#pragma once

#include <cmath>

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

/// The sRGB transfer (IEC 61966-2-1), as the back buffer's sRGB view applies it (C-25, ADR-072): the light a channel
/// stands for, from the channel as a display shows it. A colour authored as the screen shows it, a palette's, a
/// material's or a light's, is decoded by this where it enters the lighting, so that a face lit full keeps its colour.
[[nodiscard]] inline float LinearFromDisplay(float _display) noexcept
{
  return _display <= 0.04045f ? _display / 12.92f : std::pow((_display + 0.055f) / 1.055f, 2.4f);
}

/// The channel a display shows for the light _linear: what the sRGB view writes for what a 3D pass gives it.
[[nodiscard]] inline float DisplayFromLinear(float _linear) noexcept
{
  return _linear <= 0.0031308f ? _linear * 12.92f : 1.055f * std::pow(_linear, 1.0f / 2.4f) - 0.055f;
}

/// _display's red, green and blue decoded to light; its alpha, a coverage and not a light, kept.
[[nodiscard]] inline Color LinearFromDisplay(const Color& _display) noexcept
{
  return {LinearFromDisplay(_display.red), LinearFromDisplay(_display.green), LinearFromDisplay(_display.blue), _display.alpha};
}

} // namespace NeuronClient
