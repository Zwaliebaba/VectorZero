// The terrain pipeline's second pixel shader (ADR-102): the ground TerrainBakePS.hlsl drew once, with what changes laid on it
// in every frame. A mark lies on the ground as the ground lies: each pixel's place on the patch is worked out from how far
// along its ray the ground is. The marks, by kind:
//   0  a patch that is known: its colour over the ground, denser toward its rim, with the contours of the ground inside it
//   1  a patch that is not: a dashed rim
//   2  four arcs about a patch that is picked
//   3  a thread along the ground from one place to another, with a light at each of its posts
//   4  a site that is built on: the ground darkened under it, the shadow it casts, and its lamps' light about it
// It gives light (C-25), premultiplied by the ground's share of the pixel, so the sky behind shows past the horizon.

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
  float4 g_map;
  float3 g_sun;
  uint g_seed;
  uint g_pass;
  uint g_siteCount;
  uint g_markCount;
  float g_rimPixels; // half a rim's width
  int2 g_shift;       // the area's top left on the screen
  uint2 g_areaPixels; // the size of what was drawn
};

struct Mark
{
  float2 at;
  float2 to;      // a thread's other end
  float radius;   // a patch's, a thread's or a site's
  float strength; // how rich a patch is, or how far a site's lamps are lit: 0 to 1
  uint kind;
  float height;   // a site's, which its shadow's length follows
  float4 color;   // in light
};

StructuredBuffer<Mark> g_marks : register(t0);
Texture2D<uint2> g_ground : register(t2);

static const float TURN = 6.2831853;
static const float CONTOUR = 0.0085;     // the height between two contours
static const float DASHES = 34.0;        // round a rim
static const float POSTS = 0.055;        // between two posts of a thread
static const float3 PICKED = float3(0.92, 0.96, 1.0);

float3 LinearFromDisplay(float3 _display)
{
  return lerp(pow((_display + 0.055) / 1.055, 2.4), _display / 12.92, step(_display, 0.04045));
}

float4 main(float4 _position : SV_Position) : SV_Target
{
  const int2 pixel = int2(_position.xy) - g_shift;
  const uint2 texel = uint2(clamp(pixel, int2(0, 0), int2(g_areaPixels) - 1));
  const uint2 ground = g_ground.Load(int3(texel, 0));
  const float share = float(ground.x >> 24) / 255.0;
  if (share <= 0.0)
  {
    discard;
  }
  float3 light = LinearFromDisplay(float3(ground.x & 255u, (ground.x >> 8) & 255u, (ground.x >> 16) & 255u) / 255.0);
  const float reach = asfloat(ground.y);
  const float2 seen = float2(texel) + 0.5;
  const float3 ray = normalize(g_forward * g_focalPixels + g_right * (seen.x - g_axisX) - g_up * (seen.y - g_axisY));
  const float3 place = g_eye + ray * reach;
  const float2 at = place.xy;
  const float height = place.z + dot(at, at) / (2.0 * g_bodyRadius);
  const float pixelSize = reach / g_focalPixels;

  [loop] for (uint index = 0; index < g_markCount; ++index)
  {
    const Mark mark = g_marks[index];
    const float2 off = at - mark.at;
    if (mark.kind <= 2)
    {
      const float out_ = length(off) / mark.radius;
      if (out_ > 1.9)
      {
        continue;
      }
      const float line_ = pixelSize / mark.radius;
      const float rim = saturate(g_rimPixels - abs(out_ - 1.0) / line_ + 0.5);
      if (mark.kind == 0)
      {
        const float inside = saturate((1.0 - out_) / line_ + 0.5);
        const float level = dot(light, float3(0.25, 0.60, 0.15));
        light = lerp(light, mark.color.rgb * (2.1 * level + 0.045 + 0.10 * mark.strength),
                     inside * (0.30 + 0.50 * mark.strength) * lerp(0.35, 1.0, smoothstep(0.0, 1.0, out_)));
        const float contour = height / CONTOUR;
        light += mark.color.rgb * (inside * saturate(1.0 - abs(contour - round(contour)) / 0.10) * (0.05 + 0.13 * mark.strength));
        light += mark.color.rgb * (out_ > 1.0 ? exp(-7.0 * (out_ - 1.0)) * (0.02 + 0.07 * mark.strength) : 0.0);
        light = light * (1.0 - 0.85 * rim) + mark.color.rgb * (rim * (0.45 + 0.5 * mark.strength));
      }
      else
      {
        const float round_ = atan2(off.y, off.x) / TURN + 1.0;
        if (mark.kind == 1)
        {
          const float dash = saturate((abs(frac(round_ * DASHES) - 0.5) - 0.22) * 12.0 + 0.5);
          light = light * (1.0 - 0.8 * rim * dash) + mark.color.rgb * (0.8 * rim * dash);
        }
        else
        {
          const float arc = saturate((abs(frac(round_ * 4.0) - 0.5) - 0.16) * 30.0 + 0.5);
          const float ring = saturate(1.7 * g_rimPixels - abs(out_ - 1.12) / line_ + 0.5) * arc;
          light = lerp(light, PICKED, ring);
        }
      }
    }
    else if (mark.kind == 3)
    {
      const float2 way = mark.to - mark.at;
      const float far_ = max(length(way), 1e-4);
      const float along = dot(off, way) / far_;
      const float bend = 0.018 * sin(TURN * saturate(along / far_));
      const float across = abs((off.x * way.y - off.y * way.x) / far_ + bend);
      if (along < 0.035 || along > far_ - 0.05 || across > 0.08)
      {
        continue;
      }
      light *= 1.0 - 0.62 * saturate((0.0085 - across) / max(pixelSize, 0.0008) + 0.5);
      const float wire = saturate((max(0.0018, 0.8 * pixelSize) - across) / pixelSize + 0.5);
      light += mark.color.rgb * (0.95 * wire + 0.12 * exp(-across / 0.012));
      const float post = (frac(along / POSTS) - 0.5) * POSTS;
      light += (mark.color.rgb + 0.6) * exp(-(post * post + across * across) / (0.0032 * 0.0032));
    }
    else
    {
      const float out_ = length(off) / mark.radius;
      const float shadowLength = mark.height * length(g_sun.xy) / g_sun.z;
      if (out_ > 4.0 && length(off) > shadowLength + mark.radius)
      {
        continue;
      }
      // Its shadow, away from the star, narrowing to its height's end.
      const float2 away = -normalize(g_sun.xy);
      const float down = clamp(dot(off, away), 0.0, shadowLength);
      const float wide = mark.radius * lerp(0.75, 0.16, down / shadowLength);
      const float shadow = saturate((wide - length(off - away * down)) / (0.006 + 0.10 * down) + 0.5);
      light *= 1.0 - 0.58 * shadow;
      light *= 1.0 - 0.45 * exp(-pow(out_ / 0.95, 4.0));
      light += mark.color.rgb * (mark.strength * 0.5 / pow(1.0 + out_ * out_ / 0.6, 2.0));
    }
  }
  return float4(light * share, share);
}
