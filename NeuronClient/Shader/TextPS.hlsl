// The text pipeline's pixel shader. A glyph's quad lies on whole pixels and is as large as its
// rectangle in the atlas, so each pixel reads exactly one texel: Load, with no sampler and no
// filtering. The texel's value is the glyph's coverage of that pixel.

Texture2D<float> g_atlas : register(t1);

struct GlyphVertex
{
  float4 position : SV_Position;
  float2 texel : TEXEL;
  nointerpolation float4 color : COLOR;
};

float4 main(GlyphVertex _vertex) : SV_Target
{
  // At a pixel's centre the interpolated texel is a whole number and a half; truncating gives it.
  const float coverage = g_atlas.Load(int3(int2(_vertex.texel), 0));
  return _vertex.color * coverage;
}
