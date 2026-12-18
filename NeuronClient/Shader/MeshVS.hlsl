// The mesh pipeline (ADR-072): solids from the baked table, as indexed triangles with a depth buffer. A vertex is
// the table's own record of 52 bytes: a position in metres in its part's space, a unit normal, a material, its place on
// the part's images and the tangent its normal map is read along (ADR-079).
// Transforms are rows: a point is turned by each row's dot product with (x, y, z, 1) (MeshView.h). The pixel shader is
// handed the point in the world too, for the lamps' lights and their shadows (ADR-078).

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
  uint g_part;           // not read
  uint g_lightFirst;     // its lights, in the pass's light indices (MeshPS.hlsl)
  uint g_lightCount;     // the low 16 bits: how many
};

struct MeshInput
{
  float3 position : POSITION;
  float3 normal : NORMAL;
  uint material : MATERIAL;
  float2 uv : TEXCOORD;
  float4 tangent : TANGENT; // the fourth, the bitangent's sign; 0 where the part has no normal map
};

struct MeshVertex
{
  // Precise: with the depth drawn first (ADR-072) this shader runs in two pipelines, one with no pixel shader, and the
  // lit one draws only where its depth is the first's, so the two must compute one position the same way.
  precise float4 position : SV_Position;
  float3 world : WORLD;
  float3 normal : NORMAL;
  nointerpolation uint material : MATERIAL;
  float2 uv : TEXCOORD;
  float4 tangent : TANGENT;
  float3 local : LOCAL;             // the point in the part's own frame, for the plating (MeshPS.hlsl)
  float3 localNormal : LOCALNORMAL; // and the normal there
};

MeshVertex main(MeshInput _input)
{
  const float4 local = float4(_input.position, 1.0);
  const float4 world = float4(dot(g_worldRows[0], local), dot(g_worldRows[1], local), dot(g_worldRows[2], local), 1.0);

  MeshVertex vertex;
  vertex.position = float4(dot(g_clipRows[0], world), dot(g_clipRows[1], world), dot(g_clipRows[2], world), dot(g_clipRows[3], world));
  vertex.world = world.xyz;
  // A normal is carried by the inverse transpose of the rows that carry a point, since a part may be stretched
  // along one axis (the build frame, the Shield). The cross products of the rows, two by two, are that matrix times
  // the rows' determinant, which is positive for a part that is not mirrored; the pixel shader makes it unit again.
  const float3 across = cross(g_worldRows[1].xyz, g_worldRows[2].xyz);
  const float3 upward = cross(g_worldRows[2].xyz, g_worldRows[0].xyz);
  const float3 toward = cross(g_worldRows[0].xyz, g_worldRows[1].xyz);
  vertex.normal = float3(dot(across, _input.normal), dot(upward, _input.normal), dot(toward, _input.normal));
  vertex.material = _input.material;
  vertex.uv = _input.uv;
  // A tangent lies along the surface, so it is carried as a point's direction is, by the rows alone; a mirror turns
  // the bitangent's side with it.
  const float3 tangent = float3(dot(g_worldRows[0].xyz, _input.tangent.xyz), dot(g_worldRows[1].xyz, _input.tangent.xyz),
                                dot(g_worldRows[2].xyz, _input.tangent.xyz));
  const float mirror = dot(g_worldRows[0].xyz, across) < 0.0 ? -1.0 : 1.0;
  vertex.tangent = float4(tangent, _input.tangent.w * mirror);
  vertex.local = _input.position;
  vertex.localNormal = _input.normal;
  return vertex;
}
