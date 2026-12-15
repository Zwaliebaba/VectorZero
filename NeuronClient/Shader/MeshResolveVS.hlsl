// The mesh pass's resolve (ADR-072): one triangle that covers the view, with no vertex buffer.

float4 main(uint _vertexId : SV_VertexID) : SV_Position
{
  const float2 corner = float2((_vertexId << 1) & 2, _vertexId & 2);
  return float4(corner * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}
