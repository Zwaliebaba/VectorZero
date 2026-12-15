// The mesh pipeline's light (ADR-072): one directional light, the star; a dim fill from the body below; a little
// that reaches every face; and lamps that glow by the part's own factor. A material is a flat colour, one of six.

cbuffer Scene : register(b0)
{
  float4 g_clipRows[4];  // the world to clip space
  float4 g_starToward;   // a unit vector in the world, toward the star
  float4 g_starColor;
  float4 g_fillToward;   // toward the body below
  float4 g_fillColor;
  float4 g_ambient;
  float4 g_materials[6]; // hull, panel, glass, lamp, truss, accent
};

cbuffer Instance : register(b1)
{
  float4 g_worldRows[3]; // where the part stands
  float g_lamp;          // how far its lamps are lit, 0 to 1
  float3 g_unused;
};

struct MeshVertex
{
  float4 position : SV_Position;
  float3 normal : NORMAL;
  nointerpolation uint material : MATERIAL;
};

static const uint MATERIAL_GLASS = 2;
static const uint MATERIAL_LAMP = 3;
static const uint MATERIAL_LAST = 5;

// A lit lamp is its own colour whatever falls on it. A lit window shows a share of the lamps' colour, and every other
// face of a lit part takes a little of it, so that a deck that is lit reads as lit from any side.
static const float GLASS_GLOW_SHARE = 0.55;
static const float LAMP_SPILL_SHARE = 0.10;

float4 main(MeshVertex _vertex) : SV_Target
{
  const float3 normal = normalize(_vertex.normal);
  const uint material = min(_vertex.material, MATERIAL_LAST);
  const float3 base = g_materials[material].rgb;
  const float3 lamp = g_materials[MATERIAL_LAMP].rgb;

  const float3 light = g_ambient.rgb + g_starColor.rgb * saturate(dot(normal, g_starToward.xyz)) +
                       g_fillColor.rgb * saturate(dot(normal, g_fillToward.xyz));
  float3 color = base * (light + lamp * (LAMP_SPILL_SHARE * g_lamp));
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
