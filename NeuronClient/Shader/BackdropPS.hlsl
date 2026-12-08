// The backdrop pipeline's pixel shader (D200, ADR-045): the 3D system view's sky, a nebula and a
// starfield, from noise alone with no image (R14). Both are laid on the direction a pixel looks in, from
// the view basis and the camera's focal length, so the sky turns with the camera's turn and tilt and
// stays put under a pan or a zoom: it reads as far away. One shape instance covers the rectangle:
//   ends = the rectangle, radius = the focal length in pixels, color = a tint, alpha 1 for an opaque sky.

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

// Stars per unit of direction: a cell of the grid is about a sixtieth of a radian across.
static const float STAR_CELLS = 60.0;
static const float3 SKY = float3(0.020, 0.028, 0.050);
static const float3 VIOLET = float3(0.10, 0.05, 0.16);
static const float3 TEAL = float3(0.02, 0.09, 0.12);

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
  const float across = (pixel.x - g_viewportPixels.x * 0.5) / focal;
  const float upward = (g_viewportPixels.y * 0.5 - pixel.y) / focal;
  const float3 look = normalize(-g_toward.xyz + g_right.xyz * across + g_up.xyz * upward);

  // The nebula: clouds of warped noise, violet and teal, over a dark sky, mottled by dust.
  const float3 p = look * 2.2;
  const float3 warp = float3(Fractal(p + float3(3.1, 0.0, 0.0)), Fractal(p + float3(7.7, 0.0, 0.0)), 0.0);
  const float cloud = Fractal(p * 1.3 + warp * 1.8);
  const float drift = Fractal(p * 0.8 + warp + float3(21.0, 0.0, 0.0));
  const float dust = Noise(p * 6.0 + float3(11.0, 0.0, 0.0));
  float3 sky = (SKY + VIOLET * smoothstep(0.45, 0.85, cloud) + TEAL * smoothstep(0.55, 0.90, drift)) * (0.75 + 0.5 * dust);

  // The stars: one in some cells of a grid on the direction, a point of light a pixel or so wide,
  // its brightness falling off as a power, so most are faint and a few are bright.
  const float3 q = look * STAR_CELLS;
  const float3 cell = floor(q);
  const float3 place = cell + Hash3(cell);
  const float chance = Hash(cell + float3(17.0, 3.0, 9.0));
  const float bright = pow(Hash(cell + float3(5.0, 11.0, 2.0)), 6.0) * 1.4 + 0.05;
  const float pixels = length(q - place) / STAR_CELLS * focal;
  const float star = chance > 0.55 ? bright * exp(-pixels * pixels / 0.8) : 0.0;
  const float3 tint = lerp(float3(0.85, 0.90, 1.0), float3(1.0, 0.95, 0.85), Hash(cell + float3(2.0, 7.0, 13.0)));
  sky += tint * star;

  return float4(saturate(sky) * _vertex.color.rgb, 1.0) * _vertex.color.a;
}
