#include "pch.h"

#include "MapLabel.h"

#include <algorithm>
#include <array>

namespace NeuronClient
{

namespace
{

[[nodiscard]] bool Overlap(const Rect& _a, const Rect& _b) noexcept
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

[[nodiscard]] bool Within(const Rect& _inner, const Rect& _outer) noexcept
{
  return _inner.left >= _outer.left && _inner.top >= _outer.top && _inner.right <= _outer.right && _inner.bottom <= _outer.bottom;
}

} // namespace

LabelPlacement PlaceLabels(std::span<const Rect> _marks, std::span<const MapLabel> _labels, std::span<const Size> _sizes, float _gapPixels,
                           std::optional<Rect> _within)
{
  LabelPlacement placement;
  placement.rects.reserve(_labels.size());
  // Quadratic in the labels: tens on the map, a handful on the delay bar (Interface.md 12.6).
  const auto free = [&](const Rect& _candidate)
  {
    if (_within.has_value() && !Within(_candidate, *_within))
    {
      return false;
    }
    const auto overlaps = [&_candidate](const Rect& _other) { return Overlap(_other, _candidate); };
    return std::ranges::none_of(_marks, overlaps) && std::ranges::none_of(placement.rects, [&overlaps](const std::optional<Rect>& _other)
                                                                          { return _other.has_value() && overlaps(*_other); });
  };

  for (std::size_t index = 0; index < _labels.size(); ++index)
  {
    const MapLabel& label = _labels[index];
    const Size size = index < _sizes.size() ? _sizes[index] : Size{};
    const float top = label.centerYPixels - size.height * 0.5f;
    const float middle = (label.leftPixels + label.rightPixels) * 0.5f;
    const float above = label.centerYPixels - label.halfHeightPixels - _gapPixels;
    const float below = label.centerYPixels + label.halfHeightPixels + _gapPixels;
    const std::array<Rect, 4> candidates = {
      Rect{label.rightPixels + _gapPixels, top, label.rightPixels + _gapPixels + size.width, top + size.height},
      Rect{label.leftPixels - _gapPixels - size.width, top, label.leftPixels - _gapPixels, top + size.height},
      Rect{middle - size.width * 0.5f, above - size.height, middle + size.width * 0.5f, above},
      Rect{middle - size.width * 0.5f, below, middle + size.width * 0.5f, below + size.height},
    };
    const auto chosen = std::ranges::find_if(candidates, free);
    if (chosen != candidates.end())
    {
      placement.rects.emplace_back(*chosen);
    }
    else
    {
      placement.rects.emplace_back(std::nullopt);
      placement.unplaced.push_back(index);
    }
  }
  return placement;
}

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
