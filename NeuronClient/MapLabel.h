#pragma once

#include "Geometry.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace NeuronClient
{

/// One name on the map, or on any drawing with marks: for one mark, or for several drawn too close
/// together to be told apart.
struct MapLabel
{
  std::string text;
  float leftPixels = 0.0f;         // the left edge of the leftmost mark it names
  float rightPixels = 0.0f;        // the right edge of the rightmost
  float centerYPixels = 0.0f;      // the mean height of its marks
  std::vector<std::size_t> bodies; // the bodies it names, by index, in order
  float halfHeightPixels = 0.0f;   // half the height of its marks: a label above or below clears it
};

/// Where each of _labels goes, in order, given its measured _sizes: to the right of its marks, or
/// else to the left, _gapPixels clear of them. A label that would overlap one already placed on
/// both sides is not drawn. Marks are not obstacles here; the overload below is the rule of
/// Interface.md 12.6, and this one is the map's until the map passes its marks.
[[nodiscard]] std::vector<std::optional<Rect>> PlaceLabels(std::span<const MapLabel> _labels, std::span<const Size> _sizes,
                                                           float _gapPixels);

/// Where labels went: a rectangle for each label given, in order, or none for one that had no room;
/// and, by index in order, the labels that had none.
struct LabelPlacement
{
  std::vector<std::optional<Rect>> rects;
  std::vector<std::size_t> unplaced;
};

/// Interface.md 12.6. Each of _labels in turn, so that earlier labels have priority, takes the first
/// of four places round its marks, _gapPixels clear of them: right, left, above, below. A place is
/// free when its rectangle overlaps no label already placed and none of _marks, the visuals of every
/// mark drawn, and lies within _within when that is given. A label with no free place is reported in
/// `unplaced`, never dropped without a word; whether that is a choice or a defect is the caller's.
[[nodiscard]] LabelPlacement PlaceLabels(std::span<const Rect> _marks, std::span<const MapLabel> _labels, std::span<const Size> _sizes,
                                         float _gapPixels, std::optional<Rect> _within = std::nullopt);

} // namespace NeuronClient
