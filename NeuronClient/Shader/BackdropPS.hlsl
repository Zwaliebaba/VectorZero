// The backdrop pipeline's pixel shader (D200, ADR-045): the 3D system view's sky, a nebula and a
// starfield, from noise alone with no image (R14). Both are laid on the direction a pixel looks in, from
// the view basis and the camera's focal length, so the sky turns with the camera's turn and tilt and
// stays put under a pan or a zoom: it reads as far away. Behind a station the same sky is laid on the
// station camera's basis, about its own axis on the screen (D307). One shape instance covers the rectangle:
//   ends = the rectangle, radius = the focal length in pixels, thickness = a star cell's side in pixels,
//   padding = the reference focal length for star placement, color = a tint, alpha 1 for an opaque sky.
// The sky reads as deep space (D364) and as a natural one (D440): one band of far starlight crosses it, the galaxy
// seen from inside, warm in its middle and cool at its edges, broken by dust that dims and reddens it. A few pockets of
// glowing gas lie along the band, faint wisps lie off it, and the rest is near black and smooth. The stars follow a
// power law, many faint and few bright, and crowd towards the band.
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

// The nebula's noise per unit of direction (AC-5), and how much finer it runs across the band than along it, so that the
// clouds and the dust are drawn out along the band.
static const float NEBULA_SCALE = 5.4;
static const float BAND_STRETCH = 0.8;
// Empty space: near black, a little blue, and smooth (AC-6).
static const float3 SKY = float3(0.007, 0.008, 0.012);
// The band lies about the great circle whose pole this is, one unit long. It crosses the arrival's first shot from corner
// to corner, stands at the left of the system map's first view and of the station's, clear of the bodies, and is out of the
// phone's first view of the map.
static const float3 BAND_POLE = float3(-0.8786, -0.2714, 0.3928);
// The band's half width, as the sine of the angle off its circle, and how far slow noise bends it off that circle.
static const float BAND_WIDTH = 0.20;
static const float BAND_BEND = 0.35;
// Its light at the edges and in the middle.
static const float3 STARLIGHT_COOL = float3(0.064, 0.080, 0.114);
static const float3 STARLIGHT_WARM = float3(0.158, 0.135, 0.114);
// The dust: where it starts and is full on its noise, how deep it is at its fullest, and how much more of the blue it
// takes than of the red, as dust between the stars does. The stars seen through it lose STAR_DUST of that depth.
static const float DUST_START = 0.40;
static const float DUST_FULL = 0.85;
static const float DUST_DEPTH = 3.0;
static const float3 DUST_REDDENING = float3(0.75, 1.0, 1.3);
static const float STAR_DUST = 0.8;
// The glowing gas: hydrogen's rose and the blue of dust that scatters a near star's light (AC-4), and the wisps' share.
static const float3 GAS_ROSE = float3(0.27, 0.081, 0.126);
static const float3 GAS_BLUE = float3(0.045, 0.135, 0.198);
static const float WISP_SHARE = 0.30;
// A star is lit in this share of the cells, off the band and in its middle. Its brightness before the knee follows a
// power law: one star in u^-1/STAR_SLOPE times STAR_FAINTEST, for a hash u, so most are faint and a few are bright (AC-1).
// A soft knee brings it under STAR_MOST, under half the ring of a point mark, so no star reads as a body.
static const float STAR_CHANCE_OFF_BAND = 0.35;
static const float STAR_CHANCE_IN_BAND = 1.0;
static const float STAR_FAINTEST = 0.017;
static const float STAR_SLOPE = 0.97;
static const float STAR_MOST = 0.20;
// The band's own faint stars, too small to count: cells this many times finer, a star in this share of them at the band's
// middle, at most this bright, with a core this share of a star's.
static const float FAINT_STAR_FINER = 2.6;
static const float FAINT_STAR_CHANCE = 0.6;
static const float FAINT_STAR_MOST = 0.07;
static const float FAINT_STAR_CORE = 0.4;
// Below this much of the band there is neither dust nor a faint star to work out.
static const float BAND_LEAST = 0.02;
// A star's core and its arms' width, as shares of the square of its cell's side, so a star is as large
// in millimetres on every device: the mockup's 1.6 and 0.35 square pixels at 96 dpi in a 2.5 mm cell
// (D226). A faint star's core is half that, and the brightest's 1.2 times.
static const float STAR_CORE_SHARE = 1.6 / (9.45 * 9.45);
static const float STAR_ARM_SHARE = 0.35 / (9.45 * 9.45);
// A star this many times the cap before the knee carries a cross of four arms, each half a cell long, 1.25 mm,
// which is as far as the eight cells searched reach for certain (AC-3). Few pass it.
static const float CROSS_BRIGHTNESS = 40.0;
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

// How much of the band stands at _offset off its circle: 1 on it, falling away smoothly on both sides.
float Band(float _offset)
{
  const float across = _offset / BAND_WIDTH;
  return exp(-across * across);
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float focal = max(_vertex.parameters.x, 1.0);
  const float2 pixel = _vertex.position.xy;
  // The view's axis meets the screen at the viewport's middle, moved by the padding of right and up (D307).
  const float across = (pixel.x - g_viewportPixels.x * 0.5 - g_right.w) / focal;
  const float upward = (g_viewportPixels.y * 0.5 + g_up.w - pixel.y) / focal;
  const float3 look = normalize(-g_toward.xyz + g_right.xyz * across + g_up.xyz * upward);

  // The nebula: fourteen octaves of noise in all, and the dust's five only in the band.
  const float bend = Fractal(look * (NEBULA_SCALE * 0.45) + float3(3.1, 0.0, 0.0), 2) - 0.5;
  const float3 p = (look + BAND_POLE * (dot(look, BAND_POLE) * BAND_STRETCH)) * NEBULA_SCALE;
  const float drift = Fractal(p + float3(7.7, 2.0, 0.0), 2) - 0.5;
  const float offset = dot(look, BAND_POLE) + bend * BAND_BEND;
  const float band = Band(offset);
  const float3 q = p * 1.6 + float3(1.3, -0.9, 0.7) * bend + float3(0.5, 0.8, -0.6) * drift;
  const float gas = Fractal(q, 5);
  // The dust lies closest along the band's middle, and only where there is starlight for it to stand against.
  float dust = 0.0;
  [branch] if (band > BAND_LEAST)
  {
    const float lane = Fractal(q * 1.9 + float3(11.0, 4.0, 0.0), 5) + 0.10 * (Band(offset / 0.45) - 0.5);
    dust = DUST_DEPTH * smoothstep(DUST_START, DUST_FULL, lane) * smoothstep(0.05, 0.6, band);
  }
  const float3 starlight = lerp(STARLIGHT_COOL, STARLIGHT_WARM, Band(offset / 0.55)) * (band * (0.35 + 1.1 * smoothstep(0.25, 0.8, gas)));
  const float pocket = smoothstep(0.08, 0.24, drift) * (0.15 + 0.85 * band) * smoothstep(0.42, 0.8, gas);
  const float3 glow = lerp(GAS_ROSE, GAS_BLUE, smoothstep(-0.12, 0.12, bend)) * pocket;
  const float wisp = WISP_SHARE * pow(saturate((gas - 0.5) / 0.3), 1.5);
  float3 sky = SKY + (starlight + glow) * exp(-dust * DUST_REDDENING) + GAS_BLUE * wisp;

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
    // The band as the star's own direction has it, so that a star is there or not whichever pixel asks.
    const float3 seen = spot / reach;
    const float chance = lerp(STAR_CHANCE_OFF_BAND, STAR_CHANCE_IN_BAND, Band(dot(seen, BAND_POLE)));
    if (abs(reach - cells) >= 0.5 || Hash(cell + float3(17.0, 3.0, 9.0)) >= chance)
    {
      continue;
    }
    // The star's place on the screen, so it is round and its arms are as long anywhere in the view.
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
  // The band's faint stars, in finer cells on the same sphere: a point each, with no cross.
  [branch] if (Band(dot(look, BAND_POLE)) > BAND_LEAST)
  {
    const float faintCells = cells * FAINT_STAR_FINER;
    const float core = STAR_CORE_SHARE * FAINT_STAR_CORE * cellPixels * cellPixels;
    const float3 faintBase = floor(look * faintCells - 0.5);
    for (int corner = 0; corner < 8; ++corner)
    {
      const float3 cell = faintBase + float3(corner & 1, (corner >> 1) & 1, (corner >> 2) & 1);
      const float3 spot = cell + Hash3(cell);
      const float reach = length(spot);
      const float3 seen = spot / reach;
      const float depth = dot(seen, -g_toward.xyz);
      const float chance = FAINT_STAR_CHANCE * Band(dot(seen, BAND_POLE));
      const float draw = Hash(cell + float3(17.0, 3.0, 9.0));
      if (abs(reach - faintCells) >= 0.5 || draw >= chance || depth <= 0.0)
      {
        continue;
      }
      const float x = (across - dot(seen, g_right.xyz) / depth) * focal;
      const float y = (upward - dot(seen, g_up.xyz) / depth) * focal;
      // Most are near the faintest; and a star fades out, not off, as its chance falls away from the band.
      const float rank = 1.0 - draw / chance;
      const float luminance = FAINT_STAR_MOST * (0.25 + 0.75 * rank * rank);
      stars = max(stars, float3(1.0, 0.95, 0.90) * (luminance * exp(-(x * x + y * y) / core)));
    }
  }
  // The dust dims and reddens the stars seen through it.
  sky += stars * exp(-dust * STAR_DUST * DUST_REDDENING);

  // Under half a step of the 8-bit target, so the near-black sky and the band's edges never show steps.
  const float dither = (Hash(float3(pixel, 0.37)) - 0.5) / 255.0;
  return float4(saturate(saturate(sky) * _vertex.color.rgb + dither), 1.0) * _vertex.color.a;
}
