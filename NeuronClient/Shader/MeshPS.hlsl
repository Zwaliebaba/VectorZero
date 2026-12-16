// The mesh pipeline's light (ADR-072, ADR-078): one directional light, the star; the fill of the ground below, which fills
// a cone of the sky round straight down; a little that reaches every face; the lamps' own glow by the part's factor; and
// the lamps' lights, points and spots placed on the parts, each falling off as the square of its distance and hidden by
// its shadow map. A material is a flat colour, one of six. Every colour and light the scene gives is light, not a display
// value: the game decodes what it authored as the screen shows it, and the pass draws through the back buffer's sRGB
// view, which encodes it (C-25, ADR-072). A lamp's light is in the star's units: the star's illuminance at the station is
// the scene's star colour, and a lamp of I candela gives I / d^2 lux on that scale (ADR-078).

cbuffer Scene : register(b0)
{
  float4 g_clipRows[4];  // the world to clip space
  float4 g_starToward;   // a unit vector in the world, toward the star
  float4 g_starColor;
  float4 g_fillToward;   // straight down, toward the body's centre; the fourth, the fill's linear term
  float4 g_fillColor;    // the fill on a face looking straight down; the fourth, its square term
  float4 g_ambient;
  float4 g_materials[6]; // hull, panel, glass, lamp, truss, accent
};

cbuffer Instance : register(b1)
{
  float4 g_worldRows[3]; // where the part stands
  float g_lamp;          // how far its lamps are lit, 0 to 1
  uint g_part;           // not read
  uint g_lightFirst;     // its lights: the first of them in g_lightIndices
  uint g_lightCount;     // the low 16 bits: how many, at most MESH_LIGHTS_PER_PART
};

// One light of the pass, in the world (NeuronClient/MeshLights.h, MeshLight).
struct MeshLight
{
  float3 position;
  float reach;      // where it ends: the far end of its shadow map
  float3 color;     // its light at 1 m, in the scene's units
  float range;      // not read here: the reach is no longer than it
  float3 direction; // a spot's axis
  float coneScale;  // a spot's cone; 0 for a point light
  float coneOffset; // 1 for a point light
  uint shadowSlice; // the first slice of its map in g_shadows
  uint shadowView;  // the first of its views in g_shadowViews
  uint flags;       // MESH_LIGHT_SPOT
};

// The world to a light's view: four rows, as g_clipRows.
struct ShadowView
{
  float4 rows[4];
};

StructuredBuffer<MeshLight> g_lights : register(t1);
StructuredBuffer<uint> g_lightIndices : register(t2);
StructuredBuffer<ShadowView> g_shadowViews : register(t3);
// Each light's distance to what it lights first, over its reach, by view (MeshShadowPS.hlsl).
Texture2DArray<float> g_shadows : register(t4);
SamplerComparisonState g_shadowSampler : register(s0);

struct MeshVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
  nointerpolation uint material : MATERIAL;
};

static const uint MATERIAL_GLASS = 2;
static const uint MATERIAL_LAMP = 3;
static const uint MATERIAL_LAST = 5;

// A lit lamp is its own colour whatever falls on it, and a lit window shows a share of the lamps' colour. The light they
// give round them is the lamps' lights' (ADR-078), which took the place of a share of the lamps' colour on every lit face.
static const float GLASS_GLOW_SHARE = 0.55;

// NeuronClient/MeshLights.h: the most lights a part is lit by, a light with no map, a spot, and the maps' size.
static const uint MESH_LIGHTS_PER_PART = 8;
static const uint MESH_NO_SHADOW = 0xFFFFFFFF;
static const uint MESH_LIGHT_SPOT = 1;
static const float SHADOW_SIZE = 256.0;
static const float SHADOW_GUARD_TEXELS = 3.0;
// A face's half width over its distance: a quarter turn's, widened by the guard (MeshShadowView).
static const float SHADOW_FACE_TANGENT = 1.0 / (1.0 - 2.0 * SHADOW_GUARD_TEXELS / SHADOW_SIZE);
// The bias against a surface shadowing itself: the point looked up is moved out along its normal by this many of the
// map's texels at its distance, and is taken this much nearer the light (ADR-078).
static const float SHADOW_NORMAL_OFFSET_TEXELS = 1.5;
static const float SHADOW_BIAS_METERS = 0.03;
// Nearer than this a light gives what it gives here, so that a face against a lamp is not lit without end.
static const float LIGHT_NEAREST_METERS = 0.25;

// How much of the light _light reaches _world, 0 to 1: its map, by 3 x 3 filtered comparisons (PCF).
float Shadow(MeshLight _light, float3 _world, float3 _normal)
{
  const float meters = length(_world - _light.position);
  const float texel = 2.0 * meters * SHADOW_FACE_TANGENT / SHADOW_SIZE;
  const float3 at = _world + _normal * (texel * SHADOW_NORMAL_OFFSET_TEXELS);
  const float3 away = at - _light.position;
  uint view = _light.shadowView;
  uint slice = _light.shadowSlice;
  const float4 point4 = float4(at, 1.0);
  if ((_light.flags & MESH_LIGHT_SPOT) == 0)
  {
    // A point light's face is the one that looks most nearly along the way to the point: the one whose view puts it
    // farthest ahead. The faces are the station's axes, which a turn of the station carries with it.
    uint face = 0;
    float ahead = dot(g_shadowViews[view].rows[3], point4);
    [unroll] for (uint other = 1; other < 6; ++other)
    {
      const float further = dot(g_shadowViews[view + other].rows[3], point4);
      if (further > ahead)
      {
        ahead = further;
        face = other;
      }
    }
    view += face;
    slice += face;
  }
  const ShadowView seen = g_shadowViews[view];
  const float4 clip = float4(dot(seen.rows[0], point4), dot(seen.rows[1], point4), dot(seen.rows[2], point4), dot(seen.rows[3], point4));
  if (clip.w <= 0.0)
  {
    return 0.0;
  }
  const float2 ndc = clip.xy / clip.w;
  if (abs(ndc.x) > 1.0 || abs(ndc.y) > 1.0)
  {
    return 0.0; // outside a spot's cone, which its cone term has already darkened
  }
  const float2 uv = float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5);
  const float reference = saturate((length(away) - SHADOW_BIAS_METERS) / _light.reach);
  float lit = 0.0;
  [unroll] for (int y = -1; y <= 1; ++y)
  {
    [unroll] for (int x = -1; x <= 1; ++x)
    {
      lit += g_shadows.SampleCmpLevelZero(g_shadowSampler, float3(uv, (float)slice), reference, int2(x, y));
    }
  }
  return lit / 9.0;
}

// The lamps' lights on a face at _world with _normal: each by the inverse square, faded to nothing at its reach, by its
// cone, by the angle it meets the face at, and by its map.
float3 LampLight(float3 _world, float3 _normal)
{
  float3 sum = float3(0.0, 0.0, 0.0);
  const uint count = min(g_lightCount & 0xFFFF, MESH_LIGHTS_PER_PART);
  [loop] for (uint index = 0; index < count; ++index)
  {
    const MeshLight light = g_lights[g_lightIndices[g_lightFirst + index]];
    if (light.shadowSlice == MESH_NO_SHADOW)
    {
      continue; // a light whose map could not be made is not drawn: no light reaches through a hull
    }
    const float3 toward = light.position - _world;
    const float squared = dot(toward, toward);
    const float meters = sqrt(squared);
    if (meters >= light.reach)
    {
      continue;
    }
    const float3 unit = toward / max(meters, 1.0e-4);
    const float facing = saturate(dot(_normal, unit));
    if (facing <= 0.0)
    {
      continue;
    }
    // glTF's window, (1 - (d / r)^4)^2, over the reach, so that the light ends without a step.
    const float share = meters / light.reach;
    const float window = saturate(1.0 - share * share * share * share);
    float cone = saturate(dot(light.direction, -unit) * light.coneScale + light.coneOffset);
    cone *= cone;
    const float strength = window * window * cone * facing / max(squared, LIGHT_NEAREST_METERS * LIGHT_NEAREST_METERS);
    if (strength <= 0.0)
    {
      continue;
    }
    sum += light.color * (strength * Shadow(light, _world, _normal));
  }
  return sum;
}

float4 main(MeshVertex _vertex) : SV_Target
{
  const float3 normal = normalize(_vertex.normal);
  const uint material = min(_vertex.material, MATERIAL_LAST);
  const float3 base = g_materials[material].rgb;
  const float3 lamp = g_materials[MATERIAL_LAMP].rgb;

  // The ground's fill on a face whose normal makes cosine c with straight down, as a share of a face looking down's:
  // 1 - b - k + b c + k c^2, a fit to the integral over the cone the ground fills (ADR-072).
  const float down = dot(normal, g_fillToward.xyz);
  const float fillLinear = g_fillToward.w;
  const float fillSquare = g_fillColor.w;
  const float fill = saturate(1.0 - fillLinear - fillSquare + fillLinear * down + fillSquare * down * down);
  const float3 light = g_ambient.rgb + g_starColor.rgb * saturate(dot(normal, g_starToward.xyz)) + g_fillColor.rgb * fill;
  float3 color = base * (light + LampLight(_vertex.world, normal));
  if (material == MATERIAL_LAMP)
  {
    color = lerp(color, lamp, g_lamp);
  }
  else if (material == MATERIAL_GLASS)
  {
    color = lerp(color, lamp * GLASS_GLOW_SHARE, g_lamp);
  }
  return float4(saturate(color), 1.0);
}
