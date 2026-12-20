// The planets pipeline's pixel shader (D181, ADR-041): a body's surface drawn from noise alone, with no
// image, as a placeholder until the art pass after G0 (D173). Its features come from warped fractal
// noise over the sphere's normal; a palette and a seed per body make each one its own. Every body of
// Valen is cold, 95 K at the home group and 42 K at Tessaly, so none has liquid water or clouds of
// water (D194): at most a faint haze. Hollin, a gas giant, has no surface at all, only cloud decks (D196). The day side is lit as light
// falls on it, and the rim glows with the body's air, if it has any. It shares the shapes
// pipeline's vertex shader and instance record (ShapeVS.hlsl): the quad, the light's parts, and
//   radius = palette * 4096 + seed, kind 13 with the light in front of the body, 14 behind it.
// Kinds 19 and 20 are a body seen from close above it (C-19): the quad is the area to cover, the basis's right and up
// are a pixel long, its toward's fourth part is the eye's distance from the body's centre in radii, and each pixel's
// ray is followed down to the sphere, whose ground there is lit from its own normal.

struct ShapeVertex
{
  float4 position : SV_Position;
  nointerpolation float4 ends : ENDS;
  nointerpolation float4 parameters : PARAMETERS;
  nointerpolation float4 color : COLOR;
};

// The view basis (ADR-045): the view's right, up and toward-the-viewer in the frame the surfaces are
// laid on, whose y is a body's pole. The identity lays a surface on the view itself, as the outpost does;
// the 3D system view lays it on the body, so Hollin's bands follow its equator at every tilt and turn.
cbuffer Frame : register(b0)
{
  float2 g_viewportPixels;
  float g_timeSeconds;
  float g_spare;
  float4 g_right;
  float4 g_up;
  float4 g_toward;
};

static const float SEED_SPAN = 4096.0;
static const float NIGHT_FILL = 0.03; // the far disc's night fill, the light of its sky and its neighbours, in light (ADR-047)
static const float3 NIGHT_COLOR = float3(0.62, 0.70, 0.85); // the night fill's colour, as the screen shows it
static const float FACE_GAIN = 1.055; // a far disc's face in full sun over its palette, as approved: a floor of 0.035, daylight 1.02

// The planets pipeline draws through the back buffer's sRGB view and gives it light (C-25, ADR-072): the palettes are
// authored as the screen shows them, so they are decoded where they enter the lighting, and the view encodes the light.
// A face lit full keeps its colour (C-27): the ground under the eye and the far disc alike are the decoded palette times
// the light that falls on them, so the day side falls off to the terminator as light does.
float3 LinearFromDisplay(float3 _display)
{
  const float3 display = saturate(_display);
  return lerp(pow((display + 0.055) / 1.055, 2.4), display / 12.92, step(display, 0.04045));
}

// The vertex's tint, premultiplied as a display value: its colour decoded, its alpha, a coverage, kept.
float4 LinearTint(float4 _tint)
{
  const float alpha = _tint.a;
  return alpha > 0.0 ? float4(LinearFromDisplay(_tint.rgb / alpha) * alpha, alpha) : float4(0.0, 0.0, 0.0, 0.0);
}

float Hash(float3 _point)
{
  float3 p = frac(_point * 0.1031);
  p += dot(p, p.yzx + 33.33);
  return frac((p.x + p.y) * p.z);
}

float Noise(float3 _point)
{
  const float3 cell = floor(_point);
  const float3 f = frac(_point);
  const float3 w = f * f * (3.0 - 2.0 * f);
  const float a = lerp(Hash(cell), Hash(cell + float3(1.0, 0.0, 0.0)), w.x);
  const float b = lerp(Hash(cell + float3(0.0, 1.0, 0.0)), Hash(cell + float3(1.0, 1.0, 0.0)), w.x);
  const float c = lerp(Hash(cell + float3(0.0, 0.0, 1.0)), Hash(cell + float3(1.0, 0.0, 1.0)), w.x);
  const float d = lerp(Hash(cell + float3(0.0, 1.0, 1.0)), Hash(cell + float3(1.0, 1.0, 1.0)), w.x);
  return lerp(lerp(a, b, w.y), lerp(c, d, w.y), w.z);
}

// Five octaves, each half as strong and about twice as fine: 0 to 1, about 0.5 on average.
float Fractal(float3 _point)
{
  float sum = 0.0;
  float weight = 0.5;
  float3 p = _point;
  [unroll] for (int octave = 0; octave < 5; ++octave)
  {
    sum += Noise(p) * weight;
    p = p * 2.03 + float3(1.7, 9.2, 4.1);
    weight *= 0.5;
  }
  return sum / 0.96875;
}

// The surface under the normal _n, unlit, for a palette and an offset the seed gives.
// _haze is how much of the haze, of colour _hazeColor, covers the ground; _rim is how strongly the
// limb glows with _air, in light: nothing for a body with no air. _minnaert is the ground's Minnaert exponent: 1, Lambert's
// law, for a solid surface. _n is the normal in the body's frame.
float3 Surface(float3 _n, float _palette, float3 _offset, float _radiusPixels, out float _haze, out float3 _hazeColor, out float3 _air, out float _rim,
               out float _minnaert)
{
  const float3 q = _n * 2.1 + _offset;
  const float3 warp = float3(Fractal(q), Fractal(q + float3(5.2, 1.3, 2.8)), Fractal(q + float3(1.7, 9.2, 3.1)));
  const float height = Fractal(q + warp * 1.6);
  // Let subpixel grain settle to its mean as a disc recedes.
  const float resolved = smoothstep(25.0, 110.0, _radiusPixels);
  const float detail = lerp(0.5, Noise(_n * 40.0 + _offset), resolved);
  const float3 swirl = _n * 2.6 + warp * 2.2 + _offset * 1.7 + float3(3.3, 0.7, 5.9);
  _haze = 0.0;
  _hazeColor = float3(0.0, 0.0, 0.0);
  _air = float3(0.0, 0.0, 0.0);
  _rim = 0.0;
  _minnaert = 1.0;
  float3 surface = float3(0.0, 0.0, 0.0);
  if (_palette < 0.5)
  {
    // Ice shell, as Cradle (D194): bright water ice over an ocean that Hollin's tides keep liquid,
    // crossed by long reddish-brown lineae where the shell has cracked and refrozen, and blotched by
    // chaos terrain, broken blocks of ice in darker refrozen brine. No clouds, and no air to glow.
    const float3 ice = lerp(float3(0.71, 0.79, 0.84), float3(0.97, 0.98, 0.97), smoothstep(0.35, 0.70, height));
    surface = ice * (0.94 + detail * 0.10);
    const float chaos = smoothstep(0.68, 0.76, Fractal(q * 0.9 + float3(7.1, 3.3, 1.9)));
    const float blocks = smoothstep(0.45, 0.60, Noise(_n * 26.0 + _offset));
    surface = lerp(surface, lerp(float3(0.56, 0.40, 0.29), float3(0.86, 0.82, 0.77), blocks), chaos);
    // Lineae: long bands that arc across the globe and cross one another, each near a great circle
    // and wandering a little off it, darker along their middles.
    float lineae = 0.0;
    [unroll] for (int band = 0; band < 7; ++band)
    {
      const float3 key = _offset + float3((float)band * 1.37, (float)band * 2.71, (float)band * 0.53);
      const float3 axis = normalize(float3(Hash(key), Hash(key + float3(5.1, 0.0, 0.0)), Hash(key + float3(0.0, 9.3, 0.0))) - 0.5);
      // Share the terrain's warp between faults. A pixel-wide footprint softens distant fractures.
      const float offPlane = abs(dot(_n + (warp - 0.5) * 0.12, axis) + (Noise(_n * 4.0 + key) - 0.5) * 0.06);
      const float width = 0.004 + 0.009 * Hash(key + float3(0.0, 0.0, 3.7));
      const float footprint = max(width, 1.2 / max(_radiusPixels, 1.0));
      lineae = max(lineae, (1.0 - smoothstep(0.0, footprint, offPlane)) * width / footprint);
    }
    const float fine = 1.0 - smoothstep(0.002, 0.008, abs(Fractal(q * 2.9 + float3(2.2, 8.1, 4.4)) - 0.5));
    // Raised frost along the edges of resolved faults around darker refrozen cores.
    const float frost = lineae * (1.0 - lineae) * resolved;
    surface = lerp(surface, float3(0.98, 0.99, 1.0), frost * 1.6);
    surface = lerp(surface, float3(0.55, 0.32, 0.20), saturate(lineae * lineae + fine * 0.32 * resolved));
    _air = float3(0.62, 0.70, 0.82);
    _rim = 0.23;
  }
  else if (_palette < 1.5)
  {
    // Rust, as Veil: dust plains and dark basins, a pale polar cap, thin haze.
    // A tenth brighter than the approved mockup's, in its hue, so Veil never reads as a hole in Valen's
    // edge light (AC-9, ADR-052).
    surface = lerp(float3(0.22, 0.09, 0.05), float3(0.70, 0.40, 0.20), smoothstep(0.30, 0.72, height));
    surface *= 0.95 + detail * 0.3;
    surface = lerp(surface, float3(0.80, 0.72, 0.62), smoothstep(0.88, 0.98, abs(_n.y)) * 0.7);
    // A basin and its raised lip fit inside one cell, so no search of neighbouring cells is needed.
    const float3 rock = _n * 4.5 + _offset;
    const float3 cell = floor(rock);
    const float3 center = 0.5 + (float3(Hash(cell), Hash(cell + 3.1), Hash(cell + 7.7)) - 0.5) * 0.32;
    const float basin = length(frac(rock) - center) / (0.13 + 0.14 * Hash(cell + 1.9));
    const float lip = 1.0 - smoothstep(0.0, 0.26, abs(basin - 1.0));
    const float pit = 1.0 - smoothstep(0.50, 1.0, basin);
    surface *= 1.0 + (0.32 * lip - 0.36 * pit) * smoothstep(14.0, 58.0, _radiusPixels);
    // A thin, cold atmosphere carries a faint ochre haze, never water cloud (D194).
    _haze = smoothstep(0.62, 0.80, Fractal(swirl)) * 0.15;
    _hazeColor = float3(0.78, 0.62, 0.46);
    _air = float3(0.62, 0.36, 0.20);
    _rim = 1.98;
  }
  else if (_palette < 2.5)
  {
    // Ice: blue-white plains crossed by darker cracks.
    const float crack = 1.0 - smoothstep(0.0, 0.035, abs(Fractal(q * 1.7) - 0.5));
    surface = lerp(float3(0.62, 0.74, 0.84), float3(0.92, 0.95, 0.98), height);
    surface = lerp(surface, float3(0.30, 0.44, 0.58), crack * 0.6);
    // At 42 K nothing condenses into cloud; a thin nitrogen haze shows only at the limb (D194).
    _air = float3(0.45, 0.65, 0.85);
    _rim = 0.40;
  }
  else if (_palette < 3.5)
  {
    // Ash: grey rock, darker seas of old lava, and no air: no haze and no glow at the limb.
    surface = lerp(float3(0.20, 0.20, 0.22), float3(0.58, 0.56, 0.54), smoothstep(0.35, 0.70, height));
    surface *= 0.85 + detail * 0.3;
  }
  else
  {
    // Gas giant, as Hollin (D196): no surface, only cloud decks in latitude bands of cream, tan and
    // brown, their edges torn by turbulence and sheared along the bands, and a few storm ovals. A deep, scattering
    // atmosphere darkens toward the limb more gently than Lambert's law would: Minnaert's law with k under 1.
    const float turbulence = Fractal(_n * float3(4.0, 10.0, 4.0) + _offset) - 0.5;
    const float latitude = _n.y + turbulence * 0.15 + (detail - 0.5) * 0.012;
    const float jet = Fractal(float3(_n.x * 2.5, latitude * 32.0, _n.z * 2.5) + _offset * 1.3) - 0.5;
    const float bands = sin(latitude * 23.0 + _offset.x) * 0.58 + sin(latitude * 9.0 + _offset.y) * 0.42 + jet * resolved;
    surface = lerp(float3(0.96, 0.91, 0.81), float3(0.79, 0.59, 0.39), smoothstep(-0.40, 0.25, bands));
    surface = lerp(surface, float3(0.51, 0.40, 0.35), smoothstep(0.35, 0.94, bands));
    // Narrow banks of high cloud fold into the jet edges. Fade the fine structure on small discs.
    const float wisps = sin(latitude * 116.0 + jet * 11.0 + turbulence * 6.0);
    const float shear = 1.0 - smoothstep(0.05, 0.60, abs(bands - 0.24));
    surface *= 1.0 + (0.46 * jet + 0.16 * (detail - 0.5) + 0.09 * shear * wisps) * resolved;
    [unroll] for (int storm = 0; storm < 3; ++storm)
    {
      const float3 key = _offset + float3((float)storm * 3.1, (float)storm * 1.7, (float)storm * 5.3);
      const float3 eye = storm == 0 ? normalize(float3(-0.42, 0.34, 0.84))
                                     : normalize(float3(Hash(key) - 0.5, (Hash(key + float3(2.0, 0.0, 0.0)) - 0.5) * 0.9, 0.55));
      const float size = storm == 0 ? 1.47 : 0.45;
      const float3 apart = _n - eye;
      const float oval = sqrt(dot(apart.xz, apart.xz) / (0.13 * 0.13) + apart.y * apart.y / (0.07 * 0.07)) / size + turbulence * 0.35 + resolved * (jet * 0.22 + wisps * 0.035);
      const float3 stormColor = storm == 0 ? float3(0.84, 0.44, 0.26) * (1.0 + resolved * (jet * 0.45 + 0.12 * cos(oval * 13.0 + 4.0 * jet))) : float3(0.96, 0.93, 0.86);
      surface = lerp(surface, stormColor, (1.0 - smoothstep(0.55, 1.0, oval)) * 0.85);
      surface *= 1.0 - 0.18 * (smoothstep(0.85, 1.0, oval) - smoothstep(1.0, 1.25, oval));
    }
    _air = float3(0.85, 0.76, 0.60);
    _rim = 0.26 + 0.06 * resolved;
    _minnaert = 0.9;
  }
  return surface;
}

// Minnaert's law: the share of full sun a ground sends back toward the eye, with _incidence and _emission the cosines from
// its normal to the light and to the eye. k = 1 is Lambert's law; the emission is held off zero so the limb stays finite.
float Minnaert(float _incidence, float _emission, float _k)
{
  return pow(saturate(_incidence), _k) * pow(max(_emission, 0.05), _k - 1.0);
}

// A body seen from close above it (kinds 19 and 20): the eye at the origin, the body's centre g_toward.w radii straight
// down the frame's -y. Each pixel's ray meets the sphere or passes over its horizon; the ground it meets is laid out by
// its normal in that frame and lit by Minnaert's law, Lambert's for solid ground. The body has no air (D194): the terminator is sharp, nothing glows
// at the limb, and the night side is black, lit by nothing brighter than a full Hollin, some 1/1300 of the star.
float4 NearSurface(ShapeVertex _vertex, float _kind)
{
  const float eyeDistance = g_toward.w;
  const float2 axis = g_viewportPixels * 0.5 + float2(g_right.w, g_up.w);
  const float2 pixel = _vertex.position.xy - axis;
  const float3 ray = normalize(pixel.x * g_right.xyz - pixel.y * g_up.xyz - g_toward.xyz);
  const float focal = 1.0 / max(length(g_right.xyz), 1e-6);
  // A pixel's coverage by the angle between its ray and the horizon's, so the limb is smoothed over one pixel.
  const float fromNadir = acos(clamp(-ray.y, -1.0, 1.0));
  const float coverage = saturate(0.5 + (asin(1.0 / eyeDistance) - fromNadir) * focal);
  if (coverage <= 0.0)
  {
    discard;
  }
  // Where the ray meets the sphere, the nearer of the two: t^2 + 2 t D ray.y + D^2 - 1 = 0.
  const float b = eyeDistance * ray.y;
  const float t = -b - sqrt(max(b * b - eyeDistance * eyeDistance + 1.0, 0.0));
  const float3 normal = normalize(float3(ray.x * t, ray.y * t + eyeDistance, ray.z * t));

  const float right = _vertex.parameters.y;
  const float up = _vertex.parameters.w;
  const float toward = sqrt(saturate(1.0 - right * right - up * up)) * (_kind < 19.5 ? 1.0 : -1.0);
  const float3 light = normalize(right * normalize(g_right.xyz) + up * normalize(g_up.xyz) + toward * g_toward.xyz);

  const float packed = floor(_vertex.parameters.x + 0.5);
  const float palette = floor(packed / SEED_SPAN);
  const float seed = packed - palette * SEED_SPAN;
  const float3 seedOffset = frac(float3(seed * 0.1731, seed * 0.3713, seed * 0.5119)) * 97.0;
  float haze;
  float3 hazeColor;
  float3 air;
  float rimStrength;
  float minnaert;
  const float3 ground = Surface(normal, palette, seedOffset, focal, haze, hazeColor, air, rimStrength, minnaert);
  // In light: the ground's colour decoded, times the share of the sun it sends back.
  const float3 lit = LinearFromDisplay(lerp(ground, hazeColor, haze)) * Minnaert(dot(normal, light), saturate(-dot(ray, normal)), minnaert);
  const float4 tint = LinearTint(_vertex.color);
  return float4(tint.rgb * lit, tint.a) * coverage;
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float shapeKind = floor(_vertex.parameters.z + 0.5);
  if (shapeKind > 18.5)
  {
    return NearSurface(_vertex, shapeKind);
  }
  const float2 low = min(_vertex.ends.xy, _vertex.ends.zw);
  const float2 high = max(_vertex.ends.xy, _vertex.ends.zw);
  const float2 center = (low + high) * 0.5;
  const float radius = max((high.x - low.x) * 0.5, 1e-3);
  const float2 offset = (_vertex.position.xy - center) / radius;
  const float across = dot(offset, offset);
  const float coverage = saturate(0.5 - (sqrt(across) - 1.0) * radius);
  if (coverage <= 0.0)
  {
    discard;
  }

  // The light, rebuilt from its right and up parts as the shapes pipeline does (ADR-021).
  const float kind = floor(_vertex.parameters.z + 0.5);
  const float right = _vertex.parameters.y;
  const float up = _vertex.parameters.w;
  const float toward = sqrt(saturate(1.0 - right * right - up * up)) * (kind < 13.5 ? 1.0 : -1.0);
  const float3 light = float3(right, up, toward);
  const float3 normal = float3(offset.x, -offset.y, sqrt(saturate(1.0 - across)));

  const float packed = floor(_vertex.parameters.x + 0.5);
  const float palette = floor(packed / SEED_SPAN);
  const float seed = packed - palette * SEED_SPAN;
  const float3 seedOffset = frac(float3(seed * 0.1731, seed * 0.3713, seed * 0.5119)) * 97.0;

  float haze;
  float3 hazeColor;
  float3 air;
  float rimStrength;
  float minnaert;
  // The surface is laid on the body's frame; the light, the rim and the limb stay the view's.
  const float3 body = normal.x * g_right.xyz + normal.y * g_up.xyz + normal.z * g_toward.xyz;
  const float3 ground = Surface(body, palette, seedOffset, radius, haze, hazeColor, air, rimStrength, minnaert);
  const float3 albedo = LinearFromDisplay(lerp(ground, hazeColor, haze) * FACE_GAIN);

  // In light (C-27): the ground times the sun it sends back, so the day side falls off to the terminator as light does.
  // The night side keeps a faint cool fill, the light of its sky and its neighbours (ADR-047), so the limb still reads
  // against space and a mark on the dark half stands on ground rather than in a hole. The air, if any, glows at the limb
  // in the star's light alone, the fill being a viewing concession; it reaches a little past the ground's terminator,
  // the twilight that forward scattering gives.
  const float facing = dot(normal, light);
  const float3 night = LinearFromDisplay(NIGHT_COLOR) * (NIGHT_FILL * (1.0 - saturate(facing)));
  // Scattered light softens only the giant's terminator. Keep the solid moons' sharp shadow.
  const float twilight = palette > 3.5 ? 0.018 * (1.0 - smoothstep(0.0, 0.12, abs(facing))) : 0.0;
  const float3 lit = albedo * (Minnaert(facing, normal.z, minnaert) + night + twilight);
  const float rim = pow(saturate(1.0 - normal.z), palette > 3.5 ? 4.0 : 2.6) * smoothstep(-0.3, 0.6, facing);
  const float3 shaded = saturate(lit + LinearFromDisplay(air) * (rim * rimStrength));
  const float4 tint = LinearTint(_vertex.color);
  return float4(tint.rgb * shaded, tint.a) * coverage;
}
