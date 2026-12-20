// The backdrop pipeline's pixel shader (D200, ADR-045): the 3D system view's sky, a nebula and a
// starfield, from noise alone with no image (R14). Both are laid on the direction a pixel looks in, from
// the view basis and the camera's focal length, so the sky turns with the camera's turn and tilt and
// stays put under a pan or a zoom: it reads as far away. Behind a station the same sky is laid on the
// station camera's basis, about its own axis on the screen (D307). One shape instance covers the rectangle:
//   ends = the rectangle, radius = the focal length in pixels, thickness = a star cell's side in pixels,
//   padding = the reference focal length for star placement, color = a tint, alpha 1 for an opaque sky.
// The sky reads as deep space (D364): most of it is near black and smooth, the clouds are sparse, with
// dark lanes only inside them, and the stars follow a power law, many faint and few bright.
// At the widest angle the stars are laid in cells of a fixed size on the screen, so a millimetre of every device holds as many
// (D223, ADR-052), and each star is placed on the sphere it is seen along.

struct ShapeVertex
{
  float4 position : SV_Position;
  nointerpolation float4 ends : ENDS;
  nointerpolation float4 parameters : PARAMETERS; // radius, thickness, kind, padding
  nointerpolation float4 color : COLOR;
};

cbuffer Frame : register(b0)
{
  float2 g_viewportPixels;
  float g_timeSeconds;
  float g_spare;
  float4 g_right;
  float4 g_up;
  float4 g_toward;
};

// The nebula's noise per unit of direction: about five cells across the desktop's widest view (AC-5).
static const float NEBULA_SCALE = 5.4;
// Empty space: near black, a little blue, and smooth (AC-6).
static const float3 SKY = float3(0.007, 0.008, 0.012);
// The clouds' two colours at their fullest, mixed by a slow field of their own (AC-4).
static const float3 VIOLET = float3(0.22, 0.10, 0.34);
static const float3 TEAL = float3(0.04, 0.19, 0.25);
// Where the clouds start on their noise, and over how much of it they grow to their fullest. Most of the
// sky lies below the start and stays empty (AC-4).
static const float CLOUD_START = 0.54;
static const float CLOUD_SPAN = 0.22;
static const float CLOUD_CURVE = 1.6;
// A faint skirt round each cloud, so it fades into the dark rather than ending at an edge.
static const float SKIRT = 0.12;
// The filaments' noise, against the clouds', and how much of a cloud's light they carry.
static const float FILAMENT_SCALE = 1.7;
static const float FILAMENT_SHARE = 0.3;
// Where a filament is dark enough to be a lane, few and broad, and how much a lane takes from a cloud's light and from
// the stars seen through it.
static const float LANE_START = 0.75;
static const float LANE_FULL = 0.97;
static const float LANE_DEPTH = 0.8;
static const float LANE_STARS = 0.85;
// A star is lit in this share of the cells. Its brightness before the knee follows a power law: one star in
// u^-1/STAR_SLOPE times STAR_FAINTEST, for a hash u, so most are faint and a few are bright (AC-1). A soft
// knee brings it under STAR_MOST, under half the ring of a point mark, so no star reads as a body.
static const float STAR_CHANCE = 0.75;
static const float STAR_FAINTEST = 0.015;
static const float STAR_SLOPE = 0.97;
static const float STAR_MOST = 0.20;
// A star's core and its arms' width, as shares of the square of its cell's side, so a star is as large
// in millimetres on every device: the mockup's 1.6 and 0.35 square pixels at 96 dpi in a 2.5 mm cell
// (D226). A faint star's core is half that, and the brightest's 1.2 times.
static const float STAR_CORE_SHARE = 1.6 / (9.45 * 9.45);
static const float STAR_ARM_SHARE = 0.35 / (9.45 * 9.45);
// A star this many times the cap before the knee carries a cross of four arms, each half a cell long, 1.25 mm,
// which is as far as the eight cells searched reach for certain (AC-3). Few pass it.
static const float CROSS_BRIGHTNESS = 10.0;
// A star's colour runs from warm through white to cool.
static const float3 WARM = float3(1.0, 0.80, 0.62);
static const float3 COOL = float3(0.72, 0.84, 1.0);
// A turn between octaves, so no two octaves' lattices line up and no axis shows in the clouds.
static const float3x3 OCTAVE_TURN = float3x3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);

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

float3 Hash3(float3 _point)
{
  precise float3 p = frac(_point * float3(0.1031, 0.1030, 0.0973));
  precise float3 terms = p * (p.yxz + 33.33);
  p += (terms.x + terms.y) + terms.z;
  precise float3 value = (p.xxy + p.yxx) * p.zyx;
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

// _octaves octaves, each turned from the last: 0 to 1, about 0.5 on average.
float Fractal(float3 _point, int _octaves)
{
  float total = 0.0;
  float weight = 0.5;
  float sum = 0.0;
  float3 p = _point;
  for (int octave = 0; octave < _octaves; ++octave)
  {
    total += Noise(p) * weight;
    sum += weight;
    weight *= 0.5;
    p = mul(p, OCTAVE_TURN) * 2.03 + float3(1.7, 9.2, 4.1);
  }
  return total / sum;
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float focal = max(_vertex.parameters.x, 1.0);
  const float2 pixel = _vertex.position.xy;
  // The view's axis meets the screen at the viewport's middle, moved by the padding of right and up (D307).
  const float across = (pixel.x - g_viewportPixels.x * 0.5 - g_right.w) / focal;
  const float upward = (g_viewportPixels.y * 0.5 + g_up.w - pixel.y) / focal;
  const float3 look = normalize(-g_toward.xyz + g_right.xyz * across + g_up.xyz * upward);

  // The nebula: sparse clouds of warped noise over a near-black sky. Twelve octaves of noise in all, one
  // fewer than before D364, and the filaments' three only where there is a cloud.
  const float3 p = look * NEBULA_SCALE;
  const float3 warp = float3(Fractal(p + float3(3.1, 0.0, 0.0), 2), Fractal(p + float3(7.7, 0.0, 0.0), 2), 0.0);
  const float3 q = p * 1.3 + warp * 1.8;
  const float cloud = Fractal(q, 4);
  const float density = pow(saturate((cloud - CLOUD_START) / CLOUD_SPAN), CLOUD_CURVE);
  // Filaments run through a cloud, and dark lanes of dust cross it, never the empty sky between.
  float ridge = 0.0;
  float lanes = 0.0;
  [branch] if (density > 0.0)
  {
    ridge = 1.0 - abs(2.0 * Fractal(q * FILAMENT_SCALE + float3(11.0, 0.0, 0.0), 3) - 1.0);
    lanes = smoothstep(LANE_START, LANE_FULL, ridge) * smoothstep(0.0, 0.35, density);
  }
  const float hue = smoothstep(0.35, 0.65, Noise(p * 0.9 + float3(21.0, -0.07, -0.28)));
  const float skirt = smoothstep(CLOUD_START - 0.10, CLOUD_START + 0.12, cloud);
  const float glow = (SKIRT * skirt + density * (1.0 - FILAMENT_SHARE + FILAMENT_SHARE * ridge)) * (1.0 - LANE_DEPTH * lanes);
  float3 sky = SKY + lerp(VIOLET, TEAL, hue) * glow;

  // The reference lens fixes the grid on the celestial sphere. Zoom only changes the projection below.
  // Use the widest lens for placement so that the eight neighbours still cover a star's arms at every zoom.
  // A cell holds a point; the point is a star only where it lies within half a cell
  // of the sphere the directions sweep, and the star is drawn where that point is seen. The eight cells
  // nearest the pixel are searched, so a star near a cell's edge is never cut.
  const float cellPixels = max(_vertex.parameters.y, 1.0);
  const float cells = max(_vertex.parameters.w, 1.0) / cellPixels;
  const float3 starCells = look * cells;
  const float3 base = floor(starCells - 0.5);
  const float arm = cellPixels * 0.5;
  float3 stars = float3(0.0, 0.0, 0.0);
  for (int corner = 0; corner < 8; ++corner)
  {
    const float3 cell = base + float3(corner & 1, (corner >> 1) & 1, (corner >> 2) & 1);
    const float3 spot = cell + Hash3(cell);
    const float reach = length(spot);
    if (abs(reach - cells) >= 0.5 || Hash(cell + float3(17.0, 3.0, 9.0)) >= STAR_CHANCE)
    {
      continue;
    }
    // The star's place on the screen, so it is round and its arms are as long anywhere in the view.
    const float3 seen = spot / reach;
    const float depth = dot(seen, -g_toward.xyz);
    if (depth <= 0.0)
    {
      continue;
    }
    const float x = (across - dot(seen, g_right.xyz) / depth) * focal;
    const float y = (upward - dot(seen, g_up.xyz) / depth) * focal;
    const float raw = STAR_FAINTEST * pow(max(Hash(cell + float3(5.0, 11.0, 2.0)), 0.001), -1.0 / STAR_SLOPE);
    const float luminance = STAR_MOST * (1.0 - exp(-raw / STAR_MOST));
    const float bright = luminance / STAR_MOST;
    float light = exp(-(x * x + y * y) / (STAR_CORE_SHARE * cellPixels * cellPixels * (0.5 + 0.7 * bright)));
    if (raw > CROSS_BRIGHTNESS * STAR_MOST)
    {
      const float width = STAR_ARM_SHARE * cellPixels * cellPixels;
      const float arms = 0.5 * (exp(-y * y / width) * saturate(1.0 - abs(x) / arm) + exp(-x * x / width) * saturate(1.0 - abs(y) / arm));
      light = max(light, arms);
    }
    const float temperature = Hash(cell + float3(2.0, 7.0, 13.0));
    const float3 tint = temperature < 0.5 ? lerp(WARM, float3(1.0, 1.0, 1.0), temperature * 2.0) : lerp(float3(1.0, 1.0, 1.0), COOL, temperature * 2.0 - 1.0);
    // The brightest star at the pixel, not the sum, so two that touch never pass the cap.
    stars = max(stars, tint * (luminance * light));
  }
  // A lane dims the stars seen through it.
  sky += stars * (1.0 - LANE_STARS * lanes);

  // Under half a step of the 8-bit target, so the near-black sky and the clouds' skirts never band.
  const float dither = (Hash(float3(pixel, 0.37)) - 0.5) / 255.0;
  return float4(saturate(saturate(sky) * _vertex.color.rgb + dither), 1.0) * _vertex.color.a;
}
