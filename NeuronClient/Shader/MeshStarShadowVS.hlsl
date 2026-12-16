// The star's shadow map (D321, ADR-078's amendment): the solids as the star sees them, along its light, in one
// orthographic view over the station and the ships at it, in the station's own space. Depth alone: the view's depth is
// already linear from the face nearest the star, so no pixel shader writes it. A lamp's face casts here, unlike in a lamp
// light's map: against the star it is as solid as the hull it sits on. A glow is never drawn into it.

cbuffer Shadow : register(b0)
{
  float4 g_viewRows[4];  // the station's space to the star's view
  float4 g_worldRows[3]; // where the part stands
  float4 g_unused;       // the lamps' maps' light; not read
};

struct ShadowInput
{
  float3 position : POSITION;
  uint material : MATERIAL;
};

float4 main(ShadowInput _input) : SV_Position
{
  const float4 local = float4(_input.position, 1.0);
  const float4 world = float4(dot(g_worldRows[0], local), dot(g_worldRows[1], local), dot(g_worldRows[2], local), 1.0);
  return float4(dot(g_viewRows[0], world), dot(g_viewRows[1], world), dot(g_viewRows[2], world), dot(g_viewRows[3], world));
}
