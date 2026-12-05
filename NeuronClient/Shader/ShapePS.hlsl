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

// The share of the light a sphere's dark side still gets, so that its shape shows.
static const float SPHERE_AMBIENT = 0.22;

// A sphere seen face on: coverage of its disc, shaded by the light. The light comes as its right
// and up parts; its part towards the viewer is rebuilt, in front for one kind and behind for the
// other (ADR-021).
float4 Sphere(ShapeVertex _vertex, float2 _pixel)
{
  const float2 low = min(_vertex.ends.xy, _vertex.ends.zw);
  const float2 high = max(_vertex.ends.xy, _vertex.ends.zw);
  const float2 center = (low + high) * 0.5;
  const float radius = max((high.x - low.x) * 0.5, 1e-3);
  const float2 offset = (_pixel - center) / radius;
  const float across = dot(offset, offset);
  const float coverage = saturate(0.5 - (sqrt(across) - 1.0) * radius);

  const float lightRight = _vertex.parameters.y;
  const float lightUp = _vertex.parameters.w;
  const float lightToward = sqrt(saturate(1.0 - lightRight * lightRight - lightUp * lightUp)) * (_vertex.parameters.z < 2.5 ? 1.0 : -1.0);
  // Screen y points down; the surface's normal points up the screen where the pixel is above.
  const float3 normal = float3(offset.x, -offset.y, sqrt(saturate(1.0 - across)));
  const float lit = SPHERE_AMBIENT + (1.0 - SPHERE_AMBIENT) * saturate(dot(normal, float3(lightRight, lightUp, lightToward)));
  // The colour is premultiplied, so its colour channels are dimmed and its alpha kept.
  return float4(_vertex.color.rgb * lit, _vertex.color.a) * coverage;
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float2 pixel = _vertex.position.xy;
  const float radius = _vertex.parameters.x;
  const float thickness = _vertex.parameters.y;

  if (_vertex.parameters.z > 1.5)
  {
    return Sphere(_vertex, pixel);
  }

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
