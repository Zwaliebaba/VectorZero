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
// The same pass draws a hot face of a ship's engine (C-36), on the instances MESH_INSTANCE_HOT marks: what of a nuclear
// thermal engine burning hydrogen gives light of its own in vacuum (D193). Not its plume: hydrogen has no dipole, and
// the Balmer lines' upper level is 2.7e-23 of the gas at the core's 2,700 K. Not its bell: the hydrogen cools it on its
// way to the core. The core's exit face, seen through the throat, is a grey body at the core's temperature: its light is
// Planck's law at three wavelengths against a white face under the star the scene is lit by.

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
  float g_lamp;          // a hot face's temperature against CORE_KELVIN; the Shield's none
  uint g_part;
  uint g_lightFirst;
  uint g_lightCount; // the high 16 bits: the instance's flags
};

struct GlowVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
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

// MESH_INSTANCE_HOT (MeshView.h), in the high half of g_lightCount.
static const uint HOT = 2u;
// The core of a nuclear thermal engine at full power, and the hydrogen leaving it: 2,700 K (NASA NTRS 20190002787). After
// the burn a trickle of hydrogen carries the decay heat away at a high, roughly constant exit temperature (OSTI 4174542).
static const float CORE_KELVIN = 2700.0;
// The fuel's faces: carbide and graphite, near a black body.
static const float EMISSIVITY = 0.85;
// The star the scene is lit by (D193): a body of 5,772 K giving 18 W/m2 at Cradle. A white face under it sends back
// 18 W/m2 over pi steradians, in the star's spectrum: sigma T^4 / 18 is the black body's radiance at the star's
// temperature against that face's, bolometric.
static const float STAR_KELVIN = 5772.0;
static const float STAR_RATIO = 3496588.0;
// The second radiation constant, 0.01438777 m K, over the red, green and blue wavelengths, 610, 550 and 465 nm.
static const float3 C2_OVER_WAVELENGTH = float3(23586.5, 26159.6, 30941.4);

/// The light of a grey body at _kelvin against a white face under the star, at each channel's wavelength: Planck's law,
/// whose 2hc^2 / lambda^5 cancels between the two.
float3 GreyBody(float _kelvin)
{
  if (_kelvin < 500.0)
  {
    return float3(0.0, 0.0, 0.0); // under 500 K a body sends no light the eye sees, and exp(c2 / lambda T) would overflow
  }
  return EMISSIVITY * STAR_RATIO * (exp(C2_OVER_WAVELENGTH / STAR_KELVIN) - 1.0) / (exp(C2_OVER_WAVELENGTH / _kelvin) - 1.0);
}

float4 main(GlowVertex _vertex) : SV_Target
{
  if (((g_lightCount >> 16u) & HOT) != 0u)
  {
    return float4(g_starColor.rgb * GreyBody(CORE_KELVIN * g_lamp), 0.0);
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
