// The mesh pass's resolve (ADR-072). With multisampling the solids are drawn into a target of four samples a pixel,
// cleared to nothing. This lays the mean of a pixel's samples over the frame: a sample a solid covered is opaque and
// one it did not is nothing, so the mean is the solid's colour premultiplied by how much of the pixel it covers.

Texture2DMS<float4> g_samples : register(t0);

static const int SAMPLE_COUNT = 4;

float4 main(float4 _position : SV_Position) : SV_Target
{
  const int2 pixel = int2(_position.xy);
  float4 sum = float4(0.0, 0.0, 0.0, 0.0);
  for (int index = 0; index < SAMPLE_COUNT; ++index)
  {
    sum += g_samples.Load(pixel, index);
  }
  return sum / (float)SAMPLE_COUNT;
}
