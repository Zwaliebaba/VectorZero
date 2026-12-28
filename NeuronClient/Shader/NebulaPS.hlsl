// The sky's clouds, drawn once into a cube texture that BackdropPS.hlsl reads behind the stars (D446): the band of far
// starlight, its dust and its gas, from noise alone with no image (R14). They stand still on the sphere of directions, so
// one drawing serves every camera. The renderer draws each of the cube's six faces as one shape instance over it, through
// a lens of a quarter turn:
//   ends = the face, radius = the focal length in texels, half the face's side.
// Its colour is the clouds' light over empty space, and its alpha is the dust's depth, which dims the stars.
// The sky reads as deep space (D364) and as a natural one (D441): one band of far starlight crosses it, the galaxy
// seen from inside, warm in its middle and cool at its edges, broken by dust that dims and reddens it. A few pockets of
// glowing gas lie along the band, faint wisps lie off it, and the rest is near black and smooth.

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
// to corner, stands at the left of the system map's first view and is out of the phone's, and shows only its outskirts
// behind the station.
static const float3 BAND_POLE = float3(-0.8786, -0.2714, 0.3928);
// The band's half width, as the sine of the angle off its circle, and how far slow noise bends it off that circle.
static const float BAND_WIDTH = 0.20;
static const float BAND_BEND = 0.35;
// Its light at the edges and in the middle.
static const float3 STARLIGHT_COOL = float3(0.064, 0.080, 0.114);
static const float3 STARLIGHT_WARM = float3(0.158, 0.135, 0.114);
// The dust: where it starts and is full on its noise, how deep it is at its fullest, and how much more of the blue it
// takes than of the red, as dust between the stars does.
static const float DUST_START = 0.40;
static const float DUST_FULL = 0.85;
static const float DUST_DEPTH = 3.0;
static const float3 DUST_REDDENING = float3(0.75, 1.0, 1.3);
// The glowing gas: hydrogen's rose and the blue of dust that scatters a near star's light (AC-4), and the wisps' share.
static const float3 GAS_ROSE = float3(0.27, 0.081, 0.126);
static const float3 GAS_BLUE = float3(0.045, 0.135, 0.198);
static const float WISP_SHARE = 0.30;
// Below this much of the band there is no dust to work out.
static const float BAND_LEAST = 0.02;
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
  const float across = (pixel.x - g_viewportPixels.x * 0.5) / focal;
  const float upward = (g_viewportPixels.y * 0.5 - pixel.y) / focal;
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
  const float3 sky = SKY + (starlight + glow) * exp(-dust * DUST_REDDENING) + GAS_BLUE * wisp;
  return float4(sky, dust);
}
