#include "pch.h"

#include "Layout.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::HitTarget;
using NeuronClient::Point;
using NeuronClient::Rect;

namespace NeuronClientTests
{

namespace
{

// Ten pixels to the millimetre makes every size in these tests readable in both units.
constexpr double PIXELS_PER_MILLIMETER = 10.0;

[[nodiscard]] NeuronClient::ScreenMetrics TenPerMillimeter()
{
  return {PIXELS_PER_MILLIMETER, true};
}

[[nodiscard]] Rect Around(Point _center, float _halfPixels)
{
  return {_center.x - _halfPixels, _center.y - _halfPixels, _center.x + _halfPixels, _center.y + _halfPixels};
}

[[nodiscard]] HitTarget MarkAt(std::uint64_t _id, Point _center)
{
  const Rect visual = Around(_center, 15.0f); // 3 mm across
  return {_id, visual, NeuronClient::TargetFor(visual, 90.0f)};
}

} // namespace

// MvpPlan S2.4: layout and hit testing.
TEST_CLASS(LayoutTests)
{
public:
  TEST_METHOD(TheSizeClassFollowsTheWidthInMillimeters)
  {
    const NeuronClient::ScreenMetrics metrics = TenPerMillimeter();
    Assert::IsTrue(NeuronClient::SizeClassFor(1'799.0f, metrics) == NeuronClient::SizeClass::OneColumn);
    Assert::IsTrue(NeuronClient::SizeClassFor(1'800.0f, metrics) == NeuronClient::SizeClass::TwoPanes);
    Assert::IsTrue(NeuronClient::SizeClassFor(2'900.0f, metrics) == NeuronClient::SizeClass::TwoPanes);
    Assert::IsTrue(NeuronClient::SizeClassFor(2'901.0f, metrics) == NeuronClient::SizeClass::ThreePanes);
    Assert::AreEqual(std::size_t{2}, NeuronClient::PaneCount(NeuronClient::SizeClass::TwoPanes));
  }

  // ADR-048: a 13-inch laptop used with a keyboard gets the desktop's three panes; held as a tablet, the
  // same width keeps two.
  TEST_METHOD(UsedWithAPointerThreePanesStartNarrower)
  {
    NeuronClient::ScreenMetrics metrics = TenPerMillimeter();
    Assert::IsTrue(metrics.interaction == NeuronClient::InteractionMode::Touch, L"Touch where nothing says otherwise");
    const float laptop = 2'860.0f; // a 13.3-inch 16:10 panel, 286 mm wide
    Assert::IsTrue(NeuronClient::SizeClassFor(laptop, metrics) == NeuronClient::SizeClass::TwoPanes);
    metrics.interaction = NeuronClient::InteractionMode::Mouse;
    Assert::IsTrue(NeuronClient::SizeClassFor(laptop, metrics) == NeuronClient::SizeClass::ThreePanes);
    Assert::IsTrue(NeuronClient::SizeClassFor(2'500.0f, metrics) == NeuronClient::SizeClass::ThreePanes);
    Assert::IsTrue(NeuronClient::SizeClassFor(2'499.0f, metrics) == NeuronClient::SizeClass::TwoPanes);
    // The phone's column does not move: a narrow window is a narrow window, however it is used.
    Assert::IsTrue(NeuronClient::SizeClassFor(1'799.0f, metrics) == NeuronClient::SizeClass::OneColumn);
  }

  TEST_METHOD(AThreeMillimeterMarkHasANineMillimeterTarget)
  {
    const HitTarget mark = MarkAt(1, {500, 500});
    Assert::AreEqual(90.0, static_cast<double>(mark.target.Width()), 1e-4);
    Assert::AreEqual(90.0, static_cast<double>(mark.target.Height()), 1e-4);
    Assert::IsTrue(mark.target.Center() == Point{500, 500});

    const std::array<HitTarget, 1> targets = {mark};
    Assert::IsTrue(NeuronClient::HitTest(targets, {544, 500}) == std::uint64_t{1}); // 4.4 mm off: still the mark
    Assert::IsFalse(NeuronClient::HitTest(targets, {546, 500}).has_value());        // 4.6 mm off: nothing
  }

  TEST_METHOD(SomethingLargerThanATargetKeepsItsOwnSize)
  {
    const Rect button = {0, 0, 300, 120};
    Assert::IsTrue(NeuronClient::TargetFor(button, 90.0f) == button);
  }

  // Two marks 5 mm apart: their targets overlap, and each keeps the touches nearer to it.
  TEST_METHOD(OverlappingTargetsGoToTheNearestMark)
  {
    const std::array<HitTarget, 2> targets = {MarkAt(1, {500, 500}), MarkAt(2, {550, 500})};
    Assert::IsTrue(NeuronClient::HitTest(targets, {520, 500}) == std::uint64_t{1});
    Assert::IsTrue(NeuronClient::HitTest(targets, {530, 500}) == std::uint64_t{2});
    Assert::IsTrue(NeuronClient::HitTest(targets, {470, 500}) == std::uint64_t{1});
  }

  TEST_METHOD(OnATieTheOneDrawnLastWins)
  {
    const std::array<HitTarget, 2> targets = {MarkAt(1, {500, 500}), MarkAt(2, {500, 500})};
    Assert::IsTrue(NeuronClient::HitTest(targets, {500, 500}) == std::uint64_t{2});
  }

  // ADR-022: a target on the overlay takes the touch from the page under it, whatever is nearer.
  TEST_METHOD(TheHighestLayerUnderATouchWins)
  {
    HitTarget page = MarkAt(1, {500, 500});
    HitTarget cover = {2, {0, 0, 1'000, 1'000}, {0, 0, 1'000, 1'000}, NeuronClient::HitLayer::OverlayCover};
    HitTarget content = MarkAt(3, {700, 700});
    content.layer = NeuronClient::HitLayer::OverlayContent;
    const std::array<HitTarget, 3> targets = {content, page, cover};
    Assert::IsTrue(NeuronClient::HitTest(targets, {500, 500}) == std::uint64_t{2});
    Assert::IsTrue(NeuronClient::HitTest(targets, {700, 700}) == std::uint64_t{3});
    Assert::IsTrue(NeuronClient::HitTest(std::span(targets).first(2), {500, 500}) == std::uint64_t{1});
  }

  TEST_METHOD(RowsArePagedWhole)
  {
    const std::vector<float> rows = {30, 30, 30, 30, 30};
    const std::vector<std::size_t> pages = NeuronClient::Paginate(rows, 70.0f, 5.0f);
    Assert::IsTrue(pages == std::vector<std::size_t>{0, 2, 4});

    // A row taller than a page has a page to itself; the rows around it are not lost.
    const std::vector<float> tall = {10, 100, 10};
    Assert::IsTrue(NeuronClient::Paginate(tall, 70.0f, 5.0f) == std::vector<std::size_t>{0, 1, 2});

    Assert::IsTrue(NeuronClient::Paginate({}, 70.0f, 5.0f) == std::vector<std::size_t>{0});
  }

  TEST_METHOD(AGridDividesItsAreaWithGaps)
  {
    const std::vector<Rect> cells = NeuronClient::GridCells({0, 0, 100, 100}, 2, 2, 10.0f);
    Assert::AreEqual(std::size_t{4}, cells.size());
    Assert::IsTrue(cells[0] == Rect{0, 0, 45, 45});
    Assert::IsTrue(cells[3] == Rect{55, 55, 100, 100});
    Assert::AreEqual(std::size_t{3}, NeuronClient::Columns({0, 0, 100, 10}, 3, 5.0f).size());
  }
};

} // namespace NeuronClientTests
