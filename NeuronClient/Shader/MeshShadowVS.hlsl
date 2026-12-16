// A lamp light's shadow map (ADR-078): the solids as one light sees them, from one face of a point light or a spot's cone,
// into a slice of the shadow array. A lamp's own face is the cover its light shines through and casts no shadow: its
// triangles are put outside the view, where they are clipped.

cbuffer Shadow : register(b0)
{
  float4 g_viewRows[4];  // the world to the light's view
  float4 g_worldRows[3]; // where the part stands
  float4 g_light;        // the light's place; the fourth, its reach
};

struct ShadowInput
{
  float3 position : POSITION;
  uint material : MATERIAL;
};

struct ShadowVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
};

static const uint MATERIAL_LAMP = 3;

ShadowVertex main(ShadowInput _input)
{
  const float4 local = float4(_input.position, 1.0);
  const float4 world = float4(dot(g_worldRows[0], local), dot(g_worldRows[1], local), dot(g_worldRows[2], local), 1.0);
  ShadowVertex vertex;
  vertex.world = world.xyz;
  vertex.position = float4(dot(g_viewRows[0], world), dot(g_viewRows[1], world), dot(g_viewRows[2], world), dot(g_viewRows[3], world));
  if (_input.material == MATERIAL_LAMP)
  {
    vertex.position = float4(2.0, 0.0, 0.0, 1.0); // beyond the right edge, with its triangle's every corner
  }
  return vertex;
}
