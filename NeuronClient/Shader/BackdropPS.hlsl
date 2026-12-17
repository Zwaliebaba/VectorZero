// The backdrop pipeline's pixel shader (D200, ADR-045): the 3D system view's sky, a nebula and a
// starfield, from noise alone with no image (R14). Both are laid on the direction a pixel looks in, from
// the view basis and the camera's focal length, so the sky turns with the camera's turn and tilt and
// stays put under a pan or a zoom: it reads as far away. Behind a station the same sky is laid on the
// station camera's basis, about its own axis on the screen (D307). One shape instance covers the rectangle:
//   ends = the rectangle, radius = the focal length in pixels, thickness = a star cell's side in pixels,
//   color = a tint, alpha 1 for an opaque sky.
// The stars are laid in cells of a fixed size on the screen, so a millimetre of every device holds as many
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
// A star is lit in this share of the cells, and at its brightest reaches this luminance: under half the
// ring of a point mark, so no star reads as a body (AC-1).
// Few cells hold one, so the stars fall nearly at random rather than on a lattice, about as many per
// millimetre as the approved mockup's (D226).
static const float STAR_CHANCE = 0.195;
static const float STAR_MOST = 0.22;
// A star's brightness b runs from STAR_DIM to STAR_DIM + STAR_SPREAD, and a few, by a steep spike, to 1.
static const float STAR_DIM = 0.34;
static const float STAR_SPREAD = 0.46;
// A star's core and its arms' width, as shares of the square of its cell's side, so a star is as large
// in millimetres on every device: the mockup's 1.6 and 0.35 square pixels at 96 dpi in a 2.5 mm cell.
static const float STAR_CORE_SHARE = 1.6 / (9.45 * 9.45);
static const float STAR_ARM_SHARE = 0.35 / (9.45 * 9.45);
// A star brighter than this carries a cross of four arms, each half a cell long, 1.25 mm, which is as far as
// the eight cells searched reach for certain (AC-3).
static const float CROSS_BRIGHTNESS = 0.8;
// The sky, and its clouds at their fullest: at these the nebula's luminance and chroma, 90th and 98th
// percentiles, sit within 2/255 of the approved mockup's sky (D226, ADR-052).
static const float3 SKY = float3(0.020, 0.028, 0.050);
static const float3 VIOLET = float3(0.05, 0.025, 0.08);
static const float3 TEAL = float3(0.01, 0.045, 0.06);

float Hash(float3 _point)
{
  float3 p = frac(_point * 0.1031);
  p += dot(p, p.yzx + 33.33);
  return frac((p.x + p.y) * p.z);
}

float3 Hash3(float3 _point)
{
  float3 p = frac(_point * float3(0.1031, 0.1030, 0.0973));
  p += dot(p, p.yxz + 33.33);
  return frac((p.xxy + p.yxx) * p.zyx);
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

// Three octaves: 0 to 1, about 0.5 on average.
float Fractal(float3 _point)
{
  return (Noise(_point) * 0.5 + Noise(_point * 2.03 + float3(1.7, 9.2, 4.1)) * 0.25 +
          Noise(_point * 4.11 + float3(8.3, 2.8, 5.6)) * 0.125) / 0.875;
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float focal = max(_vertex.parameters.x, 1.0);
  const float2 pixel = _vertex.position.xy;
  // The view's axis meets the screen at the viewport's middle, moved by the padding of right and up (D307).
  const float across = (pixel.x - g_viewportPixels.x * 0.5 - g_right.w) / focal;
  const float upward = (g_viewportPixels.y * 0.5 + g_up.w - pixel.y) / focal;
  const float3 look = normalize(-g_toward.xyz + g_right.xyz * across + g_up.xyz * upward);

  // The nebula: clouds of warped noise, violet and teal, over a dark sky, mottled by dust.
  const float3 p = look * NEBULA_SCALE;
  const float3 warp = float3(Fractal(p + float3(3.1, 0.0, 0.0)), Fractal(p + float3(7.7, 0.0, 0.0)), 0.0);
  const float cloud = Fractal(p * 1.3 + warp * 1.8);
  const float drift = Fractal(p * 0.8 + warp + float3(21.0, -0.07, -0.28));
  // Filaments twist with the clouds and leave stretches of the sky quiet between them.
  const float dust = Noise(p * 8.0 + warp * 5.0 + float3(11.0, 0.0, 0.0));
  float3 sky = (SKY + VIOLET * smoothstep(0.48, 0.68, cloud) + TEAL * smoothstep(0.50, 0.66, drift)) * (0.64 + 0.66 * smoothstep(0.12, 0.88, dust));

  // The stars: a grid of cells on the direction, as many across a radian as cells of the asked size fit
  // in the focal length. A cell holds a point; the point is a star only where it lies within half a cell
  // of the sphere the directions sweep, and the star is drawn where that point is seen. The eight cells
  // nearest the pixel are searched, so a star near a cell's edge is never cut.
  const float cellPixels = max(_vertex.parameters.y, 1.0);
  const float cells = focal / cellPixels;
  const float3 q = look * cells;
  const float3 base = floor(q - 0.5);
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
    const float shade = Hash(cell + float3(5.0, 11.0, 2.0));
    const float bright = min(STAR_DIM + STAR_SPREAD * shade + 0.2 * pow(shade, 60.0), 1.0);
    float light = exp(-(x * x + y * y) / (STAR_CORE_SHARE * cellPixels * cellPixels));
    if (bright > CROSS_BRIGHTNESS)
    {
      const float width = STAR_ARM_SHARE * cellPixels * cellPixels;
      const float arms = 0.5 * (exp(-y * y / width) * saturate(1.0 - abs(x) / arm) + exp(-x * x / width) * saturate(1.0 - abs(y) / arm));
      light = max(light, arms);
    }
    const float3 tint = lerp(float3(0.85, 0.90, 1.0), float3(1.0, 0.95, 0.85), Hash(cell + float3(2.0, 7.0, 13.0)));
    // The brightest star at the pixel, not the sum, so two that touch never pass the cap.
    stars = max(stars, tint * (bright * STAR_MOST * light));
  }
  sky += stars;

  return float4(saturate(sky) * _vertex.color.rgb, 1.0) * _vertex.color.a;
}
