#include "pch.h"

#include "Arden.h"
#include "Camera.h"
#include "Framing.h"
#include "MapLabels.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::MapLabel;
using NeuronClient::Point;
using NeuronClient::Rect;

namespace GameAppTests
{

namespace
{

// Arden's bodies, in the order MakeArden adds them.
constexpr std::size_t HALLA = 0;
constexpr std::size_t BRASK = 1;
constexpr std::size_t TUVE = 2;
constexpr std::size_t VESPER_WORKS = 3;
constexpr std::size_t VESPER_CUT = 4;
constexpr std::size_t ASHFALL = 5;
constexpr std::size_t PALE_HARBOR = 6;
constexpr std::size_t FARPOINT = 7;
constexpr std::size_t BODY_COUNT = 8;

constexpr float MARK_RADIUS_PIXELS = 6.0f;
constexpr float MERGE_PIXELS = 50.0f;

/// Every body far from every other, along a line.
[[nodiscard]] std::vector<std::optional<Point>> Spread()
{
  std::vector<std::optional<Point>> points(BODY_COUNT);
  for (std::size_t body = 0; body < BODY_COUNT; ++body)
  {
    points[body] = Point{100.0f + 200.0f * static_cast<float>(body), 300.0f};
  }
  return points;
}

[[nodiscard]] std::vector<std::string> Texts(const std::vector<MapLabel>& _labels)
{
  std::vector<std::string> texts;
  texts.reserve(_labels.size());
  for (const MapLabel& label : _labels)
  {
    texts.push_back(label.text);
  }
  return texts;
}

/// A stand-in for DirectWrite: ten pixels a character, twenty high.
[[nodiscard]] NeuronClient::Size Measure(const std::string& _text)
{
  return {10.0f * static_cast<float>(_text.size()), 20.0f};
}

[[nodiscard]] bool Overlap(const Rect& _a, const Rect& _b)
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

} // namespace

// MvpPlan S2.5: the map's names stay readable when marks crowd together.
TEST_CLASS(MapLabelsTests)
{
public:
  TEST_METHOD(MarksFarApartAreNamedOneByOne)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const std::vector<MapLabel> labels = GameApp::LabelBodies(arden, Spread(), MARK_RADIUS_PIXELS, MERGE_PIXELS);
    Assert::AreEqual(BODY_COUNT, labels.size());
    Assert::IsTrue(labels[HALLA].text == "Halla");
    Assert::IsTrue(labels[FARPOINT].text == "Farpoint");
    Assert::AreEqual(106.0, static_cast<double>(labels[HALLA].rightPixels), 1e-6);
  }

  TEST_METHOD(AWholeGroupInOnePlaceIsNamedForTheGroup)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    std::vector<std::optional<Point>> points = Spread();
    points[HALLA] = Point{1'000.0f, 500.0f};
    points[BRASK] = Point{1'010.0f, 504.0f};
    points[TUVE] = Point{1'030.0f, 506.0f};

    const std::vector<MapLabel> labels = GameApp::LabelBodies(arden, points, MARK_RADIUS_PIXELS, MERGE_PIXELS);
    Assert::IsTrue(Texts(labels) == std::vector<std::string>{"Home", "Vesper Works", "Vesper Cut", "Ashfall", "Pale Harbor", "Farpoint"});
    Assert::IsTrue(labels[0].bodies == std::vector<std::size_t>{HALLA, BRASK, TUVE});
    Assert::AreEqual(994.0, static_cast<double>(labels[0].leftPixels), 1e-6);
    Assert::AreEqual(1'036.0, static_cast<double>(labels[0].rightPixels), 1e-6);
    Assert::AreEqual(503.333, static_cast<double>(labels[0].centerYPixels), 1e-3);
  }

  // A chain of marks each close to the next is one cluster, even where its ends are far apart.
  TEST_METHOD(GroupsAndPartsOfGroupsShareALabel)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    std::vector<std::optional<Point>> points = Spread();
    for (const std::size_t body : {HALLA, BRASK, TUVE})
    {
      points[body] = Point{500.0f, 500.0f};
    }
    points[VESPER_WORKS] = Point{540.0f, 500.0f};
    points[VESPER_CUT] = Point{580.0f, 500.0f};
    points[ASHFALL] = Point{620.0f, 500.0f};
    points[PALE_HARBOR] = Point{660.0f, 500.0f};

    const std::vector<MapLabel> labels = GameApp::LabelBodies(arden, points, MARK_RADIUS_PIXELS, MERGE_PIXELS);
    Assert::IsTrue(Texts(labels) == std::vector<std::string>{"Home, Vesper, Pale Harbor", "Farpoint"});
  }

  TEST_METHOD(ABodyNotDrawnIsNotNamed)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    std::vector<std::optional<Point>> points = Spread();
    points[PALE_HARBOR].reset();
    points[FARPOINT] = Point{100.0f, 300.0f}; // on Halla, which is still drawn

    const std::vector<MapLabel> labels = GameApp::LabelBodies(arden, points, MARK_RADIUS_PIXELS, MERGE_PIXELS);
    Assert::IsTrue(labels[0].text == "Halla, Farpoint");
    Assert::AreEqual(std::size_t{6}, labels.size());
  }

  TEST_METHOD(ALabelGoesRightThenLeftThenNowhere)
  {
    const std::vector<MapLabel> labels = {
      {"first", 90.0f, 110.0f, 100.0f, {0}},
      {"second", 140.0f, 160.0f, 100.0f, {1}}, // its right is free
      {"third", 110.0f, 130.0f, 100.0f, {2}},  // its right is taken by the first: left of its marks
      {"fourth", 120.0f, 140.0f, 105.0f, {3}}, // taken on both sides
    };
    const std::vector<NeuronClient::Size> sizes = {{40.0f, 20.0f}, {40.0f, 20.0f}, {10.0f, 20.0f}, {40.0f, 20.0f}};
    const std::vector<std::optional<Rect>> placed = GameApp::PlaceLabels(labels, sizes, 5.0f);

    Assert::IsTrue(placed[0] == Rect{115.0f, 90.0f, 155.0f, 110.0f});
    Assert::IsTrue(placed[1] == Rect{165.0f, 90.0f, 205.0f, 110.0f});
    Assert::IsTrue(placed[2] == Rect{95.0f, 90.0f, 105.0f, 110.0f});
    Assert::IsFalse(placed[3].has_value());
  }

  // What the workbench draws for the whole system: no name over another, and the Pale named once.
  TEST_METHOD(TheWholeSystemHasNoNameOverAnother)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const NeuronClient::Size viewport = {1'900.0f, 800.0f};
    const GameApp::Framing framing =
      GameApp::FrameFor(GameApp::FramingKind::WholeSystem, arden, 0.0, static_cast<double>(viewport.width / viewport.height));
    NeuronClient::Camera camera;
    camera.Frame(framing.center, framing.widthMeters, viewport);

    std::vector<std::optional<Point>> points(arden.BodyCount());
    for (std::size_t body = 0; body < arden.BodyCount(); ++body)
    {
      const CommonLogic::Vec2 position = arden.BodyPositionAt(CommonLogic::BodyId{static_cast<std::uint16_t>(body)}, 0.0);
      points[body] = camera.ToScreen({position.x, position.y});
    }
    const std::vector<MapLabel> labels = GameApp::LabelBodies(arden, points, MARK_RADIUS_PIXELS, MERGE_PIXELS);
    std::vector<NeuronClient::Size> sizes;
    sizes.reserve(labels.size());
    for (const MapLabel& label : labels)
    {
      sizes.push_back(Measure(label.text));
    }
    const std::vector<std::optional<Rect>> placed = GameApp::PlaceLabels(labels, sizes, MARK_RADIUS_PIXELS);

    Assert::IsTrue(Texts(labels) == std::vector<std::string>{"Home, Vesper", "The Pale"});
    Assert::IsTrue(std::ranges::all_of(placed, [](const std::optional<Rect>& _rect) { return _rect.has_value(); }));
    for (std::size_t a = 0; a < placed.size(); ++a)
    {
      for (std::size_t b = a + 1; b < placed.size(); ++b)
      {
        const std::optional<Rect>& first = placed[a];
        const std::optional<Rect>& second = placed[b];
        Assert::IsFalse(first.has_value() && second.has_value() && Overlap(*first, *second));
      }
    }
  }

  // MvpPlan S5.4 (ADR-021): a label takes neither a side that would cover a drawn mark, the sun's
  // among them, nor one that would run past the edge of the map; refused on both, it is not drawn.
  TEST_METHOD(ALabelIsKeptClearOfMarksAndInsideTheMap)
  {
    std::vector<MapLabel> labels(1);
    labels[0].leftPixels = 490.0f;
    labels[0].rightPixels = 510.0f;
    labels[0].centerYPixels = 300.0f;
    const std::vector<NeuronClient::Size> sizes = {{100.0f, 20.0f}};
    const Rect bounds = {0.0f, 0.0f, 1'000.0f, 800.0f};

    // Free on both sides: to the right, as PlaceLabels puts it.
    const auto free = GameApp::PlaceLabelsClear(labels, sizes, 5.0f, bounds, {});
    Assert::IsTrue(free[0] == Rect{515.0f, 290.0f, 615.0f, 310.0f});

    // A sun to the right: to the left instead.
    const std::vector<Rect> sun = {{560.0f, 285.0f, 580.0f, 315.0f}};
    const auto left = GameApp::PlaceLabelsClear(labels, sizes, 5.0f, bounds, sun);
    Assert::IsTrue(left[0] == Rect{385.0f, 290.0f, 485.0f, 310.0f});

    // Near the right edge, the right side would run past it: to the left.
    labels[0].leftPixels = 930.0f;
    labels[0].rightPixels = 950.0f;
    const auto edge = GameApp::PlaceLabelsClear(labels, sizes, 5.0f, bounds, {});
    Assert::IsTrue(edge[0] == Rect{825.0f, 290.0f, 925.0f, 310.0f});

    // A mark on the left as well: no room, and the label is not drawn.
    const std::vector<Rect> crowded = {{850.0f, 295.0f, 860.0f, 305.0f}};
    Assert::IsFalse(GameApp::PlaceLabelsClear(labels, sizes, 5.0f, bounds, crowded)[0].has_value());

    // PlaceLabels is the same with no edge and no marks: the right side, past the map or not.
    Assert::IsTrue(GameApp::PlaceLabels(labels, sizes, 5.0f)[0] == Rect{955.0f, 290.0f, 1'055.0f, 310.0f});
  }
};

} // namespace GameAppTests
