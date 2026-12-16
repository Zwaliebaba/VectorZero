// The mesh pipeline's light (ADR-072, ADR-078): one directional light, the star; the fill of the ground below, which fills
// a cone of the sky round straight down; a little that reaches every face; the lamps' own glow by the part's factor; and
// the lamps' lights, points and spots placed on the parts, each falling off as the square of its distance and hidden by
// its shadow map. A material is a flat colour, one of six, which a part's base colour image multiplies; a part's emission
// image adds light to its own faces by its lamps' share, and its normal map turns the normal the light meets (ADR-079).
// Every colour and light the scene gives is light, not a display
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

// The part's images (ADR-079): which materials each serves, a bit a material, base colour, emission and normal map in
// turn; the emission's factor times its strength; and the normal map's scale. A part without images serves none.
cbuffer Part : register(b2)
{
  float4 g_emission;         // the fourth, the normal map's scale
  uint4 g_textureMaterials;  // base colour, emission, normal map; the fourth not read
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
// Base colour and emission are sRGB, read as light; the normal map is linear, glTF's tangent space with +Y green.
Texture2D<float4> g_baseColorImage : register(t5);
Texture2D<float4> g_emissionImage : register(t6);
Texture2D<float4> g_normalImage : register(t7);
// Each with its sampler's wraps; trilinear and anisotropic whatever the file says.
SamplerState g_baseColorSampler : register(s1);
SamplerState g_emissionSampler : register(s2);
SamplerState g_normalSampler : register(s3);

struct MeshVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
  nointerpolation uint material : MATERIAL;
  float2 uv : TEXCOORD;
  float4 tangent : TANGENT;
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

// The star's shadow (D321, ADR-078's amendment): one orthographic map from the star over the station, the world to it, a
// texel's size in metres along its u and v, and its depth's range; NeuronClient/MeshStarShadow.h, MeshStarVisibility, is
// this rule on the CPU, to the letter.
cbuffer Star : register(b3)
{
  float4 g_starRows[4]; // the world to the star's map: x and y across it, -1 to 1; depth, 0 nearest the star
  float4 g_starMap;     // a texel's metres along u and v; the depth's range in metres; 1 when there is a map
};
Texture2D<float> g_starShadow : register(t8);

static const float STAR_SHADOW_SIZE = 2048.0;           // MESH_STAR_SHADOW_SIZE
static const float STAR_PENUMBRA_PER_METER = 1.08210e-3; // the tangent of Valen's 0.062 degrees
static const float STAR_NORMAL_OFFSET_TEXELS = 1.5;
static const float STAR_BIAS_METERS = 0.05;
static const int STAR_KERNEL_MOST_STEPS = 3;

// The star map's depth at a texel; outside it, the far end.
float StarDepthAt(int2 _texel)
{
  if (any(_texel < 0) || any(_texel >= int(STAR_SHADOW_SIZE)))
  {
    return 1.0;
  }
  return g_starShadow.Load(int3(_texel, 0));
}

// How much of the star reaches _world on a face whose own normal is _face, 0 to 1. The point is moved out by the bias;
// nine depths across the widest penumbra it could have find the casters nearer the star; their mean depth gives the
// penumbra's width by the star's disc, 1.08 mm a metre behind the caster; and that width, never less than a texel either
// side, spreads a (2n + 1)^2 grid of filtered comparisons, the lamps' 3 x 3 at its narrowest (PCSS).
float StarShadow(float3 _world, float3 _face)
{
  if (g_starMap.w == 0.0)
  {
    return 1.0;
  }
  const float texel = max(g_starMap.x, g_starMap.y);
  const float4 at = float4(_world + _face * (texel * STAR_NORMAL_OFFSET_TEXELS), 1.0);
  const float3 clip = float3(dot(g_starRows[0], at), dot(g_starRows[1], at), dot(g_starRows[2], at));
  if (abs(clip.x) > 1.0 || abs(clip.y) > 1.0)
  {
    return 1.0;
  }
  const float2 uv = float2(clip.x * 0.5 + 0.5, 0.5 - clip.y * 0.5);
  const float reference = clip.z - STAR_BIAS_METERS / g_starMap.z;
  const float reach = 0.5 * max(reference, 0.0) * g_starMap.z * STAR_PENUMBRA_PER_METER;
  const float2 searchStep = max(float2(1.0, 1.0), reach / g_starMap.xy);
  float nearer = 0.0;
  int casters = 0;
  [unroll] for (int sy = -1; sy <= 1; ++sy)
  {
    [unroll] for (int sx = -1; sx <= 1; ++sx)
    {
      const float depth = StarDepthAt(int2(floor(uv * STAR_SHADOW_SIZE + float2(sx, sy) * searchStep)));
      if (depth < reference)
      {
        nearer += depth;
        ++casters;
      }
    }
  }
  if (casters == 0)
  {
    return 1.0;
  }
  const float halfWidth = 0.5 * (reference - nearer / float(casters)) * g_starMap.z * STAR_PENUMBRA_PER_METER;
  const float2 spread = max(float2(1.0, 1.0), halfWidth / g_starMap.xy);
  const int steps = clamp(int(ceil(max(spread.x, spread.y))), 1, STAR_KERNEL_MOST_STEPS);
  float lit = 0.0;
  [loop] for (int dy = -steps; dy <= steps; ++dy)
  {
    [loop] for (int dx = -steps; dx <= steps; ++dx)
    {
      const float2 offset = float2(dx, dy) * spread / float(steps) / STAR_SHADOW_SIZE;
      lit += g_starShadow.SampleCmpLevelZero(g_shadowSampler, uv + offset, reference);
    }
  }
  const int side = 2 * steps + 1;
  return lit / float(side * side);
}

// The lamps' lights on a face at _world with _normal, which a normal map may have turned from the face's own, _face:
// each by the inverse square, faded to nothing at its reach, by its cone, by the angle it meets _normal at, and by its
// map, which is looked up from the face's own. A light behind the face gives nothing, whatever the normal map says.
float3 LampLight(float3 _world, float3 _normal, float3 _face)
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
    if (facing <= 0.0 || dot(_face, unit) <= 0.0)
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
    sum += light.color * (strength * Shadow(light, _world, _face));
  }
  return sum;
}

// _face turned by the normal map's texel _texel, in glTF's tangent space, along _tangent: its scale stretches the tilt.
float3 MappedNormal(float3 _face, float4 _tangent, float3 _texel)
{
  float3 tilt = _texel * 2.0 - 1.0;
  tilt.xy *= g_emission.w;
  const float3 along = normalize(_tangent.xyz - _face * dot(_face, _tangent.xyz));
  const float3 up = cross(_face, along) * (_tangent.w < 0.0 ? -1.0 : 1.0);
  return normalize(along * tilt.x + up * tilt.y + _face * tilt.z);
}

float4 main(MeshVertex _vertex) : SV_Target
{
  const float3 face = normalize(_vertex.normal);
  const uint material = min(_vertex.material, MATERIAL_LAST);
  const uint bit = 1u << material;
  // Each image is read only where it serves the material: a part without images draws as it did before them.
  float3 base = g_materials[material].rgb;
  if ((g_textureMaterials.x & bit) != 0)
  {
    base *= g_baseColorImage.Sample(g_baseColorSampler, _vertex.uv).rgb;
  }
  float3 normal = face;
  if ((g_textureMaterials.z & bit) != 0 && _vertex.tangent.w != 0.0)
  {
    normal = MappedNormal(face, _vertex.tangent, g_normalImage.Sample(g_normalSampler, _vertex.uv).rgb);
  }
  const float3 lamp = g_materials[MATERIAL_LAMP].rgb;

  // The ground's fill on a face whose normal makes cosine c with straight down, as a share of a face looking down's:
  // 1 - b - k + b c + k c^2, a fit to the integral over the cone the ground fills (ADR-072).
  const float down = dot(normal, g_fillToward.xyz);
  const float fillLinear = g_fillToward.w;
  const float fillSquare = g_fillColor.w;
  const float fill = saturate(1.0 - fillLinear - fillSquare + fillLinear * down + fillSquare * down * down);
  // The star lights no face that looks away from it, whatever the normal map says; its shadows stay the geometry's.
  float starFacing = dot(face, g_starToward.xyz) > 0.0 ? saturate(dot(normal, g_starToward.xyz)) : 0.0;
  // And no face the station hides from the star (D321): a face already turned from it keeps the darkness it has.
  if (starFacing > 0.0)
  {
    starFacing *= StarShadow(_vertex.world, face);
  }
  const float3 light = g_ambient.rgb + g_starColor.rgb * starFacing + g_fillColor.rgb * fill;
  float3 color = base * (light + LampLight(_vertex.world, normal, face));
  if (material == MATERIAL_LAMP)
  {
    color = lerp(color, lamp, g_lamp);
  }
  else if (material == MATERIAL_GLASS)
  {
    color = lerp(color, lamp * GLASS_GLOW_SHARE, g_lamp);
  }
  // Emission adds light to its own face by the lamps' share, and lights nothing else.
  if ((g_textureMaterials.y & bit) != 0)
  {
    color += g_emissionImage.Sample(g_emissionSampler, _vertex.uv).rgb * g_emission.rgb * g_lamp;
  }
  return float4(saturate(color), 1.0);
}
