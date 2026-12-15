// The mesh pipeline's light (ADR-072): one directional light, the star; the fill of the ground below, which fills a cone
// of the sky round straight down; a little that reaches every face; and lamps that glow by the part's own factor. A
// material is a flat colour, one of six. Every colour and light the scene gives is light, not a display value: the game
// decodes what it authored as the screen shows it, and the pass draws through the back buffer's sRGB view, which encodes
// it (C-25, ADR-072).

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

  // The ground's fill on a face whose normal makes cosine c with straight down, as a share of a face looking down's:
  // 1 - b - k + b c + k c^2, a fit to the integral over the cone the ground fills (ADR-072).
  const float down = dot(normal, g_fillToward.xyz);
  const float fillLinear = g_fillToward.w;
  const float fillSquare = g_fillColor.w;
  const float fill = saturate(1.0 - fillLinear - fillSquare + fillLinear * down + fillSquare * down * down);
  const float3 light = g_ambient.rgb + g_starColor.rgb * saturate(dot(normal, g_starToward.xyz)) + g_fillColor.rgb * fill;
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
