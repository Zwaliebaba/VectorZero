#pragma once

#include "Geometry.h"
#include "StarSystem.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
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

/// The labels for the bodies of _system drawn at _points, where an empty point is a body not drawn.
/// Marks less than _mergePixels apart share one label, and so does a chain of them. A label for
/// one mark is the body's name. A label for several names each bound group whose bodies are all
/// among them, and each other body by its own name, in the system's order: "Home, Vesper".
[[nodiscard]] std::vector<MapLabel> LabelBodies(const CommonLogic::StarSystem& _system,
                                                std::span<const std::optional<NeuronClient::Point>> _points, float _markRadiusPixels,
                                                float _mergePixels);

/// Where each of _labels goes, in order, given its measured _sizes: to the right of its marks, or
/// else to the left, _gapPixels clear of them. A label that would overlap one already placed on
/// both sides is not drawn.
[[nodiscard]] std::vector<std::optional<NeuronClient::Rect>> PlaceLabels(std::span<const MapLabel> _labels,
                                                                         std::span<const NeuronClient::Size> _sizes, float _gapPixels);

/// PlaceLabels, with two more reasons to refuse a side: a label must lie wholly inside _bounds, and
/// must not cover any of _marks, the drawn rectangles of every mark on the map, the sun's among
/// them. A label refused on both sides is not drawn, and its marks keep their targets (ADR-021).
/// PlaceLabels is this with no bounds and no marks.
[[nodiscard]] std::vector<std::optional<NeuronClient::Rect>> PlaceLabelsClear(std::span<const MapLabel> _labels,
                                                                              std::span<const NeuronClient::Size> _sizes, float _gapPixels,
                                                                              const NeuronClient::Rect& _bounds,
                                                                              std::span<const NeuronClient::Rect> _marks);

} // namespace GameApp
