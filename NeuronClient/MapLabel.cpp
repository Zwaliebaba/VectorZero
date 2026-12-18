#include "pch.h"

#include "MapLabel.h"

#include <algorithm>
#include <array>
#include <optional>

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
                           std::optional<Rect> _within, bool _stepPastMarks)
{
  LabelPlacement placement;
  placement.rects.reserve(_labels.size());
  // Quadratic in the labels: tens on the map, a handful on the delay bar (UIDesignSystem.md 7).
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
    // With none of the four free, above and then below once more, each moved on past the marks it
    // would cover, as a neighbour's larger mark does (D191): the label then hangs off a leader.
    std::optional<Rect> stepped;
    if (chosen == candidates.end() && _stepPastMarks)
    {
      for (const bool up : {true, false})
      {
        Rect candidate = up ? candidates[2] : candidates[3];
        for (std::size_t step = 0; step < _marks.size() && !free(candidate); ++step)
        {
          const auto hit = std::ranges::find_if(_marks, [&candidate](const Rect& _mark) { return Overlap(_mark, candidate); });
          if (hit == _marks.end())
          {
            break;
          }
          const float shift = up ? hit->top - _gapPixels - candidate.bottom : hit->bottom + _gapPixels - candidate.top;
          candidate.top += shift;
          candidate.bottom += shift;
        }
        if (free(candidate))
        {
          stepped = candidate;
          break;
        }
      }
    }
    if (chosen != candidates.end())
    {
      placement.rects.emplace_back(*chosen);
    }
    else if (stepped.has_value())
    {
      placement.rects.emplace_back(*stepped);
    }
    else
    {
      placement.rects.emplace_back(std::nullopt);
      placement.unplaced.push_back(index);
    }
  }
  return placement;
}

} // namespace NeuronClient
