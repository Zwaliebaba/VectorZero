// The glow's pass of the mesh pipeline (C-21, ADR-072): the parts of the glow material, after the solids. As
// MeshVS.hlsl, but it hands the pixel shader the point in the world as well, for the field's coordinates there, and in
// the part's own frame with the eye in that frame, for an exhaust's light (C-36).

cbuffer Scene : register(b0)
{
  float4 g_clipRows[4]; // the world to clip space
  float4 g_starToward;
  float4 g_starColor;
  float4 g_fillToward;
  float4 g_fillColor;
  float4 g_ambient;
  float4 g_materials[6];
  float4 g_eye; // the camera's place in the world
};

cbuffer Instance : register(b1)
{
  float4 g_worldRows[3]; // where the part stands
  float g_lamp;          // not read: the glow has no lamp
  float3 g_unused;
};

struct MeshInput
{
  float3 position : POSITION;
  float3 normal : NORMAL;
  uint material : MATERIAL;
};

struct GlowVertex
{
  float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
  float3 local : LOCAL;  // the point in the part's own frame
  float3 localEye : EYE; // the eye in the part's own frame: the same at every vertex
};

GlowVertex main(MeshInput _input)
{
  const float4 local = float4(_input.position, 1.0);
  const float4 world = float4(dot(g_worldRows[0], local), dot(g_worldRows[1], local), dot(g_worldRows[2], local), 1.0);

  GlowVertex vertex;
  vertex.position = float4(dot(g_clipRows[0], world), dot(g_clipRows[1], world), dot(g_clipRows[2], world), dot(g_clipRows[3], world));
  vertex.world = world.xyz;
  // The normal by the inverse transpose, as MeshVS.hlsl carries it: the shell is stretched along the spire.
  const float3 across = cross(g_worldRows[1].xyz, g_worldRows[2].xyz);
  const float3 upward = cross(g_worldRows[2].xyz, g_worldRows[0].xyz);
  const float3 toward = cross(g_worldRows[0].xyz, g_worldRows[1].xyz);
  vertex.normal = float3(dot(across, _input.normal), dot(upward, _input.normal), dot(toward, _input.normal));
  // The eye carried back by the inverse of the part's rows: their adjugate, the same cross products, over their
  // determinant.
  vertex.local = _input.position;
  const float3 fromOrigin = g_eye.xyz - float3(g_worldRows[0].w, g_worldRows[1].w, g_worldRows[2].w);
  vertex.localEye = mul(fromOrigin, float3x3(across, upward, toward)) / dot(g_worldRows[0].xyz, across);
  return vertex;
}
