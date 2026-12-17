// The glow's pass of the mesh pipeline (C-21, D305): the faint light of a thin shell of plasma held by a magnetic
// field. The field cannot be seen; the plasma it holds can. Everything here follows from that (D193):
//
// - The shell is optically thin, so what reaches the eye is its emission summed along the line of sight. A wall of
//   thickness t on a radius R is crossed by a path that grows toward the rim, as a chord of the wall, and falls to
//   nothing at the outer edge. Each side of the shell is drawn, so the far wall adds its own light where no solid hides it.
// - The field is a dipole along the world's +Y through g_glowField.xyz. Its lines lie in planes through the axis, so
//   on the shell they run pole to pole, and the plasma's filaments lie along them. The trapped particles drift round
//   the axis, faster on the lines that reach farther out, and a filament lives a while before others replace it.
// - Trapped plasma gathers toward the field's equator, so the shell is brighter round the waist than at the poles.
// - A strike heats the plasma where it lands. The heat runs along the field's line both ways, fast, and only slowly
//   across it, and is gone in STRIKE_SECONDS.
//
// The light is added over the frame, and the alpha left as it is: with multisampling the resolve then lays it over
// the frame as light added (MeshResolvePS.hlsl).
//
// The same pass draws an engine's exhaust (C-36), on the instances its flags mark, in the exhaust's own frame: its origin
// the middle of the bell's exit, its +Z downstream. Under D193, what is seen of a burning engine in vacuum is light the
// gas and the metal give themselves; nothing is there for it to light:
//
// - The bell is radiatively cooled: its metal glows by its heat, as a grey body of EMISSIVITY at a temperature that falls
//   from its throat to its exit, and follows the engine's burn with the lag of its own heat (GameApp's NozzleHeat). Its
//   light is Planck's law at three wavelengths, against a white face under the star the scene is lit by.
// - The plume expands freely into vacuum: a broad cone, its density falling as the square of the distance and across it
//   as a Gaussian of the angle, 1/e at ALPHA (Simons' model gives 43 to 46 degrees for this bell). Its light is from
//   collisions, two bodies at a time, so it goes as the density squared: brightest at the exit, and gone a few exit
//   radii out. It is optically thin, so what reaches the eye is its emission summed along the line of sight, from where
//   the line enters the cone to where it leaves it, or the solids hide it. The gas inside the bell is the same gas,
//   denser by the bell's area ratio.

cbuffer Scene : register(b0)
{
  float4 g_clipRows[4];
  float4 g_starToward;
  float4 g_starColor;
  float4 g_fillToward;
  float4 g_fillColor;
  float4 g_ambient;
  float4 g_materials[6];
  float4 g_eye;        // the camera's place in the world; w: the shell's radius
  float4 g_glowColor;  // the colour of the emission line; w: how bright the shell is at rest
  float4 g_glowField;  // the field's middle, on its axis; w: the seconds the plasma has drifted
  float4 g_glowStrike; // where the shell was struck; w: the seconds since, below 0 none
};

cbuffer Instance : register(b1)
{
  float4 g_worldRows[3]; // where the part stands
  float g_lamp;          // an exhaust's: the plume's thrust, or the bell's temperature against full thrust's; the Shield's none
  uint g_part;
  uint g_lightFirst;
  uint g_lightCount; // the high 16 bits: the instance's flags
};

struct GlowVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
  float3 local : LOCAL;  // the point in the part's own frame
  float3 localEye : EYE; // the eye in the part's own frame
};

static const float PI = 3.14159265;
static const float TAU = 6.28318531;

// The shell's wall, against its radius (g_eye.w, 140 m on a full station): 10 m on 140. Its path at the rim is
// sqrt(2R/t - 1), about 5.2 times its path face on.
static const float SHELL_THICKNESS_SHARE = 10.0 / 140.0;


// The filaments: so many round the axis, a finer set beside them, and a few changes of brightness along each.
static const float FILAMENTS = 56.0;
static const float FINE_FILAMENTS = 151.0;
static const float CHANGES_ALONG = 3.0;
// The drift: a turn in two minutes on the lines at the waist, up to twice as fast on lines that reach farther out.
static const float DRIFT_RADIANS_PER_SECOND = TAU / 120.0;
static const float DRIFT_FASTEST_SHARE = 2.0;
static const float FILAMENT_LIFE_SECONDS = 20.0;
// How bright the poles are against the waist.
static const float POLE_SHARE = 0.35;
// The even haze between the filaments, and how much a filament adds over it (D310): a filament is a cell's value to
// the fourth power, so they stand out of the haze, and the two together keep the shell's mean, 0.9, as before.
static const float HAZE = 0.25;
static const float FILAMENT_GAIN = 4.64;

// A strike: its peak against the shell at rest, how wide it starts, how fast it runs along the line and across it.
static const float STRIKE_SECONDS = 1.0;
static const float STRIKE_PEAK = 1.2;
static const float STRIKE_SPOT_METERS = 8.0;
static const float STRIKE_ALONG_METERS_PER_SECOND = 200.0;
static const float STRIKE_ACROSS_METERS_PER_SECOND = 10.0;

static const float LEVELS = 255.0; // of the frame's 8-bit channels

/// A number from 0 to 1 for a cell, from an integer hash: the same on every GPU.
float Hash(uint3 _cell)
{
  uint3 v = _cell * 1664525u + 1013904223u;
  v.x += v.y * v.z;
  v.y += v.z * v.x;
  v.z += v.x * v.y;
  v ^= v >> 16u;
  v.x += v.y * v.z;
  v.y += v.z * v.x;
  v.z += v.x * v.y;
  return float(v.x & 0xFFFFFFu) / 16777216.0;
}

/// Value noise round the axis, _cells to a turn and wrapping, and a few cells along the line from pole to pole.
float Filament(float _turnShare, float _along, float _cells, uint _seed)
{
  const float u = frac(_turnShare) * _cells;
  const float i = floor(u);
  const float f = smoothstep(0.0, 1.0, u - i);
  const uint left = uint(i) % uint(_cells);
  const uint right = (left + 1u) % uint(_cells);
  const float j = floor(_along);
  const float g = smoothstep(0.0, 1.0, _along - j);
  const uint low = uint(j);
  const float below = lerp(Hash(uint3(left, low, _seed)), Hash(uint3(right, low, _seed)), f);
  const float above = lerp(Hash(uint3(left, low + 1u, _seed)), Hash(uint3(right, low + 1u, _seed)), f);
  const float n = lerp(below, above, g);
  return n * n * n * n;
}

/// The path through one wall, against the wall's thickness, for a line of sight at _cosine to its normal.
float PathThroughWall(float _cosine)
{
  const float inner = (1.0 - SHELL_THICKNESS_SHARE) * (1.0 - SHELL_THICKNESS_SHARE) - (1.0 - _cosine * _cosine);
  return (_cosine - sqrt(max(inner, 0.0))) / SHELL_THICKNESS_SHARE;
}

float3 LinearFromDisplay(float3 _display)
{
  const float3 display = saturate(_display);
  return lerp(pow((display + 0.055) / 1.055, 2.4), display / 12.92, step(display, 0.04045));
}

// The exhaust's flags (MeshView.h): MESH_INSTANCE_PLUME and MESH_INSTANCE_HOT_BELL, in the high half of g_lightCount.
static const uint PLUME = 2u;
static const uint HOT_BELL = 4u;

// The seat's ship's bell, as Tools/StationModels/MakeExhaust.py measures it from SeatShip.glb and builds Exhaust.glb on
// it, in metres from the middle of its exit: the exit's inner radius, and the throat's place and radius.
static const float EXIT_RADIUS = 1.686;
static const float THROAT_Z = -2.905;
static const float THROAT_RADIUS = 0.756;
// The plume's spread, and the cone Exhaust.glb holds it in, as MakeExhaust.py builds it.
static const float TAN_ALPHA = 1.0;
static const float PROXY_SHARE = 2.5;
static const float PROXY_LENGTH = 7.0 * EXIT_RADIUS;
// Where the plume's cone would meet the axis upstream: its density falls as the square of the distance from there.
static const float APEX_DEPTH = EXIT_RADIUS / TAN_ALPHA;
static const uint PLUME_STEPS = 24;
static const uint BELL_STEPS = 8;
// A line of sight that leaves the cone through its side is summed no farther than this: past the cone there is no light.
static const float CHORD_MOST = 4.0 * PROXY_SHARE * (EXIT_RADIUS + PROXY_LENGTH * TAN_ALPHA);
// The plume's colour, as the screen shows it, and how bright a line of sight straight across the exit is against a white
// face under the star (C-36): chosen, since no propellant is named.
static const float3 PLUME_COLOR = float3(0.55, 0.68, 1.0);
static const float PLUME_EXIT_RADIANCE = 3.0;

// The bell's metal at full thrust: its throat end and its exit, in kelvin, and how near a black body it is: a niobium
// alloy's silicide coating.
static const float THROAT_KELVIN = 1600.0;
static const float EXIT_KELVIN = 1200.0;
static const float EMISSIVITY = 0.8;
// The star the scene is lit by (D193): a body of 5,772 K giving 18 W/m2 at Cradle. A white face under it sends back
// 18 W/m2 over pi steradians, in the star's spectrum: sigma T^4 / 18 is the black body's radiance at the star's temperature
// against that face's, bolometric.
static const float STAR_KELVIN = 5772.0;
static const float STAR_RATIO = 3496588.0;
// The second radiation constant, 0.01438777 m K, over the red, green and blue wavelengths, 610, 550 and 465 nm.
static const float3 C2_OVER_WAVELENGTH = float3(23586.5, 26159.6, 30941.4);

/// The bell's radius at _z, along its wall from the throat to the exit.
float BellRadius(float _z)
{
  return lerp(THROAT_RADIUS, EXIT_RADIUS, saturate((_z - THROAT_Z) / -THROAT_Z));
}

/// The light of a grey body at _kelvin, against a white face under the star, at each channel's wavelength: Planck's law,
/// whose 2hc^2 / lambda^5 cancels between the two.
float3 GreyBody(float _kelvin)
{
  if (_kelvin < 500.0)
  {
    return float3(0.0, 0.0, 0.0); // under 500 K a body sends no light the eye sees; and exp(c2 / lambda T) would overflow
  }
  return EMISSIVITY * STAR_RATIO * (exp(C2_OVER_WAVELENGTH / STAR_KELVIN) - 1.0) / (exp(C2_OVER_WAVELENGTH / _kelvin) - 1.0);
}

/// The plume's emission at _point, against its emission at the middle of the exit.
float PlumeEmission(float3 _point)
{
  if (_point.z < 0.0)
  {
    return 0.0;
  }
  const float width = TAN_ALPHA * (_point.z + APEX_DEPTH);
  const float closeness = EXIT_RADIUS / width;
  const float across = dot(_point.xy, _point.xy) / (width * width);
  return closeness * closeness * closeness * closeness * exp(-2.0 * across);
}

/// The plume's emission summed along the line of sight from _eye toward _toward, unit length, from _from to _to metres out.
/// It is summed over the angle the line turns through seen from the cone's apex, where the emission's fall with
/// reach is gentle, rather than over the distance, where it is steep.
float PlumeColumn(float3 _eye, float3 _toward, float _from, float _to)
{
  const float3 apex = float3(0.0, 0.0, -APEX_DEPTH);
  const float nearest = dot(apex - _eye, _toward);
  const float miss = max(length(_eye + nearest * _toward - apex), 0.05 * APEX_DEPTH);
  const float first = atan((_from - nearest) / miss);
  const float last = atan((_to - nearest) / miss);
  const float stride = (last - first) / float(PLUME_STEPS);
  float sum = 0.0;
  for (uint i = 0u; i < PLUME_STEPS; ++i)
  {
    const float angle = first + (float(i) + 0.5) * stride;
    const float cosine = cos(angle);
    const float along = nearest + miss * tan(angle);
    sum += PlumeEmission(_eye + along * _toward) * miss / (cosine * cosine);
  }
  return sum * stride;
}

/// The gas inside the bell summed along the line of sight from where it crosses the exit's plane to _to metres out.
float BellColumn(float3 _eye, float3 _toward, float _to)
{
  const float from = _eye.z > 0.0 && _toward.z < 0.0 ? min(-_eye.z / _toward.z, _to) : 0.0;
  const float stride = (_to - from) / float(BELL_STEPS);
  float sum = 0.0;
  for (uint i = 0u; i < BELL_STEPS; ++i)
  {
    const float z = _eye.z + (from + (float(i) + 0.5) * stride) * _toward.z;
    const float closeness = EXIT_RADIUS / BellRadius(min(z, 0.0));
    sum += closeness * closeness * closeness * closeness;
  }
  return sum * stride;
}

/// What an exhaust's instance adds at a pixel of its part: the plume's, or the hot bell's.
float3 ExhaustLight(GlowVertex _vertex, bool _front, uint _flags)
{
  const float3 eye = _vertex.localEye;
  const float3 from = _vertex.local - eye;
  const float reach = length(from);
  const float3 toward = from / max(reach, 1.0e-4);
  const bool bell = _vertex.local.z <= 0.005;
  const bool inside = length(_vertex.local.xy) < BellRadius(_vertex.local.z);
  if ((_flags & HOT_BELL) != 0u)
  {
    if (!bell)
    {
      return float3(0.0, 0.0, 0.0);
    }
    const float kelvin = lerp(THROAT_KELVIN, EXIT_KELVIN, saturate((_vertex.local.z - THROAT_Z) / -THROAT_Z)) * g_lamp;
    return g_starColor.rgb * GreyBody(kelvin);
  }
  // The plume's instance: the gas inside the bell on the bell's inner shell, the plume on its cone.
  float column = 0.0;
  if (bell)
  {
    column = inside ? BellColumn(eye, toward, reach) : 0.0;
  }
  else
  {
    const float leaving = toward.z > 1.0e-4 ? (PROXY_LENGTH - eye.z) / toward.z : (toward.z < -1.0e-4 ? -eye.z / toward.z : CHORD_MOST);
    const bool eyeInside = eye.z >= 0.0 && eye.z <= PROXY_LENGTH && length(eye.xy) <= PROXY_SHARE * (EXIT_RADIUS + eye.z * TAN_ALPHA);
    if (_front)
    {
      column = PlumeColumn(eye, toward, reach, min(leaving, reach + CHORD_MOST));
    }
    else if (eyeInside)
    {
      column = PlumeColumn(eye, toward, 0.0, reach);
    }
  }
  // Against the column straight across the exit's middle: EXIT_RADIUS sqrt(pi / 2) of the exit's emission.
  return LinearFromDisplay(PLUME_COLOR) * (PLUME_EXIT_RADIANCE * g_lamp * column / (EXIT_RADIUS * 1.25331414));
}

float4 main(GlowVertex _vertex, bool _front : SV_IsFrontFace) : SV_Target
{
  const uint flags = g_lightCount >> 16u;
  if ((flags & (PLUME | HOT_BELL)) != 0u)
  {
    return float4(ExhaustLight(_vertex, _front, flags), 0.0);
  }
  const float3 normal = normalize(_vertex.normal);
  const float3 toEye = normalize(g_eye.xyz - _vertex.world);
  const float path = PathThroughWall(abs(dot(normal, toEye)));

  // The field's coordinates: round the axis, the magnetic latitude, and the line's reach at the equator.
  const float3 fromMiddle = _vertex.world - g_glowField.xyz;
  const float outward = length(fromMiddle.xz);
  const float away = max(length(fromMiddle), 1.0e-3);
  const float around = atan2(fromMiddle.z, fromMiddle.x);
  const float latitude = atan2(fromMiddle.y, outward);
  const float cosLatitude = outward / away;
  const float reach = away / max(cosLatitude * cosLatitude, 1.0e-3) / max(g_eye.w, 1.0);

  const float drift = DRIFT_RADIANS_PER_SECOND * clamp(reach, 1.0, DRIFT_FASTEST_SHARE);
  const float along = (latitude / PI + 0.5) * CHANGES_ALONG;

  // Two generations of filaments, half a life apart, each fading in and out as it is born and lost.
  float filaments = 0.0;
  for (uint generation = 0u; generation < 2u; ++generation)
  {
    const float age = g_glowField.w / FILAMENT_LIFE_SECONDS + 0.5 * float(generation);
    const float born = floor(age);
    const float life = age - born;
    const float weight = 1.0 - abs(2.0 * life - 1.0);
    const float turnShare = (around - drift * life * FILAMENT_LIFE_SECONDS) / TAU;
    const uint seed = uint(born) * 2u + generation;
    const float coarse = Filament(turnShare, along, FILAMENTS, seed);
    const float fine = Filament(turnShare, along * 2.0, FINE_FILAMENTS, seed + 7919u);
    filaments += weight * (0.7 * coarse + 0.3 * fine);
  }
  float emission = g_glowColor.w * (POLE_SHARE + (1.0 - POLE_SHARE) * cosLatitude * cosLatitude) * (HAZE + FILAMENT_GAIN * filaments);

  const float since = g_glowStrike.w;
  if (since >= 0.0 && since < STRIKE_SECONDS)
  {
    const float3 struck = g_glowStrike.xyz - g_glowField.xyz;
    const float struckOut = length(struck.xz);
    const float turned = around - atan2(struck.z, struck.x);
    const float apart = abs(atan2(sin(turned), cos(turned)));
    const float acrossMeters = apart * 0.5 * (outward + struckOut);
    const float alongMeters = length(float2(outward - struckOut, fromMiddle.y - struck.y));
    const float alongSpread = STRIKE_SPOT_METERS + STRIKE_ALONG_METERS_PER_SECOND * since;
    const float acrossSpread = STRIKE_SPOT_METERS + STRIKE_ACROSS_METERS_PER_SECOND * since;
    const float fade = (1.0 - since / STRIKE_SECONDS) * (1.0 - since / STRIKE_SECONDS);
    const float alongShare = alongMeters / alongSpread;
    const float acrossShare = acrossMeters / acrossSpread;
    const float spot = exp(-0.5 * (alongShare * alongShare + acrossShare * acrossShare));

    emission += STRIKE_PEAK * fade * sqrt(STRIKE_SPOT_METERS / alongSpread) * spot;
  }

  // Rounded to the frame's levels up or down by chance, in proportion, so a faint glow does not band; light is never
  // taken away.
  const float3 light = g_glowColor.rgb * (emission * path) * LEVELS;
  const float chance = frac(52.9829189 * frac(dot(_vertex.position.xy, float2(0.06711056, 0.00583715))));
  // The glow is authored, and rounded, as the screen shows it; the pass draws through the back buffer's sRGB view and is
  // added as light (C-25), so the level is decoded to the light it stands for: over the dark sky it shows as before.
  return float4(LinearFromDisplay(floor(light + chance) / LEVELS), 0.0);
}
