#include "pch.h"

#include "TextureMips.h"

#include "ParallelFor.h"

#include <algorithm>
#include <bit>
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

/// sRGB's curve, inverted and rounded to a byte, by its formula.
[[nodiscard]] std::uint8_t Srgb8ByFormula(float _linear) noexcept
{
  const double linear = std::clamp(static_cast<double>(_linear), 0.0, 1.0);
  return Byte(linear <= 0.0031308 ? linear * 12.92 : 1.055 * std::pow(linear, 1.0 / 2.4) - 0.055);
}

/// For each byte from 1 to 255, at its index, the least float from 0 to 1 that Srgb8ByFormula takes to that byte or above,
/// found by halving the floats between them, which are ordered as their bits are. The formula climbs with its input, so a
/// float's byte is the number of these at or below it: the same byte, without a pow for each texel (ADR-081).
[[nodiscard]] const std::array<float, 256>& SrgbThresholds() noexcept
{
  static const std::array<float, 256> TABLE = []
  {
    std::array<float, 256> table = {};
    const std::uint32_t one = std::bit_cast<std::uint32_t>(1.0f);
    for (std::size_t at = 1; at < table.size(); ++at)
    {
      std::uint32_t low = 0; // Srgb8ByFormula(0) is 0, below every byte here
      std::uint32_t high = one;
      while (high - low > 1)
      {
        const std::uint32_t middle = low + (high - low) / 2;
        if (static_cast<std::size_t>(Srgb8ByFormula(std::bit_cast<float>(middle))) >= at)
        {
          high = middle;
        }
        else
        {
          low = middle;
        }
      }
      table[at] = std::bit_cast<float>(high);
    }
    return table;
  }();
  return TABLE;
}

} // namespace

float LinearFromSrgb8(std::uint8_t _display) noexcept
{
  return SrgbTable()[_display];
}

std::uint8_t Srgb8FromLinear(float _linear) noexcept
{
  if (!(_linear >= 0.0f && _linear <= 1.0f))
  {
    return Srgb8ByFormula(_linear);
  }
  // The last threshold at or below _linear, by halves over the table's bytes; written out, as it is a texel's inner loop
  // in Debug as well.
  const float* const thresholds = SrgbThresholds().data();
  std::size_t byte = 0;
  for (std::size_t step = 128; step != 0; step /= 2)
  {
    if (thresholds[byte + step] <= _linear)
    {
      byte += step;
    }
  }
  return static_cast<std::uint8_t>(byte);
}

std::vector<PngImage> MakeMips(const PngImage& _image, MipKind _kind)
{
  // The texels through pointers and the sums in locals, the arithmetic as it always was: a checked index or a call a
  // channel was most of a Debug load's mipmaps (ADR-081).
  const float* const linearOf = SrgbTable().data();
  std::vector<PngImage> mips;
  const PngImage* above = &_image;
  while (above->width > 1 || above->height > 1)
  {
    PngImage level;
    level.width = std::max(1u, above->width / 2);
    level.height = std::max(1u, above->height / 2);
    level.rgba.resize(static_cast<std::size_t>(level.width) * level.height * 4);
    const std::uint8_t* const source = above->rgba.data();
    const std::uint32_t lastX = above->width - 1;
    const std::uint32_t lastY = above->height - 1;
    for (std::uint32_t y = 0; y < level.height; ++y)
    {
      std::uint8_t* out = level.rgba.data() + static_cast<std::size_t>(y) * level.width * 4;
      for (std::uint32_t x = 0; x < level.width; ++x, out += 4)
      {
        double sum[4] = {}; // indexed a channel at a time, unchecked in Debug
        for (std::uint32_t dy = 0; dy < 2; ++dy)
        {
          for (std::uint32_t dx = 0; dx < 2; ++dx)
          {
            const std::uint32_t sx = x * 2 + dx < lastX ? x * 2 + dx : lastX;
            const std::uint32_t sy = y * 2 + dy < lastY ? y * 2 + dy : lastY;
            const std::uint8_t* texel = source + (static_cast<std::size_t>(sy) * above->width + sx) * 4;
            for (std::size_t channel = 0; channel < 3; ++channel)
            {
              sum[channel] += _kind == MipKind::Color ? static_cast<double>(linearOf[texel[channel]])
                                                      : static_cast<double>(texel[channel]) / 255.0 * 2.0 - 1.0;
            }
            sum[3] += static_cast<double>(texel[3]) / 255.0;
          }
        }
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

namespace
{

/// The chains _table's parts and its plating need, none of them made.
[[nodiscard]] TableMips ChainsOf(const ModelTable& _table)
{
  TableMips mips;
  for (const ModelPart& part : _table.parts)
  {
    for (const ModelMaterialLook& look : part.looks)
    {
      for (std::size_t slot = 0; slot < MODEL_SLOT_COUNT; ++slot)
      {
        const std::optional<ModelTexture>& texture = look.textures[slot];
        if (texture.has_value() && texture->image < _table.images.size() && mips.Find(texture->image, MipKindOf(slot)) == nullptr)
        {
          mips.chains.push_back({texture->image, MipKindOf(slot), {}});
        }
      }
    }
  }
  if (_table.plating.has_value())
  {
    for (const auto& [image, kind] : {std::pair{_table.plating->color, MipKind::Color}, std::pair{_table.plating->relief, MipKind::Normal}})
    {
      if (image < _table.images.size() && mips.Find(image, kind) == nullptr)
      {
        mips.chains.push_back({image, kind, {}});
      }
    }
  }
  return mips;
}

} // namespace

std::uint64_t TableTextureBytes(const ModelTable& _table)
{
  std::uint64_t bytes = 0;
  for (const TableMips::Chain& chain : ChainsOf(_table).chains)
  {
    std::uint64_t width = _table.images[chain.image].width;
    std::uint64_t height = _table.images[chain.image].height;
    bytes += width * height * 4;
    while (width > 1 || height > 1)
    {
      width = std::max<std::uint64_t>(1, width / 2);
      height = std::max<std::uint64_t>(1, height / 2);
      bytes += width * height * 4;
    }
  }
  return bytes;
}

TableMips MakeTableMips(const ModelTable& _table)
{
  TableMips mips = ChainsOf(_table);
  // Each chain is its own; one that could not be made is left empty, and the pipeline makes it again where it is wanted.
  static_cast<void>(ForEachInParallel(mips.chains.size(),
                                      [&](std::size_t _at)
                                      {
                                        TableMips::Chain& chain = mips.chains[_at];
                                        chain.mips = MakeMips(_table.images[chain.image], chain.kind);
                                        return true;
                                      }));
  return mips;
}

std::array<float, 3> MeshShouldered(const std::array<float, 3>& _light) noexcept
{
  const float most = std::max({_light[0], _light[1], _light[2]});
  if (most <= MESH_SHOULDER)
  {
    return _light;
  }
  const float bent = MESH_SHOULDER + (1.0f - MESH_SHOULDER) * (1.0f - std::exp((MESH_SHOULDER - most) / (1.0f - MESH_SHOULDER)));
  const float share = bent / most;
  return {_light[0] * share, _light[1] * share, _light[2] * share};
}

std::array<float, 3> MeshSurfaceColor(const MeshSurface& _surface) noexcept
{
  const float level = _surface.litRooms ? MESH_LIT_ROOMS_LEVEL : 1.0f;
  const float lampLevel = 1.0f + (level - 1.0f) * _surface.lamp * _surface.lamp;
  std::array<float, 3> color = {};
  for (std::size_t channel = 0; channel < 3; ++channel)
  {
    // A lamp that is off is a dark lens: the panel's colour, and its own by its lamps' share.
    const float face = _surface.materialNumber == MATERIAL_LAMP
                         ? _surface.panelColor[channel] + (_surface.material[channel] - _surface.panelColor[channel]) * _surface.lamp
                         : _surface.material[channel];
    const float base = face * (_surface.baseTexel.has_value() ? (*_surface.baseTexel)[channel] : 1.0f);
    float shown = base * _surface.light[channel];
    if (_surface.materialNumber == MATERIAL_LAMP)
    {
      shown += (_surface.lampColor[channel] * lampLevel - shown) * _surface.lamp;
    }
    else if (_surface.materialNumber == MATERIAL_GLASS)
    {
      shown += (_surface.lampColor[channel] * (GLASS_GLOW_SHARE * level) - shown) * _surface.lamp;
    }
    if (_surface.emissionTexel.has_value())
    {
      shown += (*_surface.emissionTexel)[channel] * _surface.emissionFactor[channel] * (_surface.lamp * level);
    }
    color[channel] = shown;
  }
  if (_surface.litRooms)
  {
    color = MeshShouldered(color);
  }
  for (float& channel : color)
  {
    channel = std::clamp(channel, 0.0f, 1.0f);
  }
  return color;
}

} // namespace NeuronClient
