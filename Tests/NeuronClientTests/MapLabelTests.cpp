#include "pch.h"

#include "MapLabel.h"

#include <optional>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::MapLabel;
using NeuronClient::Rect;

namespace NeuronClientTests
{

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
};

} // namespace NeuronClientTests
