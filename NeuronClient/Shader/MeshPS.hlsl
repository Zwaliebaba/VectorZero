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
  float4 g_starToward;   // a unit vector in the world, toward the star; the fourth, above 0 for the lit rooms
  float4 g_starColor;
  float4 g_fillToward;   // straight down, toward the body's centre; the fourth, the fill's linear term
  float4 g_fillColor;    // the fill on a face looking straight down; the fourth, its square term
  float4 g_ambient;      // what reaches every face; the fourth, above 0 for the wear
  float4 g_materials[6]; // hull, panel, glass, lamp, truss, accent
  float4 g_eye;          // camera position, as in MeshGlowPS
};

cbuffer Instance : register(b1)
{
  float4 g_worldRows[3]; // where the part stands
  float g_lamp;          // how far its lamps are lit, 0 to 1
  uint g_part;           // which part: its looks in g_partLooks
  uint g_lightFirst;     // its lights: the first of them in g_lightIndices
  uint g_lightCount;     // the low 16 bits: how many, at most MESH_LIGHTS_PER_PART
};

// How a part's materials look (ADR-079), each its own: its emission's factor times its strength, the fourth its normal
// map's scale; and which of the part's eighteen images it has, bit 3 x material + slot, base colour, emission and normal
// map in turn. A part without images has no bit set. Each image's wraps, a code of 3 x u's + v's (Repeat 0, Clamp 1,
// Mirror 2), four bits an image: image i in wraps[i / 8], from bit 4 x (i % 8). Above the images' eighteen bits, LOOK_PLATED
// and LOOK_WINDOWS: what the part's plain walls take of the station's plating (D457).
struct PartLook
{
  float4 emission[6];
  uint images;
  uint3 wraps;
};
StructuredBuffer<PartLook> g_partLooks : register(t0, space2);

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
// A part's images, three a material: base colour and emission are sRGB, read as light; the normal map is linear, glTF's
// tangent space with +Y green. Each is read through the static sampler of its wraps, one for each of the nine pairs along
// u and v, at 3 x u's + v's, trilinear and anisotropic whatever the file says. With g_shadowSampler that is ten samplers:
// resource binding tier 1 allows 16 a stage, and NeuronClient/MeshPipeline.cpp asserts it. They are nine names, not an
// array: an array must lie in one table's range, and static samplers are none.
Texture2D<float4> g_images[18] : register(t0, space1);
SamplerState g_repeatRepeat : register(s0, space1);
SamplerState g_repeatClamp : register(s1, space1);
SamplerState g_repeatMirror : register(s2, space1);
SamplerState g_clampRepeat : register(s3, space1);
SamplerState g_clampClamp : register(s4, space1);
SamplerState g_clampMirror : register(s5, space1);
SamplerState g_mirrorRepeat : register(s6, space1);
SamplerState g_mirrorClamp : register(s7, space1);
SamplerState g_mirrorMirror : register(s8, space1);
// The station's plating (D457), which the plain walls of its parts repeat: what multiplies their colour, sRGB, its alpha
// where a window lets the light out; and their normals, red along the image and green down it.
Texture2D<float4> g_platingColor : register(t0, space3);
Texture2D<float4> g_platingRelief : register(t1, space3);
static const uint LOOK_PLATED = 1u << 18;
static const uint LOOK_WINDOWS = 1u << 19;
static const uint SLOT_BASE_COLOR = 0;
static const uint SLOT_EMISSION = 1;
static const uint SLOT_NORMAL = 2;

// The part's image _image, at _uv, wrapped as _look says. Its index is the triangle's material's, which may differ from
// one triangle to the next within a quad, so it is read with the gradients main took before any branch.
float3 PartImage(PartLook _look, uint _image, float2 _uv, float2 _uvDx, float2 _uvDy)
{
  const uint wrap = (_look.wraps[_image / 8] >> ((_image % 8) * 4)) & 0xF;
  Texture2D<float4> image = g_images[NonUniformResourceIndex(_image)];
  float4 read;
  [branch] switch (wrap)
  {
  case 1:
    read = image.SampleGrad(g_repeatClamp, _uv, _uvDx, _uvDy);
    break;
  case 2:
    read = image.SampleGrad(g_repeatMirror, _uv, _uvDx, _uvDy);
    break;
  case 3:
    read = image.SampleGrad(g_clampRepeat, _uv, _uvDx, _uvDy);
    break;
  case 4:
    read = image.SampleGrad(g_clampClamp, _uv, _uvDx, _uvDy);
    break;
  case 5:
    read = image.SampleGrad(g_clampMirror, _uv, _uvDx, _uvDy);
    break;
  case 6:
    read = image.SampleGrad(g_mirrorRepeat, _uv, _uvDx, _uvDy);
    break;
  case 7:
    read = image.SampleGrad(g_mirrorClamp, _uv, _uvDx, _uvDy);
    break;
  case 8:
    read = image.SampleGrad(g_mirrorMirror, _uv, _uvDx, _uvDy);
    break;
  default:
    read = image.SampleGrad(g_repeatRepeat, _uv, _uvDx, _uvDy);
    break;
  }
  return read.rgb;
}

struct MeshVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
  nointerpolation uint material : MATERIAL;
  float2 uv : TEXCOORD;
  float4 tangent : TANGENT;
  float3 local : LOCAL;             // the point in the part's own frame
  float3 localNormal : LOCALNORMAL; // and the normal there
};

static const uint MATERIAL_HULL = 0;
static const uint MATERIAL_PANEL = 1;
static const uint MATERIAL_GLASS = 2;
static const uint MATERIAL_LAMP = 3;
static const uint MATERIAL_TRUSS = 4;
static const uint MATERIAL_LAST = 5;
static const uint MESH_INSTANCE_HIGHLIGHTS = 8;

// A lit lamp is its own colour whatever falls on it, and a lit window shows a share of the lamps' colour. The light they
// give round them is the lamps' lights' (ADR-078), which took the place of a share of the lamps' colour on every lit face.
// A lamp that is off is a dark lens: under the light that falls on it, its face is the panel's colour, and its own by its
// lamps' share (ADR-072).
static const float GLASS_GLOW_SHARE = 0.55;

// The lit rooms (ADR-072, amended 18 December 2026), where the scene asks for them: lit glass and a part's emission show
// three times their light, and so does a lamp's face once its lamps are fully lit, by the square of their share, so that
// a recovering lamp stays as far under a lit one as it was. Nothing sunlit reaches SHOULDER, and what the levels add is
// bent under the screen's white from there, on the pixel's largest channel with the other two scaled with it: an amber
// stays amber, where a clip would turn it white.
static const float LIT_GLASS_LEVEL = 3.0;
static const float EMISSION_LEVEL = 3.0;
static const float LAMP_FACE_LEVEL = 3.0;
static const float SHOULDER = 0.6;

// NeuronClient/MeshLights.h: the most lights a part is lit by, a light with no map, a spot, and the maps' size.
static const uint MESH_LIGHTS_PER_PART = 64;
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

// A bounded reflection lobe. A broad, low peak for paint, a tighter one for glass and bare metal.
// Its strength follows the light's existing visibility and incidence, including shadow maps. Dark
// heat protection reflects less than exposed metal. The matte panel lining catches a broad warm return.
struct Finish
{
  float3 reflection;
  float focus;
  float peak;
};

Finish SurfaceFinish(uint _material, float3 _base, float3 _world, float3 _normal)
{
  Finish result = (Finish)0;
  if (((g_lightCount >> 16) & MESH_INSTANCE_HIGHLIGHTS) != 0 && _material != MATERIAL_LAMP)
  {
    const float3 eye = g_eye.xyz - _world;
    const float3 view = eye * rsqrt(max(dot(eye, eye), 1.0e-8));
    result.reflection = reflect(-view, _normal);
    const float grazing = 1.0 - saturate(dot(view, _normal));
    result.focus = 3.5;
    result.peak = 0.135;
    if (_material == MATERIAL_TRUSS)
    {
      result.focus = 12.0;
      result.peak = 0.68 * saturate(4.0 * _base.g);
    }
    else if (_material == MATERIAL_PANEL)
    {
      result.focus = 2.0;
      result.peak = 0.065;
    }
    else if (_material == MATERIAL_GLASS)
    {
      result.focus = 22.0;
      result.peak = 0.38;
    }
    result.peak *= 1.0 + 0.8 * grazing * grazing;
  }
  return result;
}

float Highlight(Finish _finish, float3 _toward)
{
  const float width = 1.0 + _finish.focus * (1.0 - saturate(dot(_finish.reflection, _toward)));
  return _finish.peak / (width * width);
}

// The lamps' lights on a face at _world with _normal, which a normal map may have turned from the face's own, _face:
// each by the inverse square, faded to nothing at its reach, by its cone, by the angle it meets _normal at, and by its
// map, which is looked up from the face's own. A light behind the face gives nothing, whatever the normal map says.
float3 LampLight(float3 _world, float3 _normal, float3 _face, Finish _finish, out float3 _reflected)
{
  float3 sum = float3(0.0, 0.0, 0.0);
  _reflected = sum;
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
    const float3 incident = light.color * (strength * Shadow(light, _world, _face));
    sum += incident;
    if (_finish.peak > 0.0)
    {
      _reflected += incident * Highlight(_finish, unit);
    }
  }
  return sum;
}

// _face turned by the normal map's texel _texel, in glTF's tangent space, along _tangent: its scale stretches the tilt.
float3 MappedNormal(float3 _face, float4 _tangent, float3 _texel, float _scale)
{
  float3 tilt = _texel * 2.0 - 1.0;
  tilt.xy *= _scale;
  const float3 along = normalize(_tangent.xyz - _face * dot(_face, _tangent.xyz));
  const float3 up = cross(_face, along) * (_tangent.w < 0.0 ? -1.0 : 1.0);
  return normalize(along * tilt.x + up * tilt.y + _face * tilt.z);
}

// The plating (D365): hull and panel faces that lie on the sheet's plain tile, which is one flat colour, are drawn as
// plates PLATE_METERS in a brick course, in the part's own frame, across the two axes the face's normal looks least
// along. A groove GROOVE_METERS wide between plates darkens by GROOVE_DARK, and each plate's value is within PLATE_TONE
// of the face's by a hash of its column, course and side, one in PLATE_DARK_ONE_IN darker by PLATE_DARK. Both are
// filtered over what the pixel covers of the part, so a groove narrower than a pixel is a share of it and never a broken
// line, and both fade out with that cover: the grooves between GROOVE_FADE's two widths, the values between PLATE_FADE's.
static const float2 PLATE_METERS = float2(2.4, 1.2);
static const float GROOVE_METERS = 0.03;
static const float GROOVE_DARK = 0.47;
static const float PLATE_TONE = 0.09;
static const float PLATE_DARK = 0.12;
static const float PLATE_DARK_ONE_IN = 12.0;
static const float2 GROOVE_FADE = float2(0.10, 0.35);
static const float2 PLATE_FADE = float2(0.35, 0.9);
static const float PLAIN_TILE = 0.25; // the sheet is four tiles a side, and the plain one is its first

// MeshGlowPS.hlsl's hash: 0 to 1 from three integers.
float PlateHash(uint3 _cell)
{
  uint3 v = _cell * 1664525u + 1013904223u;
  v.x += v.y * v.z;
  v.y += v.z * v.x;
  v.z += v.x * v.y;
  v ^= v >> 16u;
  v.x += v.y * v.z;
  v.y += v.z * v.x;
  v.z += v.x * v.y;
  return float(v.x & 0xFFFFFFu) / 16777216.0;
}

// The share of a pixel _cover wide that lies in the groove at the nearer edge of a plate _size across, _fromMiddle from
// the plate's middle: half the groove is this plate's and half its neighbour's.
float GrooveShare(float _fromMiddle, float _size, float _cover)
{
  const float halfGroove = 0.5 * GROOVE_METERS;
  const float toEdge = 0.5 * _size - abs(_fromMiddle);
  const float low = toEdge - 0.5 * _cover;
  const float high = toEdge + 0.5 * _cover;
  const float ours = max(min(high, halfGroove) - max(low, 0.0), 0.0);
  const float theirs = max(min(high, 0.0) - max(low, -halfGroove), 0.0);
  return (ours + theirs) / _cover;
}

// What the plating multiplies a face's colour by at _local, a point of the part, on a face whose normal there is
// _localNormal, where a pixel covers _cover of the part along each axis. _toEdge is how far the plate's edge is, and _age
// the plate's own, -1 to 1, for the wear.
float Plating(float3 _local, float3 _localNormal, float3 _cover, out float _toEdge, out float _age)
{
  const float3 size = abs(_localNormal);
  float2 at;
  float2 cover;
  uint side;
  if (size.x >= size.y && size.x >= size.z)
  {
    at = _local.yz;
    cover = _cover.yz;
    side = _localNormal.x < 0.0 ? 3u : 0u;
  }
  else if (size.y >= size.z)
  {
    at = _local.zx;
    cover = _cover.zx;
    side = _localNormal.y < 0.0 ? 4u : 1u;
  }
  else
  {
    at = _local.xy;
    cover = _cover.xy;
    side = _localNormal.z < 0.0 ? 5u : 2u;
  }
  cover = max(cover, 1.0e-6);
  const float course = floor(at.y / PLATE_METERS.y);
  const float shifted = at.x + 0.5 * PLATE_METERS.x * (course - 2.0 * floor(0.5 * course));
  const float column = floor(shifted / PLATE_METERS.x);
  const float inAcross = GrooveShare(shifted - (column + 0.5) * PLATE_METERS.x, PLATE_METERS.x, cover.x);
  const float inAlong = GrooveShare(at.y - (course + 0.5) * PLATE_METERS.y, PLATE_METERS.y, cover.y);
  const float foot = max(cover.x, cover.y);
  const float grooves = 1.0 - smoothstep(GROOVE_FADE.x, GROOVE_FADE.y, foot);
  const float plates = 1.0 - smoothstep(PLATE_FADE.x, PLATE_FADE.y, foot);
  const uint3 cell = uint3(uint(int(column)), uint(int(course)), side);
  float tone = PLATE_TONE * (2.0 * PlateHash(cell) - 1.0);
  if (PlateHash(cell + uint3(0u, 0u, 101u)) < 1.0 / PLATE_DARK_ONE_IN)
  {
    tone -= PLATE_DARK;
  }
  _toEdge = min(0.5 * PLATE_METERS.x - abs(shifted - (column + 0.5) * PLATE_METERS.x),
                0.5 * PLATE_METERS.y - abs(at.y - (course + 0.5) * PLATE_METERS.y));
  _age = (2.0 * PlateHash(cell + uint3(0u, 0u, 211u)) - 1.0) * plates;
  return (1.0 + tone * plates) * (1.0 - GROOVE_DARK * (1.0 - (1.0 - inAcross) * (1.0 - inAlong)) * grooves);
}

// The wear (D458), where the scene asks for it: on hull and panel faces with an image, grime in patches of three sizes, dirt
// gathered at the plates' seams, paint chipped to metal at their edges, and a gloss that is each plate's own. It is all in
// the part's own frame, reads no texture, and each size fades out before a pixel covers it. The radiators' slats, the
// sheet's tile below the plain one, stay clean. Tools/ScreenPreview/Render.py mirrors it.
static const float3 WEAR_PATCH_METERS = float3(7.0, 2.3, 0.7);
static const float3 WEAR_GRIME = float3(0.40, 0.35, 0.29); // what grime at its thickest leaves of a colour
static const float WEAR_BLEACH = 0.16;
static const float WEAR_SEAM_METERS = 0.30;
static const float WEAR_CHIP_METERS = 0.09;
static const float WEAR_CLEAN_SHARE = 0.15;
static const float WEAR_WIDE_METERS = 16.0;
static const float2 WEAR_FAR = float2(0.10, 0.25); // the metres a pixel covers between which the far wear comes in

// Smooth noise over a lattice of 1, -1 to 1.
float WearNoise(float3 _at, uint _seed)
{
  const float3 low = floor(_at);
  float3 share = _at - low;
  share = share * share * (3.0 - 2.0 * share);
  const uint3 cell = uint3(int3(low)) + uint3(0u, 0u, _seed);
  float4 near;
  float4 far;
  [unroll] for (uint index = 0; index < 4; ++index)
  {
    const uint3 corner = cell + uint3(index & 1u, index >> 1u, 0u);
    near[index] = PlateHash(corner);
    far[index] = PlateHash(corner + uint3(0u, 0u, 1u));
  }
  const float4 plane = lerp(near, far, share.z);
  const float2 row = lerp(plane.xz, plane.yw, share.x);
  return 2.0 * lerp(row.x, row.y, share.y) - 1.0;
}

struct Worn
{
  float3 base;
  float focus; // what the finish's focus and peak are multiplied by
  float peak;
};

Worn Wear(float3 _base, float3 _local, float3 _cover, float _toEdge, float _age, bool _plain, bool _clean)
{
  const float foot = max(_cover.x, max(_cover.y, _cover.z));
  float3 grain = float3(0.0, 0.0, 0.0);
  [unroll] for (uint size = 0; size < 3; ++size)
  {
    const float fade = 1.0 - smoothstep(0.35 * WEAR_PATCH_METERS[size], 0.9 * WEAR_PATCH_METERS[size], foot);
    [branch] if (fade > 0.0)
    {
      grain[size] = fade * WearNoise(_local / WEAR_PATCH_METERS[size], 1000u * (1u + size) + 320u);
    }
  }
  // From far, where the plates and the small patches are too fine to read, the wear is larger and deeper.
  const float far = smoothstep(WEAR_FAR.x, WEAR_FAR.y, foot);
  float patch = grain.x + 0.6 * grain.y + 0.35 * grain.z + 0.55 * _age;
  [branch] if (far > 0.0)
  {
    patch += 0.9 * far * WearNoise(_local / WEAR_WIDE_METERS, 6000u);
  }
  float grime = (0.70 + 0.25 * far) * smoothstep(-0.25, 0.85 - 0.40 * far, patch);
  if (_plain)
  {
    const float seam = (1.0 - smoothstep(0.0, WEAR_SEAM_METERS, _toEdge)) * (1.0 - smoothstep(0.15, 0.5, foot));
    grime += 0.45 * seam * smoothstep(-0.6, 0.3, grain.x + grain.y + grain.z);
  }
  grime = min(grime, 0.95) * (_clean ? WEAR_CLEAN_SHARE : 1.0);
  const float bleach = _clean ? 0.0 : WEAR_BLEACH * (1.0 + far) * smoothstep(0.1, 0.8, -patch);
  Worn result;
  result.base = _base * (1.0 + bleach) * (1.0 - grime * (1.0 - WEAR_GRIME));
  float chip = 0.0;
  const float close = 1.0 - smoothstep(0.04, 0.12, foot);
  [branch] if (close > 0.0 && !_clean)
  {
    const float speck = 0.8 * WearNoise(_local / 0.22, 4000u) + 0.5 * WearNoise(_local / 0.07, 5000u);
    const float edge = _plain ? 1.0 - smoothstep(0.0, WEAR_CHIP_METERS, _toEdge) : 0.0;
    chip = close * smoothstep(0.0, 0.25, speck + 0.75 * edge - 0.85 + 0.5 * grain.y);
  }
  result.base = lerp(result.base, 1.15 * g_materials[MATERIAL_TRUSS].rgb, 0.85 * chip);
  const float gloss = -0.6 * _age - 0.8 * (grain.x + 0.5 * grain.y);
  result.peak = clamp(1.0 + gloss, 0.2, 2.4) * (1.0 - 0.7 * grime) + 2.0 * chip;
  result.focus = clamp(1.0 + 1.6 * max(gloss, 0.0), 1.0, 3.0) + 2.0 * chip;
  return result;
}

// The plating's image repeats every PLATING_METERS over a wall, thirty-two courses of Plating's plates: across the two axes
// of the part its normal looks least along, upright on the walls that stand (D457).
static const float PLATING_METERS = 38.4;

// Whether _uv is on one of the sheet's wall tiles, the jackets and the lined plate, which cover most of the hull: they take
// the plating's colour over their own seams, and neither its relief nor its windows.
bool WallTile(float2 _uv)
{
  const float2 tile = floor(_uv / PLAIN_TILE);
  return (tile.y == 3.0 && tile.x >= 0.0 && tile.x < 3.0) || (tile.y == 0.0 && tile.x == 1.0);
}

// Which of the part's axes the image runs along, on a face whose normal there is _localNormal: _along to its right, _down
// down it.
void PlatingAxes(float3 _localNormal, out float3 _along, out float3 _down)
{
  const float3 size = abs(_localNormal);
  const bool x = size.x >= size.y && size.x >= size.z;
  const bool y = !x && size.y >= size.z;
  _along = x ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0);
  _down = y ? float3(0.0, 0.0, 1.0) : float3(0.0, -1.0, 0.0);
}

// _light with its largest channel bent under the screen's white above SHOULDER, and its hue kept.
float3 Shouldered(float3 _light)
{
  const float most = max(max(_light.r, max(_light.g, _light.b)), SHOULDER);
  const float bent = SHOULDER + (1.0 - SHOULDER) * (1.0 - exp((SHOULDER - most) / (1.0 - SHOULDER)));
  return _light * (bent / most);
}

float4 main(MeshVertex _vertex) : SV_Target
{
  const float3 face = normalize(_vertex.normal);
  const uint material = min(_vertex.material, MATERIAL_LAST);
  // The UVs' gradients, taken while every pixel of the quad is here: the branches below are not uniform across it.
  const float2 uvDx = ddx(_vertex.uv);
  const float2 uvDy = ddy(_vertex.uv);
  // And what the pixel covers of the part, along each of its axes, for the plating.
  const float3 localDx = ddx(_vertex.local);
  const float3 localDy = ddy(_vertex.local);
  const float3 cover = abs(localDx) + abs(localDy);
  // The face's material's own images, each read only where it has one: a part without images draws as it did before them.
  const PartLook look = g_partLooks[g_part];
  const uint first = material * 3;
  float3 base = g_materials[material].rgb;
  Worn worn;
  worn.base = base;
  worn.focus = 1.0;
  worn.peak = 1.0;
  if (material == MATERIAL_LAMP)
  {
    base = lerp(g_materials[MATERIAL_PANEL].rgb, base, g_lamp);
  }
  bool plated = false; // it takes the plating's colour
  bool bare = false;   // and its relief and its windows as well
  bool wears = false;
  bool onPlates = false; // on the sheet's plain tile, where Plating's plates are
  bool clean = false;
  float toEdge = 0.0;
  float age = 0.0;
  if ((look.images & (1u << (first + SLOT_BASE_COLOR))) != 0)
  {
    base *= PartImage(look, first + SLOT_BASE_COLOR, _vertex.uv, uvDx, uvDy);
    [branch] if (material <= MATERIAL_PANEL)
    {
      const bool column = _vertex.uv.x >= 0.0 && _vertex.uv.x < PLAIN_TILE;
      const bool plain = column && _vertex.uv.y >= 0.0 && _vertex.uv.y < PLAIN_TILE;
      const bool walls = (look.images & LOOK_PLATED) != 0;
      wears = g_ambient.w > 0.0;
      clean = column && _vertex.uv.y >= PLAIN_TILE && _vertex.uv.y < 2.0 * PLAIN_TILE;
      bare = plain && walls;
      plated = bare || (walls && material == MATERIAL_HULL && WallTile(_vertex.uv));
      onPlates = plain;
      if (plain)
      {
        base *= Plating(_vertex.local, _vertex.localNormal, cover, toEdge, age);
      }
    }
  }
  float3 normal = face;
  if ((look.images & (1u << (first + SLOT_NORMAL))) != 0 && _vertex.tangent.w != 0.0)
  {
    normal = MappedNormal(face, _vertex.tangent, PartImage(look, first + SLOT_NORMAL, _vertex.uv, uvDx, uvDy), look.emission[material].w);
  }
  const float3 lamp = g_materials[MATERIAL_LAMP].rgb;
  float window = 0.0;
  [branch] if (plated)
  {
    float3 along;
    float3 down;
    PlatingAxes(_vertex.localNormal, along, down);
    const float2 at = float2(dot(_vertex.local, along), dot(_vertex.local, down)) / PLATING_METERS;
    const float2 atDx = float2(dot(localDx, along), dot(localDx, down)) / PLATING_METERS;
    const float2 atDy = float2(dot(localDy, along), dot(localDy, down)) / PLATING_METERS;
    const float4 plate = g_platingColor.SampleGrad(g_repeatRepeat, at, atDx, atDy);
    base *= plate.rgb;
    [branch] if (bare)
    {
      const float3 lean = g_platingRelief.SampleGrad(g_repeatRepeat, at, atDx, atDy).rgb * 2.0 - 1.0;
      window = (look.images & LOOK_WINDOWS) != 0 ? plate.a : 0.0;
      // The image's two ways in the world, laid on the face.
      float3 alongWorld = float3(dot(g_worldRows[0].xyz, along), dot(g_worldRows[1].xyz, along), dot(g_worldRows[2].xyz, along));
      float3 downWorld = float3(dot(g_worldRows[0].xyz, down), dot(g_worldRows[1].xyz, down), dot(g_worldRows[2].xyz, down));
      alongWorld = normalize(alongWorld - face * dot(face, alongWorld));
      downWorld = normalize(downWorld - face * dot(face, downWorld));
      normal = normalize(normal * lean.z + alongWorld * lean.x + downWorld * lean.y);
    }
  }
  // The wear lies over both platings, so that chipped metal is bare of their colours too.
  [branch] if (wears)
  {
    worn = Wear(base, _vertex.local, cover, toEdge, age, onPlates, clean);
    base = worn.base;
  }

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
  Finish finish = SurfaceFinish(material, base, _vertex.world, normal);
  finish.focus *= worn.focus;
  finish.peak *= worn.peak;
  float3 reflected;
  const float3 lamps = LampLight(_vertex.world, normal, face, finish, reflected);
  float3 color = base * (light + lamps);
  if (finish.peak > 0.0)
  {
    // The planet subtends a wide cone. Soften its reflection across the limb.
    const float ground = smoothstep(-0.3, 0.8, dot(finish.reflection, g_fillToward.xyz));
    color += reflected + g_starColor.rgb * (starFacing * Highlight(finish, g_starToward.xyz));
    color += g_fillColor.rgb * (fill * ground * finish.peak);
  }
  // A broad reflection of the ice on coated metal and dark glass, strongest at grazing angles.
  // Only the ground contributes to it, so unpowered windows stay dark away from the planet.
  if (material <= MATERIAL_GLASS && (look.images & (1u << (first + SLOT_BASE_COLOR))) != 0)
  {
    // Perspective clip w is distance along the camera axis. Use that axis across the face.
    const float edge = 1.0 - saturate(dot(normal, -g_clipRows[3].xyz));
    const float sheen = material == MATERIAL_GLASS ? 0.10 : 0.055;
    color += g_fillColor.rgb * fill * sheen * (1.0 + 3.0 * edge * edge);
  }
  const bool litRooms = g_starToward.w > 0.0;
  if (material == MATERIAL_LAMP)
  {
    color = lerp(color, lamp * (litRooms ? lerp(1.0, LAMP_FACE_LEVEL, g_lamp * g_lamp) : 1.0), g_lamp);
  }
  else if (material == MATERIAL_GLASS)
  {
    color = lerp(color, lamp * (GLASS_GLOW_SHARE * (litRooms ? LIT_GLASS_LEVEL : 1.0)), g_lamp);
  }
  // Emission adds light to its own face by the lamps' share, and lights nothing else.
  if ((look.images & (1u << (first + SLOT_EMISSION))) != 0)
  {
    color += PartImage(look, first + SLOT_EMISSION, _vertex.uv, uvDx, uvDy) * look.emission[material].rgb *
             (g_lamp * (litRooms ? EMISSION_LEVEL : 1.0));
  }
  // The plating's windows are lit as a part's emission is, in the lamps' own colour.
  color += lamp * (window * g_lamp * (litRooms ? EMISSION_LEVEL : 1.0));
  return float4(saturate(litRooms ? Shouldered(color) : color), 1.0);
}
