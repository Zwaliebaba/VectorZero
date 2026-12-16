#include "pch.h"

#include "TextureMips.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace NeuronClient
{

namespace
{

constexpr std::uint32_t MATERIAL_GLASS = 2;
constexpr std::uint32_t MATERIAL_LAMP = 3;
constexpr float GLASS_GLOW_SHARE = 0.55f; // as MeshPS.hlsl

[[nodiscard]] const std::array<float, 256>& SrgbTable() noexcept
{
  static const std::array<float, 256> TABLE = []
  {
    std::array<float, 256> table = {};
    for (std::size_t at = 0; at < table.size(); ++at)
    {
      const double display = static_cast<double>(at) / 255.0;
      table[at] = static_cast<float>(display <= 0.04045 ? display / 12.92 : std::pow((display + 0.055) / 1.055, 2.4));
    }
    return table;
  }();
  return TABLE;
}

[[nodiscard]] std::uint8_t Byte(double _share) noexcept
{
  return static_cast<std::uint8_t>(std::lround(std::clamp(_share, 0.0, 1.0) * 255.0));
}

} // namespace

float LinearFromSrgb8(std::uint8_t _display) noexcept
{
  return SrgbTable()[_display];
}

std::uint8_t Srgb8FromLinear(float _linear) noexcept
{
  const double linear = std::clamp(static_cast<double>(_linear), 0.0, 1.0);
  return Byte(linear <= 0.0031308 ? linear * 12.92 : 1.055 * std::pow(linear, 1.0 / 2.4) - 0.055);
}

std::vector<PngImage> MakeMips(const PngImage& _image, MipKind _kind)
{
  std::vector<PngImage> mips;
  const PngImage* above = &_image;
  while (above->width > 1 || above->height > 1)
  {
    PngImage level;
    level.width = std::max(1u, above->width / 2);
    level.height = std::max(1u, above->height / 2);
    level.rgba.resize(static_cast<std::size_t>(level.width) * level.height * 4);
    for (std::uint32_t y = 0; y < level.height; ++y)
    {
      for (std::uint32_t x = 0; x < level.width; ++x)
      {
        std::array<double, 4> sum = {};
        for (std::uint32_t dy = 0; dy < 2; ++dy)
        {
          for (std::uint32_t dx = 0; dx < 2; ++dx)
          {
            const std::uint32_t sx = std::min(x * 2 + dx, above->width - 1);
            const std::uint32_t sy = std::min(y * 2 + dy, above->height - 1);
            const std::uint8_t* texel = above->rgba.data() + (static_cast<std::size_t>(sy) * above->width + sx) * 4;
            for (std::size_t channel = 0; channel < 3; ++channel)
            {
              sum[channel] += _kind == MipKind::Color ? static_cast<double>(LinearFromSrgb8(texel[channel]))
                                                      : static_cast<double>(texel[channel]) / 255.0 * 2.0 - 1.0;
            }
            sum[3] += static_cast<double>(texel[3]) / 255.0;
          }
        }
        std::uint8_t* out = level.rgba.data() + (static_cast<std::size_t>(y) * level.width + x) * 4;
        if (_kind == MipKind::Color)
        {
          for (std::size_t channel = 0; channel < 3; ++channel)
          {
            out[channel] = Srgb8FromLinear(static_cast<float>(sum[channel] / 4.0));
          }
        }
        else
        {
          // The mean of four unit directions is shorter than one: made unit again, or flat where they cancel.
          const double length = std::sqrt(sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);
          const std::array<double, 3> unit =
            length > 1e-9 ? std::array<double, 3>{sum[0] / length, sum[1] / length, sum[2] / length} : std::array<double, 3>{0.0, 0.0, 1.0};
          for (std::size_t channel = 0; channel < 3; ++channel)
          {
            out[channel] = Byte(unit[channel] * 0.5 + 0.5);
          }
        }
        out[3] = Byte(sum[3] / 4.0);
      }
    }
    mips.push_back(std::move(level));
    above = &mips.back();
  }
  return mips;
}

std::array<float, 3> MeshSurfaceColor(const MeshSurface& _surface) noexcept
{
  std::array<float, 3> color = {};
  for (std::size_t channel = 0; channel < 3; ++channel)
  {
    const float base = _surface.material[channel] * (_surface.baseTexel.has_value() ? (*_surface.baseTexel)[channel] : 1.0f);
    float shown = base * _surface.light[channel];
    if (_surface.materialNumber == MATERIAL_LAMP)
    {
      shown += (_surface.lampColor[channel] - shown) * _surface.lamp;
    }
    else if (_surface.materialNumber == MATERIAL_GLASS)
    {
      shown += (_surface.lampColor[channel] * GLASS_GLOW_SHARE - shown) * _surface.lamp;
    }
    if (_surface.emissionTexel.has_value())
    {
      shown += (*_surface.emissionTexel)[channel] * _surface.emissionFactor[channel] * _surface.lamp;
    }
    color[channel] = std::clamp(shown, 0.0f, 1.0f);
  }
  return color;
}

} // namespace NeuronClient
