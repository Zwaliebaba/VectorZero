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
// for the ground's relief. Kind 21 is that relief's heights, drawn into an image of their own.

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
  float g_relief; // the packed number of the ground whose heights g_ground holds, and one more; 0 where it holds none (D460)
  float4 g_right;
  float4 g_up;
  float4 g_toward;
};

Texture2D<float2> g_ground : register(t3); // the ground's heights and its frost, about the frame's +y (D460)
SamplerState g_sampler : register(s0);

static const float SEED_SPAN = 4096.0;
static const float RELIEF_SPAN = 8.0; // what a packed palette carries on top of its own number for a ground with relief
static const float NIGHT_FILL = 0.0135; // the far disc's night fill, the light of its sky and its neighbours, in light (ADR-047)
static const float3 NIGHT_COLOR = float3(0.62, 0.70, 0.85); // the night fill's colour, as the screen shows it
static const float DAY_GAIN = 1.04;     // a far disc's day side, and its air's glow, with the softer terminator (D460)
static const float RIM_GAIN = 1.5;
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

// The ground of a solid body seen from close, with low mountain ranges, broken crater rims and plains between them (D460).
// Its heights over the unit sphere, for the cap under the eye, are drawn once into g_ground, since a pixel's ray and its
// shadow ask for them some thirty times (kind 21, GroundHeights). What is finer than that image is worked out for each
// pixel from the same noise, as slope alone. Tools/ScreenPreview/Render.py mirrors it.
static const float GROUND_HALF = 0.32;       // the image's half side on the plane the cap is laid out on, 35 degrees of the body's round
static const float GROUND_TEXELS = 2048.0;
static const float GROUND_LOW = 0.006;       // the lowest and the highest ground the image can hold, under and over the sphere
static const float GROUND_HIGH = 0.010;
static const float RANGE_CELLS = 29.0;       // the ranges' own size, in cells a radius
static const float RANGE_HEIGHT = 0.0065;
static const float RANGE_STEP = 2.07;        // how much finer each octave is, and how much lower
static const float RANGE_FALL = 0.55;
static const int RANGE_BAKED = 4;            // the octaves in the image, and those a pixel works out
static const int RANGE_LIVE = 5;
static const float PLAIN_SHARE = 0.13;       // the plains' own roughness, of the ranges' height
static const float RANGE_CREST = 0.12;       // how far from its crest a fine ridge is rounded
static const float GROUND_STEEPEST = 0.7;    // no slope of the image is steeper, so a ray may go on by its gap over it
static const float GROUND_STEEPEN = 1.6;     // the slopes the light sees over those the ground has
static const float GROUND_SUN = 1.8;
static const float3 GROUND_FILL = float3(0.020, 0.030, 0.045); // the sky's light in the shadows, for their shapes to be read
static const float3x3 RANGE_TURN = float3x3(0.0, 0.8, 0.6, -0.8, 0.36, -0.48, -0.6, -0.48, 0.64);
// The low ground, the high ground and the bare slopes of the four solid palettes, as the screen shows them.
static const float3 GROUND_LOWS[4] = {float3(0.26, 0.36, 0.47), float3(0.30, 0.14, 0.08), float3(0.42, 0.53, 0.63), float3(0.24, 0.24, 0.26)};
static const float3 GROUND_HIGHS[4] = {float3(0.79, 0.88, 0.96), float3(0.72, 0.43, 0.23), float3(0.90, 0.94, 0.98), float3(0.60, 0.58, 0.56)};
static const float3 GROUND_BARES[4] = {float3(0.20, 0.25, 0.31), float3(0.24, 0.11, 0.07), float3(0.28, 0.37, 0.45), float3(0.18, 0.18, 0.19)};

float2 GroundPlace(float3 _n)
{
  return _n.xz / ((1.0 + _n.y) * GROUND_HALF) * 0.5 + 0.5;
}

// The share of the ranges at _n: none on the plains. _warp bends their edges.
float RangeShare(float3 _n, float3 _offset, float3 _warp)
{
  const float field = 0.65 * Noise(_n * 4.3 + _offset * 1.7 + _warp * 0.6) + 0.35 * Noise(_n * 9.7 + _offset * 0.7);
  return smoothstep(0.42, 0.58, field);
}

// Great craters of three sizes: a floor, a rim that _rough breaks, and an apron that falls away from it.
float Bowls(float3 _n, float3 _offset, float _rough)
{
  static const float CELLS[3] = {9.0, 20.0, 44.0};
  static const float SHARES[3] = {0.42, 0.38, 0.40};
  float height = 0.0;
  [unroll] for (int size = 0; size < 3; ++size)
  {
    const float3 at = _n * CELLS[size] + _offset + 13.7 * (float)size;
    const float3 cell = floor(at);
    if (Hash(cell + 11.3) < SHARES[size])
    {
      const float3 within = at - cell;
      const float3 center = 0.5 + (float3(Hash(cell), Hash(cell + 3.1), Hash(cell + 7.7)) - 0.5) * 0.3;
      const float reach = 0.13 + 0.15 * Hash(cell + 1.9);
      const float radius = length(within - center) / reach * (1.0 + clamp(0.8 * _rough, -0.25, 0.35));
      const float past = (radius - 1.0) / (radius < 1.0 ? 0.16 : 0.30);
      const float rim = 0.6 * exp(-past * past) * saturate((1.72 - radius) / 0.3);
      const float basin = radius < 1.0 ? -0.8 * saturate((1.0 - radius * radius) / 0.55) : 0.0;
      const float3 edge = min(within, 1.0 - within);
      height += reach / CELLS[size] * 0.22 * saturate(min(edge.x, min(edge.y, edge.z)) / 0.10) * (basin + rim) * (0.5 + 0.5 * Hash(cell + 17.0));
    }
  }
  return height;
}

// One texel of the image (kind 21): the ground's height, and where bright frost lies on it. The instance's quad is the
// image and its packed palette and seed are the body's.
float4 GroundHeights(ShapeVertex _vertex)
{
  const float2 plane = (_vertex.position.xy / GROUND_TEXELS * 2.0 - 1.0) * GROUND_HALF;
  const float across = dot(plane, plane);
  const float3 n = float3(2.0 * plane.x, 1.0 - across, 2.0 * plane.y) / (1.0 + across);
  const float packed = floor(_vertex.parameters.x + 0.5);
  const float seed = packed - floor(packed / SEED_SPAN) * SEED_SPAN;
  const float3 offset = frac(float3(seed * 0.1731, seed * 0.3713, seed * 0.5119)) * 97.0;

  float3 p = n * RANGE_CELLS + offset;
  const float3 warp = float3(Noise(p * 1.1 + 3.1), Noise(p * 1.1 + 17.7), Noise(p * 1.1 + 41.3)) - 0.5;
  p += 0.8 * warp;
  float ranges = 0.0;
  float plain = 0.0;
  float amplitude = 0.5;
  float weight = 1.0;
  [unroll] for (int octave = 0; octave < RANGE_BAKED; ++octave)
  {
    const float from = 2.0 * Noise(p) - 1.0;
    const float ridge = (1.0 - abs(from)) * (1.0 - abs(from));
    ranges += amplitude * ridge * weight;
    plain += amplitude * from * (octave == 0 ? 0.3 : 1.0);
    weight = saturate(1.9 * ridge);
    amplitude *= RANGE_FALL;
    p = mul(RANGE_TURN, p) * RANGE_STEP + 5.3;
  }
  const float height = RANGE_HEIGHT * (ranges * RangeShare(n, offset, warp) + PLAIN_SHARE * (1.2 + plain)) + Bowls(n, offset, 1.3 * plain + warp.x);

  float3 veil = n * 3.0 + offset;
  veil += 1.6 * float3(Noise(veil * 1.3 + 1.0), Noise(veil * 1.3 + 9.0), Noise(veil * 1.3 + 23.0));
  const float frost = 0.6 * Noise(veil * 2.1) + 0.4 * Noise(veil * 4.7);
  return float4((height + GROUND_LOW) / (GROUND_LOW + GROUND_HIGH), frost, 0.0, 1.0);
}

float GroundHeight(float3 _n)
{
  return g_ground.SampleLevel(g_sampler, GroundPlace(_n), 0.0).x * (GROUND_LOW + GROUND_HIGH) - GROUND_LOW;
}

// The slope of the octaves finer than the image, at _n, whose pixels show _scale of them a radian.
float3 FineSlope(float3 _n, float3 _offset, float _scale)
{
  float3 p = _n * RANGE_CELLS + _offset;
  const float4 first = NoiseAndSlope(p * 1.1 + 3.1);
  const float4 second = NoiseAndSlope(p * 1.1 + 17.7);
  const float4 third = NoiseAndSlope(p * 1.1 + 41.3);
  const float3 warp = float3(first.w, second.w, third.w) - 0.5;
  const float share = RangeShare(_n, _offset, warp);
  p += 0.8 * warp;
  // How p changes with _n: the warp's own change, then each octave's turn and step.
  float3x3 change = (float3x3(1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0) + 0.88 * float3x3(first.xyz, second.xyz, third.xyz)) * RANGE_CELLS;
  float cells = RANGE_CELLS;
  float amplitude = 0.5;
  [unroll] for (int baked = 1; baked < RANGE_BAKED; ++baked)
  {
    p = mul(RANGE_TURN, p) * RANGE_STEP + 5.3;
    change = mul(RANGE_TURN, change) * RANGE_STEP;
    cells *= RANGE_STEP;
    amplitude *= RANGE_FALL;
  }
  const float last = 1.0 - abs(2.0 * Noise(p) - 1.0);
  float weight = saturate(1.9 * last * last);
  float3 slope = float3(0.0, 0.0, 0.0);
  [loop] for (int octave = 0; octave < RANGE_LIVE; ++octave)
  {
    p = mul(RANGE_TURN, p) * RANGE_STEP + 5.3;
    change = mul(RANGE_TURN, change) * RANGE_STEP;
    cells *= RANGE_STEP;
    amplitude *= RANGE_FALL;
    const float shown = saturate((_scale / cells - 1.5) / 5.0);
    if (shown <= 0.0)
    {
      break;
    }
    const float4 noise = NoiseAndSlope(p);
    const float from = 2.0 * noise.w - 1.0;
    const float crest = 1.0 - abs(from);
    const float rise = 2.0 * PLAIN_SHARE - 4.0 * crest * clamp(from / RANGE_CREST, -1.0, 1.0) * weight * share;
    slope += mul(noise.xyz, change) * (rise * RANGE_HEIGHT * amplitude * shown);
    weight = saturate(1.9 * crest * crest);
  }
  return slope;
}

// The ground under one ray from _eye radii over the body's centre: the ray goes down to the shell the peaks reach, then on by
// what its gap to the ground allows. A ray that passes a peak within a pixel covers a part of it, so the skyline is smooth.
float4 CarvedSurface(float3 _ray, float _eye, float _focal, float3 _light, float _palette, float3 _offset)
{
  const float shell = 1.0 + GROUND_HIGH;
  const float b = _eye * _ray.y;
  const float inside = b * b - _eye * _eye + shell * shell;
  if (inside <= 0.0 || b >= 0.0)
  {
    return float4(0.0, 0.0, 0.0, 0.0);
  }
  float t = -b - sqrt(inside);
  float nearest = 9.0; // the least gap on the way, in pixels, and where it was
  float at = t;
  [loop] for (int step = 0; step < 64; ++step)
  {
    const float3 place = float3(_ray.x * t, _ray.y * t + _eye, _ray.z * t);
    const float radius = length(place);
    const float3 n = place / radius;
    const float gap = radius - 1.0 - GroundHeight(n);
    const float pixel = t / _focal;
    if (gap / pixel < nearest)
    {
      nearest = gap / pixel;
      at = t;
    }
    const float sink = -dot(_ray, n);
    if (nearest < 0.5 || (radius > shell + 1e-5 && sink < 0.0))
    {
      break;
    }
    t += max(gap / (max(sink, 0.0) + GROUND_STEEPEST * sqrt(saturate(1.0 - sink * sink))), 0.5 * pixel);
  }
  const float coverage = saturate(1.5 - nearest);
  if (coverage <= 0.0)
  {
    return float4(0.0, 0.0, 0.0, 0.0);
  }

  const float3 n = normalize(float3(_ray.x * at, _ray.y * at + _eye, _ray.z * at));
  const float2 uv = GroundPlace(n);
  const float2 sampled = g_ground.SampleLevel(g_sampler, uv, 0.0);
  const float height = sampled.x * (GROUND_LOW + GROUND_HIGH) - GROUND_LOW;
  // The image's slope between the texels either side, laid back on the sphere.
  const float texel = 1.0 / GROUND_TEXELS;
  const float2 rise = float2(g_ground.SampleLevel(g_sampler, uv + float2(texel, 0.0), 0.0).x - g_ground.SampleLevel(g_sampler, uv - float2(texel, 0.0), 0.0).x,
                             g_ground.SampleLevel(g_sampler, uv + float2(0.0, texel), 0.0).x - g_ground.SampleLevel(g_sampler, uv - float2(0.0, texel), 0.0).x)
                    * ((GROUND_LOW + GROUND_HIGH) / (2.0 * texel));
  const float down = 1.0 + n.y;
  float3 slope = (rise.x * float3(down, -n.x, 0.0) + rise.y * float3(0.0, -n.z, down)) / (down * down * 2.0 * GROUND_HALF);
  slope += FineSlope(n, _offset, _focal * pow(max(-dot(_ray, n), 0.02), 0.3) / at);
  slope -= n * dot(slope, n);
  const float3 facing = normalize(n - slope * GROUND_STEEPEN);

  // The ranges' shadows, softer the farther what casts them stands.
  float sun = saturate(dot(facing, _light));
  [branch] if (sun > 0.0)
  {
    float open = 1.0;
    [loop] for (int tap = 1; tap < 13; ++tap)
    {
      const float reach = 0.00065 * pow((float)tap, 1.5);
      const float3 toward = n * (1.0 + height + 1e-4) + _light * reach;
      const float radius = length(toward);
      open = min(open, saturate(0.5 + 9.0 * (radius - 1.0 - GroundHeight(toward / radius)) / reach));
    }
    sun *= open;
  }

  const int kind = clamp((int)(_palette + 0.5), 0, 3);
  const float level = saturate(height / (0.62 * RANGE_HEIGHT));
  const float flat = saturate(dot(facing, n));
  const float3 high = GROUND_HIGHS[kind];
  float3 ground = lerp(GROUND_LOWS[kind], high, saturate(0.10 + 1.1 * saturate(sampled.y - 0.34) + 0.45 * level));
  ground = lerp(ground, GROUND_BARES[kind], 0.7 * saturate((0.86 - flat) / 0.25));
  ground = lerp(ground, high, 0.7 * saturate((level - 0.30) / 0.45) * saturate((flat - 0.72) / 0.2));
  return float4(saturate(LinearFromDisplay(ground * 1.04) * (GROUND_SUN * sun + GROUND_FILL * (0.4 + 0.6 * flat))), coverage);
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
  const float right = _vertex.parameters.y;
  const float up = _vertex.parameters.w;
  const float toward = sqrt(saturate(1.0 - right * right - up * up)) * (_kind < 19.5 ? 1.0 : -1.0);
  const float3 light = normalize(right * normalize(g_right.xyz) + up * normalize(g_up.xyz) + toward * g_toward.xyz);

  const float packed = floor(_vertex.parameters.x + 0.5);
  const float marked = floor(packed / SEED_SPAN);
  const float palette = marked > RELIEF_SPAN - 0.5 ? marked - RELIEF_SPAN : marked;
  const float seed = packed - marked * SEED_SPAN;
  const float3 seedOffset = frac(float3(seed * 0.1731, seed * 0.3713, seed * 0.5119)) * 97.0;
  const float4 tint = LinearTint(_vertex.color);
  // Only the ground the image holds is carved: g_relief is its packed number and one more, or 0.
  [branch] if (abs(g_relief - packed - 1.0) < 0.5)
  {
    const float4 carved = CarvedSurface(ray, eyeDistance, focal, light, palette, seedOffset);
    if (carved.a <= 0.0)
    {
      discard;
    }
    return float4(tint.rgb * carved.rgb, tint.a) * carved.a;
  }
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

  float haze;
  float3 hazeColor;
  float3 air;
  float rimStrength;
  float minnaert;
  // Pixels per radian of ground along the foreshortened direction, smallest at the horizon.
  const float scale = focal * saturate(-dot(ray, normal)) / max(t, 0.001);
  const float3 ground = Surface(normal, palette, seedOffset, scale, light, haze, hazeColor, air, rimStrength, minnaert);
  // In light: the ground's colour decoded, times the share of the sun it sends back.
  const float3 lit = LinearFromDisplay(lerp(ground, hazeColor, haze)) * Minnaert(dot(normal, light), saturate(-dot(ray, normal)), minnaert);
  return float4(tint.rgb * lit, tint.a) * coverage;
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float shapeKind = floor(_vertex.parameters.z + 0.5);
  if (shapeKind > 20.5)
  {
    return GroundHeights(_vertex);
  }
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
  // The light fades past the terminator by the palette's own reach, as the concept of the map draws it (D460): far for the giant's
  // clouds, a little for Veil's dust, least for bare ground.
  const float reach = palette > 3.5 ? 0.30 : palette > 0.5 && palette < 1.5 ? 0.16 : 0.10;
  const float fall = palette > 3.5 ? 1.9 : palette > 0.5 && palette < 1.5 ? 1.5 : 1.15;
  const float3 night = LinearFromDisplay(NIGHT_COLOR) * (NIGHT_FILL * (1.0 - saturate(facing)));
  const float soft = pow(saturate((facing + reach) / (1.0 + reach)), fall);
  const float limb = pow(max(normal.z, 0.05), minnaert - 1.0);
  const float3 lit = albedo * (DAY_GAIN * soft * limb + night);
  const float rim = pow(saturate(1.0 - normal.z), palette > 3.5 ? 4.0 : 2.6) * smoothstep(-0.3, 0.6, facing);
  const float3 shaded = saturate(lit + LinearFromDisplay(air) * (RIM_GAIN * rim * rimStrength));
  const float4 tint = LinearTint(_vertex.color);
  return float4(tint.rgb * shaded, tint.a) * coverage;
}
