// A lamp light's shadow map (ADR-078): each texel holds the distance from the light to the nearest solid it sees there,
// over the light's reach, so that the 16 bits a texel has measure the same at every distance and every face of a point
// light measures alike. MeshPS.hlsl compares a point's own distance, the same way, with it.

cbuffer Shadow : register(b0)
{
  float4 g_viewRows[4];  // the world to the light's view
  float4 g_worldRows[3]; // where the part stands
  float4 g_light;        // the light's place; the fourth, its reach
};

struct ShadowVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
};

float main(ShadowVertex _vertex) : SV_Depth
{
  return saturate(length(_vertex.world - g_light.xyz) / g_light.w);
}
