// The mesh pipeline (ADR-072): solids from the baked table, as indexed triangles with a depth buffer. A vertex is
// the table's own record of 28 bytes: a position in metres in its part's space, a unit normal, and a material.
// Transforms are rows: a point is turned by each row's dot product with (x, y, z, 1) (MeshView.h).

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

struct MeshInput
{
  float3 position : POSITION;
  float3 normal : NORMAL;
  uint material : MATERIAL;
};

struct MeshVertex
{
  float4 position : SV_Position;
  float3 normal : NORMAL;
  nointerpolation uint material : MATERIAL;
};

MeshVertex main(MeshInput _input)
{
  const float4 local = float4(_input.position, 1.0);
  const float4 world = float4(dot(g_worldRows[0], local), dot(g_worldRows[1], local), dot(g_worldRows[2], local), 1.0);

  MeshVertex vertex;
  vertex.position = float4(dot(g_clipRows[0], world), dot(g_clipRows[1], world), dot(g_clipRows[2], world), dot(g_clipRows[3], world));
  // A part is moved and turned, never sheared, so its rows turn a normal as they turn a point.
  vertex.normal = float3(dot(g_worldRows[0].xyz, _input.normal), dot(g_worldRows[1].xyz, _input.normal),
                         dot(g_worldRows[2].xyz, _input.normal));
  vertex.material = _input.material;
  return vertex;
}
