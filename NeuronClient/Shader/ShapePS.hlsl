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

// A chord of a polyline (ADR-051): _radius either side of the line from _from to _to, with flat ends,
// and owning the pixels whose foot falls in [_from, _to). Two chords that share an end each cover
// one side of it, so a translucent polyline is not doubled at its joints.
float ChordDistance(float2 _point, float2 _from, float2 _to, float _radius)
{
  const float2 along = _to - _from;
  const float chordLength = max(sqrt(dot(along, along)), 1e-6);
  const float2 direction = along / chordLength;
  const float2 offset = _point - _from;
  const float foot = dot(offset, direction);
  const float across = abs(offset.x * direction.y - offset.y * direction.x);
  return foot >= 0.0 && foot < chordLength ? across - _radius : 1e6;
}

// The share of the light a sphere's dark side still gets, so that its shape shows.
static const float SPHERE_AMBIENT = 0.22;

// A sphere seen face on: coverage of its disc, shaded by the light. The light comes as its right
// and up parts; its part towards the viewer is rebuilt, in front for one kind and behind for the
// other (ADR-021).
// Bounded procedural detail: no sampled content, texture dependency or time-varying truth.
float Hash(float3 _point)
{
  float3 p = frac(_point * 0.1031);
  p += dot(p, p.yzx + 33.33);
  return frac((p.x + p.y) * p.z);
}

float Noise(float3 _point)
{
  const float3 cell = floor(_point);
  const float3 f = frac(_point);
  const float3 w = f * f * (3.0 - 2.0 * f);
  const float a = lerp(Hash(cell), Hash(cell + float3(1, 0, 0)), w.x);
  const float b = lerp(Hash(cell + float3(0, 1, 0)), Hash(cell + float3(1, 1, 0)), w.x);
  const float c = lerp(Hash(cell + float3(0, 0, 1)), Hash(cell + float3(1, 0, 1)), w.x);
  const float d = lerp(Hash(cell + float3(0, 1, 1)), Hash(cell + float3(1, 1, 1)), w.x);
  return lerp(lerp(a, b, w.y), lerp(c, d, w.y), w.z);
}

float Terrain(float3 _point)
{
  return Noise(_point) * 0.57 + Noise(_point * 2.03 + 4.7) * 0.29 + Noise(_point * 4.07 + 9.2) * 0.14;
}

float3 Planet(float3 _normal, float3 _light, float _material)
{
  const float height = Terrain(_normal * 2.7 + float3(1.7, 5.2, 8.3));
  const float detail = Noise(_normal * 32.0);
  const float daylight = saturate(dot(_normal, _light));
  float3 surface = float3(0.0, 0.0, 0.0);
  if (_material < 0.5)
  {
    const float land = smoothstep(0.49, 0.515, height);
    const float highlands = smoothstep(0.55, 0.7, height);
    const float3 ocean = lerp(float3(0.018, 0.10, 0.23), float3(0.04, 0.30, 0.43), smoothstep(0.35, 0.50, height));
    const float3 continent = lerp(float3(0.19, 0.29, 0.17), float3(0.52, 0.46, 0.30), highlands);
    surface = lerp(ocean, continent * (0.92 + detail * 0.16), land);
    const float polar = smoothstep(0.76, 0.94, abs(_normal.y) + height * 0.08);
    surface = lerp(surface, float3(0.78, 0.85, 0.87), polar);
    const float3 wind = _normal + float3(sin(_normal.y * 11.0) * 0.12, 0, cos(_normal.x * 8.0) * 0.07);
    const float clouds = smoothstep(0.53, 0.69, Terrain(wind * 8.0 + float3(9.1, 0.4, 3.2)));
    surface = lerp(surface, float3(0.89, 0.93, 0.95), clouds * 0.86);
    const float glint = pow(saturate(dot(reflect(-_light, _normal), float3(0, 0, 1))), 28.0);
    surface += (1.0 - land) * (1.0 - clouds) * glint * daylight * 0.26;
  }
  else if (_material < 1.5)
  {
    surface = lerp(float3(0.24, 0.095, 0.045), float3(0.67, 0.36, 0.16), height);
    surface *= 0.88 + detail * 0.24;
    surface = lerp(surface, float3(0.72, 0.66, 0.54), smoothstep(0.91, 0.99, abs(_normal.y)) * 0.6);
  }
  else
  {
    const float bands = sin(_normal.y * 19.0 + height * 7.0) * 0.5 + 0.5;
    surface = lerp(float3(0.24, 0.43, 0.59), float3(0.83, 0.90, 0.93), saturate(height + bands * 0.36));
    surface *= 0.96 + detail * 0.08;
  }
  const float3 lit = surface * (0.11 + daylight * 0.99);
  const float rim = pow(1.0 - _normal.z, 3.5) * (0.1 + daylight * 0.9);
  const float3 air = _material < 0.5 ? float3(0.10, 0.34, 0.61) :
                      (_material < 1.5 ? float3(0.29, 0.15, 0.08) : float3(0.15, 0.28, 0.40));
  return saturate(lit + air * rim * 0.65);
}

float4 Sphere(ShapeVertex _vertex, float2 _pixel)
{
  const float2 low = min(_vertex.ends.xy, _vertex.ends.zw);
  const float2 high = max(_vertex.ends.xy, _vertex.ends.zw);
  const float2 center = (low + high) * 0.5;
  const float radius = max((high.x - low.x) * 0.5, 1e-3);
  const float2 offset = (_pixel - center) / radius;
  const float across = dot(offset, offset);
  const float coverage = saturate(0.5 - (sqrt(across) - 1.0) * radius);
  const float kind = floor(_vertex.parameters.z + 0.5);
  const float right = _vertex.parameters.y;
  const float up = _vertex.parameters.w;
  const float toward = sqrt(saturate(1.0 - right * right - up * up)) * (fmod(kind, 2.0) < 0.5 ? 1.0 : -1.0);
  const float3 light = float3(right, up, toward);
  const float3 normal = float3(offset.x, -offset.y, sqrt(saturate(1.0 - across)));
  const float lit = SPHERE_AMBIENT + (1.0 - SPHERE_AMBIENT) * saturate(dot(normal, light));
  float3 shaded = float3(lit, lit, lit);
  if (kind >= 4.0)
  {
    shaded = Planet(normal, light, floor((kind - 4.0) * 0.5));
  }
  return float4(_vertex.color.rgb * shaded, _vertex.color.a) * coverage;
}

float4 main(ShapeVertex _vertex) : SV_Target
{
  const float2 pixel = _vertex.position.xy;
  const float radius = _vertex.parameters.x;
  const float thickness = _vertex.parameters.y;

  if (abs(_vertex.parameters.z - 18.0) < 0.5)
  {
    return _vertex.color * saturate(0.5 - ChordDistance(pixel, _vertex.ends.xy, _vertex.ends.zw, radius));
  }

  if (_vertex.parameters.z > 10.5)
  {
    // A glow. The star that was kind 12 is the stars pipeline's now (StarPS.hlsl, ADR-043).
    const float2 center = (_vertex.ends.xy + _vertex.ends.zw) * 0.5;
    const float distance = length((pixel - center) / max(radius, 1.0));
    const float glow = pow(saturate(1.0 - distance), 3.0);
    return _vertex.color * glow;
  }

  if (_vertex.parameters.z > 1.5 && _vertex.parameters.z < 9.5)
  {
    return Sphere(_vertex, pixel);
  }

  float signedDistance;
  if (_vertex.parameters.z < 0.5 || _vertex.parameters.z > 9.5)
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
  const float shade = _vertex.parameters.z > 9.5 ?
                        lerp(1.0, _vertex.parameters.w,
                             saturate((pixel.y - _vertex.ends.y) / max(_vertex.ends.w - _vertex.ends.y, 1.0))) : 1.0;
  return float4(_vertex.color.rgb * shade, _vertex.color.a) * coverage;
}
