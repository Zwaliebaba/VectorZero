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
// ray is followed down to the sphere, whose ground there is lit from its own normal. A palette with RELIEF_SPAN added asks
// for the ground's relief.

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
  float g_relief; // above 0 where a near surface that asks for it has its relief (D456)
  float4 g_right;
  float4 g_up;
  float4 g_toward;
};

static const float SEED_SPAN = 4096.0;
static const float RELIEF_SPAN = 8.0; // what a packed palette carries on top of its own number for a ground with relief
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
  // Evaluate a shared corner identically on both sides of a noise cell. Reassociating (n + 1) * scale
  // as n * scale + scale can wrap the final fraction from nearly one to zero (e.g. at -1, 14, 19).
  precise float3 p = frac(_point * 0.1031);
  precise float3 terms = p * (p.yzx + 33.33);
  p += (terms.x + terms.y) + terms.z;
  precise float value = (p.x + p.y) * p.z;
  return frac(value);
}

float Noise(float3 _point)
{
  // Form each lattice address in integers before converting it once for the hash.
  const int3 cell = int3(floor(_point));
  const float3 f = frac(_point);
  const float3 w = f * f * (3.0 - 2.0 * f);
  const float a = lerp(Hash(float3(cell)), Hash(float3(cell + int3(1, 0, 0))), w.x);
  const float b = lerp(Hash(float3(cell + int3(0, 1, 0))), Hash(float3(cell + int3(1, 1, 0))), w.x);
  const float c = lerp(Hash(float3(cell + int3(0, 0, 1))), Hash(float3(cell + int3(1, 0, 1))), w.x);
  const float d = lerp(Hash(float3(cell + int3(0, 1, 1))), Hash(float3(cell + int3(1, 1, 1))), w.x);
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

// Turn the flow in the tangent plane of an elliptical vortex. Fall off before the opposite
// hemisphere, where the tangent projection would put a second eye.
float3 Vortex(float3 _n, float3 _eye, float2 _size, float _spin, out float _radius)
{
  const float3 east = normalize(cross(float3(0.0, 1.0, 0.0), _eye));
  const float3 north = cross(_eye, east);
  const float2 p = float2(dot(_n, east), dot(_n, north)) / _size;
  _radius = length(p) + 4.0 * saturate(-dot(_n, _eye));
  const float angle = _spin * (1.0 - smoothstep(0.0, 1.85, _radius));
  float s;
  float c;
  sincos(angle, s, c);
  const float2 drift = ((c - 1.0) * p + s * float2(-p.y, p.x)) * _size;
  return east * drift.x + north * drift.y;
}

// Hollin (D196). Bend both the belts and their fine cloud streamers around the same three storms.
float3 CloudDecks(float3 _n, float3 _offset, float _scale)
{
  float eye;
  float north;
  float south;
  float3 flow = _n + Vortex(_n, normalize(float3(-0.42, 0.34, 0.84)), float2(0.205, 0.106), 5.5, eye);
  flow += Vortex(_n, normalize(float3(0.46, 0.23, 0.86)), float2(0.084, 0.046), -3.8, north);
  flow += Vortex(_n, normalize(float3(0.36, -0.45, 0.82)), float2(0.096, 0.048), 4.2, south);

  const float resolved = smoothstep(28.0, 120.0, _scale);
  const float fine = smoothstep(110.0, 420.0, _scale);
  const float roll = Fractal(flow * float3(5.0, 9.0, 5.0) + _offset) - 0.5;
  const float3 curl = flow * float3(13.0, 28.0, 13.0) + _offset + roll * 2.8;
  const float eddies = Fractal(curl) - 0.5;
  const float latitude = flow.y + 0.13 * roll + 0.043 * eddies * resolved;
  const float3 jet = float3(flow.x, latitude, flow.z);
  const float streak = Fractal(jet * float3(3.0, 51.0, 3.0) + _offset * 1.3) - 0.5;
  const float thread = Noise(jet * float3(24.0, 180.0, 24.0) + _offset + streak * 1.7) - 0.5;
  const float filaments = streak * resolved + thread * 0.32 * fine;
  const float belt = 0.57 * sin(latitude * 23.0 + _offset.x) + 0.39 * sin(latitude * 9.0 + _offset.y)
                   + 0.16 * sin(latitude * 63.0 + 3.0 * roll) * resolved + filaments;
  float3 deck = lerp(float3(0.99, 0.94, 0.84), float3(0.84, 0.60, 0.39), smoothstep(-0.52, 0.22, belt));
  deck = lerp(deck, float3(0.51, 0.30, 0.20), smoothstep(0.14, 0.79, belt));
  deck = lerp(deck, float3(0.31, 0.35, 0.40), smoothstep(0.59, 1.05, belt + roll));
  const float plume = 0.24 * eddies * resolved + 0.19 * filaments;
  const float wall = 1.0 - smoothstep(0.02, 0.31, abs(eye + plume - 0.94));
  const float pearls = 1.0 - smoothstep(0.24, 1.0, min(north, south) + plume);
  deck = lerp(deck, float3(1.0, 0.95, 0.85), max(0.76 * wall, 0.86 * pearls));
  const float3 copper = lerp(float3(0.63, 0.24, 0.13), float3(1.0, 0.68, 0.43),
                            smoothstep(-0.24, 0.32, 0.8 * eddies + filaments + flow.y - 0.34));
  deck = lerp(deck, copper, 1.0 - smoothstep(0.54, 0.98, eye + plume));
  return deck * (1.0 + 0.34 * filaments + 0.19 * eddies * resolved);
}

// Each hollow and its lip fit inside a single noise cell. Light the inward-facing wall and
// the outer bank in opposite directions, using only the light tangent to the ground.
float Impact(float3 _rock, float3 _sun, float _scale)
{
  const float3 cell = floor(_rock);
  const float3 center = 0.5 + (float3(Hash(cell), Hash(cell + 3.1), Hash(cell + 7.7)) - 0.5) * 0.32;
  const float3 radial = (frac(_rock) - center) / (0.13 + 0.14 * Hash(cell + 1.9));
  const float basin = length(radial);
  const float lip = 1.0 - smoothstep(0.0, 0.25, abs(basin - 1.0));
  const float pit = 1.0 - smoothstep(0.50, 1.0, basin);
  const float wall = 1.0 - smoothstep(0.0, 0.34, abs(basin - 0.73));
  return (0.32 * lip - 0.36 * pit + dot(radial, _sun) * (0.35 * lip - 0.76 * wall)) * smoothstep(3.0, 15.0, _scale);
}

// The surface under the normal _n, unlit, for a palette and an offset the seed gives.
// _haze is how much of the haze, of colour _hazeColor, covers the ground; _rim is how strongly the
// limb glows with _air, in light: nothing for a body with no air. _minnaert is the ground's Minnaert exponent: 1, Lambert's
// law, for a solid surface. _n is the normal in the body's frame.
float3 Surface(float3 _n, float _palette, float3 _offset, float _scale, float3 _light, out float _haze, out float3 _hazeColor, out float3 _air, out float _rim,
               out float _minnaert)
{
  _haze = 0.0;
  _hazeColor = float3(0.0, 0.0, 0.0);
  _air = float3(0.0, 0.0, 0.0);
  _rim = 0.0;
  _minnaert = 1.0;
  if (_palette > 3.5)
  {
    _air = float3(0.85, 0.76, 0.60);
    _rim = 0.26 + 0.06 * smoothstep(25.0, 110.0, _scale);
    _minnaert = 0.9;
    return CloudDecks(_n, _offset, _scale);
  }

  const float3 sun = _light - _n * dot(_light, _n);
  const float3 q = _n * 2.1 + _offset;
  const float3 warp = float3(Fractal(q), Fractal(q + float3(5.2, 1.3, 2.8)), Fractal(q + float3(1.7, 9.2, 3.1)));
  const float height = Fractal(q + warp * 1.6);
  // Let subpixel grain settle to its mean as a disc recedes.
  const float resolved = smoothstep(25.0, 110.0, _scale);
  const float detail = lerp(0.5, Noise(_n * 40.0 + _offset), resolved);
  const float3 swirl = _n * 2.6 + warp * 2.2 + _offset * 1.7 + float3(3.3, 0.7, 5.9);
  float3 surface;
  if (_palette < 0.5)
  {
    // Faults in Cradle's ice shell (D194). The gap between the two strongest fields closes
    // along seams and at triple junctions. Broken plates show most clearly in dark chaos terrain.
    const float nearDetail = smoothstep(160.0, 660.0, _scale);
    const float grain = (Noise(_n * 282.0 + _offset + 2.0 * detail) - 0.5) * nearDetail;
    const float3 shelf = _n * 78.0 + _offset + 2.7 * warp + grain * 0.39;
    const float a = Noise(shelf);
    const float b = Noise(shelf + 7.6);
    const float c = Noise(shelf + 19.3);
    const float gap = abs(max(a, b) - max(min(a, b), c));
    const float seam = 1.0 - smoothstep(0.0, 0.045, gap);
    const float chaos = smoothstep(0.44, 0.70, height + (detail - 0.5) * 0.25);
    const float rubble = (max(a, max(b, c)) - 0.60) * resolved + grain * 0.82;
    surface = lerp(float3(0.87, 0.95, 1.0), float3(0.39, 0.58, 0.73), chaos);
    surface *= 0.98 + (detail - 0.5) * 0.22 + rubble * (0.32 + 0.35 * chaos);
    surface = lerp(surface, float3(0.24, 0.32, 0.39), seam * nearDetail * (0.32 + 0.46 * chaos));

    // Great-circle fractures with dark brine down the middle and paired frost ridges.
    // Widen unresolved cores to one pixel and reduce their contrast by the same ratio.
    float core = 0.0;
    float ridge = 0.0;
    float relief = 0.0;
    [unroll] for (int band = 0; band < 7; ++band)
    {
      const float3 key = _offset + float3((float)band * 1.37, (float)band * 2.71, (float)band * 0.53);
      // One long rift cuts the polar cap below Command. Its plane is fixed to the moon.
      const float3 axis = band == 0 ? normalize(float3(1.0, 0.045, 0.21))
                                    : normalize(float3(Hash(key), Hash(key + float3(5.1, 0.0, 0.0)), Hash(key + float3(0.0, 9.3, 0.0))) - 0.5);
      const float distance = dot(_n + (warp - 0.5) * 0.12, axis) + (Noise(_n * 4.0 + key) - 0.5) * 0.06
                           + (detail - 0.5) * 0.009 + grain * 0.002;
      const float breadth = band == 0 ? 0.006 : 0.003 + 0.007 * Hash(key + float3(0.0, 0.0, 3.7));
      const float width = breadth * (0.83 + 0.34 * detail);
      const float footprint = max(width, 1.2 / max(_scale, 1.0));
      const float lip = 1.0 - smoothstep(0.0, 0.54, abs(abs(distance) / width - 0.97));
      core = max(core, (1.0 - smoothstep(0.0, footprint, abs(distance))) * width / footprint);
      ridge = max(ridge, lip);
      relief += lip * sign(distance) * dot(axis, sun);
    }
    const float3 brine = lerp(float3(0.37, 0.20, 0.13), float3(0.73, 0.51, 0.34), saturate(detail + grain));
    surface = lerp(surface, brine, core);
    surface = lerp(surface, float3(0.97, 0.99, 1.0), ridge * nearDetail * 0.77);
    surface *= 1.0 + clamp(relief, -1.0, 1.0) * 0.34 * nearDetail;
  }
  else if (_palette < 1.5)
  {
    // Rust, as Veil: dust plains and dark basins, a pale polar cap, thin haze.
    // A tenth brighter than the approved mockup's, in its hue, so Veil never reads as a hole in Valen's
    // edge light (AC-9, ADR-052).
    surface = lerp(float3(0.22, 0.09, 0.05), float3(0.70, 0.40, 0.20), smoothstep(0.30, 0.72, height));
    surface *= 0.95 + detail * 0.3;
    surface = lerp(surface, float3(0.80, 0.72, 0.62), smoothstep(0.88, 0.98, abs(_n.y)) * 0.7);
    surface *= 1.0 + Impact(_n * 4.5 + _offset, sun, _scale / 4.5) + 0.64 * Impact(_n * 16.0 + _offset, sun, _scale / 16.0);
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
    surface = lerp(surface, float3(0.30, 0.44, 0.58), crack * 0.6 * resolved);
    surface *= 0.91 + detail * 0.18 + 0.52 * Impact(_n * 9.0 + _offset, sun, _scale / 9.0);
    // At 42 K nothing condenses into cloud; a thin nitrogen haze shows only at the limb (D194).
    _air = float3(0.45, 0.65, 0.85);
    _rim = 0.40;
  }
  else
  {
    // Ash: grey rock, darker seas of old lava, and no air: no haze and no glow at the limb.
    surface = lerp(float3(0.20, 0.20, 0.22), float3(0.58, 0.56, 0.54), smoothstep(0.35, 0.70, height));
    surface *= (0.85 + detail * 0.3) * (1.0 + Impact(_n * 5.0 + _offset, sun, _scale / 5.0)
                                      + 0.74 * Impact(_n * 21.0 + _offset, sun, _scale / 21.0));
  }
  return surface;
}

// Minnaert's law: the share of full sun a ground sends back toward the eye, with _incidence and _emission the cosines from
// its normal to the light and to the eye. k = 1 is Lambert's law; the emission is held off zero so the limb stays finite.
float Minnaert(float _incidence, float _emission, float _k)
{
  return pow(saturate(_incidence), _k) * pow(max(_emission, 0.05), _k - 1.0);
}

// The relief of a solid body's ground seen from close (D456), on the unit sphere: basins with raised lips over five sizes,
// some 3 to 100 km across on Cradle, and ridged broken plains between them over six. What is given is the height's
// slope, worked out and not differenced, so that no pixel depends on its neighbours; a size a pixel cannot show is left
// out. Tools/ScreenPreview/Render.py mirrors it.
static const float CRATER_CELLS[5] = {13.0, 31.0, 74.0, 176.0, 400.0};      // cells a radius, one basin at the most in each
static const float CRATER_SHARES[5] = {0.30, 0.34, 0.40, 0.45, 0.50};       // of the cells that hold one
static const float CRATER_DEPTHS[5] = {0.085, 0.11, 0.13, 0.13, 0.12};      // of its radius
static const float RIDGE_CELLS[6] = {14.0, 33.0, 75.0, 170.0, 390.0, 900.0};
static const float RIDGE_SLOPES[6] = {0.028, 0.031, 0.034, 0.034, 0.034, 0.031};
static const float RIDGE_CREST = 0.25;       // how far from its crest a ridge is rounded: sharp ones read as shingles
static const float CRATER_LIP = 0.42;         // the lip's height over the ground, of the basin's depth
static const float CRATER_FLOOR = 0.22;       // the share of a basin's radius squared that its flat floor takes
static const float LIP_INSIDE = 0.13;         // how fast the lip falls to the basin and to the plain, of the radius
static const float LIP_OUTSIDE = 0.18;
static const float3 RELIEF_ICE = float3(0.84, 0.99, 1.14);
static const float RELIEF_ICE_SHARE = 0.38;
static const float RELIEF_ICE_LEVEL = 0.86;

// Noise's own slope, the change of its value along each axis.
float4 NoiseAndSlope(float3 _point)
{
  const int3 cell = int3(floor(_point));
  const float3 f = frac(_point);
  const float3 w = f * f * (3.0 - 2.0 * f);
  const float3 dw = 6.0 * f * (1.0 - f);
  float4 low;
  float4 high;
  [unroll] for (int corner = 0; corner < 4; ++corner)
  {
    const int3 at = cell + int3(corner & 1, corner >> 1, 0);
    low[corner] = Hash(float3(at));
    high[corner] = Hash(float3(at + int3(0, 0, 1)));
  }
  const float4 plane = lerp(low, high, w.z);
  const float2 row = lerp(plane.xz, plane.yw, w.x);
  const float4 rise = high - low;
  const float2 riseRow = lerp(rise.xz, rise.yw, w.x);
  return float4(lerp(plane.y - plane.x, plane.w - plane.z, w.y) * dw.x, (row.y - row.x) * dw.y,
                lerp(riseRow.x, riseRow.y, w.y) * dw.z, lerp(row.x, row.y, w.y));
}

// The slope of the ground's height at _n, whose fourth part is what its craters multiply its colour by.
float4 Relief(float3 _n, float3 _offset, float _scale)
{
  float3 slope = float3(0.0, 0.0, 0.0);
  float shade = 1.0;
  [unroll] for (int size = 0; size < 5; ++size)
  {
    const float shown = smoothstep(2.0, 8.0, _scale / CRATER_CELLS[size]);
    [branch] if (shown > 0.0)
    {
      const float3 at = _n * CRATER_CELLS[size] + _offset + 13.7 * (float)size;
      const float3 cell = floor(at);
      [branch] if (Hash(cell + 11.3) < CRATER_SHARES[size])
      {
        const float3 center = 0.5 + (float3(Hash(cell), Hash(cell + 3.1), Hash(cell + 7.7)) - 0.5) * 0.3;
        const float3 away = (at - cell - center) / (0.13 + 0.13 * Hash(cell + 1.9));
        const float radius = max(length(away), 1e-4);
        const float age = shown * (0.35 + 0.65 * Hash(cell + 17.0));
        const float width = radius < 1.0 ? LIP_INSIDE : LIP_OUTSIDE;
        const float past = (radius - 1.0) / width;
        const float lip = exp(-past * past);
        const float wall = radius < 1.0 && radius * radius > CRATER_FLOOR ? 2.0 * radius : 0.0;
        slope += away / radius * (CRATER_DEPTHS[size] * age * (wall - CRATER_LIP * 2.0 * past / width * lip));
        shade *= 1.0 + age * 0.10 * (lip - (radius < 0.8 ? 1.0 : 0.0));
      }
    }
  }
  [unroll] for (int fold = 0; fold < 6; ++fold)
  {
    const float shown = smoothstep(1.5, 6.0, _scale / RIDGE_CELLS[fold]);
    [branch] if (shown > 0.0)
    {
      const float4 noise = NoiseAndSlope(_n * RIDGE_CELLS[fold] + _offset + 0.37 * RIDGE_CELLS[fold]);
      const float fromCrest = 2.0 * noise.w - 1.0;
      const float crest = 1.0 - abs(fromCrest);
      slope -= noise.xyz * (RIDGE_SLOPES[fold] * shown * 4.0 * crest * clamp(fromCrest / RIDGE_CREST, -1.0, 1.0));
    }
  }
  return float4(slope, shade);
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
  const float marked = floor(packed / SEED_SPAN);
  const bool relief = marked > RELIEF_SPAN - 0.5 && g_relief > 0.0;
  const float palette = marked > RELIEF_SPAN - 0.5 ? marked - RELIEF_SPAN : marked;
  const float seed = packed - marked * SEED_SPAN;
  const float3 seedOffset = frac(float3(seed * 0.1731, seed * 0.3713, seed * 0.5119)) * 97.0;
  float haze;
  float3 hazeColor;
  float3 air;
  float rimStrength;
  float minnaert;
  // Pixels per radian of ground along the foreshortened direction, smallest at the horizon.
  const float scale = focal * saturate(-dot(ray, normal)) / max(t, 0.001);
  float3 ground = Surface(normal, palette, seedOffset, scale, light, haze, hazeColor, air, rimStrength, minnaert);
  float3 facing = normal;
  [branch] if (relief && palette < 3.5)
  {
    const float4 slope = Relief(normal, seedOffset, scale);
    facing = normalize(normal - (slope.xyz - normal * dot(slope.xyz, normal)));
    ground *= slope.w;
    if (palette < 0.5)
    {
      // Cradle's old ice, greyer and a little darker than its far disc, for its slopes to be read by.
      ground = lerp(ground, dot(ground, 1.0 / 3.0) * RELIEF_ICE, RELIEF_ICE_SHARE) * RELIEF_ICE_LEVEL;
    }
  }
  // In light: the ground's colour decoded, times the share of the sun it sends back.
  const float3 lit = LinearFromDisplay(lerp(ground, hazeColor, haze)) * Minnaert(dot(facing, light), saturate(-dot(ray, normal)), minnaert);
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
  const float3 bodyLight = right * g_right.xyz + up * g_up.xyz + toward * g_toward.xyz;
  const float3 ground = Surface(body, palette, seedOffset, radius * normal.z, bodyLight, haze, hazeColor, air, rimStrength, minnaert);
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
