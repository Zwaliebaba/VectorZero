// The terrain pipeline's first pixel shader (ADR-102): a patch of a small body's ground, seen on a slant by a camera that
// stands still, from noise alone with no image (R14). The view and the light do not move, so all of this is drawn once, into
// a texture that TerrainPS.hlsl lays under the marks in every frame. It runs in two passes:
//   g_pass 0: the ground's height into a map of the patch, one texel a place, finer near the eye than at the horizon;
//   g_pass 1: the ground as the eye sees it, each pixel's ray followed down to the heights of the map, with what the
//             ground hides from the star in shadow.
// The patch lies in a frame of its own: x right, y away from the eye, z up, with the body falling away below z = 0 as a
// parabola of its radius. What gives each length its size is the caller's: places are in radii of the disc the sites lie on.
// Both passes write whole numbers, so that nothing between them and TerrainPS.hlsl rounds or filters:
//   pass 0: the bits of the height as a float;
//   pass 1: x = the colour as the screen shows it, 8 bits a channel from red up, and the ground's share of the pixel in the
//           top 8; y = the bits of how far along the pixel's ray the ground lies, 0 where the ray meets the sky.
// Tools/ScreenPreview/Terrain.py mirrors it, and MeshParityTests holds the two together.

cbuffer Terrain : register(b0)
{
  float3 g_eye;
  float g_bodyRadius;
  float3 g_right;
  float g_axisX; // where the view's axis meets the drawn area, in pixels from its top left
  float3 g_up;
  float g_axisY;
  float3 g_forward;
  float g_focalPixels;
  float g_nearY; // the map: its first row's place, how far it reaches from there, its half width there and what a row adds
  float g_lengthY;
  float g_halfWidth;
  float g_widening;
  float3 g_sun; // toward the star, one unit long
  uint g_seed;
  uint g_pass;
  uint g_siteCount;
  uint g_markCount;
  float g_rimPixels;
  int2 g_shift;
  uint2 g_areaPixels;
};

StructuredBuffer<float2> g_sites : register(t0); // the places the ground lies level at
Texture2D<uint> g_heights : register(t1);

static const float MAP_SIDE = 2048.0;
static const float MAP_CROWDING = 2.0;  // how much closer the map's first rows lie than its last
static const float SITE_REACH = 0.20;   // how far from a site the ground is held level
static const float SITE_CORE = 0.065;   // how far from it no crater lies
static const float HIGHEST = 0.62;      // no ground is higher than this
static const float FARTHEST = 11.0;     // a ray that has gone so far meets the sky
static const uint MARCH_STEPS = 220;
static const uint HALVINGS = 7;
static const uint COARSE_OCTAVES = 9;   // the map's
static const uint FINE_OCTAVES = 12;    // the light's, down to a pixel
static const uint CREST_OCTAVES = 4;    // the largest folds, which rise to crests
static const float SHADOW_REACH = 1.2;
static const float STARLIGHT = 1.5;
static const float3 STAR_COLOR = float3(1.0, 0.965, 0.90);
static const float3 SKY_COLOR = float3(0.62, 0.80, 1.12);
// Craters of four sizes: cells a unit, the share of the cells that hold one, and its depth.
static const float3 CRATERS[4] = {float3(1.1, 0.32, 0.060), float3(2.9, 0.30, 0.030), float3(7.7, 0.26, 0.011), float3(21.0, 0.30, 0.0036)};

float Hash(int2 _cell, uint _salt)
{
  uint h = uint(_cell.x) * 374761393u + uint(_cell.y) * 668265263u + _salt * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return float((h ^ (h >> 16)) & 0xFFFFFFu) / 16777216.0;
}

// Value noise, 0 to 1, and its slope: x the value, y and z the change along each axis.
float3 Noise(float2 _at, uint _salt)
{
  const float2 whole = floor(_at);
  const int2 cell = int2(whole);
  const float2 f = _at - whole;
  const float2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
  const float2 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);
  const float a = Hash(cell, _salt);
  const float b = Hash(cell + int2(1, 0), _salt);
  const float c = Hash(cell + int2(0, 1), _salt);
  const float d = Hash(cell + int2(1, 1), _salt);
  const float cross = a - b - c + d;
  return float3(a + (b - a) * u.x + (c - a) * u.y + cross * u.x * u.y, du.x * (b - a + cross * u.y), du.y * (c - a + cross * u.x));
}

// How freely the ground rises at _at: nothing at a site, little among them, all of it beyond, and little toward the eye, so
// that no ridge stands before a site.
// The second value is how freely a crater lies there: not on a site itself, where what is built stands on the body's curve.
float2 Rise(float2 _at)
{
  float open = 1.0;
  float clear_ = 1.0;
  [loop] for (uint site = 0; site < g_siteCount; ++site)
  {
    const float2 off = _at - g_sites[site];
    const float square = dot(off, off) / (SITE_REACH * SITE_REACH);
    open *= 1.0 - exp(-square * square);
    const float core = dot(off, off) / (SITE_CORE * SITE_CORE);
    clear_ *= 1.0 - exp(-core * core);
  }
  open *= lerp(0.26, 1.0, smoothstep(0.62, 1.5, length(_at))) * (1.0 - 0.72 * smoothstep(0.45, 1.0, -_at.y));
  return float2(open, clear_);
}

// The ground's height over the body's curve: eroded folds, each finer one held back where the ground is steep already, the
// largest rising to crests; and craters, few and old.
float Height(float2 _at, uint _octaves)
{
  const float2 warp = float2(Noise(float2(_at.x * 1.1 + 7.0, _at.y * 1.1), g_seed + 50).x, Noise(float2(_at.x * 1.1, _at.y * 1.1 + 31.0), g_seed + 51).x);
  float2 q = (_at + (warp - 0.5) * 0.45) * 1.55;
  float folds = 0.0;
  float weight = 0.5;
  float2 slope = float2(0.0, 0.0);
  [loop] for (uint octave = 0; octave < _octaves; ++octave)
  {
    float3 noise = Noise(q, g_seed + octave);
    float leans = 1.0;
    if (octave < CREST_OCTAVES)
    {
      const float from = 2.0 * noise.x - 1.0;
      const float rounded = sqrt(from * from + (octave > 0 ? 0.006 : 0.012));
      const float crest = 1.04 - rounded;
      noise = float3(crest * crest, noise.yz * (-4.0 * from / rounded * crest));
      leans = 0.55;
    }
    slope += noise.yz * weight * leans;
    folds += weight * noise.x / (1.0 + 0.9 * dot(slope, slope));
    weight *= 0.49;
    q = float2(0.8 * q.x - 0.6 * q.y, 0.6 * q.x + 0.8 * q.y) * 2.03 + float2(3.1, 1.7);
  }
  const float2 rise = Rise(_at);
  const float range = 0.35 + smoothstep(0.35, 0.75, Noise(_at * 0.55 + float2(3.0, 9.0), g_seed + 80).x);
  const float beyond = 1.0 - 0.58 * smoothstep(1.1, 2.8, _at.y);
  float height = folds * 0.5 * range * 0.95 * rise.x * beyond;
  [loop] for (uint size = 0; size < 4; ++size)
  {
    const float2 at = _at * CRATERS[size].x;
    const float2 whole = floor(at);
    const int2 cell = int2(whole);
    if (Hash(cell, g_seed + 100 + size) < CRATERS[size].y)
    {
      const float2 middle = 0.5 + (float2(Hash(cell, g_seed + 110 + size), Hash(cell, g_seed + 120 + size)) - 0.5) * 0.34;
      const float out_ = length(at - whole - middle) / (0.10 + 0.22 * Hash(cell, g_seed + 130 + size));
      const float past = (out_ - 1.0) / (out_ < 1.0 ? 0.16 : 0.30);
      const float bowl = (out_ < 1.0 ? max(out_ * out_, 0.25) - 1.0 : 0.0) + 0.42 * exp(-past * past);
      height += bowl * CRATERS[size].z * (0.4 + 0.6 * Hash(cell, g_seed + 140 + size)) * (0.25 + 0.75 * rise.x) * rise.y;
    }
  }
  return height;
}

float Fall(float2 _at)
{
  return dot(_at, _at) / (2.0 * g_bodyRadius);
}

// The place a point of the map stands for, and back: its rows crowd toward the eye, and widen with the view.
float2 PlaceOf(float2 _uv)
{
  const float along = g_lengthY * _uv.y / (1.0 + MAP_CROWDING * (1.0 - _uv.y));
  return float2((2.0 * _uv.x - 1.0) * (g_halfWidth + g_widening * along), g_nearY + along);
}

float2 MapOf(float2 _at)
{
  const float along = clamp(_at.y - g_nearY, 0.0, g_lengthY);
  return float2(0.5 + 0.5 * _at.x / (g_halfWidth + g_widening * along), along * (1.0 + MAP_CROWDING) / (g_lengthY + MAP_CROWDING * along));
}

// The map's height over the body's curve, between its texels.
float MapHeight(float2 _at)
{
  const float2 texel = clamp(MapOf(_at) * MAP_SIDE - 0.5, 0.0, MAP_SIDE - 1.001);
  const int2 low = int2(texel);
  const float2 share = texel - float2(low);
  const float a = asfloat(g_heights.Load(int3(low, 0)));
  const float b = asfloat(g_heights.Load(int3(low + int2(1, 0), 0)));
  const float c = asfloat(g_heights.Load(int3(low + int2(0, 1), 0)));
  const float d = asfloat(g_heights.Load(int3(low + int2(1, 1), 0)));
  return lerp(lerp(a, b, share.x), lerp(c, d, share.x), share.y);
}

float GroundAt(float2 _at)
{
  return MapHeight(_at) - Fall(_at);
}

float3 RayAt(float2 _pixel)
{
  return normalize(g_forward * g_focalPixels + g_right * (_pixel.x - g_axisX) - g_up * (_pixel.y - g_axisY));
}

// How far along _ray the ground lies, or 0 where the ray meets the sky.
float Reach(float3 _ray)
{
  // From where the ray enters the shell of the highest ground.
  const float a = dot(_ray.xy, _ray.xy) / (2.0 * g_bodyRadius);
  const float b = _ray.z + dot(g_eye.xy, _ray.xy) / g_bodyRadius;
  const float c = g_eye.z + Fall(g_eye.xy) - HIGHEST;
  const float inside = b * b - 4.0 * a * c;
  if (inside <= 0.0 || b >= 0.0)
  {
    return 0.0;
  }
  float reach = (-b - sqrt(inside)) / (2.0 * max(a, 1e-9));
  float before = reach;
  bool met = false;
  [loop] for (uint step = 0; step < MARCH_STEPS && reach < FARTHEST; ++step)
  {
    const float3 at = g_eye + _ray * reach;
    const float gap = at.z - GroundAt(at.xy);
    if (gap <= 0.0)
    {
      met = true;
      break;
    }
    before = reach;
    reach += max(gap * 0.42, 0.00066 * reach);
  }
  if (!met)
  {
    return 0.0;
  }
  [loop] for (uint halving = 0; halving < HALVINGS; ++halving)
  {
    const float middle = 0.5 * (before + reach);
    const float3 at = g_eye + _ray * middle;
    if (at.z <= GroundAt(at.xy))
    {
      reach = middle;
    }
    else
    {
      before = middle;
    }
  }
  return reach;
}

// The share of the star's light that reaches _at past the ground toward it, softer the farther off what hides it stands.
float Lit(float2 _at, float _ground)
{
  const float level = length(g_sun.xy);
  const float2 toward = g_sun.xy / level;
  const float climb = g_sun.z / level;
  float lit = 1.0;
  float along = 0.006;
  [loop] while (along < SHADOW_REACH && lit > 0.0)
  {
    const float over = _ground + climb * along - GroundAt(_at + toward * along);
    lit = min(lit, saturate(0.5 + over / (along * 0.045 + 0.002)));
    along = along * 1.09 + 0.0015;
  }
  return lit;
}

// The ground's mean height over a ring about _at.
float RingMean(float2 _at, float _radius)
{
  float sum = 0.0;
  [unroll] for (uint spoke = 0; spoke < 8; ++spoke)
  {
    float s;
    float c;
    sincos(0.7853982 * (float(spoke) + 0.5), s, c);
    sum += MapHeight(_at + _radius * float2(c, s));
  }
  return sum / 8.0;
}

float3 LinearFromDisplay(float3 _display)
{
  const float3 display = saturate(_display);
  return lerp(pow((display + 0.055) / 1.055, 2.4), display / 12.92, step(display, 0.04045));
}

float3 DisplayFromLinear(float3 _light)
{
  const float3 light = saturate(_light);
  return lerp(1.055 * pow(max(light, 1e-6), 1.0 / 2.4) - 0.055, light * 12.92, step(light, 0.0031308));
}

// The light the ground at _at sends to the eye, _reach away.
float3 Light(float3 _at, float _reach)
{
  const float2 at = _at.xy;
  const float pixel = max(_reach / g_focalPixels * 0.9, 0.0004);
  const float height = Height(at, FINE_OCTAVES);
  const float2 slope = float2(Height(at + float2(pixel, 0.0), FINE_OCTAVES), Height(at + float2(0.0, pixel), FINE_OCTAVES)) - height;
  const float3 normal = normalize(float3(at / g_bodyRadius - slope / pixel, 1.0));

  const float broad = max(3.0 * pixel, 0.006);
  const float2 broadSlope = float2(MapHeight(at + float2(broad, 0.0)) - MapHeight(at - float2(broad, 0.0)),
                                   MapHeight(at + float2(0.0, broad)) - MapHeight(at - float2(0.0, broad))) / (2.0 * broad);
  const float level = smoothstep(0.84, 0.975, 0.6 / sqrt(1.0 + dot(broadSlope, broadSlope)) + 0.4 * normal.z);

  // Dark rock where it is steep, old ice where it is level, and brine along the long faults, Cradle's own mark.
  const float2 turned = float2(at.x * 0.8 - at.y * 0.6, at.x * 0.6 + at.y * 0.8);
  const float2 back = float2(at.x * 0.6 - at.y * 0.8, at.x * 0.8 + at.y * 0.6);
  const float stain = 0.5 * Noise(turned * 5.0, 900).x + 0.28 * Noise(turned * 11.3, 901).x + 0.22 * Noise(turned * 27.7, 902).x;
  const float grain = 0.5 * Noise(back * 63.0, 911).x + 0.5 * Noise(back * 139.0, 912).x;
  const float wide = Noise(at * 2.1, 902).x;
  const float3 rock = float3(0.33, 0.345, 0.375) + 0.10 * stain;
  const float3 ice = float3(0.58, 0.645, 0.72) + float3(0.12, 0.12, 0.11) * grain;
  const float cover = level * smoothstep(0.30, 0.62, 0.6 * wide + 0.25 * stain + 0.15 * grain + 0.25 * smoothstep(0.05, 0.3, height));
  float3 ground = lerp(rock, ice, 0.62 * cover);
  const float fault = (Noise(float2(at.x * 0.8 + (stain - 0.5) * 0.07 + 20.0, at.y * 0.8 + 4.0), 903).x - 0.5) / 0.0065;
  ground = lerp(ground, float3(0.40, 0.25, 0.17), exp(-fault * fault) * 0.8 * (0.4 + 0.6 * level));

  const float base = MapHeight(at);
  const float open = clamp(clamp(1.0 - (RingMean(at, 0.03) - base) * 20.0, 0.45, 1.15) * clamp(1.0 - (RingMean(at, 0.14) - base) * 6.0, 0.5, 1.2), 0.3, 1.2);
  const float star = saturate(dot(normal, g_sun)) * Lit(at, base - Fall(at)) * STARLIGHT;
  return LinearFromDisplay(ground) * (star * STAR_COLOR + open * (0.055 + 0.045 * normal.z) * SKY_COLOR);
}

float3 Seen(float2 _pixel, out float _reach)
{
  const float3 ray = RayAt(_pixel);
  _reach = Reach(ray);
  [branch] if (_reach <= 0.0)
  {
    return float3(0.0, 0.0, 0.0);
  }
  const float3 light = Light(g_eye + ray * _reach, _reach);
  // Under the screen's white with a soft shoulder.
  return lerp(light, 0.6 + 0.4 * (1.0 - exp(-max(light - 0.6, 0.0) / 0.4)), step(0.6, light));
}

uint2 main(float4 _position : SV_Position) : SV_Target
{
  if (g_pass == 0)
  {
    return uint2(asuint(Height(PlaceOf(_position.xy / MAP_SIDE), COARSE_OCTAVES)), 0);
  }
  float reach;
  float3 light = Seen(_position.xy, reach);
  float share = reach > 0.0 ? 1.0 : 0.0;
  // A pixel at the edge of a ridge is worked out at four places in it, and their mean taken.
  const float jump = max(abs(ddx(reach)), abs(ddy(reach)));
  [branch] if (jump > 0.025 * max(reach, 1.0))
  {
    static const float2 PLACES[4] = {float2(-0.125, -0.375), float2(0.375, -0.125), float2(-0.375, 0.125), float2(0.125, 0.375)};
    light = float3(0.0, 0.0, 0.0);
    share = 0.0;
    [loop] for (uint place = 0; place < 4; ++place)
    {
      float partReach;
      light += Seen(_position.xy + PLACES[place], partReach) * 0.25;
      share += partReach > 0.0 ? 0.25 : 0.0;
      reach = reach > 0.0 ? reach : partReach;
    }
  }
  const uint3 color = uint3(DisplayFromLinear(light / max(share, 0.25)) * 255.0 + 0.5);
  return uint2(color.x | (color.y << 8) | (color.z << 16) | (uint(share * 255.0 + 0.5) << 24), asuint(reach));
}
