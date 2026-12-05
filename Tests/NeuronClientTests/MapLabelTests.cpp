#include "pch.h"

#include "MapLabel.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::MapLabel;
using NeuronClient::Rect;

namespace NeuronClientTests
{

namespace
{

[[nodiscard]] bool Overlap(const Rect& _a, const Rect& _b)
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

/// A mark of radius 6 at _x, _y, and the label for it alone.
[[nodiscard]] Rect MarkAt(float _x, float _y)
{
  return {_x - 6.0f, _y - 6.0f, _x + 6.0f, _y + 6.0f};
}

[[nodiscard]] MapLabel LabelFor(float _x, float _y)
{
  return {"", _x - 6.0f, _x + 6.0f, _y, {}, 6.0f};
}

} // namespace

// Interface.md 12.6: labels placed round their marks, never over one another.
TEST_CLASS(MapLabelTests)
{
public:
  TEST_METHOD(ALabelGoesRightThenLeftThenNowhere)
  {
    const std::vector<MapLabel> labels = {
      {"first", 90.0f, 110.0f, 100.0f, {0}},
      {"second", 140.0f, 160.0f, 100.0f, {1}}, // its right is free
      {"third", 110.0f, 130.0f, 100.0f, {2}},  // its right is taken by the first: left of its marks
      {"fourth", 120.0f, 140.0f, 105.0f, {3}}, // taken on both sides
    };
    const std::vector<NeuronClient::Size> sizes = {{40.0f, 20.0f}, {40.0f, 20.0f}, {10.0f, 20.0f}, {40.0f, 20.0f}};
    const std::vector<std::optional<Rect>> placed = NeuronClient::PlaceLabels(labels, sizes, 5.0f);

    Assert::IsTrue(placed[0] == Rect{115.0f, 90.0f, 155.0f, 110.0f});
    Assert::IsTrue(placed[1] == Rect{165.0f, 90.0f, 205.0f, 110.0f});
    Assert::IsTrue(placed[2] == Rect{95.0f, 90.0f, 105.0f, 110.0f});
    Assert::IsFalse(placed[3].has_value());
  }

  // A label is not drawn over a mark: the right of the first is taken by a second mark, so it goes
  // to the left; the left and right of the next are both taken, so it goes above.
  TEST_METHOD(ALabelAvoidsMarks)
  {
    const std::vector<Rect> marks = {MarkAt(100, 100), MarkAt(130, 100), MarkAt(70, 100)};
    const std::vector<MapLabel> labels = {LabelFor(100, 100)};
    const std::vector<NeuronClient::Size> sizes = {{20.0f, 10.0f}};

    const NeuronClient::LabelPlacement onlyRight = NeuronClient::PlaceLabels(std::span(marks).first(2), labels, sizes, 4.0f);
    Assert::IsTrue(onlyRight.rects[0] == Rect{70.0f, 95.0f, 90.0f, 105.0f});

    const NeuronClient::LabelPlacement bothSides = NeuronClient::PlaceLabels(marks, labels, sizes, 4.0f);
    Assert::IsTrue(bothSides.rects[0] == Rect{90.0f, 80.0f, 110.0f, 90.0f});
    Assert::IsTrue(bothSides.unplaced.empty());
  }

  // Hemmed in on all four sides, a label is reported, not dropped without a word.
  TEST_METHOD(ALabelWithNoRoomIsReported)
  {
    const std::vector<Rect> marks = {MarkAt(100, 100), MarkAt(125, 100), MarkAt(75, 100), MarkAt(100, 80), MarkAt(100, 120)};
    const std::vector<MapLabel> labels = {LabelFor(300, 300), LabelFor(100, 100), LabelFor(500, 300)};
    const std::vector<NeuronClient::Size> sizes(labels.size(), NeuronClient::Size{20.0f, 10.0f});
    const NeuronClient::LabelPlacement placement = NeuronClient::PlaceLabels(marks, labels, sizes, 4.0f);

    Assert::IsTrue(placement.rects[0].has_value());
    Assert::IsFalse(placement.rects[1].has_value());
    Assert::IsTrue(placement.rects[2].has_value());
    Assert::IsTrue(placement.unplaced == std::vector<std::size_t>{1});
  }

  // A mark at the right edge of the map: the label that would run past the edge goes to its left,
  // and does not block a neighbour there. In a corner with its left taken too, it is reported.
  TEST_METHOD(ALabelStaysInsideTheMap)
  {
    const Rect map = {0.0f, 0.0f, 200.0f, 100.0f};
    const std::vector<Rect> marks = {MarkAt(190, 50), MarkAt(190, 94), MarkAt(160, 94)};
    const std::vector<MapLabel> labels = {LabelFor(190, 50), LabelFor(190, 94)};
    const std::vector<NeuronClient::Size> sizes(labels.size(), NeuronClient::Size{20.0f, 10.0f});
    const NeuronClient::LabelPlacement placement = NeuronClient::PlaceLabels(marks, labels, sizes, 4.0f, map);

    Assert::IsTrue(placement.rects[0] == Rect{160.0f, 45.0f, 180.0f, 55.0f});
    // Right is off the map, left is the mark at 160, below is off the map: above.
    Assert::IsTrue(placement.rects[1] == Rect{180.0f, 74.0f, 200.0f, 84.0f});

    const std::vector<Rect> crowded = {MarkAt(190, 94), MarkAt(160, 94), MarkAt(190, 70)};
    const NeuronClient::LabelPlacement corner =
      NeuronClient::PlaceLabels(crowded, std::span(labels).subspan(1), std::span(sizes).subspan(1), 4.0f, map);
    Assert::IsFalse(corner.rects[0].has_value());
    Assert::IsTrue(corner.unplaced == std::vector<std::size_t>{0});
  }

  // A crowd of marks with long names: whatever is placed overlaps no other label and no mark, and
  // every label not placed is reported.
  TEST_METHOD(NoPlacedLabelOverlapsALabelOrAMark)
  {
    std::vector<Rect> marks;
    std::vector<MapLabel> labels;
    std::vector<NeuronClient::Size> sizes;
    for (int row = 0; row < 6; ++row)
    {
      for (int column = 0; column < 8; ++column)
      {
        const float x = 40.0f + 37.0f * static_cast<float>(column) + 11.0f * static_cast<float>(row % 2);
        const float y = 30.0f + 23.0f * static_cast<float>(row);
        marks.push_back(MarkAt(x, y));
        labels.push_back(LabelFor(x, y));
        sizes.push_back({18.0f + 4.0f * static_cast<float>((row + column) % 5), 12.0f});
      }
    }
    const Rect within = {0.0f, 0.0f, 360.0f, 180.0f};
    const NeuronClient::LabelPlacement placement = NeuronClient::PlaceLabels(marks, labels, sizes, 3.0f, within);

    Assert::AreEqual(labels.size(), placement.rects.size());
    std::size_t placed = 0;
    std::vector<std::size_t> missing;
    for (std::size_t a = 0; a < placement.rects.size(); ++a)
    {
      const std::optional<Rect>& first = placement.rects[a];
      if (!first.has_value())
      {
        missing.push_back(a);
        continue;
      }
      ++placed;
      Assert::IsTrue(first->left >= within.left && first->right <= within.right && first->top >= within.top &&
                     first->bottom <= within.bottom);
      for (const Rect& mark : marks)
      {
        Assert::IsFalse(Overlap(*first, mark));
      }
      for (std::size_t b = a + 1; b < placement.rects.size(); ++b)
      {
        const std::optional<Rect>& second = placement.rects[b];
        Assert::IsFalse(second.has_value() && Overlap(*first, *second));
      }
    }
    Assert::IsTrue(placement.unplaced == missing);
    Assert::IsTrue(placed > 0 && !missing.empty()); // the crowd is dense enough to test both halves
  }
};

} // namespace NeuronClientTests
