#include "pch.h"

#include "Arden.h"
#include "Briefing.h"
#include "DrawList.h"
#include "Flight.h"
#include "Framing.h"
#include "Input.h"
#include "Ledger.h"
#include "Order.h"
#include "MapCaption.h"
#include "MapScreen.h"
#include "MapSubject.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Track.h"
#include "Tuning.h"
#include "Ui.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Vec2;
using GameApp::MapSubject;
using NeuronClient::InputEvent;
using NeuronClient::Rect;

namespace GameAppTests
{

namespace
{

constexpr NeuronClient::Size DESKTOP_PANE = {1'700.0f, 2'600.0f}; // the third pane of a desktop, at 10 px to the mm
constexpr NeuronClient::Size DESKTOP = {5'200.0f, 2'900.0f};
constexpr NeuronClient::Size PHONE = {700.0f, 1'500.0f};
constexpr std::uint16_t CONTACT_8 = 8;
constexpr std::uint16_t CONTACT_7 = 7;

[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = _style.singleLine ? 1.0f : std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

[[nodiscard]] BodyId Body(const CommonLogic::StarSystem& _system, const char* _name)
{
  const std::optional<BodyId> body = _system.FindBody(_name);
  Assert::IsTrue(body.has_value());
  return body.value_or(BodyId{});
}

/// The owner's moment of Interface.md 15, built by hand, since a client test cannot run the server:
/// Mon 07:03, you aboard the court ship on its way to Vesper Works, contact 8 burning hard and
/// braking 1.5 million km out from Vesper, contact 7 in sight further out, the Vesper Guard at
/// Vesper Works and the Home Squadron at Halla.
class OwnersMoment
{
public:
  OwnersMoment()
    : m_arden(CommonLogic::MakeArden())
  {
    const BodyId halla = Body(m_arden, "Halla");
    const BodyId vesper = Body(m_arden, "Vesper Works");
    const BodyId cut = Body(m_arden, "Vesper Cut");
    m_now = SimTime::Start() + SimDuration::Minutes(3);
    const double seconds = m_now.InSeconds();
    const Vec2 works = m_arden.BodyPositionAt(vesper, seconds);

    m_view.SetCover({CommonLogic::SensorCover{vesper,
                                              {CommonLogic::VESPER_WORKS_HARD_BURN_REACH_AU * CommonLogic::METERS_PER_AU,
                                               CommonLogic::VESPER_WORKS_LOW_BURN_REACH_AU * CommonLogic::METERS_PER_AU,
                                               CommonLogic::VESPER_WORKS_COASTING_REACH_KILOMETERS * CommonLogic::METERS_PER_KILOMETER}}});
    Contact(CONTACT_8, works + Vec2{1.0e9, 1.1e9}, {-2.0e4, -2.2e4}, {13.0, 14.0}, true, 8, 10);
    Contact(CONTACT_7, works + Vec2{-6.0e10, -2.0e10}, {1.5e4, 0.5e4}, {3.0, 1.0}, false, 2, 4);

    CommonLogic::ForceReport guard;
    guard.force = ForceId{2};
    guard.strengthPoints = 3;
    guard.body = vesper;
    m_view.Receive(guard, SimTime::Start(), SimTime::Start());
    CommonLogic::ForceReport squadron;
    squadron.force = ForceId{3};
    squadron.strengthPoints = 5;
    squadron.body = halla;
    m_view.Receive(squadron, SimTime::Start(), SimTime::Start());

    m_brief.forces = {{ForceId{2}, CommonLogic::PlaceId{4}, "the Vesper Guard"},
                      {ForceId{3}, CommonLogic::PlaceId{5}, "the Home Squadron"}};
    CommonLogic::BriefRegion region;
    region.name = "Vesper";
    region.governor = vesper;
    region.settlements = {{vesper, CommonLogic::SettlementKind::Developed}, {cut, CommonLogic::SettlementKind::Outpost}};
    m_brief.regions.push_back(region);

    // You left Halla four days before and arrive at Vesper Works a little after the moment.
    const std::optional<CommonLogic::Flight> flight =
      CommonLogic::PlanFlight(m_arden, halla, vesper, m_now - SimDuration::Days(4), CommonLogic::FlightProfile{});
    Assert::IsTrue(flight.has_value());
    m_seat = CommonLogic::SeatLocation{halla, flight};
  }

  [[nodiscard]] GameApp::SeatFeed Feed() const
  {
    GameApp::SeatFeed feed;
    feed.view = &m_view;
    feed.brief = &m_brief;
    feed.system = &m_arden;
    feed.now = m_now;
    feed.location = m_seat;
    return feed;
  }
  [[nodiscard]] const CommonLogic::StarSystem& Arden() const noexcept
  {
    return m_arden;
  }
  [[nodiscard]] SimTime Now() const noexcept
  {
    return m_now;
  }

private:
  void Contact(std::uint16_t _id, Vec2 _at, Vec2 _velocity, Vec2 _acceleration, bool _braking, std::int32_t _low, std::int32_t _high)
  {
    CommonLogic::TrackReport report;
    report.contact = ForceId{_id};
    report.inView = true;
    report.lightLeft = m_now - SimDuration::Minutes(4);
    report.positionMeters = _at;
    report.velocityMetersPerSecond = _velocity;
    report.accelerationMetersPerSecondSquared = _acceleration;
    report.brightness = CommonLogic::Brightness::HardBurn;
    report.braking = _braking;
    report.strengthLowPoints = _low;
    report.strengthHighPoints = _high;
    m_view.Receive(report, m_now - SimDuration::Minutes(1));
  }

  CommonLogic::StarSystem m_arden;
  CommonLogic::PlaceView m_view;
  CommonLogic::SeatBrief m_brief;
  CommonLogic::SeatLocation m_seat;
  SimTime m_now;
};

/// Frames of the map alone, filling a viewport, and what each drew.
class MapHarness
{
public:
  explicit MapHarness(NeuronClient::Size _viewport)
    : m_ui(FakeMeasure),
      m_viewport(_viewport)
  {
  }

  GameApp::MapResult Frame(const GameApp::SeatFeed& _feed, const std::vector<InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {10.0, true}, _input}, m_draw);
    const GameApp::MapResult result = m_map.Show(m_ui, m_ui.Bounds(), _feed);
    m_ui.End();
    return result;
  }

  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(),
                               [_text](const NeuronClient::TextItem& _item) { return _item.text.find(_text) != std::wstring::npos; });
  }
  [[nodiscard]] const NeuronClient::TextItem* Text(std::wstring_view _text) const
  {
    const auto found = std::ranges::find_if(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
    return found != m_draw.Texts().end() ? &*found : nullptr;
  }
  [[nodiscard]] InputEvent Tap(std::wstring_view _text) const
  {
    const NeuronClient::TextItem* item = Text(_text);
    if (item == nullptr)
    {
      throw std::logic_error("Nothing with that text was drawn.");
    }
    return TapAt(item->bounds.Center());
  }
  [[nodiscard]] static InputEvent TapAt(NeuronClient::Point _point)
  {
    InputEvent event;
    event.kind = NeuronClient::InputKind::Tap;
    event.position = _point;
    return event;
  }

  /// Taps "+" _times, each on its own frame, as a player would.
  void ZoomIn(const GameApp::SeatFeed& _feed, int _times)
  {
    for (int time = 0; time < _times; ++time)
    {
      static_cast<void>(Frame(_feed, {Tap(L"+")}));
    }
    static_cast<void>(Frame(_feed));
  }

  GameApp::MapScreen& Map() noexcept
  {
    return m_map;
  }

  [[nodiscard]] const NeuronClient::DrawList& Drawn() const noexcept
  {
    return m_draw;
  }

private:
  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  GameApp::MapScreen m_map;
  NeuronClient::Size m_viewport;
};

[[nodiscard]] bool Overlap(const Rect& _a, const Rect& _b) noexcept
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

void AssertTextClearsPlanets(const MapHarness& _harness)
{
  for (const auto& planet : _harness.Drawn().Shapes())
  {
    if (planet.kind < NeuronClient::ShapeKind::OceanFront || planet.kind > NeuronClient::ShapeKind::IceBehind)
    {
      continue;
    }
    Rect footprint{planet.x0, planet.y0, planet.x1, planet.y1};
    for (const auto& glow : _harness.Drawn().Shapes())
    {
      if (glow.kind == NeuronClient::ShapeKind::Glow && std::abs((planet.x0 + planet.x1) - (glow.x0 + glow.x1)) < 0.1f &&
          std::abs((planet.y0 + planet.y1) - (glow.y0 + glow.y1)) < 0.1f)
      {
        footprint = {glow.x0, glow.y0, glow.x1, glow.y1};
      }
    }
    for (const auto& text : _harness.Drawn().Texts())
    {
      Assert::IsFalse(Overlap(text.bounds, footprint), (L"Planet overlaps text: " + text.text).c_str());
    }
  }
}

} // namespace

// MvpPlan S4.17: the map in the redesign (Interface.md 8).
TEST_CLASS(MapScreenTests)
{
public:
  TEST_METHOD(TheSystemShortcutFitsOrbitsAndLocalReturnsToReadableWorlds)
  {
    const OwnersMoment moment;
    MapHarness harness(DESKTOP);
    static_cast<void>(harness.Frame(moment.Feed()));
    static_cast<void>(harness.Frame(moment.Feed(), {harness.Tap(L"System")}));
    static_cast<void>(harness.Frame(moment.Feed()));
    Assert::IsTrue(harness.Map().Framed() == GameApp::FramingKind::WholeSystem);
    Assert::IsFalse(harness.Shows(L"Local view · magnified"));
    double radius = 0.0;
    for (std::size_t index = 0; index < moment.Arden().GroupCount(); ++index)
    {
      radius = std::max(radius, moment.Arden().GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)}).orbit.radiusMeters);
    }
    Assert::IsTrue(harness.Map().View().WidthMeters() > radius * 2.0);
    static_cast<void>(harness.Frame(moment.Feed(), {harness.Tap(L"Local")}));
    static_cast<void>(harness.Frame(moment.Feed()));
    Assert::IsTrue(harness.Map().View().WidthMeters() < CommonLogic::METERS_PER_AU * 0.01);
    std::size_t materials = 0;
    for (const auto& shape : harness.Drawn().Shapes())
    {
      const auto kind = static_cast<std::uint32_t>(shape.kind);
      if (kind >= 4 && kind <= 9 && shape.x1 - shape.x0 > 20.0f)
      {
        ++materials;
      }
    }
    Assert::IsTrue(materials >= 3, L"The main local scene must show readable planetary materials.");
  }

  TEST_METHOD(SignalsAreFaintByDefaultAndEveryActiveRecordCanBeSelected)
  {
    const OwnersMoment moment;
    auto feed = moment.Feed();
    feed.location = CommonLogic::SeatLocation{Body(*feed.system, "Vesper Works"), std::nullopt};
    CommonLogic::PlaceView view = *feed.view;
    feed.view = &view;
    CommonLogic::SeatBrief brief = *feed.brief;
    brief.regions[0].region = CommonLogic::PlaceId{1};
    CommonLogic::BriefRegion distant;
    distant.region = CommonLogic::PlaceId{2};
    distant.name = "Distant command";
    brief.regions.push_back(distant);
    feed.brief = &brief;
    for (std::uint64_t id = 1; id <= 3; ++id)
    {
      CommonLogic::Order order;
      order.id = id;
      order.recipient = CommonLogic::PlaceId{static_cast<std::uint16_t>(id)};
      order.sent = feed.now;
      CommonLogic::OrderMoments moments;
      moments.lands = feed.now + SimDuration::Minutes(5);
      moments.acknowledged = moments.lands + SimDuration::Minutes(5);
      const auto start = feed.location.PositionAt(*feed.system, feed.now.InSeconds());
      moments.path = CommonLogic::OrderPath{start, start + Vec2{100, 100}, start};
      view.Record(order, moments);
    }
    MapHarness harness(DESKTOP);
    static_cast<void>(harness.Frame(feed));
    Assert::IsTrue(harness.Shows(L"Signals 3"));
    Assert::IsTrue(harness.Shows(L"Commands 3"));
    Assert::IsTrue(harness.Shows(L"Signal link detail"));
    std::size_t envelopes = 0;
    for (const auto& shape : harness.Drawn().Shapes())
    {
      if (shape.kind == NeuronClient::ShapeKind::Box && shape.thickness > 0.0f && shape.color[3] >= 0.24f && shape.color[3] <= 0.31f)
      {
        ++envelopes;
      }
    }
    Assert::IsTrue(envelopes >= 3, L"Each command needs its faint hollow envelope, including overlapping commands.");
    for (const NeuronClient::Size viewport : {DESKTOP, DESKTOP_PANE, PHONE})
    {
      MapHarness labelsHarness(viewport);
      static_cast<void>(labelsHarness.Frame(feed));
      for (const std::wstring_view framing : {L"Local", L"System", L"Fit activity"})
      {
        static_cast<void>(labelsHarness.Frame(feed, {labelsHarness.Tap(framing)}));
        static_cast<void>(labelsHarness.Frame(feed));
        Assert::IsTrue(labelsHarness.Shows(L"3 signals"));
        AssertTextClearsPlanets(labelsHarness);
      }
    }
    static_cast<void>(harness.Frame(feed, {harness.Tap(L"Signals 3")}));
    static_cast<void>(harness.Frame(feed));
    Assert::IsFalse(harness.Shows(L"Signal link detail"));
    Assert::IsTrue(harness.Shows(L"Commands 3"), L"Visibility must not discard the transit records.");
    const auto second = std::ranges::find_if(harness.Drawn().Texts(), [](const NeuronClient::TextItem& _item)
                                             { return _item.text.starts_with(L"Request detail → Distant command"); });
    Assert::IsTrue(second != harness.Drawn().Texts().end());
    const std::wstring row = second->text;
    static_cast<void>(harness.Frame(feed, {harness.Tap(row)}));
    static_cast<void>(harness.Frame(feed));
    Assert::IsTrue(harness.Shows(L"Signal link detail · Distant command"));
  }

  TEST_METHOD(OverlappingSignalsCanBePickedIndividuallyAndRoutesUseTheSameSelection)
  {
    const OwnersMoment moment;
    auto feed = moment.Feed();
    feed.location = CommonLogic::SeatLocation{Body(*feed.system, "Vesper Works"), std::nullopt};
    CommonLogic::PlaceView view = *feed.view;
    feed.view = &view;
    const Vec2 works = feed.system->BodyPositionAt(Body(*feed.system, "Vesper Works"), feed.now.InSeconds());
    for (std::uint64_t id = 11; id <= 12; ++id)
    {
      CommonLogic::Order order;
      order.id = id;
      order.kind = id == 11 ? CommonLogic::OrderKind::AskForDetail : CommonLogic::OrderKind::SetAcceptedOdds;
      order.sent = feed.now;
      CommonLogic::OrderMoments moments;
      moments.lands = feed.now + SimDuration::Minutes(5);
      moments.acknowledged = moments.lands + SimDuration::Minutes(5);
      moments.path = CommonLogic::OrderPath{works + Vec2{-30.0e6, -100.0e6}, works + Vec2{250.0e6, -100.0e6}, works};
      view.Record(order, moments);
    }
    MapHarness harness(DESKTOP);
    static_cast<void>(harness.Frame(feed));
    static_cast<void>(harness.Frame(feed));
    Assert::IsTrue(harness.Shows(L"2 signals"), L"No cluster count");
    static_cast<void>(harness.Frame(feed, {harness.Tap(L"2 signals")}));
    static_cast<void>(harness.Frame(feed));
    Assert::IsTrue(harness.Shows(L"Overlapping signals"), L"No chooser after selecting the count label");
    InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    static_cast<void>(harness.Frame(feed, {escape}));
    static_cast<void>(harness.Frame(feed));
    static_cast<void>(harness.Frame(feed, {harness.Tap(L"Overview")}));
    static_cast<void>(harness.Frame(feed));
    const auto envelope = std::ranges::find_if(
      harness.Drawn().Shapes(), [](const auto& _shape)
      { return _shape.kind == NeuronClient::ShapeKind::Box && _shape.thickness > 0 && std::abs(_shape.color[3] - 0.27f) < 1e-4f; });
    if (envelope == harness.Drawn().Shapes().end())
    {
      throw std::logic_error("No signal cluster drawn");
    }
    const NeuronClient::Point at{(envelope->x0 + envelope->x1) * 0.5f, (envelope->y0 + envelope->y1) * 0.5f};
    static_cast<void>(harness.Frame(feed, {MapHarness::TapAt(at)}));
    static_cast<void>(harness.Frame(feed));
    Assert::IsTrue(harness.Shows(L"Overlapping signals"), L"No chooser after selecting cluster");
    static_cast<void>(harness.Frame(feed, {harness.Tap(L"Change fight limit → Vesper")}));
    static_cast<void>(harness.Frame(feed));
    Assert::IsTrue(harness.Map().SelectedOrder() == std::uint64_t{12}, L"Signal identity was not selected");
    Assert::IsTrue(harness.Shows(L"Expected confirmation"), L"No timing in inspector");

    // An isolated route remains directly pickable away from both the glyph and its endpoints.
    CommonLogic::Message acknowledgement;
    acknowledgement.payload = CommonLogic::Acknowledgement{11};
    view.Receive(acknowledgement, feed.now);
    static_cast<void>(harness.Frame(feed));
    static_cast<void>(harness.Frame(feed, {harness.Tap(L"Overview")}));
    static_cast<void>(harness.Frame(feed));
    const auto route = std::ranges::find_if(harness.Drawn().Shapes(),
                                            [&](const auto& _shape)
                                            {
                                              return _shape.kind == NeuronClient::ShapeKind::Segment &&
                                                     std::abs(_shape.color[3] - 0.24f) < 1e-4f &&
                                                     std::abs((_shape.x0 + _shape.x1) * 0.5f - at.x) > 160.0f;
                                            });
    if (route == harness.Drawn().Shapes().end())
    {
      throw std::logic_error("No pickable signal route drawn");
    }
    const NeuronClient::Point along{(route->x0 + route->x1) * 0.5f, (route->y0 + route->y1) * 0.5f};
    static_cast<void>(harness.Frame(feed, {MapHarness::TapAt(along)}));
    static_cast<void>(harness.Frame(feed));
    Assert::IsTrue(harness.Map().SelectedOrder() == std::uint64_t{12});
  }

  // Interface.md 8.1: choosing a card chooses its contact on the map, which frames it.
  TEST_METHOD(ChoosingACardChoosesItsContact)
  {
    const OwnersMoment moment;
    MapHarness harness(DESKTOP_PANE);
    // Home asked for before the first frame is shown rather than your region, Vesper.
    harness.Map().Frame(GameApp::FramingKind::Neighborhood);
    static_cast<void>(harness.Frame(moment.Feed()));
    Assert::IsTrue(harness.Map().Framed() == GameApp::FramingKind::Neighborhood);

    harness.Map().Choose(MapSubject::OfContact(ForceId{CONTACT_8}));
    static_cast<void>(harness.Frame(moment.Feed()));
    const std::optional<GameApp::MapMark> chosen = harness.Map().Selected();
    Assert::IsTrue(chosen.has_value() && chosen->kind == GameApp::MapMarkKind::Track && chosen->index == CONTACT_8);
    // Individual selections retain local zoom and move to the reported contact.
    Assert::IsFalse(harness.Map().Framed().has_value());
    // Its caption names it, in bold.
    const NeuronClient::TextItem* caption = harness.Text(L"Contact 8");
    Assert::IsTrue(caption != nullptr && caption->style.weight == NeuronClient::FontWeight::Bold);

    // Chosen again while in view, it keeps the width and comes to the middle.
    const double width = harness.Map().View().WidthMeters();
    harness.Map().Choose(MapSubject::OfContact(ForceId{CONTACT_8}));
    static_cast<void>(harness.Frame(moment.Feed()));
    Assert::AreEqual(width, harness.Map().View().WidthMeters(), width * 1e-12);

    // At that width it is a few pixels from Vesper's marks, and its label has no room. Zoomed in,
    // its label is placed first, in bold (Interface.md 8.1, 8.3).
    harness.ZoomIn(moment.Feed(), 4);
    const NeuronClient::TextItem* label = harness.Text(L"Contact 8 · in sight");
    Assert::IsTrue(label != nullptr && label->style.weight == NeuronClient::FontWeight::Bold);
  }

  // A region's group has no mark: its bodies are framed, and nothing is chosen.
  TEST_METHOD(ChoosingAGroupFramesItsBodies)
  {
    const OwnersMoment moment;
    MapHarness harness(DESKTOP_PANE);
    harness.Map().Choose(MapSubject::OfContact(ForceId{CONTACT_8}));
    static_cast<void>(harness.Frame(moment.Feed()));
    const std::optional<CommonLogic::GroupId> pale = moment.Arden().FindGroup("The Pale");
    Assert::IsTrue(pale.has_value());
    harness.Map().Choose(MapSubject::OfGroup(pale.value_or(CommonLogic::GroupId{})));
    static_cast<void>(harness.Frame(moment.Feed()));
    Assert::IsFalse(harness.Map().Selected().has_value());
    Assert::IsFalse(harness.Map().Framed().has_value());
    Assert::IsTrue(harness.Map().View().WidthMeters() < CommonLogic::METERS_PER_AU * 0.01);
  }

  // Labels clear marks and the actual rendered planetary glow across framings, tilted and flat.
  TEST_METHOD(AtTheOwnersMomentNoLabelCoversAMark)
  {
    const OwnersMoment moment;
    for (const NeuronClient::Size viewport : {DESKTOP, DESKTOP_PANE, PHONE})
    {
      for (const bool flat : {false, true})
      {
        for (const std::wstring_view framing : {L"Local", L"System", L"Fit activity"})
        {
          MapHarness harness(viewport);
          harness.Map().Choose(MapSubject::OfContact(ForceId{CONTACT_8}));
          static_cast<void>(harness.Frame(moment.Feed()));
          static_cast<void>(harness.Frame(moment.Feed(), {harness.Tap(framing)}));
          if (flat)
          {
            static_cast<void>(harness.Frame(moment.Feed(), {harness.Tap(L"2D")}));
          }
          static_cast<void>(harness.Frame(moment.Feed()));
          Assert::IsFalse(harness.Map().PlacedLabels().empty());
          for (const Rect& label : harness.Map().PlacedLabels())
          {
            for (const Rect& mark : harness.Map().MarkVisuals())
            {
              Assert::IsFalse(Overlap(label, mark), L"a label covers a mark");
            }
          }
          AssertTextClearsPlanets(harness);
        }
      }
    }
  }

  // Interface.md 8.1 and 8.4: a contact chosen on the map is reported, so that the Briefing can open
  // its card; Details says the rest, with "Open its card".
  TEST_METHOD(ATapOnAContactChoosesItAndItsCardCanBeOpened)
  {
    const OwnersMoment moment;
    MapHarness harness(DESKTOP_PANE);
    // Chosen twice: framed, then brought to the middle, clear of the controls at the right edge.
    harness.Map().Choose(MapSubject::OfContact(ForceId{CONTACT_8}));
    static_cast<void>(harness.Frame(moment.Feed()));
    // Chosen twice: framed, then brought to the middle.
    harness.Map().Choose(MapSubject::OfContact(ForceId{CONTACT_8}));
    static_cast<void>(harness.Frame(moment.Feed()));
    harness.Map().Choose(MapSubject::OfContact(ForceId{CONTACT_8}));
    static_cast<void>(harness.Frame(moment.Feed()));
    // Zoomed in until no other mark's 9 mm target holds the touch, so that no chooser opens.
    harness.ZoomIn(moment.Feed(), 7);
    const std::optional<GameApp::MapMark> mark = harness.Map().Selected();
    Assert::IsTrue(mark.has_value());

    // A tap on its mark, where it was drawn, reports it chosen on the map.
    const GameApp::MapResult tapped = harness.Frame(moment.Feed(), {MapHarness::TapAt(mark.value_or(GameApp::MapMark{}).center)});
    Assert::IsTrue(tapped.chosen == MapSubject::OfContact(ForceId{CONTACT_8}));

    static_cast<void>(harness.Frame(moment.Feed(), {harness.Tap(L"Details")}));
    static_cast<void>(harness.Frame(moment.Feed()));
    Assert::IsTrue(harness.Shows(L"Its light left it at 06:59 and reached you at 07:02."));
    const GameApp::MapResult opened = harness.Frame(moment.Feed(), {harness.Tap(L"Open its card")});
    Assert::IsTrue(opened.openCard == ForceId{CONTACT_8});
  }

  // Interface.md 8.2 and 8.7: the legend names every shape, and the tilted view's rows only tilted.
  TEST_METHOD(TheLegendNamesTheShapes)
  {
    const OwnersMoment moment;
    MapHarness harness(PHONE);
    static_cast<void>(harness.Frame(moment.Feed()));
    static_cast<void>(harness.Frame(moment.Feed(), {harness.Tap(L"Legend")}));
    static_cast<void>(harness.Frame(moment.Feed()));
    for (const std::wstring_view row : {L"Ships in sight", L"Dark, course known: on its line, inside the wedge", L"A body",
                                        L"Grid: one square is the length shown below"})
    {
      Assert::IsTrue(harness.Shows(row));
    }
  }

  // Interface.md 8.5: + and - zoom and F cycles the framings, as the cluster's buttons do.
  TEST_METHOD(TheKeysZoomAndCycleTheFramings)
  {
    const OwnersMoment moment;
    MapHarness harness(DESKTOP_PANE);
    static_cast<void>(harness.Frame(moment.Feed()));
    const double width = harness.Map().View().WidthMeters();
    const auto key = [](NeuronClient::Key _key)
    {
      InputEvent event;
      event.kind = NeuronClient::InputKind::KeyDown;
      event.key = _key;
      return event;
    };
    static_cast<void>(harness.Frame(moment.Feed(), {key(NeuronClient::Key::Plus)}));
    Assert::AreEqual(width / 2.0, harness.Map().View().WidthMeters(), width * 1e-9);
    static_cast<void>(harness.Frame(moment.Feed(), {key(NeuronClient::Key::Minus)}));
    Assert::AreEqual(width, harness.Map().View().WidthMeters(), width * 1e-9);
    Assert::IsFalse(harness.Map().Framed().has_value(), L"a zoom leaves the framing");
    static_cast<void>(harness.Frame(moment.Feed(), {key(NeuronClient::Key::F)}));
    Assert::IsTrue(harness.Map().Framed() == GameApp::FramingKind::Neighborhood);
    static_cast<void>(harness.Frame(moment.Feed(), {key(NeuronClient::Key::F)}));
    Assert::IsTrue(harness.Map().Framed() == GameApp::FramingKind::TwoRegions);
  }
};

// D197, D199: every disc on the map by one rule from its true radius, at the map's zoom.
TEST_CLASS(DiscRadiusTests)
{
public:
  TEST_METHOD(TheOrderOfTrueRadiiHoldsAtEveryZoom)
  {
    // Valen, Hollin, then the moons by radius: bigger is drawn bigger, far out, at home and close in.
    const std::array<double, 6> radii = {CommonLogic::VALEN_RADIUS_KILOMETERS,         CommonLogic::HOLLIN_RADIUS_KILOMETERS,
                                         CommonLogic::VEIL_RADIUS_KILOMETERS,          CommonLogic::CRADLE_RADIUS_KILOMETERS,
                                         CommonLogic::TESSALY_REACH_RADIUS_KILOMETERS, CommonLogic::MARROW_RADIUS_KILOMETERS};
    for (const double zoom : {GameApp::MAP_ZOOM_SMALLEST, 1.0, GameApp::MAP_ZOOM_LARGEST})
    {
      for (std::size_t index = 1; index < radii.size(); ++index)
      {
        Assert::IsTrue(GameApp::DiscRadiusMillimeters(radii[index - 1], zoom) > GameApp::DiscRadiusMillimeters(radii[index], zoom),
                       L"A larger body is drawn larger");
      }
    }
    // At the home framing the sun is 9 mm, Hollin clearly smaller, and every moon clearly smaller still.
    const double sun = GameApp::DiscRadiusMillimeters(CommonLogic::VALEN_RADIUS_KILOMETERS, 1.0);
    const double hollin = GameApp::DiscRadiusMillimeters(CommonLogic::HOLLIN_RADIUS_KILOMETERS, 1.0);
    const double veil = GameApp::DiscRadiusMillimeters(CommonLogic::VEIL_RADIUS_KILOMETERS, 1.0);
    Assert::AreEqual(GameApp::STAR_HOME_RADIUS_MILLIMETERS, sun, 1e-9);
    Assert::IsTrue(hollin < sun * 0.7 && veil < hollin * 0.5);
  }

  TEST_METHOD(TheCurveRisesStrictlyAndIsHeldAtBothEnds)
  {
    double previous = 0.0;
    for (int doubling = 0; doubling <= 20; ++doubling)
    {
      const double disc = GameApp::DiscRadiusMillimeters(std::ldexp(1.0, doubling), 1.0);
      Assert::IsTrue(disc > previous, L"Strictly increasing in true radius");
      Assert::IsTrue(disc < GameApp::DISC_CAP_MILLIMETERS, L"Never past the cap");
      previous = disc;
    }
    // The zoom is held: far past either end the discs stop changing, and none is flattened to another.
    constexpr double HOME = 1.0e12;
    Assert::AreEqual(1.0, GameApp::MapZoom(HOME, HOME), 1e-12);
    Assert::AreEqual(GameApp::MAP_ZOOM_SMALLEST, GameApp::MapZoom(HOME, HOME * 1'000.0), 1e-12);
    Assert::AreEqual(GameApp::MAP_ZOOM_LARGEST, GameApp::MapZoom(HOME, HOME / 1'000.0), 1e-12);
    Assert::AreEqual(1.0, GameApp::MapZoom(0.0, HOME), 1e-12);
    // On a phone the zoom is held lower (D199), and the order still holds there.
    Assert::AreEqual(GameApp::MAP_ZOOM_LARGEST_PHONE, GameApp::MapZoom(HOME, HOME / 1'000.0, GameApp::MAP_ZOOM_LARGEST_PHONE), 1e-12);
    Assert::AreEqual(GameApp::MAP_ZOOM_SMALLEST, GameApp::MapZoom(HOME, HOME * 1'000.0, GameApp::MAP_ZOOM_LARGEST_PHONE), 1e-12);
    Assert::IsTrue(GameApp::MAP_ZOOM_LARGEST_PHONE < GameApp::MAP_ZOOM_LARGEST);
    Assert::IsTrue(GameApp::DiscRadiusMillimeters(CommonLogic::HOLLIN_RADIUS_KILOMETERS, GameApp::MAP_ZOOM_LARGEST_PHONE) >
                   GameApp::DiscRadiusMillimeters(CommonLogic::VEIL_RADIUS_KILOMETERS, GameApp::MAP_ZOOM_LARGEST_PHONE));
    double wider = GameApp::DiscRadiusMillimeters(CommonLogic::VALEN_RADIUS_KILOMETERS, GameApp::MapZoom(HOME, HOME / 64.0));
    for (int doubling = -5; doubling <= 6; ++doubling)
    {
      const double disc =
        GameApp::DiscRadiusMillimeters(CommonLogic::VALEN_RADIUS_KILOMETERS, GameApp::MapZoom(HOME, std::ldexp(HOME, doubling)));
      Assert::IsTrue(disc <= wider, L"The sun never grows as the view widens");
      wider = disc;
    }
    Assert::IsTrue(GameApp::DiscRadiusMillimeters(CommonLogic::VALEN_RADIUS_KILOMETERS, GameApp::MAP_ZOOM_SMALLEST) > 1.9,
                   L"Far out the sun stays a visible point");
  }

  TEST_METHOD(AMarkAnswersTouchesNoSmallerThanHalfATarget)
  {
    constexpr float TARGET = 90.0f;
    for (const float disc : {0.0f, 5.0f, 44.9f, 45.0f, 120.0f})
    {
      const float hit = GameApp::HitRadiusPixels(disc, TARGET);
      Assert::IsTrue(hit >= TARGET * 0.5f && hit >= disc);
    }
  }
};

// Interface.md 8.1: the framing a choice changes to.
TEST_CLASS(MapSubjectTests)
{
public:
  TEST_METHOD(TheNarrowestFramingThatHoldsAPlace)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const auto at = [&](const char* _name) { return arden.BodyPositionAt(Body(arden, _name), 0.0); };
    const std::array<Vec2, 1> halla = {at("Halla")};
    const std::array<Vec2, 1> vesper = {at("Vesper Works")};
    const std::array<Vec2, 1> pale = {at("Pale Harbor")};
    const std::array<Vec2, 2> both = {at("Halla"), at("Vesper Works")};
    Assert::IsTrue(GameApp::NarrowestFramingHolding(halla, arden, 0.0, 1.6) == GameApp::FramingKind::Neighborhood);
    Assert::IsTrue(GameApp::NarrowestFramingHolding(vesper, arden, 0.0, 1.6) == GameApp::FramingKind::TwoRegions);
    Assert::IsTrue(GameApp::NarrowestFramingHolding(both, arden, 0.0, 1.6) == GameApp::FramingKind::TwoRegions);
    Assert::IsTrue(GameApp::NarrowestFramingHolding(pale, arden, 0.0, 1.6) == GameApp::FramingKind::WholeSystem);
    // Far beyond every orbit, still the widest framing.
    const std::array<Vec2, 1> beyond = {Vec2{500.0 * CommonLogic::METERS_PER_AU, 0.0}};
    Assert::IsTrue(GameApp::NarrowestFramingHolding(beyond, arden, 0.0, 1.6) == GameApp::FramingKind::WholeSystem);
    Assert::IsFalse(GameApp::FramingHolds(GameApp::FrameFor(GameApp::FramingKind::WholeSystem, arden, 0.0, 1.6), beyond, 1.6));
  }

  // A card of the Briefing names what the map shows: a raid card its contact, an operation the
  // force it was sent to, a last transmission its settlement, any other card its region's group.
  TEST_METHOD(ACardNamesWhatTheMapShows)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const BodyId vesper = Body(arden, "Vesper Works");
    CommonLogic::PlaceView view;
    CommonLogic::Order order;
    order.id = 12;
    order.recipient = CommonLogic::PlaceId{5};
    view.Record(order, CommonLogic::OrderMoments{});
    CommonLogic::SeatBrief brief;
    brief.forces = {{ForceId{3}, CommonLogic::PlaceId{5}, "the Home Squadron"}};
    CommonLogic::BriefRegion region;
    region.region = CommonLogic::PlaceId{1};
    region.governor = vesper;
    brief.regions.push_back(region);

    CommonLogic::BriefingCard raid;
    raid.kind = CommonLogic::CardKind::Raid;
    raid.contact = ForceId{CONTACT_8};
    Assert::IsTrue(GameApp::SubjectOfCard(raid, view, brief, arden) == MapSubject::OfContact(ForceId{CONTACT_8}));

    CommonLogic::BriefingCard operation;
    operation.kind = CommonLogic::CardKind::Operation;
    operation.order = 12;
    Assert::IsTrue(GameApp::SubjectOfCard(operation, view, brief, arden) == MapSubject::OfForce(ForceId{3}));

    CommonLogic::BriefingCard situation;
    situation.kind = CommonLogic::CardKind::Situation;
    situation.region = CommonLogic::PlaceId{1};
    Assert::IsTrue(GameApp::SubjectOfCard(situation, view, brief, arden) == MapSubject::OfGroup(arden.BodyAt(vesper).group));

    situation.region = CommonLogic::PlaceId{9};
    Assert::IsFalse(GameApp::SubjectOfCard(situation, view, brief, arden).has_value());
  }
};

// Interface.md 8.4: the caption line and its details, in the plain words of 2.1.
TEST_CLASS(MapCaptionTests)
{
public:
  // The example of Interface.md 8.4, Tue 07:03: "Contact 8 · in sight · strength 8 to 10 · seen
  // 06:59 there 🕑 4 min old", and its details.
  TEST_METHOD(AContactInSightReadsAsTheInterfaceSaysIt)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const BodyId vesper = Body(arden, "Vesper Works");
    const SimTime now = SimTime::Start() + SimDuration::Days(1) + SimDuration::Minutes(3);
    CommonLogic::TrackReport report;
    report.contact = ForceId{CONTACT_8};
    report.inView = true;
    report.lightLeft = now - SimDuration::Minutes(4);
    report.positionMeters = arden.BodyPositionAt(vesper, report.lightLeft.InSeconds()) + Vec2{1.0e9, 1.1e9};
    report.velocityMetersPerSecond = {-2.0e4, -2.2e4};
    report.accelerationMetersPerSecondSquared = {13.0, 14.0};
    report.brightness = CommonLogic::Brightness::HardBurn;
    report.braking = true;
    report.strengthLowPoints = 8;
    report.strengthHighPoints = 10;
    CommonLogic::Track track;
    track.contact = ForceId{CONTACT_8};
    track.readings.push_back({report, now - SimDuration::Minutes(1)});
    const CommonLogic::TrackAssessment assessment = CommonLogic::AssessTrack(report, now, arden, {});
    const std::array<BodyId, 1> settlements = {vesper};

    const GameApp::MapCaption caption = GameApp::CaptionForContact(track, assessment, now, arden, settlements);
    Assert::IsTrue(caption.name == L"Contact 8");
    Assert::IsTrue(caption.summary == L"in sight · strength 8 to 10 · seen 06:59 there");
    Assert::IsTrue(caption.age == L"4 min old");
    Assert::IsTrue(caption.hasCard);
    Assert::IsTrue(caption.details.starts_with(L"Coming to a stop at "));
    Assert::IsTrue(caption.details.find(L"on its present course. It could reach Vesper Works from ") != std::wstring::npos);
    Assert::IsTrue(caption.details.ends_with(L"Seen burning hard. Its light left it at 06:59 and reached you at 07:02."));
  }

  TEST_METHOD(TheStatesHaveThePlainWords)
  {
    Assert::IsTrue(GameApp::StateWords(CommonLogic::TrackState::Held) == L"in sight");
    Assert::IsTrue(GameApp::StateWords(CommonLogic::TrackState::OnRails) == L"dark, course known");
    Assert::IsTrue(GameApp::StateWords(CommonLogic::TrackState::Bounded) == L"dark, area known");
    Assert::IsTrue(GameApp::StateWords(CommonLogic::TrackState::Lost) == L"lost");
  }

  TEST_METHOD(AForceNotYetConfirmedSaysSo)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const BodyId brask = Body(arden, "Brask");
    const SimTime now = SimTime::Start() + SimDuration::Hours(3);
    CommonLogic::ForceReading reading;
    reading.report.force = ForceId{2};
    reading.report.strengthPoints = 6;
    reading.report.body = brask;
    reading.asOf = SimTime::Start() + SimDuration::Hours(1);
    reading.received = SimTime::Start() + SimDuration::Hours(1);
    const GameApp::MapCaption caption = GameApp::CaptionForForce(L"Home Guard", reading, brask, nullptr, true, now, arden);
    Assert::IsTrue(caption.summary == L"strength 6 · at Brask · not yet confirmed · heard 08:00");
    Assert::IsTrue(caption.age == L"2 h old");
    Assert::IsFalse(caption.hasCard);
  }
};

} // namespace GameAppTests
