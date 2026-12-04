// The text pipeline (MvpPlan 3.9; ADR-007): one quad per glyph, on whole pixels, filled one to one
// from a rectangle of the same size in the R8 glyph atlas.

struct Glyph
{
  float4 rect;     // x, y, width, height on screen, in pixels
  float2 atlas;    // the top left of the glyph in the atlas, in texels
  float2 padding;
  float4 color;    // premultiplied
};

cbuffer Frame : register(b0)
{
  float2 g_viewportPixels;
  float2 g_unused;
};

StructuredBuffer<Glyph> g_glyphs : register(t0);

struct GlyphVertex
{
  float4 position : SV_Position;
  float2 texel : TEXEL;
  nointerpolation float4 color : COLOR;
};

GlyphVertex main(uint _vertexId : SV_VertexID, uint _instanceId : SV_InstanceID)
{
  const Glyph glyph = g_glyphs[_instanceId];
  const float2 corner = float2(_vertexId & 1, _vertexId >> 1);
  const float2 pixel = glyph.rect.xy + glyph.rect.zw * corner;

  GlyphVertex vertex;
  vertex.position = float4(pixel / g_viewportPixels * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
  vertex.texel = glyph.atlas + glyph.rect.zw * corner;
  vertex.color = glyph.color;
  return vertex;
}
