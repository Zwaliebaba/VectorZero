// The stars pipeline's pixel shader (D189, ADR-043): the system's star drawn from noise alone, with no
// image, as a placeholder until the art pass after G0 (D173), as the planets are (PlanetPS.hlsl). It
// shares the shapes pipeline's vertex shader and instance record (ShapeVS.hlsl), and draws two kinds:
//
//   kind 15, the photosphere: the quad is the disc. Limb darkening by a quadratic law per channel,
//     a colour from white-yellow at the centre to deep orange at the limb, fine cellular granulation
//     that boils slowly, faculae near the limb, and a few faint spots that turn with the surface.
//     Drawn with premultiplied alpha, as the shapes are.
//   kind 16, the corona: the quad is its reach, and radius is the disc's radius in pixels. A steep
//     fall from the limb and a softer glow streaked by noise. Drawn by the additive pipeline.
//
// Both read the time from the record's thickness: wall-clock seconds into a period of PERIOD_SECONDS,
// which the caller wraps. Every motion turns a whole number of times in that period, so the wrap is
// seamless. The corona's padding is its strength, 0 to 1.

struct ShapeVertex
{
  float4 position : SV_Position;
  nointerpolation float4 ends : ENDS;
  nointerpolation float4 parameters : PARAMETERS; // radius, thickness, kind, padding
  nointerpolation float4 color : COLOR;
};

static const float TWO_PI = 6.2831853;
static const float PERIOD_SECONDS = 3600.0; // NeuronClient::STAR_PERIOD_SECONDS

// Quadratic limb darkening, I(mu) / I(1) = 1 - a (1 - mu) - b (1 - mu)^2, per channel: blue darkens
// most, so the limb reddens. Green's pair, a = 0.47 and b = 0.23, puts the limb at 0.30 of the centre,
// about where the Sun's visible limb is; red and blue bracket it.
static const float3 LIMB_LINEAR = float3(0.38, 0.47, 0.58);
static const float3 LIMB_QUADRATIC = float3(0.20, 0.23, 0.27);
static const float3 CENTER_COLOR = float3(1.00, 0.97, 0.86);
static const float3 LIMB_COLOR = float3(1.00, 0.50, 0.14);

// Granulation: about this many cells across a radius, each living GRANULE_TURNS cycles a period, and
// the surface turning once a period about its upright axis.
static const float GRANULE_SCALE = 12.0;
static const float GRANULE_TURNS = 300.0;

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

// Cellular noise whose cells boil: each cell's centre wanders and its brightness swells and fades, at
// a whole number of turns a period. Returns the granule's brightness, 0 in the dark lanes to 1.
float Granulation(float3 _point, float _phase)
{
  const float3 cell = floor(_point);
  const float3 f = frac(_point);
  float nearest = 8.0;
  float second = 8.0;
  float life = 0.0;
  [unroll] for (int z = -1; z <= 1; ++z)
  {
    [unroll] for (int y = -1; y <= 1; ++y)
    {
      [unroll] for (int x = -1; x <= 1; ++x)
      {
        const float3 neighbor = float3((float)x, (float)y, (float)z);
        const float3 h = Hash3(cell + neighbor);
        const float3 turns = GRANULE_TURNS + floor(h * 4.0);
        const float3 center = neighbor + 0.5 + 0.34 * sin(TWO_PI * frac(turns * _phase + h));
        const float3 apart = center - f;
        const float distance = dot(apart, apart);
        if (distance < nearest)
        {
          second = nearest;
          nearest = distance;
          life = 0.5 + 0.5 * sin(TWO_PI * frac((GRANULE_TURNS + floor(h.z * 3.0)) * _phase + h.x));
        }
        else if (distance < second)
        {
          second = distance;
        }
      }
    }
  }
  const float lane = sqrt(second) - sqrt(nearest);
  return smoothstep(-0.15, 0.65, lane) * (0.60 + 0.40 * life);
}

float4 Photosphere(ShapeVertex _vertex, float _phase)
{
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

  // mu is the cosine of the angle between the line of sight and the surface's normal.
  const float mu = sqrt(saturate(1.0 - across));
  const float3 normal = float3(offset.x, -offset.y, mu);
  // The surface turns once a period about its upright axis; everything on it turns with it.
  const float angle = TWO_PI * _phase;
  const float3 turned = float3(normal.x * cos(angle) + normal.z * sin(angle), normal.y, normal.z * cos(angle) - normal.x * sin(angle));

  const float rim = 1.0 - mu;
  const float3 darkening = saturate(1.0 - LIMB_LINEAR * rim - LIMB_QUADRATIC * rim * rim);
  const float3 hue = lerp(CENTER_COLOR, LIMB_COLOR, pow(saturate(rim), 1.1));

  // Granulation, fading toward the limb where it is seen edge on; a slow mottle over it.
  const float granule = Granulation(turned * GRANULE_SCALE, _phase);
  const float mottle = Fractal(turned * 3.1 + float3(4.2, 1.9, 7.3));
  float brightness = lerp(1.0, 0.86 + 0.24 * granule, 0.35 + 0.65 * mu) * (0.94 + 0.12 * mottle);

  // Faculae: bright patches that show near the limb, where the surface around them has darkened.
  const float facula = smoothstep(0.58, 0.78, Fractal(turned * 5.3 + float3(2.6, 6.1, 0.4)));
  brightness += facula * rim * 0.22;

  // A few faint spots, each a darker umbra in a lighter penumbra, fixed on the turning surface.
  const float3 spots[4] = {normalize(float3(0.55, 0.26, 0.80)), normalize(float3(-0.70, -0.20, 0.68)), normalize(float3(-0.30, 0.34, -0.89)),
                           normalize(float3(0.80, -0.30, -0.52))};
  const float sizes[4] = {1.0, 0.7, 0.85, 0.6};
  [unroll] for (int index = 0; index < 4; ++index)
  {
    const float apart = acos(saturate(dot(turned, spots[index]))) / sizes[index];
    const float ragged = (Noise(turned * 40.0 + float3((float)index, (float)index * 2.0, 5.0)) - 0.5) * 0.012;
    brightness *= 1.0 - 0.18 * (1.0 - smoothstep(0.045, 0.085, apart + ragged)) - 0.24 * (1.0 - smoothstep(0.018, 0.034, apart + ragged));
  }

  const float3 shaded = saturate(hue * darkening * brightness);
  return float4(_vertex.color.rgb * shaded, _vertex.color.a) * coverage;
}

float4 Corona(ShapeVertex _vertex, float _phase)
{
  const float2 low = min(_vertex.ends.xy, _vertex.ends.zw);
  const float2 high = max(_vertex.ends.xy, _vertex.ends.zw);
  const float2 center = (low + high) * 0.5;
  const float disc = max(_vertex.parameters.x, 1.0);
  const float reach = max((high.x - low.x) * 0.5 / disc, 1.01);
  const float2 offset = (_vertex.position.xy - center) / disc;
  const float r = length(offset);
  if (r >= reach)
  {
    discard;
  }

  // Inside the disc only a thin bloom over the limb; the photosphere under it is drawn first.
  const float inward = exp(-max(1.0 - r, 0.0) * 30.0);
  // Outside, a steep fall from the limb, and a softer glow streaked into streamers by noise along
  // each direction. The streamers drift, turning a whole number of times a period.
  const float2 along = offset / max(r, 1e-3);
  const float drift = TWO_PI * _phase * 4.0;
  const float3 where = float3(along * 2.3, log2(max(r, 1.0)) * 0.45) + float3(cos(drift), sin(drift), 0.0) * 0.35;
  const float streak = smoothstep(0.30, 0.78, Fractal(where + float3(3.7, 1.1, 8.4)));
  const float fine = Noise(float3(along * 13.0, log2(max(r, 1.0)) * 1.5 + 0.6 * sin(drift)));
  const float streamers = 0.45 + 1.10 * streak + 0.30 * (fine - 0.5);

  const float outside = max(r - 1.0, 0.0);
  const float steep = exp(-outside * 9.0);
  const float soft = pow(max(r, 1.0), -2.4) * streamers;
  const float fade = 1.0 - smoothstep(0.45, 1.0, r / reach);
  const float intensity = (r < 1.0 ? inward * 0.55 : steep * 0.85 + soft * 0.50) * fade * saturate(_vertex.parameters.w);
  const float3 hue = lerp(float3(1.00, 0.86, 0.58), float3(1.00, 0.55, 0.20), saturate(outside * 0.6));
  // The additive pipeline adds the colour and leaves the target's alpha as it was.
  return float4(_vertex.color.rgb * hue * intensity, 0.0);
}

// The stars pipeline draws through the back buffer's sRGB view (C-25, ADR-072). The star is light of its own, authored
// as the screen shows it, so what it gives is decoded to light here: the view writes the photosphere's colour back as it
// was, and the corona's light is added to the light beneath it, as light adds.
float3 LinearFromDisplay(float3 _display)
{
  const float3 display = saturate(_display);
  return lerp(pow((display + 0.055) / 1.055, 2.4), display / 12.92, step(display, 0.04045));
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float phase = frac(_vertex.parameters.y / PERIOD_SECONDS);
  if (_vertex.parameters.z < 15.5)
  {
    // Premultiplied by its coverage: the colour decoded, the coverage kept.
    const float4 disc = Photosphere(_vertex, phase);
    return disc.a > 0.0 ? float4(LinearFromDisplay(disc.rgb / disc.a) * disc.a, disc.a) : disc;
  }
  const float4 corona = Corona(_vertex, phase);
  return float4(LinearFromDisplay(corona.rgb), corona.a);
}
