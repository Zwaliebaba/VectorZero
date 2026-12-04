#pragma once

namespace NeuronClient
{

/// A colour with straight (not premultiplied) alpha, each channel from 0 to 1, in the space of the
/// back buffer. The renderer premultiplies it.
struct Color
{
  float red = 0.0f;
  float green = 0.0f;
  float blue = 0.0f;
  float alpha = 1.0f;

  [[nodiscard]] constexpr Color WithAlpha(float _alpha) const noexcept
  {
    return {red, green, blue, _alpha};
  }

  [[nodiscard]] friend constexpr bool operator==(const Color&, const Color&) noexcept = default;
};

} // namespace NeuronClient
