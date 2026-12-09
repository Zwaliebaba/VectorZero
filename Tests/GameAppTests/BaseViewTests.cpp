#include "pch.h"

#include "BaseFeed.h"
#include "BaseFixture.h"
#include "BaseModel.h"
#include "BaseScreen.h"
#include "DrawList.h"
#include "EventRail.h"
#include "Flight.h"
#include "Input.h"
#include "Layout.h"
#include "Message.h"
#include "OpportunityOffer.h"
#include "OpportunityRail.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "RaidRail.h"
#include "SeatBrief.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Units.h"
#include "SeatFeed.h"
#include "SeatText.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Ui.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameApp::BaseFixture;
using GameApp::BaseSnapshot;
using GameApp::ModuleKind;
using GameApp::RailHeading;
using GameApp::RailItem;
using GameApp::RailSection;

namespace GameAppTests
{

namespace
{

constexpr double PIXELS_PER_MILLIMETER = 10.0;

/// A phone held upright, a 13-inch tablet and a desktop monitor, at ten pixels to the millimetre.
constexpr NeuronClient::Size BASE_PHONE = {700.0f, 1'500.0f};
constexpr NeuronClient::Size BASE_TABLET = {2'750.0f, 1'830.0f};
constexpr NeuronClient::Size BASE_DESKTOP = {5'200.0f, 2'900.0f};

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size HalfEmMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = _style.singleLine ? 1.0f : std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

[[nodiscard]] bool Overlaps(const NeuronClient::Rect& _a, const NeuronClient::Rect& _b) noexcept
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

[[nodiscard]] std::uint32_t FreeSite(const BaseSnapshot& _base)
{
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (!_base.sites[site].kind.has_value() && _base.QueuedOn(site) == nullptr)
    {
      return site;
    }
  }
  throw std::logic_error("The base has no free site.");
}

[[nodiscard]] std::optional<std::uint32_t> SiteOf(const BaseSnapshot& _base, ModuleKind _kind)
{
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (_base.sites[site].kind == _kind)
    {
      return site;
    }
  }
  return std::nullopt;
}

/// Queues _kind, on its own site or a free one, and waits until it is built.
void Build(BaseFixture& _fixture, ModuleKind _kind)
{
  const BaseSnapshot before = _fixture.Snapshot();
  const std::optional<std::uint32_t> held = SiteOf(before, _kind);
  const std::uint32_t site = held.has_value() ? *held : FreeSite(before);
  Assert::IsTrue(_fixture.Enqueue(site, _kind), std::wstring(GameApp::ModuleLabel(_kind)).c_str());
  _fixture.AdvanceTo(_fixture.Snapshot().queue.back().finishes);
}

/// Frames of the base view, as the client draws them.
class BaseHarness
{
public:
  explicit BaseHarness(NeuronClient::Size _viewport, BaseFixture::Moment _moment = BaseFixture::Moment::Start,
                       double _pixelsPerMillimeter = PIXELS_PER_MILLIMETER)
    : m_ui(HalfEmMeasure),
      m_viewport(_viewport),
      m_pixelsPerMillimeter(_pixelsPerMillimeter),
      m_fixture(_moment)
  {
  }

  GameApp::BaseScreenResult Frame(const std::vector<NeuronClient::InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {m_pixelsPerMillimeter, true}, _input}, m_draw);
    const GameApp::BaseSnapshot snapshot = m_fixture.Snapshot();
    const GameApp::BaseScreenResult result = m_screen.Show(m_ui, m_ui.Bounds(), snapshot, m_fixture.Orders());
    m_ui.End();
    return result;
  }

  /// A tap at _point, and the frame after it, which shows what it did.
  GameApp::BaseScreenResult TapAt(NeuronClient::Point _point)
  {
    NeuronClient::InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    tap.position = _point;
    const GameApp::BaseScreenResult result = Frame({tap});
    static_cast<void>(Frame());
    return result;
  }

  /// A tap on what was drawn with exactly _text in the last frame.
  GameApp::BaseScreenResult Tap(std::wstring_view _text)
  {
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (item.text == _text)
      {
        return TapAt(item.bounds.Center());
      }
    }
    throw std::logic_error("Nothing with that text was drawn.");
  }

  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
  }
  [[nodiscard]] bool ShowsStarting(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text.starts_with(_text); });
  }

  [[nodiscard]] const GameApp::BaseScreen& Screen() const noexcept
  {
    return m_screen;
  }
  [[nodiscard]] std::optional<NeuronClient::WidgetId> KeyboardFocus() const noexcept
  {
    return m_ui.KeyboardFocus();
  }
  [[nodiscard]] GameApp::BaseScreen& EditScreen() noexcept
  {
    return m_screen;
  }
  [[nodiscard]] BaseFixture& Fixture() noexcept
  {
    return m_fixture;
  }
  [[nodiscard]] const NeuronClient::DrawList& Draw() const noexcept
  {
    return m_draw;
  }

private:
  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  NeuronClient::Size m_viewport;
  double m_pixelsPerMillimeter;
  BaseFixture m_fixture;
  GameApp::BaseScreen m_screen;
};

[[nodiscard]] RailItem Item(RailSection _section, std::wstring _title, std::optional<SimTime> _at = std::nullopt)
{
  RailItem item;
  item.section = _section;
  item.title = std::move(_title);
  item.at = _at;
  return item;
}

[[nodiscard]] SimTime At(std::int64_t _minutes)
{
  return SimTime::Start() + SimDuration::Minutes(_minutes);
}

} // namespace

// The fixture that stands in for SA.1 (ADR-030): it must play Overhaul.md 3.1's tables, or the
// pictures the owner reviews show figures no rule computes.
TEST_CLASS(BaseFixtureTests)
{
public:
  TEST_METHOD(TheStartIsD94s)
  {
    const BaseSnapshot start = BaseFixture(BaseFixture::Moment::Start).Snapshot();
    Assert::AreEqual(std::size_t{6}, start.sites.size());
    Assert::IsTrue(start.sites[0].kind == ModuleKind::Command && start.sites[0].level == 1);
    Assert::AreEqual(3, start.SitesUsed());
    Assert::IsTrue(SiteOf(start, ModuleKind::Mine).has_value() && SiteOf(start, ModuleKind::IceWorks).has_value());
    Assert::IsTrue(start.queue.empty());
    Assert::AreEqual(2, start.queueSlots);
    // D128: the stores start below Command's store of 150 and 60. Mine 1 makes 6 a day, Ice works 1
    // makes 2 and the settlement burns 1.
    Assert::AreEqual(std::int64_t{1'000}, start.pool.materials.amountTenths);
    Assert::AreEqual(std::int64_t{1'500}, start.pool.materials.limitTenths);
    Assert::AreEqual(std::int64_t{400}, start.pool.propellant.amountTenths);
    Assert::AreEqual(std::int64_t{600}, start.pool.propellant.limitTenths);
    // Command on site 0, Mine and Ice works on sites 1 and 2.
    Assert::IsTrue(start.sites[1].kind == ModuleKind::Mine && start.sites[2].kind == ModuleKind::IceWorks);
    Assert::AreEqual(std::int64_t{60}, start.pool.materials.ratePerDayTenths);
    Assert::AreEqual(std::int64_t{10}, start.pool.propellant.ratePerDayTenths);
    Assert::IsFalse(start.pool.reportedAt.has_value());
    // Staffing (D98): Mine 1 and Ice works 1 need one each; Command 1 houses six.
    Assert::AreEqual(2, start.staffNeeded);
    Assert::AreEqual(6, start.staffHoused);
  }

  TEST_METHOD(OffersFollowTheCurveOf3Point1)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    const std::uint32_t free = FreeSite(fixture.Snapshot());
    const std::vector<GameApp::SiteOffer> offers = fixture.Offers(free);
    const auto shipyard = std::ranges::find(offers, ModuleKind::Shipyard, &GameApp::SiteOffer::kind);
    Assert::IsTrue(shipyard != offers.end());
    Assert::IsTrue(shipyard->Allowed());
    Assert::AreEqual(std::int64_t{20}, shipyard->cost.materialsTenths); // 2/0 at step 1
    Assert::AreEqual(std::int64_t{0}, shipyard->cost.propellantTenths);
    Assert::IsTrue(shipyard->duration == SimDuration::Minutes(8));

    // Command 2 is step 6: 6/1 and 15 h 50 min.
    const std::vector<GameApp::SiteOffer> command = fixture.Offers(0);
    Assert::AreEqual(std::size_t{1}, command.size());
    Assert::AreEqual(2, command.front().level);
    Assert::AreEqual(std::int64_t{60}, command.front().cost.materialsTenths);
    Assert::AreEqual(std::int64_t{10}, command.front().cost.propellantTenths);
    Assert::IsTrue(command.front().duration == SimDuration::Minutes(950));

    // The Dock needs Command 2, and a free site does not take a second Mine.
    for (const ModuleKind kind : {ModuleKind::Dock, ModuleKind::Mine})
    {
      const auto offer = std::ranges::find(offers, kind, &GameApp::SiteOffer::kind);
      Assert::IsTrue(offer != offers.end() && !offer->Allowed(), std::wstring(GameApp::ModuleLabel(kind)).c_str());
    }
    // Defences take no site (D131): never offered on one, and offered on the walls.
    Assert::IsTrue(std::ranges::find(offers, ModuleKind::Defenses, &GameApp::SiteOffer::kind) == offers.end());
    const std::vector<GameApp::SiteOffer> walls = fixture.Offers(GameApp::WALLS);
    Assert::AreEqual(std::size_t{1}, walls.size());
    Assert::IsTrue(walls.front().kind == ModuleKind::Defenses && walls.front().level == 1);
    Assert::IsTrue(walls.front().Allowed()); // D133: Defences 1 at Command 1, and never gated by research
  }

  TEST_METHOD(ResearchGatesALevelAndTheSheetSaysWhich)
  {
    // SA.2 (ADR-031): Shipyard 3 needs Freighter, and nothing is researched in week one.
    BaseFixture fixture(BaseFixture::Moment::WeekOne);
    const BaseSnapshot base = fixture.Snapshot();
    const std::vector<GameApp::SiteOffer> shipyard = fixture.Offers(*SiteOf(base, ModuleKind::Shipyard));
    Assert::AreEqual(std::size_t{1}, shipyard.size());
    Assert::AreEqual(3, shipyard.front().level);
    Assert::IsTrue(shipyard.front().refusal == GameApp::BuildRefusal::NotResearched);
    Assert::IsTrue(GameApp::RefusalText(shipyard.front(), base).find(L"Freighter") != std::wstring::npos);
    // The Lab stands at home, and Cradle is home: the gate of D89 does not close it here.
    const std::vector<GameApp::SiteOffer> lab = fixture.Offers(*SiteOf(base, ModuleKind::Lab));
    Assert::IsTrue(lab.front().refusal != GameApp::BuildRefusal::NotAtHome);
  }

  TEST_METHOD(AQueuedBuildIsPaidAndFinishesInItsTime)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    const std::uint32_t free = FreeSite(fixture.Snapshot());
    Assert::IsTrue(fixture.Enqueue(free, ModuleKind::Shipyard));
    BaseSnapshot queued = fixture.Snapshot();
    Assert::AreEqual(std::int64_t{980}, queued.pool.materials.amountTenths);
    Assert::AreEqual(std::size_t{1}, queued.queue.size());
    Assert::IsTrue(queued.queue.front().UnderWay());
    Assert::IsTrue(queued.queue.front().finishes == At(8));

    fixture.AdvanceTo(At(7));
    Assert::IsFalse(fixture.Snapshot().sites[free].kind.has_value());
    fixture.AdvanceTo(At(8));
    const BaseSnapshot built = fixture.Snapshot();
    Assert::IsTrue(built.sites[free].kind == ModuleKind::Shipyard);
    Assert::IsTrue(built.queue.empty());
    Assert::IsTrue(std::ranges::any_of(built.rail, [](const RailItem& _item) { return _item.title == L"Shipyard 1 finished"; }));
  }

  TEST_METHOD(OneCrewBuildsInTheOrderQueued)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    const BaseSnapshot start = fixture.Snapshot();
    Assert::IsTrue(fixture.Enqueue(*SiteOf(start, ModuleKind::Mine), ModuleKind::Mine));
    Assert::IsTrue(fixture.Enqueue(FreeSite(fixture.Snapshot()), ModuleKind::Lab));
    const BaseSnapshot queued = fixture.Snapshot();
    Assert::IsTrue(queued.queue[0].finishes == At(21)); // Mine 2 is step 2
    Assert::IsFalse(queued.queue[1].UnderWay());
    Assert::IsTrue(queued.queue[1].finishes == At(29)); // the Lab, step 1, after it
    // The queue is full at Command 1's two slots, and that is the refusal given, ahead of any after it.
    const std::vector<GameApp::SiteOffer> more = fixture.Offers(FreeSite(queued));
    Assert::IsTrue(std::ranges::none_of(more, &GameApp::SiteOffer::Allowed));
    const auto array = std::ranges::find(more, ModuleKind::Array, &GameApp::SiteOffer::kind);
    Assert::IsTrue(array != more.end() && array->refusal == GameApp::BuildRefusal::QueueFull);
    const auto dock = std::ranges::find(more, ModuleKind::Dock, &GameApp::SiteOffer::kind);
    Assert::IsTrue(dock != more.end() && dock->refusal == GameApp::BuildRefusal::NotAllowedYet && dock->commandLevelNeeded == 2);
  }

  TEST_METHOD(CancelingRefundsAllWhileWaitingAndHalfOnceBegun)
  {
    // D126. Mine 2 is under way and the Lab waits behind it; both cost 2 materials.
    BaseFixture fixture(BaseFixture::Moment::Start);
    Assert::IsTrue(fixture.Enqueue(*SiteOf(fixture.Snapshot(), ModuleKind::Mine), ModuleKind::Mine));
    Assert::IsTrue(fixture.Enqueue(FreeSite(fixture.Snapshot()), ModuleKind::Lab));
    const BaseSnapshot queued = fixture.Snapshot();
    Assert::AreEqual(std::int64_t{960}, queued.pool.materials.amountTenths);
    Assert::AreEqual(std::int64_t{20}, queued.queue[1].refund.materialsTenths);
    Assert::AreEqual(std::int64_t{10}, queued.queue[0].refund.materialsTenths);

    Assert::IsTrue(fixture.Cancel(ModuleKind::Lab));
    Assert::AreEqual(std::int64_t{980}, fixture.Snapshot().pool.materials.amountTenths);
    Assert::IsTrue(fixture.Cancel(ModuleKind::Mine));
    const BaseSnapshot canceled = fixture.Snapshot();
    Assert::AreEqual(std::int64_t{990}, canceled.pool.materials.amountTenths);
    Assert::IsTrue(canceled.queue.empty());
    Assert::IsFalse(fixture.Cancel(ModuleKind::Mine));
  }

  TEST_METHOD(StaffingRefusesPastTheHabitatCap)
  {
    // Command 1 houses six. Shipyard, Lab and Array take three more, Mine 3 a second for the Mine, and
    // Ice works 2 still needs one: six of six. Ice works 3 needs a second, and is refused until a
    // Habitat stands.
    BaseFixture fixture(BaseFixture::Moment::Start);
    for (const ModuleKind kind :
         {ModuleKind::Shipyard, ModuleKind::Lab, ModuleKind::Array, ModuleKind::Mine, ModuleKind::Mine, ModuleKind::IceWorks})
    {
      Build(fixture, kind);
    }
    const BaseSnapshot full = fixture.Snapshot();
    Assert::AreEqual(6, full.staffNeeded);
    const std::vector<GameApp::SiteOffer> ice = fixture.Offers(*SiteOf(full, ModuleKind::IceWorks));
    Assert::IsTrue(ice.front().level == 3);
    Assert::IsFalse(ice.front().Allowed());
    Assert::IsTrue(ice.front().refusal == GameApp::BuildRefusal::StaffShort);
    Assert::IsFalse(fixture.Enqueue(*SiteOf(full, ModuleKind::IceWorks), ModuleKind::IceWorks));
  }
};

// The rail's threats and answers, read from the seat's Briefing (ADR-036): a first week's seat at
// Cradle that has seen unknown ships burning for it.
class RaidBench
{
public:
  RaidBench()
    : valen(CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen)),
      cradle(valen.FindBody("Cradle").value_or(CommonLogic::BodyId{})),
      seen(SimTime::Start() + SimDuration::Hours(39) + SimDuration::Minutes(4))
  {
    namespace Cl = CommonLogic;
    brief.system = Cl::SystemKind::Valen;
    Cl::BriefRegion region;
    region.region = REGION;
    region.name = "Cradle";
    region.governor = cradle;
    region.settlements = {{cradle, Cl::SettlementKind::Home}};
    region.pools = {{0, Cl::Resource::Materials}, {1, Cl::Resource::Propellant}};
    brief.regions = {region};

    // Half an AU out, burning hard straight for Cradle at 1 g.
    const Cl::Vec2 cradleAt = valen.BodyPositionAt(cradle, seen.InSeconds());
    const Cl::Vec2 out = {Cl::METERS_PER_AU * 0.5, 0.0};
    Cl::TrackReport track;
    track.contact = SCOUT;
    track.inView = true;
    track.lightLeft = seen;
    track.positionMeters = cradleAt + out;
    track.accelerationMetersPerSecondSquared = out * (-9.81 / out.Length());
    track.brightness = Cl::Brightness::HardBurn;
    track.strengthLowPoints = 1;
    track.strengthHighPoints = 2;
    view.Receive(track, seen + SimDuration::Minutes(4));

    situation.about = {Cl::SituationKind::UnknownContactInbound, cradle.index};
    situation.contact = SCOUT;
    situation.observation = Cl::Observation{seen, track.positionMeters, Cl::Brightness::HardBurn, false};
    situation.opened = seen + SimDuration::Minutes(4);
    situation.actBy = situation.opened + SimDuration::Hours(32);
    Hear(situation);
  }

  void Hear(const CommonLogic::Situation& _situation)
  {
    CommonLogic::Message raised;
    raised.payload = CommonLogic::SituationReport{REGION, _situation};
    view.Receive(raised, _situation.opened);
  }

  [[nodiscard]] GameApp::SeatFeed Feed() const
  {
    GameApp::SeatFeed feed;
    feed.view = &view;
    feed.brief = &brief;
    feed.system = &valen;
    feed.now = Now();
    feed.location = {cradle, std::nullopt};
    return feed;
  }

  /// The seat's orders: drafted to land at once, as at Cradle, and kept when sent.
  [[nodiscard]] GameApp::SeatOrders Orders()
  {
    GameApp::SeatOrders orders;
    orders.draft = [this](const CommonLogic::OrderRequest&)
    {
      const SimTime now = Now();
      return std::optional<CommonLogic::OrderMoments>{CommonLogic::OrderMoments{now, now, now, now}};
    };
    orders.submit = [this](const CommonLogic::OrderRequest& _request)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    return orders;
  }

  [[nodiscard]] SimTime Now() const noexcept
  {
    return later.value_or(seen + SimDuration::Minutes(10));
  }

  static constexpr CommonLogic::PlaceId REGION{0};
  static constexpr CommonLogic::ForceId SCOUT{1};
  static constexpr SimDuration START = SimDuration::Hours(CommonLogic::FIRST_WEEK_START_HOUR);

  CommonLogic::StarSystem valen;
  CommonLogic::BodyId cradle;
  SimTime seen;
  CommonLogic::SeatBrief brief;
  CommonLogic::PlaceView view;
  CommonLogic::Situation situation;
  std::vector<CommonLogic::OrderRequest> sent;
  std::optional<SimTime> later; // the seat's time, when a test moves it on
};

TEST_CLASS(RaidRailTests)
{
public:
  TEST_METHOD(UnknownShipsAreADecisionOnTheRail)
  {
    RaidBench bench;
    const std::vector<RailItem> items = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    const auto decision = std::ranges::find(items, RailSection::Decision, &RailItem::section);
    Assert::IsTrue(decision != items.end());
    // D49: it says only what the seat knows, in the Briefing's words.
    Assert::AreEqual(std::wstring(L"Unknown ships heading for Cradle"), decision->title);
    Assert::IsTrue(decision->decideBy.has_value() && *decision->decideBy <= *bench.situation.actBy);
    Assert::IsFalse(decision->changeBy);
    Assert::IsTrue(decision->lightLeft == bench.seen);
    Assert::IsTrue(decision->jump == GameApp::RailJump{GameApp::RailJump::Kind::Answer, 0});
    Assert::IsTrue(decision->detail.find(L"Could reach Cradle from") != std::wstring::npos);
    // Its clock reads from the first week's start: act-by is day 4, a Thursday.
    Assert::IsTrue(decision->detail.find(L"Thu ") != std::wstring::npos);
  }

  TEST_METHOD(TheAnswerSheetOffersTheThreeAnswersAndTheStandingOrder)
  {
    RaidBench bench;
    const std::optional<GameApp::AnswerOffer> offer = GameApp::AnswerOfferFor(bench.Feed(), bench.Orders(), 0, RaidBench::START);
    Assert::IsTrue(offer.has_value());
    const GameApp::AnswerOffer& sheet = offer.value_or(GameApp::AnswerOffer{});
    Assert::IsTrue(sheet.answerable);
    Assert::AreEqual(std::wstring(L"How should Cradle meet them?"), sheet.question);
    Assert::IsTrue(sheet.choices[0].response == CommonLogic::Response::StandTo && sheet.choices[0].standing);
    Assert::IsFalse(sheet.choices[1].standing || sheet.choices[2].standing);
    Assert::IsTrue(sheet.ifNothing.find(L"standing orders will") != std::wstring::npos);
    Assert::IsFalse(sheet.lands.empty());
    Assert::IsFalse(sheet.standingLands.empty());
  }

  TEST_METHOD(AnAnswerAndAStandingOrderAreTheSeatsOrders)
  {
    RaidBench bench;
    GameApp::BaseOrders orders;
    GameApp::AddAnswerOrders(orders, bench.Feed(), bench.Orders(), RaidBench::START);
    Assert::IsTrue(orders.Answer(0, CommonLogic::Response::Shadow));
    Assert::AreEqual(std::size_t{1}, bench.sent.size());
    Assert::IsTrue(bench.sent[0].kind == CommonLogic::OrderKind::Answer && bench.sent[0].response == CommonLogic::Response::Shadow);
    Assert::IsTrue(bench.sent[0].premise == bench.situation.about && bench.sent[0].recipient == RaidBench::REGION);
    // D50: the standing order for unknown ships, and only an answer of their kind.
    Assert::IsTrue(orders.Standing(0, CommonLogic::Response::CoverTheApproach));
    Assert::IsTrue(bench.sent[1].kind == CommonLogic::OrderKind::SetStandingAnswer);
    Assert::IsFalse(orders.Standing(0, CommonLogic::Response::Hold));
    Assert::IsFalse(orders.Answer(7, CommonLogic::Response::StandTo));
    Assert::AreEqual(std::size_t{2}, bench.sent.size());
  }

  TEST_METHOD(ARaidIsOneStoryUntilItsSiegeEnds)
  {
    // D163: the scout reaches Cradle and lays siege. The unknown ships give way to the siege, and
    // the raid is not over; "Raid on Cradle: over" comes when the siege ends.
    RaidBench bench;
    const SimTime arrived = bench.situation.opened + SimDuration::Hours(20);
    CommonLogic::Situation inbound = bench.situation;
    inbound.applied = CommonLogic::Response::StandTo;
    inbound.ended = arrived;
    bench.Hear(inbound);
    CommonLogic::Situation siege;
    siege.id = bench.situation.id + 1;
    siege.about = {CommonLogic::SituationKind::SettlementUnderAssault, bench.cradle.index};
    siege.opened = arrived;
    siege.actBy = arrived + SimDuration::Hours(CommonLogic::ASSAULT_ACT_BY_HOURS);
    bench.Hear(siege);
    bench.later = arrived + SimDuration::Minutes(5);
    const auto titled = [](const std::vector<RailItem>& _items, std::wstring_view _title)
    { return std::ranges::any_of(_items, [_title](const RailItem& _item) { return _item.title == _title; }); };

    const std::vector<RailItem> during = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    Assert::IsTrue(titled(during, L"Cradle under siege"));
    Assert::IsFalse(titled(during, L"Raid on Cradle: over"));
    Assert::IsFalse(titled(during, L"Unknown ships heading for Cradle"));

    siege.ended = arrived + SimDuration::Hours(6);
    bench.Hear(siege);
    bench.later = arrived + SimDuration::Hours(7);
    const std::vector<RailItem> after = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    const auto over = std::ranges::find(after, std::wstring_view(L"Raid on Cradle: over"), &RailItem::title);
    Assert::IsTrue(over != after.end() && over->section == RailSection::News);
    Assert::IsFalse(titled(after, L"Cradle under siege"));
  }

  TEST_METHOD(ARaidThatEndsInASackSaysSo)
  {
    // D167: the siege of Cradle ends with a sack, the raiders gone with what they took. The raid is one
    // card of news that tells the sack, and the sack is not a card of its own.
    RaidBench bench;
    const SimTime arrived = bench.situation.opened + SimDuration::Hours(20);
    CommonLogic::Situation inbound = bench.situation;
    inbound.applied = CommonLogic::Response::StandTo;
    inbound.ended = arrived;
    bench.Hear(inbound);
    const SimTime fell = arrived + SimDuration::Days(CommonLogic::HOME_PLUNDER_CLOCK_DAYS);
    CommonLogic::Situation siege;
    siege.id = bench.situation.id + 1;
    siege.about = {CommonLogic::SituationKind::SettlementUnderAssault, bench.cradle.index};
    siege.opened = arrived;
    siege.ended = fell;
    bench.Hear(siege);
    CommonLogic::LastTransmission sack;
    sack.settlement = bench.cradle;
    sack.fell = fell;
    sack.materialsTakenTenths = 264;
    sack.propellantTakenTenths = 120;
    sack.plundered = true;
    CommonLogic::Message message;
    message.payload = sack;
    bench.view.Receive(message, fell);
    bench.later = fell + SimDuration::Minutes(5);

    const std::vector<RailItem> items = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    const auto over = std::ranges::find(items, std::wstring_view(L"Raid on Cradle: over \u2014 sacked"), &RailItem::title);
    Assert::IsTrue(over != items.end() && over->section == RailSection::News);
    Assert::IsTrue(over != items.end() && over->detail.starts_with(L"Cradle was sacked at ") &&
                   over->detail.ends_with(L": the raiders took 26.4 materials and 12 propellant, and left."));
    Assert::IsFalse(std::ranges::any_of(items, [](const RailItem& _item) { return _item.title.ends_with(L"last transmission"); }));
  }

  TEST_METHOD(WhatStandingOrdersDidIsNewsAndNoLongerAsked)
  {
    RaidBench bench;
    CommonLogic::Situation applied = bench.situation;
    applied.applied = CommonLogic::Response::StandTo;
    bench.Hear(applied);
    Assert::IsFalse(GameApp::AnswerOfferFor(bench.Feed(), bench.Orders(), 0, RaidBench::START).has_value());
    const std::vector<RailItem> items = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    Assert::IsTrue(std::ranges::find(items, RailSection::Decision, &RailItem::section) == items.end());
    const auto news = std::ranges::find(items, RailSection::News, &RailItem::section);
    Assert::IsTrue(news != items.end() && news->detail.find(L"Cradle") != std::wstring::npos);
  }
};

// The rail's opportunities (D120, D140, ADR-033): an open offer is a decision that expires; what came
// of one taken, and a trade when the trader's ship docks, are news.
TEST_CLASS(OpportunityRailTests)
{
public:
  TEST_METHOD(AnOpenOfferIsADecisionThatExpires)
  {
    RaidBench bench;
    const CommonLogic::BodyId marrow = bench.valen.FindBody("Marrow").value_or(CommonLogic::BodyId{});
    CommonLogic::OpportunityReport derelict;
    derelict.opportunity = 3;
    derelict.region = RaidBench::REGION;
    derelict.offer.kind = CommonLogic::OpportunityKind::Derelict;
    derelict.offer.state = CommonLogic::OpportunityState::Open;
    derelict.offer.origin = marrow;
    derelict.offer.offered = bench.Now() - SimDuration::Hours(1);
    derelict.offer.expires = bench.Now() + SimDuration::Hours(15);
    CommonLogic::Message message;
    message.payload = derelict;
    bench.view.Receive(message, derelict.offer.offered);

    const std::vector<RailItem> items = GameApp::OpportunityRailItems(bench.Feed());
    Assert::AreEqual(std::size_t{1}, items.size());
    Assert::IsTrue(items[0].section == RailSection::Decision && items[0].expires);
    Assert::AreEqual(std::wstring(L"A derelict near Marrow"), items[0].title);
    Assert::AreEqual(std::wstring(L"Gives 5 materials. Costs 1 propellant."), items[0].detail);
    Assert::IsTrue(items[0].decideBy == derelict.offer.expires);
    Assert::IsTrue(items[0].jump == GameApp::RailJump{GameApp::RailJump::Kind::Opportunity, 3});

    // Its sheet, and taking it: the seat's order to the region that carries it out.
    GameApp::BaseOrders orders;
    GameApp::AddOpportunityOrders(orders, bench.Feed(), bench.Orders(), RaidBench::START);
    const std::optional<GameApp::OpportunityCard> card = orders.OpportunityCardFor(3);
    Assert::IsTrue(card.has_value() && card->answerable && card->expires == derelict.offer.expires);
    Assert::IsTrue(card.has_value() && card->gives == L"5 materials" && card->costs == L"1 propellant" && !card->lands.empty());
    Assert::IsTrue(orders.AnswerOpportunity(3, true));
    Assert::AreEqual(std::size_t{1}, bench.sent.size());
    Assert::IsTrue(bench.sent[0].kind == CommonLogic::OrderKind::TakeOpportunity && bench.sent[0].opportunity == 3);
    Assert::IsTrue(bench.sent[0].recipient == RaidBench::REGION);
    Assert::IsFalse(orders.AnswerOpportunity(4, false));

    // Expired by the seat's clock, it is no longer a decision, nor answerable.
    bench.later = derelict.offer.expires;
    Assert::IsTrue(GameApp::OpportunityRailItems(bench.Feed()).empty());
    GameApp::BaseOrders later;
    GameApp::AddOpportunityOrders(later, bench.Feed(), bench.Orders(), RaidBench::START);
    Assert::IsFalse(later.AnswerOpportunity(3, true));
  }

  TEST_METHOD(WhatCameOfATakingAndATradeAreNews)
  {
    RaidBench bench;
    CommonLogic::OpportunityReport trader;
    trader.opportunity = 5;
    trader.region = RaidBench::REGION;
    trader.offer.kind = CommonLogic::OpportunityKind::TraderOffersPropellant;
    trader.offer.state = CommonLogic::OpportunityState::Taken;
    trader.offer.expires = bench.Now() + SimDuration::Hours(10);
    CommonLogic::OpportunityReport lapsed = trader;
    lapsed.opportunity = 6;
    lapsed.offer.kind = CommonLogic::OpportunityKind::Derelict;
    lapsed.offer.state = CommonLogic::OpportunityState::Lapsed;
    for (const CommonLogic::OpportunityReport& report : {trader, lapsed})
    {
      CommonLogic::Message message;
      message.payload = report;
      bench.view.Receive(message, bench.Now());
    }
    std::vector<RailItem> items = GameApp::OpportunityRailItems(bench.Feed());
    Assert::AreEqual(std::size_t{2}, items.size());
    Assert::IsTrue(std::ranges::all_of(items, [](const RailItem& _item) { return _item.section == RailSection::News; }));
    Assert::AreEqual(std::wstring(L"A trader offers propellant: taken"), items[0].title);
    Assert::AreEqual(std::wstring(L"A derelict near Cradle: lapsed"), items[1].title);

    // D140: the trade is news when the ship docks, with what changed hands.
    CommonLogic::OpportunityReport traded = trader;
    traded.trade = CommonLogic::TradeOutcome{bench.Now() + SimDuration::Hours(3), true, 0, 40, 60, 0};
    CommonLogic::Message message;
    message.payload = traded;
    bench.view.Receive(message, traded.trade->docked);
    items = GameApp::OpportunityRailItems(bench.Feed());
    Assert::AreEqual(std::wstring(L"The trader's ship docked"), items[0].title);
    Assert::AreEqual(std::wstring(L"It brought 4 propellant and took 6 materials."), items[0].detail);
    Assert::IsTrue(items[0].at == traded.trade->docked);
  }
};

// The base view read from what the seat was told (ADR-034): an outpost's report, its rules, and the
// seat's orders to it.
TEST_CLASS(BaseFeedTests)
{
public:
  TEST_METHOD(AReportBecomesWhatTheViewDraws)
  {
    BaseFixture fixture(BaseFixture::Moment::WeekOne);
    const CommonLogic::OutpostReport report = fixture.Report();
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf);
    Assert::AreEqual(report.state.Sites(), static_cast<std::int32_t>(snapshot.sites.size()));
    Assert::IsTrue(snapshot.sites[1].kind == ModuleKind::Mine && snapshot.sites[1].level == 3);
    Assert::IsFalse(snapshot.sites[6].kind.has_value()); // Habitat 1 is queued on it, not built
    Assert::IsTrue(snapshot.QueuedOn(6) != nullptr && snapshot.QueuedOn(6)->kind == ModuleKind::Habitat);
    Assert::AreEqual(report.queue.size(), snapshot.queue.size());
    Assert::IsTrue(snapshot.queue[1].finishes == report.queue[1].finishes);
    Assert::AreEqual(report.state.StaffNeeded(), snapshot.staffNeeded);
    Assert::AreEqual(report.Store(CommonLogic::Resource::Materials)->amountTenths, snapshot.pool.materials.amountTenths);
    Assert::IsFalse(snapshot.pool.reportedAt.has_value()); // heard at once: live
  }

  TEST_METHOD(TheClockReadsFromTheRunsOwnStart)
  {
    // ADR-035: the first week starts at 19:00 on day 1, and its day turns at midnight, not 19:00.
    BaseFixture fixture(BaseFixture::Moment::Start);
    const CommonLogic::OutpostReport report = fixture.Report();
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.place = L"Cradle";
    names.startSinceMonday = SimDuration::Hours(CommonLogic::FIRST_WEEK_START_HOUR);
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf);
    Assert::IsTrue(snapshot.startSinceMonday == SimDuration::Hours(CommonLogic::FIRST_WEEK_START_HOUR));
    Assert::AreEqual(std::wstring(L"19:55"),
                     GameApp::ClockText(report.asOf + SimDuration::Minutes(55), report.asOf, snapshot.startSinceMonday));
    Assert::AreEqual(std::wstring(L"Tue 01:00"),
                     GameApp::ClockText(report.asOf + SimDuration::Hours(6), report.asOf, snapshot.startSinceMonday));
  }

  TEST_METHOD(TheStoresAreCarriedToNowByThePoolsRule)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    const CommonLogic::OutpostReport report = fixture.Report();
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    // Mine 1's 6 a day for a day, and never past the limit after.
    Assert::AreEqual(std::int64_t{1'060}, feed.Snapshot(At(std::int64_t{24} * 60)).pool.materials.amountTenths);
    Assert::AreEqual(std::int64_t{1'500}, feed.Snapshot(At(std::int64_t{60} * 24 * 60)).pool.materials.amountTenths);
  }

  TEST_METHOD(AModuleStandingHigherIsNews)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    GameApp::BaseFeed feed;
    feed.Read(fixture.Report(), fixture.Now());
    Assert::IsTrue(fixture.Enqueue(FreeSite(fixture.Snapshot()), ModuleKind::Lab));
    fixture.AdvanceTo(At(8));
    feed.Read(fixture.Report(), fixture.Now());
    const BaseSnapshot snapshot = feed.Snapshot(fixture.Now());
    Assert::IsTrue(std::ranges::any_of(snapshot.rail, [](const RailItem& _item) { return _item.title == L"Lab 1 finished"; }));
  }

  TEST_METHOD(TheViewsOrdersGoToTheOutpostsRegion)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.outpost = 4;
    report.region = CommonLogic::PlaceId{2};
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::IsTrue(orders.Enqueue(3, ModuleKind::Lab));
    Assert::IsTrue(orders.Enqueue(1, ModuleKind::Mine));
    Assert::IsTrue(orders.Cancel(ModuleKind::Lab));
    Assert::AreEqual(std::size_t{3}, sent.size());
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::Build && sent[0].module == ModuleKind::Lab && sent[0].outpostSite == 3);
    Assert::IsTrue(sent[0].recipient == CommonLogic::PlaceId{2} && sent[0].outpost == 4);
    Assert::AreEqual(CommonLogic::NO_SITE, sent[1].outpostSite); // an upgrade stays on its own site
    Assert::IsTrue(sent[2].kind == CommonLogic::OrderKind::CancelBuild && sent[2].module == ModuleKind::Lab);
  }

  TEST_METHOD(ARefusedBuildIsNewsWithItsReason)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    const CommonLogic::OutpostReport report = fixture.Report();
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    CommonLogic::OrderRecord record;
    record.order.id = 11;
    record.order.kind = CommonLogic::OrderKind::Build;
    record.order.module = ModuleKind::Lab;
    record.resultKnown = At(5);
    record.lapsed = true;
    record.refusal = GameApp::BuildRefusal::SiteOccupied;
    const std::vector<CommonLogic::OrderRecord> records = {record};
    feed.ReadOrders(records);
    feed.ReadOrders(records); // heard once
    const BaseSnapshot snapshot = feed.Snapshot(At(6));
    Assert::AreEqual(std::ptrdiff_t{1}, static_cast<std::ptrdiff_t>(std::ranges::count_if(
                                          snapshot.rail, [](const RailItem& _item) { return _item.title == L"Lab was not built"; })));
  }

  TEST_METHOD(TheShipyardOffersItsShipsByTheSharedRules)
  {
    // SA.3, ADR-034: a Shipyard 1 with a survey ship under way. The sheet's offers are the shared
    // rules' answers on the report, then the stores'; its orders go to the outpost's region.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.state.levels[static_cast<std::size_t>(ModuleKind::Shipyard)] = 1;
    report.state.shipQueueLength = 1;
    report.state.berthsUsed = 1;
    report.ships.push_back({CommonLogic::ShipKind::Survey, report.asOf + SimDuration::Minutes(20), report.asOf + SimDuration::Minutes(20),
                            CommonLogic::ShipCancelRefund(CommonLogic::ShipKind::Survey, true)});
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf);
    Assert::AreEqual(std::size_t{1}, snapshot.shipQueue.size());
    Assert::IsTrue(snapshot.shipQueue[0].UnderWay());
    Assert::AreEqual(report.state.Berths(), snapshot.berths);

    const std::vector<GameApp::ShipOffer> offers = feed.ShipOffers(report.asOf);
    Assert::AreEqual(std::size_t{3}, offers.size());
    Assert::IsTrue(offers[0].kind == CommonLogic::ShipKind::Survey && offers[0].Allowed());
    // A new ship is done after the one under way.
    Assert::IsTrue(offers[0].finishes == report.ships[0].finishes + CommonLogic::ShipBuildDuration(CommonLogic::ShipKind::Survey));
    Assert::IsTrue(offers[1].refusal == CommonLogic::ShipRefusal::NotResearched);
    Assert::AreEqual(std::wstring(L"Needs Settler ship researched at the Lab."), GameApp::ShipRefusalText(offers[1], snapshot));

    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::IsTrue(orders.OrderShip(CommonLogic::ShipKind::Survey));
    Assert::IsTrue(orders.CancelShip(0));
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::BuildShip && sent[0].shipKind == CommonLogic::ShipKind::Survey);
    Assert::IsTrue(sent[0].recipient == report.region && sent[0].outpost == report.outpost);
    Assert::IsTrue(sent[1].kind == CommonLogic::OrderKind::CancelShip && sent[1].shipPlace == 0);

    // A ship refused where the order landed is news, with why.
    CommonLogic::OrderRecord record;
    record.order.id = 12;
    record.order.kind = CommonLogic::OrderKind::BuildShip;
    record.order.outpost = report.outpost;
    record.order.shipKind = CommonLogic::ShipKind::Survey;
    record.resultKnown = At(5);
    record.lapsed = true;
    record.shipRefusal = CommonLogic::ShipRefusal::NoFreeBerth;
    const std::vector<CommonLogic::OrderRecord> records = {record};
    feed.ReadOrders(records);
    const BaseSnapshot later = feed.Snapshot(At(6));
    Assert::IsTrue(std::ranges::any_of(later.rail, [](const RailItem& _item) { return _item.title == L"Survey ship was not ordered"; }));
  }

  TEST_METHOD(TheSendSheetOffersEverySendThatFitsItsRequest)
  {
    // SA.3, D166: a survey ship and a settler docked at Cradle, and a survey ship flying. The send
    // options are planned on the client's map, by the flight rules, and refused for what the seat can
    // tell; opened on a body, they are every docked ship's ways there.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::BodyId cradle{0};
    const CommonLogic::BodyId veil{1};
    const CommonLogic::BodyId marrow{2};
    report.body = cradle;
    report.fleet.push_back(
      {7, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Docked, cradle, cradle, std::nullopt, CommonLogic::ShipErrand::Move});
    report.fleet.push_back(
      {8, CommonLogic::ShipKind::Settler, CommonLogic::ShipStatus::Docked, cradle, cradle, std::nullopt, CommonLogic::ShipErrand::Move});
    report.fleet.push_back({9, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Flying, cradle, marrow,
                            report.asOf + SimDuration::Hours(30), CommonLogic::ShipErrand::Survey});
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.system = &valen;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf);
    Assert::AreEqual(std::size_t{3}, snapshot.ships.size());
    Assert::AreEqual(std::wstring(L"Cradle"), snapshot.ships[0].place);
    Assert::AreEqual(std::wstring(L"Marrow"), snapshot.ships[2].toPlace);

    // Opened on the survey ship: each other body, surveyed or gone to; it lands when the flight
    // rules say, and burns what they charge.
    const std::vector<GameApp::SendOption> fromShip = feed.SendOptions({7, std::nullopt}, report.asOf);
    Assert::AreEqual(std::size_t{6}, fromShip.size());
    Assert::IsTrue(std::ranges::all_of(fromShip, [](const GameApp::SendOption& _option) { return _option.ship == 7; }));
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
      valen, cradle, veil, report.asOf, {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Survey), std::nullopt});
    Assert::IsTrue(fromShip[0].to == veil && fromShip[0].errand == CommonLogic::ShipErrand::Survey && fromShip[0].Allowed());
    Assert::IsTrue(flight.has_value() && fromShip[0].lands == flight->arrival);
    Assert::AreEqual(std::wstring(L"Survey Veil"), GameApp::SendErrandText(fromShip[0]));

    // Opened on Marrow: the docked ships only. The settler may not found outside the home group.
    const std::vector<GameApp::SendOption> toMarrow = feed.SendOptions({std::nullopt, marrow}, report.asOf);
    Assert::AreEqual(std::size_t{4}, toMarrow.size());
    Assert::IsTrue(std::ranges::none_of(toMarrow, [](const GameApp::SendOption& _option) { return _option.ship == 9; }));
    const auto found = std::ranges::find(toMarrow, CommonLogic::ShipErrand::Found, &GameApp::SendOption::errand);
    Assert::IsTrue(found != toMarrow.end() && found->refusal == CommonLogic::SendRefusal::OutsideHomeGroup);
    // At its own body, a ship is there already.
    const std::vector<GameApp::SendOption> toCradle = feed.SendOptions({7, cradle}, report.asOf);
    Assert::IsTrue(!toCradle.empty() && toCradle[0].refusal == CommonLogic::SendRefusal::AlreadyThere);

    // The send is the seat's SendShip order to the outpost's region.
    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::AreEqual(std::size_t{6}, orders.SendOptions({7, std::nullopt}).size());
    Assert::IsTrue(orders.SendShip(7, veil, CommonLogic::ShipErrand::Survey));
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::SendShip && sent[0].ship == 7 && sent[0].site == veil);
    Assert::IsTrue(sent[0].errand == CommonLogic::ShipErrand::Survey && sent[0].recipient == report.region);
  }
};

// The rail (SA.6, D92): decisions first, then news, in flight, coming up and the next news; no time
// it shows is its own, and every fact from afar carries its age.
TEST_CLASS(EventRailTests)
{
public:
  TEST_METHOD(OperationsPrioritizeDecisionsThenActiveAndUpcomingThenIntelligence)
  {
    BaseSnapshot base;
    base.now = At(60);
    base.rail = {Item(RailSection::ComingUp, L"Due", At(300)), Item(RailSection::News, L"Older", At(10)),
                 Item(RailSection::InFlight, L"Flying", At(200)), Item(RailSection::News, L"Newer", At(50)),
                 Item(RailSection::Decision, L"Open")};
    RailItem urgent = Item(RailSection::Decision, L"Urgent");
    urgent.decideBy = At(120);
    base.rail.push_back(urgent);

    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(base);
    const std::vector<std::wstring> titles = [&]
    {
      std::vector<std::wstring> out;
      out.reserve(cards.size());
      for (const GameApp::RailCard& card : cards)
      {
        out.push_back(card.title);
      }
      return out;
    }();
    const std::vector<std::wstring> expected = {L"Urgent", L"Open", L"Flying", L"Due", L"Newer", L"Older"};
    Assert::AreEqual(expected.size(), titles.size());
    for (std::size_t i = 0; i < expected.size(); ++i)
    {
      Assert::AreEqual(expected[i], titles[i]);
    }
    Assert::IsFalse(std::ranges::any_of(cards, [](const GameApp::RailCard& _card) { return _card.heading == RailHeading::NextNews; }));
    Assert::AreEqual(std::wstring(L"No deadline"), cards[1].when);
    Assert::IsTrue(cards[0].when.starts_with(L"Decide by"));
  }

  TEST_METHOD(ActiveConstructionAppearsOnceWithProgressAndItsSite)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    const std::uint32_t site = FreeSite(fixture.Snapshot());
    Assert::IsTrue(fixture.Enqueue(site, ModuleKind::Lab));
    const BaseSnapshot start = fixture.Snapshot();
    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(start);
    const auto job = std::ranges::find(cards, L"Lab 1", &GameApp::RailCard::title);
    Assert::IsTrue(job != cards.end());
    Assert::IsTrue(job->heading == RailHeading::InFlight);
    Assert::IsTrue(job->progress.has_value());
    Assert::AreEqual(0.0f, *job->progress);
    Assert::IsTrue(job->when.ends_with(L"left"));
    Assert::IsTrue(job->jump.kind == GameApp::RailJump::Kind::Site && job->jump.index == site);
    Assert::AreEqual(std::ptrdiff_t{1}, static_cast<std::ptrdiff_t>(std::ranges::count(cards, L"Lab 1", &GameApp::RailCard::title)));
    fixture.AdvanceTo(start.now + CommonLogic::SimDuration::Milliseconds(start.queue.front().duration.InMilliseconds() / 2));
    const auto later = GameApp::RailCards(fixture.Snapshot());
    const auto half = std::ranges::find(later, L"Lab 1", &GameApp::RailCard::title);
    Assert::IsTrue(half != later.end() && half->progress.has_value());
    Assert::AreEqual(0.5f, *half->progress, 0.001f);
  }

  TEST_METHOD(ResearchSharesTheActiveAndUpcomingOperationsSource)
  {
    BaseSnapshot base = BaseFixture(BaseFixture::Moment::Start).Snapshot();
    base.queue.clear();
    GameApp::BaseResearchEntry settler;
    settler.item = CommonLogic::ResearchItem::SettlerShip;
    settler.duration = CommonLogic::SimDuration::Hours(12);
    settler.done = base.now + settler.duration;
    settler.finishes = *settler.done;
    GameApp::BaseResearchEntry guard = settler;
    guard.item = CommonLogic::ResearchItem::GuardShip;
    guard.done.reset();
    guard.finishes = settler.finishes + settler.duration;
    base.research = {settler, guard};
    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(base);
    const auto active = std::ranges::find(cards, L"Research: Settler ship", &GameApp::RailCard::title);
    const auto waiting = std::ranges::find(cards, L"Research: Guard ship", &GameApp::RailCard::title);
    Assert::IsTrue(active != cards.end() && waiting != cards.end());
    Assert::IsTrue(active->heading == RailHeading::InFlight && active->progress.has_value());
    Assert::IsTrue(waiting->heading == RailHeading::ComingUp && !waiting->progress.has_value());
    Assert::IsTrue(waiting->when.starts_with(L"Due"));
    Assert::IsFalse(std::ranges::any_of(cards, [](const GameApp::RailCard& _card) { return _card.heading == RailHeading::NextNews; }));
  }

  TEST_METHOD(RepeatedEventsAreCoalescedButDifferentTimesAndDestinationsStay)
  {
    BaseSnapshot base;
    RailItem event = Item(RailSection::News, L"Report received", At(10));
    event.jump = {GameApp::RailJump::Kind::Site, 1};
    base.rail = {event, event};
    RailItem later = event;
    later.at = At(20);
    base.rail.push_back(later);
    RailItem other = event;
    other.jump.index = 2;
    base.rail.push_back(other);
    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(base, 10);
    Assert::AreEqual(std::size_t{3}, cards.size());
    Assert::IsTrue(cards.front().at == At(20));
  }

  TEST_METHOD(AFullStoreThatStillFillsIsAWarning)
  {
    // D128's start is below the limits: no warning on the first screen.
    BaseFixture fixture(BaseFixture::Moment::Start);
    std::vector<GameApp::RailCard> cards = GameApp::RailCards(fixture.Snapshot());
    const auto warnings = [&cards] { return std::ranges::count_if(cards, &GameApp::RailCard::loss); };
    Assert::AreEqual(std::ptrdiff_t{0}, static_cast<std::ptrdiff_t>(warnings()));

    // Mine 1's 6 a day fills the 50 left in nine days; propellant, at 1 a day net, is not full yet.
    fixture.AdvanceTo(At(std::int64_t{9} * 24 * 60));
    cards = GameApp::RailCards(fixture.Snapshot());
    Assert::AreEqual(std::ptrdiff_t{1}, static_cast<std::ptrdiff_t>(warnings()));
    // The warning leads, among what needs the player (D127).
    Assert::IsTrue(cards[0].loss && cards[0].heading == RailHeading::NeedsYou);
    Assert::AreEqual(std::wstring(L"Materials store full"), cards[0].title);

    // Spending below the limit takes the warning away.
    Assert::IsTrue(fixture.Enqueue(FreeSite(fixture.Snapshot()), ModuleKind::Lab));
    cards = GameApp::RailCards(fixture.Snapshot());
    Assert::AreEqual(std::ptrdiff_t{0}, static_cast<std::ptrdiff_t>(warnings()));
  }

  TEST_METHOD(OnlyADepletedStoreWithNetConsumptionCreatesACriticalShortage)
  {
    BaseSnapshot base = BaseFixture(BaseFixture::Moment::Start).Snapshot();
    base.pool.materials.amountTenths = 0;
    base.pool.materials.ratePerDayTenths = -10;
    const auto cards = GameApp::RailCards(base);
    Assert::IsTrue(cards.front().title == L"Materials depleted" && cards.front().critical);
    Assert::IsTrue(cards.front().heading == RailHeading::NeedsYou);
    Assert::IsTrue(cards.front().jump.kind == GameApp::RailJump::Kind::Site && cards.front().jump.index == 1u);
    for (const std::int64_t rate : {0, 10})
    {
      base.pool.materials.ratePerDayTenths = rate;
      const auto recovering = GameApp::RailCards(base);
      Assert::IsFalse(std::ranges::any_of(recovering, [](const GameApp::RailCard& _card) { return _card.critical; }));
    }
    base.pool.materials.amountTenths = 1;
    base.pool.materials.ratePerDayTenths = -10;
    const auto low = GameApp::RailCards(base);
    Assert::IsFalse(std::ranges::any_of(low, [](const GameApp::RailCard& _card) { return _card.critical; }));
  }

  TEST_METHOD(AnElapsedReportRemainsPendingUntilTheSimulationReportsCompletion)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    Assert::IsTrue(fixture.Enqueue(FreeSite(fixture.Snapshot()), ModuleKind::Lab));
    BaseSnapshot stale = fixture.Snapshot();
    stale.now = stale.queue.front().finishes + SimDuration::Minutes(5);
    const auto cards = GameApp::RailCards(stale);
    const auto job = std::ranges::find(cards, L"Lab 1", &GameApp::RailCard::title);
    Assert::IsTrue(job != cards.end());
    Assert::IsTrue(job->when == L"Awaiting report" && job->progress == 1.0f);
    Assert::AreEqual(std::size_t{1}, stale.queue.size(), L"UI never completes an authoritative queue");
  }

  TEST_METHOD(NewAttentionRevealsOperationsOnceAndIdenticalReportsDoNotReopenIt)
  {
    NeuronClient::Ui ui(HalfEmMeasure);
    NeuronClient::DrawList draw;
    GameApp::EventRail rail;
    BaseSnapshot base;
    const NeuronClient::Rect area{0.0f, 0.0f, 800.0f, 1200.0f};
    const auto frame = [&](const std::vector<NeuronClient::InputEvent>& _input = {})
    {
      draw.Clear();
      ui.Begin({{800.0f, 1200.0f}, {10.0, true}, _input}, draw);
      static_cast<void>(rail.Show(ui, area, base, GameApp::RailForm::Column));
      ui.End();
    };
    frame();
    NeuronClient::InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    tap.position = {400.0f, 30.0f};
    frame({tap});
    Assert::IsTrue(rail.Collapsed());
    RailItem decision = Item(RailSection::Decision, L"Unknown contact", At(10));
    decision.jump = {GameApp::RailJump::Kind::Site, 0};
    base.rail.push_back(decision);
    rail.Prepare(base);
    frame();
    Assert::IsFalse(rail.Collapsed());
    frame({tap});
    Assert::IsTrue(rail.Collapsed());
    base.rail.push_back(decision);
    frame();
    Assert::IsTrue(rail.Collapsed(), L"Repeated reports do not repeatedly interrupt the player");
  }

  TEST_METHOD(EveryFactFromAfarCarriesItsAge)
  {
    const BaseSnapshot week = BaseFixture(BaseFixture::Moment::WeekOne).Snapshot();
    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(week, 10);
    std::size_t aged = 0;
    for (const RailItem& item : week.rail)
    {
      if (!item.lightLeft.has_value())
      {
        continue;
      }
      ++aged;
      const auto card = std::ranges::find(cards, item.title, &GameApp::RailCard::title);
      Assert::IsTrue(card != cards.end(), item.title.c_str());
      Assert::IsTrue(card->age.starts_with(L"Seen "), item.title.c_str());
    }
    Assert::IsTrue(aged >= 2);
    // The raider scout leads, with its arrival as the decide-by (D122).
    Assert::IsTrue(cards.front().heading == RailHeading::NeedsYou);
    Assert::AreEqual(std::wstring(L"Raider scout inbound"), cards.front().title);
  }
};

// The base view (SA.5, D102, D103): its two layouts, its targets, and what a tap does.
TEST_CLASS(BaseScreenTests)
{
public:
  TEST_METHOD(TheRailIsAColumnInLandscapeAndAStripOnAPhone)
  {
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport);
      static_cast<void>(harness.Frame());
      const GameApp::BaseLayout& layout = harness.Screen().Layout();
      const bool phone = viewport == BASE_PHONE;
      Assert::AreEqual(!phone, layout.landscape);
      if (phone)
      {
        Assert::AreEqual(viewport.height, layout.rail.bottom);
        Assert::AreEqual(0.0f, layout.rail.left);
        Assert::AreEqual(viewport.width, layout.rail.right);
      }
      else
      {
        Assert::AreEqual(viewport.width, layout.rail.right);
        Assert::IsTrue(layout.rail.left > viewport.width * 0.5f);
        Assert::IsTrue(layout.rail.bottom < viewport.height, L"Operations uses only its content height");
      }
      Assert::IsTrue(harness.Shows(L"OPERATIONS"));
      Assert::IsTrue(harness.Shows(L"LIVE"));
    }
  }

  TEST_METHOD(TheWorldOwnsMostOfTheDefaultLandscapeCanvas)
  {
    for (const NeuronClient::Size viewport : {BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport);
      static_cast<void>(harness.Frame());
      const GameApp::BaseLayout& layout = harness.Screen().Layout();
      Assert::IsTrue(layout.world.Width() >= viewport.width * 0.70f);
      Assert::IsFalse(layout.sheet.has_value());
      Assert::IsFalse(layout.ships.has_value());
      Assert::IsFalse(harness.ShowsStarting(L"BUILD QUEUE"));
      Assert::IsTrue(harness.Shows(L"Build / upgrade"));
    }
  }

  TEST_METHOD(DesktopResolutionSweepKeepsWorldActionsAndMarkersAccessible)
  {
    constexpr double DESKTOP_PIXELS_PER_MILLIMETER = 96.0 / 25.4;
    for (const NeuronClient::Size viewport : {NeuronClient::Size{1920.0f, 1080.0f}, NeuronClient::Size{2560.0f, 1440.0f},
                                              NeuronClient::Size{1280.0f, 720.0f}, NeuronClient::Size{3440.0f, 1440.0f}})
    {
      BaseHarness harness(viewport, BaseFixture::Moment::Start, DESKTOP_PIXELS_PER_MILLIMETER);
      static_cast<void>(harness.Frame());
      const GameApp::BaseLayout& layout = harness.Screen().Layout();
      Assert::IsTrue(layout.world.Width() >= viewport.width * 0.70f);
      const NeuronClient::Rect screen{0.0f, 0.0f, viewport.width, viewport.height};
      Assert::IsTrue(screen.Contains(layout.queue.Center()));
      Assert::IsTrue(layout.queue.bottom <= viewport.height);
      for (const NeuronClient::Rect& mark : layout.siteMarks)
      {
        Assert::IsTrue(mark.left >= layout.world.left && mark.right <= layout.world.right);
        Assert::IsTrue(mark.top >= layout.world.top && mark.bottom <= layout.world.bottom);
        Assert::IsFalse(Overlaps(mark, layout.rail));
      }
      static_cast<void>(harness.TapAt(layout.siteMarks[1].Center()));
      Assert::IsTrue(harness.Screen().SheetSite() == 1u);
      Assert::IsTrue(harness.Shows(L"Upgrade to Mine 2"));
    }
  }

  TEST_METHOD(AStartedBuildRequiresConfirmationBeforeLosingItsHalfRefund)
  {
    BaseHarness harness(BASE_TABLET);
    const std::uint32_t site = FreeSite(harness.Fixture().Snapshot());
    Assert::IsTrue(harness.Fixture().Enqueue(site, ModuleKind::Shipyard));
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[site].Center()));
    static_cast<void>(harness.Tap(L"Cancel build"));
    Assert::AreEqual(std::size_t{1}, harness.Fixture().Snapshot().queue.size());
    Assert::IsTrue(harness.Shows(L"Confirm cancellation"));
    static_cast<void>(harness.Tap(L"Keep build"));
    Assert::AreEqual(std::size_t{1}, harness.Fixture().Snapshot().queue.size());
    static_cast<void>(harness.Tap(L"Cancel build"));
    static_cast<void>(harness.Tap(L"Confirm cancellation"));
    Assert::IsTrue(harness.Fixture().Snapshot().queue.empty());
    Assert::IsFalse(harness.Screen().SheetSite().has_value());
  }

  TEST_METHOD(OperationsCollapsesWithoutChangingSimulationOrSelection)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    const auto queue = harness.Fixture().Snapshot().queue.size();
    const float expanded = harness.Screen().Layout().rail.Height();
    static_cast<void>(harness.Tap(L"OPERATIONS"));
    const float collapsed = harness.Screen().Layout().rail.Height();
    Assert::IsTrue(collapsed < expanded);
    Assert::AreEqual(queue, harness.Fixture().Snapshot().queue.size());
    Assert::IsFalse(harness.Screen().SheetSite().has_value());
    static_cast<void>(harness.Tap(L"OPERATIONS"));
    Assert::AreEqual(expanded, harness.Screen().Layout().rail.Height());
  }

  TEST_METHOD(ASelectedFacilityDisclosesItsLabelAndKeepsTheWorldVisible)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Shows(L"Mine 1"));
    const NeuronClient::Point mine = harness.Screen().Layout().siteMarks[1].Center();
    static_cast<void>(harness.TapAt(mine));
    Assert::IsTrue(harness.Screen().SheetSite() == 1u);
    Assert::IsTrue(harness.Screen().Layout().sheet.has_value());
    Assert::IsTrue(harness.Screen().Layout().world.Width() > BASE_TABLET.width * 0.50f);
    Assert::IsTrue(harness.Shows(L"Mine 1"));
    static_cast<void>(harness.Tap(L"Cancel"));
    Assert::IsFalse(harness.Screen().Layout().sheet.has_value());
  }

  TEST_METHOD(AKeyboardFocusedFacilityLabelStaysAvailableAndOpensItsContext)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    NeuronClient::InputEvent tab;
    tab.kind = NeuronClient::InputKind::KeyDown;
    tab.key = NeuronClient::Key::Tab;
    const auto mineLabel = NeuronClient::MakeId("base-site-label", 1);
    for (int step = 0; step < 40 && harness.KeyboardFocus() != mineLabel; ++step)
    {
      static_cast<void>(harness.Frame({tab}));
      static_cast<void>(harness.Frame());
    }
    Assert::IsTrue(harness.KeyboardFocus() == mineLabel);
    Assert::IsTrue(harness.Shows(L"Mine 1"));
    Assert::IsTrue(harness.Screen().Layout().siteLabels[1].Width() > 0.0f);
    NeuronClient::InputEvent enter;
    enter.kind = NeuronClient::InputKind::KeyDown;
    enter.key = NeuronClient::Key::Enter;
    static_cast<void>(harness.Frame({enter}));
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().SheetSite() == 1u);
  }

  TEST_METHOD(EverySiteIsAFullTargetAndNoLabelCoversAnother)
  {
    for (const BaseFixture::Moment moment : {BaseFixture::Moment::Start, BaseFixture::Moment::WeekOne})
    {
      for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
      {
        BaseHarness harness(viewport, moment);
        static_cast<void>(harness.Frame());
        const GameApp::BaseLayout& layout = harness.Screen().Layout();
        const float target = static_cast<float>(NeuronClient::MINIMUM_TARGET_MILLIMETERS * PIXELS_PER_MILLIMETER);
        for (const NeuronClient::Rect& mark : layout.siteMarks)
        {
          Assert::IsTrue(mark.Width() >= target - 0.5f && mark.Height() >= target - 0.5f);
        }
        for (std::size_t i = 0; i < layout.siteLabels.size(); ++i)
        {
          const NeuronClient::Rect& label = layout.siteLabels[i];
          if (label.Width() <= 0.0f)
          {
            continue;
          }
          for (std::size_t j = 0; j < layout.siteMarks.size(); ++j)
          {
            Assert::IsFalse(Overlaps(label, layout.siteMarks[j]), L"A site's label covers a mark");
          }
          for (std::size_t j = i + 1; j < layout.siteLabels.size(); ++j)
          {
            Assert::IsFalse(Overlaps(label, layout.siteLabels[j]), L"Two sites' labels overlap");
          }
        }
      }
    }
  }

  TEST_METHOD(TappingASiteOpensItsSheetAndQueuesWhatIsChosen)
  {
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET})
    {
      BaseHarness harness(viewport);
      static_cast<void>(harness.Frame());
      const std::uint32_t free = FreeSite(harness.Fixture().Snapshot());
      static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[free].Center()));
      Assert::IsTrue(harness.Screen().SheetSite() == free);
      Assert::IsTrue(harness.Shows(std::wstring(L"Build on site ") + std::to_wstring(free + 1)));

      static_cast<void>(harness.Tap(L"Shipyard"));
      Assert::IsTrue(harness.ShowsStarting(L"Builds the survey ship"));
      const GameApp::BaseScreenResult queued = harness.Tap(L"Add to build queue");
      Assert::IsTrue(queued.queued);
      Assert::IsFalse(harness.Screen().SheetSite().has_value());
      Assert::IsTrue(harness.Fixture().Snapshot().QueuedOn(free) != nullptr);
      Assert::IsTrue(harness.Shows(L"Shipyard 1"));
    }
  }

  TEST_METHOD(ChoosingAModuleKeepsItsConsequencesClearOfThePinnedAction)
  {
    BaseHarness harness(BASE_PHONE);
    static_cast<void>(harness.Frame());
    const std::uint32_t site = FreeSite(harness.Fixture().Snapshot());
    static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[site].Center()));
    Assert::IsFalse(harness.Shows(L"Add to build queue"), L"Choose a module before committing resources");
    static_cast<void>(harness.Tap(L"Shipyard"));
    const auto textRect = [&](std::wstring_view _text)
    {
      const auto found = std::ranges::find(harness.Draw().Texts(), _text, &NeuronClient::TextItem::text);
      Assert::IsTrue(found != harness.Draw().Texts().end());
      return found->bounds;
    };
    const NeuronClient::Rect benefit = textRect(L"Builds the survey ship");
    const NeuronClient::Rect details = textRect(L"Cost and timing details");
    const NeuronClient::Rect action = textRect(L"Add to build queue");
    Assert::IsTrue(benefit.bottom <= details.top && details.bottom <= action.top,
                   L"Visible benefits and disclosure must not be covered by the pinned action");
    static_cast<void>(harness.Tap(L"Shipyard · change module"));
    Assert::IsTrue(harness.Shows(L"CHOOSE A MODULE") && !harness.Shows(L"Add to build queue"));
  }

  TEST_METHOD(AnOfferOpensItsSheetWhereTheSiteSheetStands)
  {
    // ADR-033: an offer's card opens the offer sheet; with nothing heard of it, the sheet closes.
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Opportunity, 2});
    const GameApp::BaseScreenResult result = harness.Frame();
    Assert::IsFalse(result.sheetOpen); // the fixture's base model offers no opportunity
    Assert::IsFalse(harness.Screen().Layout().sheet.has_value() && harness.Shows(L"Take"));
  }

  TEST_METHOD(TheSendSheetOpensOnABodyWhereTheSiteSheetStands)
  {
    // D166: the system map's "Send a ship here" opens the send sheet with a body, from outside the
    // base view's own taps; a site tapped then takes its place.
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET})
    {
      BaseHarness harness(viewport);
      static_cast<void>(harness.Frame());
      Assert::IsFalse(harness.Screen().Layout().ships.has_value()); // the fixture's base has no ship
      harness.EditScreen().OpenSend({std::nullopt, CommonLogic::BodyId{1}});
      const GameApp::BaseScreenResult open = harness.Frame();
      Assert::IsTrue(open.sheetOpen && harness.Screen().Layout().sheet.has_value());
      Assert::IsTrue(harness.Shows(L"SEND A SHIP"));
      Assert::IsTrue(harness.Shows(L"No ship of the base's is docked to send."));
      static_cast<void>(harness.Tap(L"Close"));
      Assert::IsFalse(harness.Screen().Sending().has_value());

      harness.EditScreen().OpenSend({std::nullopt, CommonLogic::BodyId{1}});
      static_cast<void>(harness.Frame());
      harness.EditScreen().Jump({GameApp::RailJump::Kind::Site, 0});
      static_cast<void>(harness.Frame());
      Assert::IsFalse(harness.Screen().Sending().has_value());
      Assert::IsTrue(harness.Screen().SheetSite() == 0u);
    }
  }

  TEST_METHOD(AHintsJumpOpensTheFreeSiteItNames)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    // A hint's jump to a free site (SA.7), as a tap on its card makes it.
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Site, FreeSite(harness.Fixture().Snapshot())});
    static_cast<void>(harness.Frame());
    const std::optional<std::uint32_t> site = harness.Screen().SheetSite();
    Assert::IsTrue(site.has_value());
    Assert::IsFalse(harness.Fixture().Snapshot().sites[*site].kind.has_value());
  }

  TEST_METHOD(EscapeClosesTheSheetAndBriefingLeaves)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[0].Center()));
    Assert::IsTrue(harness.Screen().SheetSite() == 0u);
    NeuronClient::InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    static_cast<void>(harness.Frame({escape}));
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().SheetSite().has_value());
    Assert::IsTrue(harness.Tap(L"Briefing").close);
  }
};

} // namespace GameAppTests
