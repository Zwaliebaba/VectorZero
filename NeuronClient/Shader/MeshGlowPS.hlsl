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
// thermal engine burning hydrogen gives light of its own in vacuum (D193). Not its hydrogen: it has no dipole, and the
// Balmer lines' upper level is 2.7e-23 of the gas at the core's 2,700 K. Not its bell: the hydrogen cools it on its way
// to the core. The core's exit face, seen through the throat, is a grey body at the core's temperature: its light is
// Planck's law at three wavelengths against a white face under the star the scene is lit by. The face is not one
// temperature (C-46): it is hottest in its middle and cooler toward the reflector round it, and it is the ends of the
// fuel's assemblies, each cooler where it meets the cooled structure between it and the next.
//
// And it draws the engine's plume (C-46, D355), on the instances MESH_INSTANCE_PLUME marks. By the owner's choice the
// burn is seen from the side, which the hydrogen alone would not let it be. What is drawn is the nearest true thing: the
// core's own fuel, shed as grains too coarse to cool with the gas, each a grey body that leaves the bell as hot as the
// core and cools by its own light as it flies. Its colour, its cooling and its thinness are physics. Its amount is not:
// an engine of this kind sheds its fuel mostly as gas, which is dark, and the amount is chosen for the eye (D355).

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
  float g_lamp;          // a hot face's temperature against CORE_KELVIN; a plume's strength; the Shield's none
  uint g_part;
  uint g_lightFirst;
  uint g_lightCount; // the high 16 bits: the instance's flags
};

struct GlowVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
  float3 local : LOCAL; // the point in the part's own frame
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

// MESH_INSTANCE_HOT and MESH_INSTANCE_PLUME (MeshView.h), in the high half of g_lightCount.
static const uint HOT = 2u;
static const uint PLUME = 4u;
// The core of a nuclear thermal engine at full power, and the hydrogen leaving it: 2,700 K (NASA NTRS 20190002787). The
// instance's lamp share is the face's temperature against it, which falls after the burn as the core's power comes down.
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

// The core's exit face (C-46), in the frame of Tools/StationModels/MakeExhaust.py's disc: its axis through the origin.
// The throat's radius, which MakeExhaust.py measures and Tools/StationModels/Check.py holds this to; how much cooler the
// face is at that radius than in its middle; the fuel's assemblies, hexagons seven across the throat; and how much
// cooler an assembly is at its edge than in its middle.
static const float CORE_FACE_METERS = 0.756;
static const float CORE_RIM_COOLER = 0.15;
static const float CORE_ASSEMBLY_METERS = 0.216;
static const float CORE_SEAM_COOLER = 0.12;

/// How hot the core's exit face is at _at, in metres from its axis, against its middle: falling as the square of the
/// radius toward the rim, and across each assembly as the sixth power of the way from its middle to its edge, so that
/// an assembly is even across its middle and the seams are narrow.
float FaceShare(float2 _at)
{
  // The assemblies' middles: two lattices of a pitch across the flats, one half a cell from the other.
  const float2 LATTICE = float2(1.0, 1.7320508);
  const float2 scaled = _at / CORE_ASSEMBLY_METERS;
  const float2 first = scaled - LATTICE * floor(scaled / LATTICE + 0.5);
  const float2 moved = scaled - 0.5 * LATTICE;
  const float2 second = moved - LATTICE * floor(moved / LATTICE + 0.5);
  const float2 from = abs(dot(first, first) < dot(second, second) ? first : second);
  // 0 at the assembly's middle, 1 on its edge: the farthest of the three ways across its flats.
  const float edge = 2.0 * max(from.x, 0.5 * from.x + 0.8660254 * from.y);
  const float edge2 = edge * edge;
  const float rim = dot(_at, _at) / (CORE_FACE_METERS * CORE_FACE_METERS);
  return (1.0 - CORE_RIM_COOLER * rim) * (1.0 - CORE_SEAM_COOLER * edge2 * edge2 * edge2);
}

// The plume (C-46, D355), in the frame of MakeExhaust.py's Plume.glb: its origin the middle of the bell's exit, +Z
// downstream. The grains leave along the bell's wall, so they fill the cone its last length points along: the exit's
// radius and how much wider the cone grows a metre, which MakeExhaust.py measures and Check.py holds these to, and how
// far the plume is drawn, where its light is under a level of the frame.
static const float PLUME_EXIT_METERS = 1.686;
static const float PLUME_SPREAD = 0.27;
static const float PLUME_METERS = 60.0;
// A grain of radius r, density rho and heat capacity c, at speed v, cools by its own light alone, so that 1 / T^3 grows
// evenly along its way: T = T0 / (1 + z / L)^(1/3), with L = v rho c r / (9 e sigma T0^3). For graphite, rho c =
// 4.0e6 J/m3 K, in grains 0.1 mm across leaving at 1 km/s, as hot as the core and as black as its face: 23.4 m.
static const float PLUME_COOLS_METERS = 23.4;
// How much of a line of sight across the plume's middle at the exit the grains cover: its optical depth there. This is
// the one figure chosen for the eye (D355): 2.6 g of such grains a second.
static const float PLUME_DEPTH = 1.0e-5;
// The steps the light is summed in along each half of the line of sight's way through the plume.
static const uint PLUME_STEPS = 8u;

/// The plume's light from a metre of a line of sight at _at, as GreyBody gives it: the grains' share of that metre times
/// their light. They thin as the cone widens, as the square of its radius, and across it from twice the mean on the
/// axis to none at its edge; a line across the exit's middle then meets PLUME_DEPTH of them.
float3 PlumeLight(float3 _at)
{
  const float radius = PLUME_EXIT_METERS + PLUME_SPREAD * _at.z;
  const float across = dot(_at.xy, _at.xy) / (radius * radius);
  if (_at.z < 0.0 || _at.z > PLUME_METERS || across >= 1.0)
  {
    return float3(0.0, 0.0, 0.0);
  }
  const float thin = PLUME_EXIT_METERS / radius;
  const float grains = 0.75 * PLUME_DEPTH / PLUME_EXIT_METERS * thin * thin * (1.0 - across);
  return grains * GreyBody(CORE_KELVIN * exp(log(1.0 + _at.z / PLUME_COOLS_METERS) / -3.0));
}

/// Where the line from _from along _toward, a unit vector, is inside the plume's cone, as metres along it: x where it
/// enters and y where it leaves, y under x when it is never inside.
float2 PlumeWay(float3 _from, float3 _toward)
{
  float enters = -1.0e6;
  float leaves = 1.0e6;
  // Between the exit's plane and the plume's end.
  if (abs(_toward.z) < 1.0e-6)
  {
    if (_from.z < 0.0 || _from.z > PLUME_METERS)
    {
      return float2(0.0, -1.0);
    }
  }
  else
  {
    const float exit = -_from.z / _toward.z;
    const float end = (PLUME_METERS - _from.z) / _toward.z;
    enters = max(enters, min(exit, end));
    leaves = min(leaves, max(exit, end));
  }
  // Inside the cone x^2 + y^2 <= (R + k z)^2: a t^2 + b t + c <= 0 along the line.
  const float radius = PLUME_EXIT_METERS + PLUME_SPREAD * _from.z;
  const float a = dot(_toward.xy, _toward.xy) - PLUME_SPREAD * PLUME_SPREAD * _toward.z * _toward.z;
  const float b = 2.0 * (dot(_from.xy, _toward.xy) - PLUME_SPREAD * radius * _toward.z);
  const float c = dot(_from.xy, _from.xy) - radius * radius;
  if (abs(a) < 1.0e-6)
  {
    // Along the cone's own slope: one crossing, or none.
    if (abs(b) < 1.0e-9)
    {
      if (c > 0.0)
      {
        return float2(0.0, -1.0);
      }
    }
    else if (b > 0.0)
    {
      leaves = min(leaves, -c / b);
    }
    else
    {
      enters = max(enters, -c / b);
    }
  }
  else
  {
    const float inside = b * b - 4.0 * a * c;
    if (inside > 0.0)
    {
      const float root = sqrt(inside);
      const float one = (-b - root) / (2.0 * a);
      const float other = (-b + root) / (2.0 * a);
      if (a > 0.0)
      {
        // Shallower than the cone: inside between the two crossings.
        enters = max(enters, one);
        leaves = min(leaves, other);
      }
      else if (_toward.z > 0.0)
      {
        // Steeper than the cone, and going downstream: inside from the later crossing on. The other is the cone's
        // mirror upstream of its point, which the exit's plane has already left out.
        enters = max(enters, max(one, other));
      }
      else
      {
        leaves = min(leaves, min(one, other));
      }
    }
    else if (a > 0.0)
    {
      return float2(0.0, -1.0);
    }
  }
  return float2(enters, leaves);
}

/// The inverse of the part's place, a turn and a move with no stretch, on _world.
float3 InPartsFrame(float3 _world)
{
  const float3 from = _world - float3(g_worldRows[0].w, g_worldRows[1].w, g_worldRows[2].w);
  return from.x * g_worldRows[0].xyz + from.y * g_worldRows[1].xyz + from.z * g_worldRows[2].xyz;
}

/// The plume's light along the line of sight through _local, a point of its room's face (Plume.glb). The room has a
/// face in front of the plume and one behind it on every line through it, and each is drawn: the one nearer the eye
/// than the middle of the line's way through the plume gives the near half of that way, and the other the far half, so
/// the two together give it once. A solid standing in the plume hides the far face and so the far half. With the eye in
/// the plume there is no near face, and the far one gives all of it from the eye on.
float3 PlumeSeen(float3 _local)
{
  const float3 eye = InPartsFrame(g_eye.xyz);
  const float3 fromEye = _local - eye;
  const float eyeMeters = length(fromEye);
  const float3 toward = fromEye / max(eyeMeters, 1.0e-4);
  const float2 way = PlumeWay(_local, toward);
  const float enters = max(way.x, -eyeMeters);
  if (way.y <= enters)
  {
    return float3(0.0, 0.0, 0.0);
  }
  const float middle = 0.5 * (enters + way.y);
  float first = middle;
  float last = way.y;
  if (middle > 0.0)
  {
    first = enters;
    last = middle;
  }
  else if (way.x <= -eyeMeters)
  {
    first = enters;
  }
  const float stride = (last - first) / float(PLUME_STEPS);
  float3 sum = float3(0.0, 0.0, 0.0);
  for (uint at = 0u; at < PLUME_STEPS; ++at)
  {
    sum += PlumeLight(_local + toward * (first + (float(at) + 0.5) * stride));
  }
  return sum * stride;
}

float4 main(GlowVertex _vertex) : SV_Target
{
  const uint flags = g_lightCount >> 16u;
  if ((flags & PLUME) != 0u)
  {
    return float4(g_starColor.rgb * PlumeSeen(_vertex.local) * g_lamp, 0.0);
  }
  if ((flags & HOT) != 0u)
  {
    return float4(g_starColor.rgb * GreyBody(CORE_KELVIN * g_lamp * FaceShare(_vertex.local.xy)), 0.0);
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
