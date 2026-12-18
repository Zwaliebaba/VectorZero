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

// UIDesignSystem.md 7: labels placed round their marks, never over one another.
TEST_CLASS(MapLabelTests)
{
public:
  // Moved from GameAppTests with the function (ADR-021, ADR-022): a label takes no side that would
  // cover a drawn mark, the sun's among them, nor one that would run past the edge of the map.
  TEST_METHOD(ALabelIsKeptClearOfMarksAndInsideTheMap)
  {
    std::vector<MapLabel> labels(1);
    labels[0].leftPixels = 490.0f;
    labels[0].rightPixels = 510.0f;
    labels[0].centerYPixels = 300.0f;
    labels[0].halfHeightPixels = 10.0f;
    const std::vector<NeuronClient::Size> sizes = {{100.0f, 20.0f}};
    const Rect bounds = {0.0f, 0.0f, 1'000.0f, 800.0f};

    // Free all round: to the right.
    Assert::IsTrue(NeuronClient::PlaceLabels({}, labels, sizes, 5.0f, bounds).rects[0] == Rect{515.0f, 290.0f, 615.0f, 310.0f});

    // A sun to the right: to the left instead.
    const std::vector<Rect> sun = {{560.0f, 285.0f, 580.0f, 315.0f}};
    Assert::IsTrue(NeuronClient::PlaceLabels(sun, labels, sizes, 5.0f, bounds).rects[0] == Rect{385.0f, 290.0f, 485.0f, 310.0f});

    // Near the right edge, the right side would run past it: to the left.
    labels[0].leftPixels = 930.0f;
    labels[0].rightPixels = 950.0f;
    Assert::IsTrue(NeuronClient::PlaceLabels({}, labels, sizes, 5.0f, bounds).rects[0] == Rect{825.0f, 290.0f, 925.0f, 310.0f});

    // A mark on the left as well: above.
    std::vector<Rect> crowded = {{850.0f, 295.0f, 860.0f, 305.0f}};
    Assert::IsTrue(NeuronClient::PlaceLabels(crowded, labels, sizes, 5.0f, bounds).rects[0] == Rect{890.0f, 265.0f, 990.0f, 285.0f});

    // Marks above and below too: no room, and the label is reported.
    crowded.push_back({900.0f, 270.0f, 910.0f, 280.0f});
    crowded.push_back({900.0f, 320.0f, 910.0f, 330.0f});
    const NeuronClient::LabelPlacement none = NeuronClient::PlaceLabels(crowded, labels, sizes, 5.0f, bounds);
    Assert::IsFalse(none.rects[0].has_value());
    Assert::IsTrue(none.unplaced == std::vector<std::size_t>{0});

    // With no edge given, the right side, past the map or not.
    Assert::IsTrue(NeuronClient::PlaceLabels({}, labels, sizes, 5.0f).rects[0] == Rect{955.0f, 290.0f, 1'055.0f, 310.0f});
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

  // D191: beside a neighbour's larger mark, with the map's edge on the other side, all four places
  // are taken. Asked to, the placer moves the label above, on past the larger mark; otherwise it is
  // reported as before.
  TEST_METHOD(ALabelMayStepPastALargerMark)
  {
    const Rect map = {0.0f, 0.0f, 320.0f, 200.0f};
    const std::vector<Rect> marks = {MarkAt(300, 100), {240.0f, 70.0f, 300.0f, 130.0f}};
    const std::vector<MapLabel> labels = {LabelFor(300, 100)};
    const std::vector<NeuronClient::Size> sizes = {{20.0f, 10.0f}};

    const NeuronClient::LabelPlacement plain = NeuronClient::PlaceLabels(marks, labels, sizes, 4.0f, map);
    Assert::IsFalse(plain.rects[0].has_value());
    Assert::IsTrue(plain.unplaced == std::vector<std::size_t>{0});

    const NeuronClient::LabelPlacement stepped = NeuronClient::PlaceLabels(marks, labels, sizes, 4.0f, map, true);
    Assert::IsTrue(stepped.rects[0] == Rect{290.0f, 56.0f, 310.0f, 66.0f});
    Assert::IsTrue(stepped.unplaced.empty());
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
