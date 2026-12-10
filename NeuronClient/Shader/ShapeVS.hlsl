// The shapes pipeline (MvpPlan 3.9): one quad per ShapeInstance, drawn as a four-vertex strip with
// no vertex buffer. The quad covers the shape and one pixel more, for the smoothed edge, and is
// clamped to the viewport so that a huge shape costs no more than the screen.

struct Shape
{
  float4 ends;      // Box: top left and bottom right. Segment: the two ends.
  float radius;     // Box: the corner radius. Segment: half the line's width.
  float thickness;  // zero when filled; otherwise the outline's width, inside the edge
  uint kind;        // 0 Box, 1 Segment, 2..9 sphere material/light side, 10 GradientBox, 11 Glow, 18 Chord
  float padding;    // sphere: light's upward part; gradient: bottom brightness
  float4 color;     // premultiplied
};

cbuffer Frame : register(b0)
{
  float2 g_viewportPixels;
  float2 g_unused;
};

StructuredBuffer<Shape> g_shapes : register(t0);

struct ShapeVertex
{
  float4 position : SV_Position;
  nointerpolation float4 ends : ENDS;
  nointerpolation float4 parameters : PARAMETERS; // radius, thickness, kind, padding
  nointerpolation float4 color : COLOR;
};

ShapeVertex main(uint _vertexId : SV_VertexID, uint _instanceId : SV_InstanceID)
{
  const Shape shape = g_shapes[_instanceId];

  float2 low = min(shape.ends.xy, shape.ends.zw);
  float2 high = max(shape.ends.xy, shape.ends.zw);
  if (shape.kind == 1 || shape.kind == 18)
  {
    low -= shape.radius;
    high += shape.radius;
  }
  low = clamp(low - 1.0, -1.0, g_viewportPixels + 1.0);
  high = clamp(high + 1.0, -1.0, g_viewportPixels + 1.0);

  const float2 corner = float2(_vertexId & 1, _vertexId >> 1);
  const float2 pixel = lerp(low, high, corner);

  ShapeVertex vertex;
  vertex.position = float4(pixel / g_viewportPixels * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
  vertex.ends = shape.ends;
  vertex.parameters = float4(shape.radius, shape.thickness, (float)shape.kind, shape.padding);
  vertex.color = shape.color;
  return vertex;
}
