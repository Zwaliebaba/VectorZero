// The shapes pipeline's pixel shader: the signed distance from the pixel's centre to the shape, in
// pixels, turned into coverage over one pixel. This is the only anti-aliasing there is; there is no
// multisampling (MvpPlan 3.9).

struct ShapeVertex
{
  float4 position : SV_Position;
  nointerpolation float4 ends : ENDS;
  nointerpolation float4 parameters : PARAMETERS;
  nointerpolation float4 color : COLOR;
};

// A rectangle from _low to _high with corners rounded by _radius: negative inside.
float BoxDistance(float2 _point, float2 _low, float2 _high, float _radius)
{
  const float2 center = (_low + _high) * 0.5;
  const float2 halfSize = (_high - _low) * 0.5;
  const float radius = min(_radius, min(halfSize.x, halfSize.y));
  const float2 q = abs(_point - center) - halfSize + radius;
  return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
}

// A line from _from to _to with round ends, _radius either side of it: negative inside.
float SegmentDistance(float2 _point, float2 _from, float2 _to, float _radius)
{
  const float2 along = _to - _from;
  const float t = saturate(dot(_point - _from, along) / max(dot(along, along), 1e-6));
  return length(_point - _from - along * t) - _radius;
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float2 pixel = _vertex.position.xy;
  const float radius = _vertex.parameters.x;
  const float thickness = _vertex.parameters.y;

  float signedDistance;
  if (_vertex.parameters.z < 0.5)
  {
    signedDistance = BoxDistance(pixel, min(_vertex.ends.xy, _vertex.ends.zw), max(_vertex.ends.xy, _vertex.ends.zw), radius);
  }
  else
  {
    signedDistance = SegmentDistance(pixel, _vertex.ends.xy, _vertex.ends.zw, radius);
  }

  if (thickness > 0.0)
  {
    // An outline is the band of the given width just inside the edge.
    signedDistance = abs(signedDistance + thickness * 0.5) - thickness * 0.5;
  }

  const float coverage = saturate(0.5 - signedDistance);
  return _vertex.color * coverage;
}
