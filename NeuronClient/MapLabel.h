#pragma once

#include "Geometry.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace NeuronClient
{

/// One name on the map: for one mark, or for several drawn too close together to be told apart.
struct MapLabel
{
  std::string text;
  float leftPixels = 0.0f;         // the left edge of the leftmost mark it names
  float rightPixels = 0.0f;        // the right edge of the rightmost
  float centerYPixels = 0.0f;      // the mean height of its marks
  std::vector<std::size_t> bodies; // the bodies it names, by index, in order
};

/// Where each of _labels goes, in order, given its measured _sizes: to the right of its marks, or
/// else to the left, _gapPixels clear of them. A label that would overlap one already placed on
/// both sides is not drawn.
[[nodiscard]] std::vector<std::optional<Rect>> PlaceLabels(std::span<const MapLabel> _labels, std::span<const Size> _sizes,
                                                           float _gapPixels);

} // namespace NeuronClient
