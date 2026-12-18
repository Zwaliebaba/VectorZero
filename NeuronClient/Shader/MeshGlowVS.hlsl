// The glow's pass of the mesh pipeline (C-21, ADR-072): the parts of the glow material, after the solids. As
// MeshVS.hlsl, but it hands the pixel shader the point in the world as well, for the field's coordinates there, and the
// point in the part's own frame, for an engine's face and its plume (C-46).

cbuffer Scene : register(b0)
{
  float4 g_clipRows[4]; // the world to clip space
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
  float3 local : LOCAL;
};

GlowVertex main(MeshInput _input)
{
  const float4 local = float4(_input.position, 1.0);
  const float4 world = float4(dot(g_worldRows[0], local), dot(g_worldRows[1], local), dot(g_worldRows[2], local), 1.0);

  GlowVertex vertex;
  vertex.position = float4(dot(g_clipRows[0], world), dot(g_clipRows[1], world), dot(g_clipRows[2], world), dot(g_clipRows[3], world));
  vertex.world = world.xyz;
  vertex.local = _input.position;
  // The normal by the inverse transpose, as MeshVS.hlsl carries it: the shell is stretched along the spire.
  const float3 across = cross(g_worldRows[1].xyz, g_worldRows[2].xyz);
  const float3 upward = cross(g_worldRows[2].xyz, g_worldRows[0].xyz);
  const float3 toward = cross(g_worldRows[0].xyz, g_worldRows[1].xyz);
  vertex.normal = float3(dot(across, _input.normal), dot(upward, _input.normal), dot(toward, _input.normal));
  return vertex;
}
