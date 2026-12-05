#include "pch.h"

#include "MapLabel.h"

#include <algorithm>

namespace NeuronClient
{

namespace
{

[[nodiscard]] bool Overlap(const Rect& _a, const Rect& _b) noexcept
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

} // namespace

std::vector<std::optional<Rect>> PlaceLabels(std::span<const MapLabel> _labels, std::span<const Size> _sizes, float _gapPixels)
{
  std::vector<std::optional<Rect>> placed;
  placed.reserve(_labels.size());
  for (std::size_t index = 0; index < _labels.size() && index < _sizes.size(); ++index)
  {
    const MapLabel& label = _labels[index];
    const Size size = _sizes[index];
    const float top = label.centerYPixels - size.height * 0.5f;
    const Rect right = {label.rightPixels + _gapPixels, top, label.rightPixels + _gapPixels + size.width, top + size.height};
    const Rect left = {label.leftPixels - _gapPixels - size.width, top, label.leftPixels - _gapPixels, top + size.height};

    const auto free = [&placed](const Rect& _candidate) {
      return std::ranges::none_of(placed, [&_candidate](const auto& _other) { return _other.has_value() && Overlap(*_other, _candidate); });
    };
    if (free(right))
    {
      placed.emplace_back(right);
    }
    else if (free(left))
    {
      placed.emplace_back(left);
    }
    else
    {
      placed.emplace_back(std::nullopt);
    }
  }
  return placed;
}

} // namespace NeuronClient
