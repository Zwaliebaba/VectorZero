#include "pch.h"

#include "AnswerComparison.h"
#include "BaseFeed.h"
#include "BaseFixture.h"
#include "BoardSheet.h"
#include "BaseModel.h"
#include "BaseScreen.h"
#include "BodyCard.h"
#include "BriefingText.h"
#include "ChamberlainHint.h"
#include "ChamberlainRail.h"
#include "DesignTokens.h"
#include "DrawList.h"
#include "EventRail.h"
#include "FirstReport.h"
#include "Flight.h"
#include "GroundSheet.h"
#include "Input.h"
#include "Layout.h"
#include "Ledger.h"
#include "LightDelay.h"
#include "MeshStarShadow.h"
#include "Message.h"
#include "OpportunityOffer.h"
#include "OpportunityRail.h"
#include "Order.h"
#include "OutcomeRail.h"
#include "OutpostCues.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "RaidHours.h"
#include "Pool.h"
#include "RaidRail.h"
#include "RequestDraft.h"
#include "RequestRail.h"
#include "RequestSheet.h"
#include "ResearchTree.h"
#include "SeatReading.h"
#include "SeatBrief.h"
#include "Situation.h"
#include "StarSystem.h"
#include "StationParts.h"
#include "StationTable.h"
#include "Units.h"
#include "SeatFeed.h"
#include "SeatText.h"
#include "SendSheet.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Temperament.h"
#include "Tuning.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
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
using NeuronClient::StationPart;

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
  explicit BaseHarness(NeuronClient::Size _viewport, BaseFixture::Moment _moment = BaseFixture::Moment::Start)
    : m_ui(HalfEmMeasure),
      m_viewport(_viewport),
      m_fixture(_moment)
  {
    // The base drawn as its station (D296), as the game draws it where the mesh pipeline stands.
    m_screen.SetStation(&StationTable());
  }

  GameApp::BaseScreenResult Frame(const std::vector<NeuronClient::InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {PIXELS_PER_MILLIMETER, true, m_interaction}, _input}, m_draw);
    GameApp::BaseSnapshot snapshot = m_fixture.Snapshot();
    if (m_amendBase)
    {
      m_amendBase(snapshot);
    }
    GameApp::BaseOrders orders = m_fixture.Orders();
    if (m_amend)
    {
      m_amend(orders);
    }
    const GameApp::BaseScreenResult result = m_screen.Show(m_ui, m_ui.Bounds(), snapshot, orders);
    m_ui.End();
    Assert::IsTrue(m_ui.PrimaryCount() <= 1, L"One Primary button on a page at most (UIDesignSystem.md 6.6)");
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

  /// A keyboard and a pointer, with which three panes start at a tablet's width (ADR-048).
  void UseMouse() noexcept
  {
    m_interaction = NeuronClient::InteractionMode::Mouse;
  }

  /// Changes the fixture's orders before each frame: a test's own halves, where the fixture has none.
  void Amend(std::function<void(GameApp::BaseOrders&)> _amend)
  {
    m_amend = std::move(_amend);
  }
  /// Changes the fixture's snapshot before each frame: what the fixture's base does not hold.
  void AmendBase(std::function<void(GameApp::BaseSnapshot&)> _amend)
  {
    m_amendBase = std::move(_amend);
  }

  /// A tap on the widget _id drawn in the last frame.
  GameApp::BaseScreenResult TapTarget(NeuronClient::WidgetId _id)
  {
    const std::optional<NeuronClient::Rect> target = m_ui.TargetRect(_id);
    if (!target.has_value())
    {
      throw std::logic_error("No widget with that id was drawn.");
    }
    return TapAt(target->Center());
  }

  /// A tap on the cross of the sheet open in the last frame (D234).
  GameApp::BaseScreenResult TapClose(std::string_view _sheet)
  {
    const std::optional<NeuronClient::Rect> cross = m_ui.TargetRect(NeuronClient::MakeId(std::string(_sheet) + "-close"));
    if (!cross.has_value())
    {
      throw std::logic_error("No sheet with that cross was drawn.");
    }
    return TapAt(cross->Center());
  }
  [[nodiscard]] bool ShowsStarting(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text.starts_with(_text); });
  }
  [[nodiscard]] std::size_t Count(std::wstring_view _text) const
  {
    return static_cast<std::size_t>(
      std::ranges::count_if(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; }));
  }

  [[nodiscard]] const GameApp::BaseScreen& Screen() const noexcept
  {
    return m_screen;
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
  NeuronClient::InteractionMode m_interaction = NeuronClient::InteractionMode::Touch;
  BaseFixture m_fixture;
  GameApp::BaseScreen m_screen;
  std::function<void(GameApp::BaseOrders&)> m_amend;
  std::function<void(GameApp::BaseSnapshot&)> m_amendBase;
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

// The fixture that stands in for SA.1 (ADR-030): it must play Game/Outpost-Modules.md 3.1's tables, or the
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

    // The Dock needs Command 2, and the fixture, which holds one of each (ADR-030), takes no second Mine.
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
  /// _later: an earlier raid, by another contact, was heard and is over, so this one is not the first
  /// raid and answers with no call sign: it is unknown ships or raiders by D399, not Errand (D414).
  explicit RaidBench(bool _later = false)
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

    if (_later)
    {
      Cl::Situation earlier;
      earlier.id = EARLIER_SITUATION;
      earlier.about = {Cl::SituationKind::UnknownContactInbound, cradle.index};
      earlier.contact = EARLIER;
      earlier.opened = seen - SimDuration::Days(2);
      earlier.actBy = earlier.opened + SimDuration::Hours(32);
      earlier.ended = earlier.opened + SimDuration::Hours(20);
      earlier.endedBecause = Cl::SituationEnd::TurnedAway;
      Hear(earlier);
    }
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

  /// A shadow's or an operation's sighting of _contact, of _empire, heard at _at.
  void Sighted(CommonLogic::ForceId _contact, CommonLogic::EmpireId _empire, SimTime _at)
  {
    CommonLogic::Message named;
    named.payload = CommonLogic::Identification{_contact, _empire, 1, _at};
    view.Receive(named, _at);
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

  /// The seat's orders: drafted to land at once, as at Cradle, and kept when sent with what prompted
  /// each (C-01).
  [[nodiscard]] GameApp::SeatOrders Orders()
  {
    GameApp::SeatOrders orders;
    orders.draft = [this](const CommonLogic::OrderRequest&)
    {
      const SimTime now = Now();
      return std::optional<CommonLogic::OrderMoments>{CommonLogic::OrderMoments{now, now, now, now}};
    };
    orders.submit = [this](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin _origin)
    {
      sent.push_back(_request);
      origins.push_back(_origin);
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
  static constexpr CommonLogic::ForceId EARLIER{2};       // the first raid's contact, in a later raid's bench
  static constexpr std::uint32_t EARLIER_SITUATION = 100; // its situation
  static constexpr SimDuration START = SimDuration::Hours(CommonLogic::FIRST_WEEK_START_HOUR);

  CommonLogic::StarSystem valen;
  CommonLogic::BodyId cradle;
  SimTime seen;
  CommonLogic::SeatBrief brief;
  CommonLogic::PlaceView view;
  CommonLogic::Situation situation;
  std::vector<CommonLogic::OrderRequest> sent;
  std::vector<CommonLogic::OrderOrigin> origins; // what prompted each order sent
  std::optional<SimTime> later;                  // the seat's time, when a test moves it on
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
    Assert::AreEqual(std::wstring(L"Errand heading for Cradle"), decision->title, L"The first raid answers as Errand (D414)");
    Assert::IsTrue(decision->decideBy.has_value() && *decision->decideBy <= *bench.situation.actBy);
    Assert::IsFalse(decision->changeBy);
    Assert::IsTrue(decision->lightLeft == bench.seen);
    Assert::IsTrue(decision->jump == GameApp::RailJump{GameApp::RailJump::Kind::Answer, 0});
    Assert::IsTrue(decision->detail.find(L"Could reach Cradle from") != std::wstring::npos);
    // Its clock reads from the first week's start, on the top bar's day of the run: act-by is day 4.
    Assert::IsTrue(decision->detail.find(L"Day 4 ") != std::wstring::npos);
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

  TEST_METHOD(TheSheetSaysWhatEachAnswerNeedsAndCosts)
  {
    // C-09 (P-12): on day 3, with Shield 1 and no guard ship at Cradle, the sheet says what Cradle has,
    // what raising the alert costs, and that scouting or meeting them outside needs a guard. The
    // chosen answer opens to what it does and risks (UIDesignSystem.md 6.7).
    RaidBench bench;
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.body = bench.cradle;
    report.region = RaidBench::REGION;
    report.state.levels[static_cast<std::size_t>(CommonLogic::ModuleKind::Defenses)] = 1;
    CommonLogic::Message heard;
    heard.payload = report;
    bench.view.Receive(heard, bench.situation.opened);
    const GameApp::AnswerOffer sheet =
      GameApp::AnswerOfferFor(bench.Feed(), bench.Orders(), 0, RaidBench::START).value_or(GameApp::AnswerOffer{});
    Assert::AreEqual(std::wstring(L"At Cradle: Shield 1 · no guard ship."), sheet.have);
    Assert::AreEqual(std::wstring(L"Ships stay in port; Cradle makes a quarter less."), sheet.choices[0].line);
    Assert::AreEqual(std::wstring(L"Now it would raise the alert: no guard there."), sheet.choices[1].line, L"Scout them");
    Assert::AreEqual(std::wstring(L"Now it would raise the alert: no guard there."), sheet.choices[2].line, L"Meet them outside");
    for (const GameApp::AnswerChoice& choice : sheet.choices)
    {
      Assert::IsFalse(choice.does.empty() || choice.risk.empty(), choice.name.c_str());
    }
    Assert::IsTrue(sheet.choices[0].does.find(L"Cradle makes a quarter less") != std::wstring::npos);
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
    // C-01: both began from the situation's card.
    Assert::IsTrue(bench.origins[0] == CommonLogic::OrderOrigin::Report && bench.origins[1] == CommonLogic::OrderOrigin::Report);
  }

  TEST_METHOD(ARaidIsOneStoryUntilItsSiegeEnds)
  {
    // D163: the scout reaches Cradle and lays siege. The unknown ships give way to the siege, and
    // the raid is not over; "Raid on Cradle: over" comes when the siege ends.
    RaidBench bench{true};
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
    // The owner's answer of 14 December 2026: the siege lifted, and no answer heard to it.
    Assert::IsTrue(over != after.end() && over->detail.starts_with(L"The siege of Cradle was lifted. It ended at "));
    Assert::IsFalse(titled(after, L"Cradle under siege"));
  }

  TEST_METHOD(ARaidThatEndsInASackSaysSo)
  {
    // D167: the siege of Cradle ends with a sack, the raiders gone with what they took. The raid is one
    // card of news that tells the sack, and the sack is not a card of its own.
    RaidBench bench{true};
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
    siege.applied = CommonLogic::Response::Hold;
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
                   over->detail.ends_with(L": the raiders took 26.4 materials and 12 propellant, and left. Hold out at Cradle, by "
                                          L"standing orders."));
    Assert::IsFalse(std::ranges::any_of(items, [](const RailItem& _item) { return _item.title.ends_with(L"last transmission"); }));
  }

  TEST_METHOD(ARaidThatIsOverSaysHowItEndedAndWhoAnswered)
  {
    // The owner's answer of 14 December 2026: the card says what the seat's view holds of the raid's
    // end, and no more: no siege, a siege lifted with relief or without, a payment, or a settlement
    // lost; the answer at the place struck, and whether the seat's order or standing orders chose it.
    // It claims no fight, since the view keeps no record of one.
    struct Case
    {
      const wchar_t* name;
      std::optional<CommonLogic::Response> siege; // the answer to the siege, if one was laid
      bool siegeByOrder;
      std::optional<CommonLogic::Response> help; // help sent to the siege's place
      std::optional<bool> scuttled;              // the place was lost: scuttled, or fell
      bool inboundByOrder;
      std::wstring_view title;
      std::wstring_view starts;
      std::wstring_view ends;
    };
    const std::array<Case, 7> cases = {{
      {L"no siege, standing orders", std::nullopt, false, std::nullopt, std::nullopt, false, L"Unknown ships at Cradle: over",
       L"No siege had been heard. Raise the alert at Cradle, by standing orders. It ended at ", L" there."},
      {L"no siege, the seat's order", std::nullopt, false, std::nullopt, std::nullopt, true, L"Unknown ships at Cradle: over",
       L"No siege had been heard. Raise the alert at Cradle, by your order. It ended at ", L" there."},
      {L"lifted with relief", CommonLogic::Response::Hold, false, CommonLogic::Response::RelieveAtOnce, std::nullopt, false,
       L"Raid on Cradle: over", L"The siege of Cradle was lifted; help went, by your order. It ended at ", L" there."},
      {L"lifted", CommonLogic::Response::Hold, false, std::nullopt, std::nullopt, false, L"Raid on Cradle: over",
       L"The siege of Cradle was lifted. Hold out at Cradle, by standing orders. It ended at ", L" there."},
      {L"bought off", CommonLogic::Response::BuyThemOff, true, std::nullopt, std::nullopt, false, L"Raid on Cradle: over \u2014 bought off",
       L"Bought off at Cradle, by your order. It ended at ", L" there."},
      {L"fell", CommonLogic::Response::Hold, false, std::nullopt, false, false, L"Raid on Cradle: over \u2014 Veil lost", L"Veil fell at ",
       L" there. Hold out at Veil, by standing orders."},
      {L"scuttled", CommonLogic::Response::EvacuateAndScuttle, true, std::nullopt, true, false, L"Raid on Cradle: over \u2014 Veil lost",
       L"Veil was scuttled at ", L" there. Evacuate and burn the stores at Veil, by your order."},
    }};
    for (const Case& raid : cases)
    {
      RaidBench bench{true};
      // A lost place is an outpost of the region, Veil: a home is never lost.
      const CommonLogic::BodyId place =
        raid.scuttled.has_value() ? bench.valen.FindBody("Veil").value_or(CommonLogic::BodyId{}) : bench.cradle;
      if (raid.scuttled.has_value())
      {
        bench.brief.regions.front().settlements.push_back({place, CommonLogic::SettlementKind::Outpost});
      }
      const SimTime arrived = bench.situation.opened + SimDuration::Hours(20);
      const SimTime ended = arrived + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS);
      CommonLogic::Situation inbound = bench.situation;
      inbound.about.subject = place.index;
      inbound.applied = CommonLogic::Response::StandTo;
      inbound.byOrder = raid.inboundByOrder;
      inbound.ended = arrived;
      bench.Hear(inbound);
      if (raid.siege.has_value())
      {
        CommonLogic::Situation siege;
        siege.id = bench.situation.id + 1;
        siege.about = {CommonLogic::SituationKind::SettlementUnderAssault, place.index};
        siege.opened = arrived;
        siege.ended = ended;
        siege.applied = raid.siege;
        siege.byOrder = raid.siegeByOrder;
        bench.Hear(siege);
      }
      if (raid.help.has_value())
      {
        CommonLogic::Situation help;
        help.id = bench.situation.id + 2;
        help.about = {CommonLogic::SituationKind::SettlementThreatened, place.index};
        help.opened = arrived;
        help.ended = ended;
        help.applied = raid.help;
        help.byOrder = true;
        bench.Hear(help);
      }
      if (raid.scuttled.has_value())
      {
        CommonLogic::LastTransmission lost;
        lost.settlement = place;
        lost.fell = ended;
        lost.scuttled = *raid.scuttled;
        CommonLogic::Message message;
        message.payload = lost;
        bench.view.Receive(message, ended);
      }
      bench.later = (raid.siege.has_value() ? ended : arrived) + SimDuration::Minutes(5);

      const std::vector<RailItem> items = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
      const auto over = std::ranges::find(items, raid.title, &RailItem::title);
      Assert::IsTrue(over != items.end() && over->section == RailSection::News, raid.name);
      Assert::IsTrue(over != items.end() && over->detail.starts_with(raid.starts) && over->detail.ends_with(raid.ends), raid.name);
      Assert::IsFalse(std::ranges::any_of(items, [](const RailItem& _item) { return _item.title.ends_with(L"last transmission"); }),
                      raid.name);
    }
  }

  // A-15, as the owner chose on 20 December 2026: the card says why the raid ended. Ships that
  // reached Cradle wait for Cradle's word from after their arrival, and then the card says they came
  // and left, or fought there, with no siege laid; ships that turned away say so in the title; and
  // ships lost from view are not called over. The answer is told as done. And D397: ships nobody has
  // named are unknown ships, not raiders, until a shadow's sighting names them.
  TEST_METHOD(ARaidThatIsOverSaysWhyItsRaidersStopped)
  {
    struct Case
    {
      const wchar_t* name;
      CommonLogic::SituationEnd because;
      CommonLogic::Response answer;
      bool byOrder;
      std::optional<bool> fought; // Cradle's word after the arrival, and whether it told of a fight
      bool named;                 // a shadow's sighting named the contact the raiders'
      std::wstring_view title;    // empty: no card of the raid's end yet
      std::wstring_view starts;
      std::wstring_view ends;
    };
    using CommonLogic::Response;
    using CommonLogic::SituationEnd;
    const std::array<Case, 8> cases = {{
      {L"reached and left", SituationEnd::Arrived, Response::StandTo, true, false, false, L"Unknown ships at Cradle: over",
       L"The unknown ships reached Cradle at ", L" and left; no siege was laid. Cradle raised the alert, by your order."},
      {L"reached and fought", SituationEnd::Arrived, Response::Shadow, false, true, false, L"Unknown ships at Cradle: over",
       L"The unknown ships reached Cradle at ",
       L" and fought there; no siege was laid. Cradle sent a ship to scout them, by standing orders."},
      {L"named, reached and left", SituationEnd::Arrived, Response::Shadow, false, false, true, L"Raid on Cradle: over",
       L"The raiders reached Cradle at ", L" and left; no siege was laid. Cradle sent a ship to scout them, by standing orders."},
      {L"reached, no word yet", SituationEnd::Arrived, Response::StandTo, true, std::nullopt, false, L"", L"", L""},
      {L"turned away", SituationEnd::TurnedAway, Response::CoverTheApproach, false, std::nullopt, false,
       L"Unknown ships at Cradle: over \u2014 turned away", L"The unknown ships turned away at ",
       L", before Cradle. Cradle sent its guard out to meet them, by standing orders."},
      {L"named, turned away", SituationEnd::TurnedAway, Response::Shadow, false, std::nullopt, true,
       L"Raid on Cradle: over \u2014 turned away", L"The raiders turned away at ",
       L", before Cradle. Cradle sent a ship to scout them, by standing orders."},
      {L"lost from view", SituationEnd::Lost, Response::StandTo, false, std::nullopt, false, L"Unknown ships at Cradle: lost from view",
       L"The unknown ships were lost from view at ", L", bound for Cradle. Cradle raised the alert, by standing orders."},
      {L"not recorded", SituationEnd::Unrecorded, Response::StandTo, false, std::nullopt, false, L"Unknown ships at Cradle: over",
       L"No siege had been heard. Raise the alert at Cradle, by standing orders. It ended at ", L" there."},
    }};
    for (const Case& raid : cases)
    {
      RaidBench bench{true};
      const SimTime ended = bench.situation.opened + SimDuration::Hours(20);
      CommonLogic::Situation inbound = bench.situation;
      inbound.applied = raid.answer;
      inbound.byOrder = raid.byOrder;
      inbound.ended = ended;
      inbound.endedBecause = raid.because;
      bench.Hear(inbound);
      if (raid.fought.has_value())
      {
        CommonLogic::SettlementReport word;
        word.settlement = bench.cradle;
        word.at = ended;
        word.fought = *raid.fought;
        CommonLogic::Message message;
        message.payload = word;
        bench.view.Receive(message, ended);
      }
      if (raid.named)
      {
        // The shadow met them on their way in: a sighting of the raiders' empire.
        const SimTime met = bench.situation.opened + SimDuration::Hours(2);
        bench.Sighted(RaidBench::SCOUT, CommonLogic::EmpireId{1}, met);
      }
      bench.later = ended + SimDuration::Minutes(5);

      const std::vector<RailItem> items = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
      const bool told =
        std::ranges::any_of(items, [](const RailItem& _item)
                            { return _item.title.starts_with(L"Raid on Cradle") || _item.title.starts_with(L"Unknown ships at Cradle"); });
      if (raid.title.empty())
      {
        Assert::IsFalse(told, raid.name);
        continue;
      }
      const auto over = std::ranges::find(items, raid.title, &RailItem::title);
      Assert::IsTrue(over != items.end() && over->section == RailSection::News, raid.name);
      Assert::IsTrue(over != items.end() && over->detail.starts_with(raid.starts) && over->detail.ends_with(raid.ends), raid.name);
    }
  }

  // The scout reaches Cradle and lays siege, priced as the governor quotes buying it off (D63, D75):
  // the inbound situation ended, the siege open, and Cradle reporting it.
  static SimTime LaySiege(RaidBench& _bench, std::int64_t _priceTenths, CommonLogic::Situation& _siege, bool _answered = true)
  {
    const SimTime arrived = _bench.situation.opened + SimDuration::Hours(20);
    CommonLogic::Situation inbound = _bench.situation;
    inbound.applied = CommonLogic::Response::StandTo;
    inbound.ended = arrived;
    _bench.Hear(inbound);
    _siege.id = _bench.situation.id + 1;
    _siege.about = {CommonLogic::SituationKind::SettlementUnderAssault, _bench.cradle.index};
    _siege.contact = RaidBench::SCOUT;
    _siege.opened = arrived;
    _siege.actBy = arrived + SimDuration::Hours(CommonLogic::ASSAULT_ACT_BY_HOURS);
    if (_answered)
    {
      _siege.applied = CommonLogic::Response::Hold;
    }
    _siege.buyOffPriceTenths = _priceTenths;
    _bench.Hear(_siege);
    CommonLogic::SettlementReport besieged;
    besieged.settlement = _bench.cradle;
    besieged.at = arrived;
    besieged.siegeSince = arrived;
    CommonLogic::Message laid;
    laid.payload = besieged;
    _bench.view.Receive(laid, arrived);
    return arrived;
  }

  // What the answer sheet's comparison prices buying the raiders off at, for the open siege.
  static std::optional<std::int64_t> ComparedPrice(const RaidBench& _bench, const CommonLogic::Situation& _siege)
  {
    const GameApp::SeatFeed feed = _bench.Feed();
    const CommonLogic::BriefRegion& region = _bench.brief.regions.front();
    const GameApp::KnownDoctrine known = GameApp::KnownDoctrineOf(region, _bench.view);
    const auto compared = CommonLogic::CompareAnswers(CommonLogic::CompareInputsFor(*feed.view, _siege, region.governor, known.odds));
    const auto buyOff = std::ranges::find(compared, CommonLogic::Response::BuyThemOff, &CommonLogic::AnswerComparison::response);
    return buyOff != compared.end() ? buyOff->priceMaterials : std::nullopt;
  }

  TEST_METHOD(TheSiegeIsACardInNextNewsUntilTheSackWithThePriceTheSheetCompares)
  {
    // C-06 (D163): from the time the siege is laid until the sack, "Cradle under siege" stands in
    // "Next news" with the sack's hour, stated once, and the price buying the raiders off has on the
    // answer sheet. It is no decision.
    RaidBench bench;
    CommonLogic::Situation siege;
    const SimTime arrived = LaySiege(bench, 200, siege);
    const SimTime sack = arrived + SimDuration::Days(CommonLogic::HOME_PLUNDER_CLOCK_DAYS);
    for (const SimDuration into : {SimDuration::Minutes(5), SimDuration::Days(1), SimDuration::Days(6)})
    {
      bench.later = arrived + into;
      const std::vector<RailItem> items = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
      const auto card = std::ranges::find_if(items, [](const RailItem& _item)
                                             { return _item.title == L"Cradle under siege" && _item.section == RailSection::ComingUp; });
      Assert::IsTrue(card != items.end(), L"The siege's card stands in Next news for its whole length");
      if (card == items.end())
      {
        continue;
      }
      Assert::IsTrue(card->at == sack, L"Its hour is the sack's");
      Assert::IsTrue(card->detail.starts_with(L"Raiders take the stores at "));
      Assert::IsTrue(card->detail.ends_with(L". Help that beats them, or paying them off (20 materials), ends it."), card->detail.c_str());
      Assert::IsFalse(card->decideBy.has_value(), L"Not a decision");
    }
    Assert::IsTrue(GameApp::BuyOffPriceMaterials(bench.Feed(), bench.cradle) == ComparedPrice(bench, siege));

    // A first payment to the same base has doubled the price (D61): the card and the sheet still agree.
    siege.buyOffPriceTenths = 400;
    bench.Hear(siege);
    const std::vector<RailItem> doubled = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    const auto card = std::ranges::find(doubled, std::wstring_view(L"Cradle under siege"), &RailItem::title);
    Assert::IsTrue(ComparedPrice(bench, siege) == std::optional<std::int64_t>{40});
    Assert::IsTrue(GameApp::BuyOffPriceMaterials(bench.Feed(), bench.cradle) == ComparedPrice(bench, siege));
    Assert::IsTrue(card != doubled.end() && card->detail.find(L"(40 materials)") != std::wstring::npos);

    // C-09: the answer sheet's Pay them to leave states the same price, on its line and in what it does.
    // The same doubled siege before standing orders have answered it, as its sheet offers it.
    RaidBench open;
    CommonLogic::Situation unanswered;
    open.later = LaySiege(open, 400, unanswered, false) + SimDuration::Minutes(5);
    Assert::IsTrue(GameApp::BuyOffPriceMaterials(open.Feed(), open.cradle) == std::optional<std::int64_t>{40});
    const auto readings = open.view.Situations();
    const auto found = std::ranges::find_if(readings, [&](const CommonLogic::SituationReading& _reading)
                                            { return _reading.report.situation.id == unanswered.id; });
    Assert::IsTrue(found != readings.end());
    const auto index = static_cast<std::uint32_t>(found - readings.begin());
    const GameApp::AnswerOffer sheet =
      GameApp::AnswerOfferFor(open.Feed(), open.Orders(), index, RaidBench::START).value_or(GameApp::AnswerOffer{});
    const auto buyOff = std::ranges::find(sheet.choices, CommonLogic::Response::BuyThemOff, &GameApp::AnswerChoice::response);
    Assert::IsTrue(buyOff != sheet.choices.end(), L"The sheet offers paying them off");
    if (buyOff != sheet.choices.end())
    {
      Assert::AreEqual(std::wstring(L"Raiders take 40 materials and go."), buyOff->line);
      Assert::IsTrue(buyOff->does.find(L"pays 40 materials") != std::wstring::npos, buyOff->does.c_str());
    }
  }

  TEST_METHOD(AfterTheSackCradleRecoversUntilOutputReturns)
  {
    // C-06: from the sack until output returns, "Cradle recovering" stands in "Next news" with that
    // hour; the home base's line on the map says the same, and the siege's card is gone.
    RaidBench bench;
    CommonLogic::Situation siege;
    const SimTime arrived = LaySiege(bench, 200, siege);
    Assert::IsTrue(GameApp::HomeBaseLine(bench.Feed(), bench.cradle).starts_with(L"home base · under siege since "));

    const SimTime sack = arrived + SimDuration::Days(CommonLogic::HOME_PLUNDER_CLOCK_DAYS);
    siege.ended = sack;
    bench.Hear(siege);
    CommonLogic::SettlementReport lifted;
    lifted.settlement = bench.cradle;
    lifted.at = sack;
    CommonLogic::Message ended;
    ended.payload = lifted;
    bench.view.Receive(ended, sack);
    CommonLogic::LastTransmission plundered;
    plundered.settlement = bench.cradle;
    plundered.fell = sack;
    plundered.materialsTakenTenths = 600;
    plundered.plundered = true;
    CommonLogic::Message last;
    last.payload = plundered;
    bench.view.Receive(last, sack);

    const SimTime returns = sack + SimDuration::Days(CommonLogic::SACK_OUTPUT_STOP_DAYS);
    bench.later = sack + SimDuration::Days(1);
    const std::vector<RailItem> items = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    const auto card = std::ranges::find(items, std::wstring_view(L"Cradle recovering"), &RailItem::title);
    Assert::IsTrue(card != items.end() && card->section == RailSection::ComingUp && card->at == returns);
    Assert::IsTrue(card != items.end() && card->detail.starts_with(L"Output returns at ") &&
                   card->detail.ends_with(L". The raiders took the stores above the reserve."));
    Assert::IsFalse(std::ranges::any_of(items, [](const RailItem& _item) { return _item.title == L"Cradle under siege"; }));
    Assert::IsTrue(GameApp::HomeBaseLine(bench.Feed(), bench.cradle).starts_with(L"home base · recovering until "));

    bench.later = returns;
    const std::vector<RailItem> after = GameApp::RaidRailItems(bench.Feed(), RaidBench::START);
    Assert::IsFalse(std::ranges::any_of(after, [](const RailItem& _item) { return _item.title == L"Cradle recovering"; }));
    Assert::AreEqual(std::wstring(L"home base · live"), GameApp::HomeBaseLine(bench.Feed(), bench.cradle));
  }

  TEST_METHOD(TheRaidIsToldInWordsOnTheMap)
  {
    // C-06: the raid's contact is inbound for Cradle, then besieging it; once its raid is over it is
    // spent, and its line is no longer drawn. RaidWords is the one place these are made. While inbound,
    // the tag states the hour the decision states it could reach Cradle from (M44). D397: it is
    // "UNKNOWN SHIPS" until it is named, and the siege it lays names it "RAIDERS", for good.
    RaidBench bench{true};
    GameApp::SeatFeed feed = bench.Feed();
    feed.startSinceMonday = RaidBench::START;
    const std::optional<GameApp::RaidTag> inbound = GameApp::RaidWords(feed, RaidBench::SCOUT);
    Assert::IsTrue(inbound.has_value());
    Assert::AreEqual(std::wstring(L"UNKNOWN SHIPS"), inbound.value_or(GameApp::RaidTag{}).name);
    const std::vector<RailItem> items = GameApp::RaidRailItems(feed, feed.startSinceMonday);
    constexpr std::wstring_view COULD_REACH = L"Could reach Cradle from ";
    const auto decision = std::ranges::find_if(items, [&](const RailItem& _item) { return _item.detail.contains(COULD_REACH); });
    Assert::IsTrue(decision != items.end(), L"The decision states the hour");
    if (decision != items.end())
    {
      const std::size_t from = decision->detail.find(COULD_REACH) + COULD_REACH.size();
      const std::wstring hour = decision->detail.substr(from, decision->detail.find(L'.', from) - from);
      Assert::AreEqual(L"inbound for Cradle · " + hour, inbound.value_or(GameApp::RaidTag{}).line);
    }
    Assert::IsFalse(inbound.value_or(GameApp::RaidTag{}).spent);
    Assert::IsFalse(GameApp::RaidWords(bench.Feed(), CommonLogic::ForceId{9}).has_value(), L"A contact that raised no raid");

    CommonLogic::Situation siege;
    const SimTime arrived = LaySiege(bench, 200, siege);
    bench.later = arrived + SimDuration::Days(1);
    const std::optional<GameApp::RaidTag> besieging = GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT);
    Assert::AreEqual(std::wstring(L"besieging Cradle"), besieging.value_or(GameApp::RaidTag{}).line);
    Assert::AreEqual(std::wstring(L"RAIDERS"), besieging.value_or(GameApp::RaidTag{}).name);

    siege.ended = arrived + SimDuration::Days(2);
    bench.Hear(siege);
    CommonLogic::SettlementReport lifted;
    lifted.settlement = bench.cradle;
    lifted.at = *siege.ended;
    CommonLogic::Message ended;
    ended.payload = lifted;
    bench.view.Receive(ended, *siege.ended);
    bench.later = *siege.ended + SimDuration::Hours(1);
    const std::optional<GameApp::RaidTag> spent = GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT);
    Assert::IsTrue(spent.has_value() && spent->spent); // what it then does is ARaidThatIsOverSaysWhatItsShipsDo's (D413)
    Assert::AreEqual(std::wstring(L"RAIDERS"), spent.value_or(GameApp::RaidTag{}).name, L"The siege it laid named it");
  }

  TEST_METHOD(ARaidThatIsOverSaysWhatItsShipsDo)
  {
    // D413: once its raid is over, a contact in sight says what it does against the place it raided,
    // from what the sensor sees: at it, holding off it, or leaving it. Closing on it again, it keeps
    // the contact's own words, and so does one out of sight.
    namespace Cl = CommonLogic;
    const auto lineFor = [](Cl::Vec2 _offsetMeters, Cl::Vec2 _velocity, Cl::Vec2 _acceleration, bool _inView = true)
    {
      RaidBench bench;
      bench.situation.ended = bench.seen + SimDuration::Hours(48);
      bench.Hear(bench.situation);
      const SimTime at = *bench.situation.ended + SimDuration::Hours(2);
      const Cl::Vec2 cradleAt = bench.valen.BodyPositionAt(bench.cradle, at.InSeconds());
      const Cl::Vec2 cradleVelocity = bench.valen.BodyPositionAt(bench.cradle, at.InSeconds() + 1.0) - cradleAt;
      Cl::TrackReport track;
      track.contact = RaidBench::SCOUT;
      track.inView = _inView;
      track.lightLeft = at;
      track.positionMeters = cradleAt + _offsetMeters;
      track.velocityMetersPerSecond = cradleVelocity + _velocity;
      track.accelerationMetersPerSecondSquared = _acceleration;
      track.brightness = _acceleration.Length() > 0.0 ? Cl::Brightness::HardBurn : Cl::Brightness::Coasting;
      bench.view.Receive(track, at + SimDuration::Seconds(1));
      bench.later = at + SimDuration::Minutes(1);
      const std::optional<GameApp::RaidTag> tag = GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT);
      Assert::IsTrue(tag.has_value() && tag->spent);
      return tag.value_or(GameApp::RaidTag{}).line;
    };
    const Cl::Vec2 still{};
    Assert::AreEqual(std::wstring(L"holding 32,543 km off Cradle"), lineFor({32'543'000.0, 0.0}, still, still));
    Assert::AreEqual(std::wstring(L"at Cradle"), lineFor(still, still, still));
    Assert::AreEqual(std::wstring(L"leaving Cradle"), lineFor({1.0e8, 0.0}, {5'000.0, 0.0}, still));
    Assert::AreEqual(std::wstring(L"leaving Cradle"), lineFor(still, still, {9.81, 0.0}), L"Burning away from where it was docked");
    Assert::AreEqual(std::wstring(), lineFor({1.0e8, 0.0}, {-5'000.0, 0.0}, still), L"Closing again: the contact's own words");
    Assert::AreEqual(std::wstring(), lineFor({32'543'000.0, 0.0}, still, still, false), L"Out of sight: how it went dark");
  }

  TEST_METHOD(UnknownShipsAreRaidersOnceASightingNamesThem)
  {
    // D397: a sighting shows that something is there, not whose it is (D27). The map names a raid's
    // contact "RAIDERS" only once a shadow's or an operation's sighting names it of an empire that is
    // not the trader's; while inbound, and once its raid is over unnamed, it is "UNKNOWN SHIPS".
    RaidBench bench{true};
    Assert::AreEqual(std::wstring(L"UNKNOWN SHIPS"), GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT).value_or(GameApp::RaidTag{}).name);
    const SimTime met = bench.situation.opened + SimDuration::Minutes(5);
    bench.Sighted(RaidBench::SCOUT, CommonLogic::TRADER_EMPIRE, met);
    bench.later = met + SimDuration::Minutes(1);
    Assert::AreEqual(std::wstring(L"UNKNOWN SHIPS"), GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT).value_or(GameApp::RaidTag{}).name,
                     L"The trader's name is no raider's");
    Assert::IsFalse(GameApp::ContactNamed(bench.view, RaidBench::SCOUT));

    RaidBench named{true};
    const SimTime sighted = named.situation.opened + SimDuration::Minutes(5);
    named.Sighted(RaidBench::SCOUT, CommonLogic::EmpireId{1}, sighted);
    named.later = sighted + SimDuration::Minutes(1);
    Assert::IsTrue(GameApp::ContactNamed(named.view, RaidBench::SCOUT));
    Assert::AreEqual(std::wstring(L"RAIDERS"), GameApp::RaidWords(named.Feed(), RaidBench::SCOUT).value_or(GameApp::RaidTag{}).name);

    // A raid over with no siege and no sighting stays unknown ships, its line spent.
    RaidBench gone{true};
    CommonLogic::Situation inbound = gone.situation;
    inbound.ended = gone.situation.opened + SimDuration::Hours(3);
    inbound.endedBecause = CommonLogic::SituationEnd::TurnedAway;
    gone.Hear(inbound);
    gone.later = *inbound.ended + SimDuration::Minutes(5);
    const std::optional<GameApp::RaidTag> spent = GameApp::RaidWords(gone.Feed(), RaidBench::SCOUT);
    Assert::IsTrue(spent.has_value() && spent->spent);
    Assert::AreEqual(std::wstring(L"UNKNOWN SHIPS"), spent.value_or(GameApp::RaidTag{}).name);
  }

  TEST_METHOD(TheFirstInboundRaidCarriesTheStorysPlantedLine)
  {
    // C-11 (Game/Story.md, section 6): the one planted line rides on the first inbound raid the seat
    // heard of, the day-3 scout, and on no raid after it. It names the ship whose call sign it is (D414).
    RaidBench bench;
    constexpr std::wstring_view PLANTED = L"It answers with the call sign of Errand, a ship of the first expedition.";
    Assert::AreEqual(std::wstring(PLANTED), GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT).value_or(GameApp::RaidTag{}).planted);

    constexpr CommonLogic::ForceId SECOND{2};
    CommonLogic::Situation later = bench.situation;
    later.id = bench.situation.id + 1;
    later.contact = SECOND;
    later.opened = bench.situation.opened + SimDuration::Days(6);
    later.actBy = later.opened + SimDuration::Hours(32);
    bench.Hear(later);
    bench.later = later.opened + SimDuration::Minutes(10);
    const std::optional<GameApp::RaidTag> second = GameApp::RaidWords(bench.Feed(), SECOND);
    Assert::IsTrue(second.has_value() && second->name == L"UNKNOWN SHIPS");
    Assert::IsTrue(second.value_or(GameApp::RaidTag{}).planted.empty(), L"A later raid carries no planted line");
    Assert::AreEqual(std::wstring(PLANTED), GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT).value_or(GameApp::RaidTag{}).planted);
  }

  TEST_METHOD(TheFirstRaidAnswersAsErrandToTheEnd)
  {
    // D414: the first raid's contact answers with the call sign of Errand, a ship of the first
    // expedition, and goes by that name on the map and on its cards from the moment the seat hears of
    // it, through the siege it lays, to its end; one ship by its name, so "was", not "were".
    RaidBench bench;
    const auto titled = [](const std::vector<RailItem>& _items, std::wstring_view _title)
    { return std::ranges::find(_items, _title, &RailItem::title) != _items.end(); };
    Assert::AreEqual(std::wstring(L"ERRAND"), GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT).value_or(GameApp::RaidTag{}).name);
    Assert::IsTrue(titled(GameApp::RaidRailItems(bench.Feed(), RaidBench::START), L"Errand heading for Cradle"));

    CommonLogic::Situation siege;
    const SimTime arrived = LaySiege(bench, 200, siege);
    bench.later = arrived + SimDuration::Days(1);
    const std::optional<GameApp::RaidTag> besieging = GameApp::RaidWords(bench.Feed(), RaidBench::SCOUT);
    Assert::AreEqual(std::wstring(L"ERRAND"), besieging.value_or(GameApp::RaidTag{}).name, L"The siege does not rename it");
    Assert::AreEqual(std::wstring(L"besieging Cradle"), besieging.value_or(GameApp::RaidTag{}).line);

    RaidBench lost;
    CommonLogic::Situation inbound = lost.situation;
    inbound.applied = CommonLogic::Response::StandTo;
    inbound.ended = lost.situation.opened + SimDuration::Hours(20);
    inbound.endedBecause = CommonLogic::SituationEnd::Lost;
    lost.Hear(inbound);
    lost.later = *inbound.ended + SimDuration::Minutes(5);
    const std::vector<RailItem> items = GameApp::RaidRailItems(lost.Feed(), RaidBench::START);
    const auto over = std::ranges::find(items, std::wstring_view(L"Errand at Cradle: lost from view"), &RailItem::title);
    Assert::IsTrue(over != items.end() && over->detail.starts_with(L"Errand was lost from view at "));

    // The first-encounter hint calls it by the same name; a later raid's hint, unknown ships.
    const auto threatHint = [](const RaidBench& _bench)
    {
      CommonLogic::ChamberlainHint threat;
      threat.kind = CommonLogic::HintKind::Threat;
      const std::span<const CommonLogic::SituationReading> situations = _bench.view.Situations();
      const auto scout = std::ranges::find(situations, std::optional{RaidBench::SCOUT},
                                           [](const CommonLogic::SituationReading& _reading) { return _reading.report.situation.contact; });
      threat.situation = static_cast<std::uint32_t>(scout - situations.begin());
      return GameApp::HintRailItem(threat, _bench.Feed(), RaidBench::START);
    };
    const RailItem first = threatHint(RaidBench{});
    Assert::AreEqual(std::wstring(L"Errand is coming"), first.title);
    Assert::IsTrue(first.detail.starts_with(L"Answer it, "));
    const RailItem later = threatHint(RaidBench{true});
    Assert::AreEqual(std::wstring(L"Unknown ships are coming"), later.title);
    Assert::IsTrue(later.detail.starts_with(L"Answer them, "));
  }

  TEST_METHOD(ASurveyShipOnItsWayIsNamedWithWhereItGoes)
  {
    const RaidBench bench;
    CommonLogic::ChamberlainHint hint;
    hint.kind = CommonLogic::HintKind::SurveyShip;
    hint.point = CommonLogic::HintPoint::Send;
    hint.to = bench.Feed().system->FindBody("Veil").value_or(CommonLogic::BodyId{});
    hint.waiting = true;
    const RailItem item = GameApp::HintRailItem(hint, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"The survey ship is on its way to Veil"), item.title);
    Assert::IsTrue(item.jump.kind == GameApp::RailJump::Kind::Place && item.jump.body == hint.to);
  }

  TEST_METHOD(TheFirstHintCarriesNoPremise)
  {
    // D309 (Game/Story.md, section 6): the premise is told in the arrival (C-19), and the first hint holds the build
    // alone, before an order is sent and after.
    RaidBench bench;
    CommonLogic::ChamberlainHint first;
    first.kind = CommonLogic::HintKind::FirstBuild;
    first.point = CommonLogic::HintPoint::Module;
    first.module = CommonLogic::ModuleKind::Shipyard;
    constexpr std::wstring_view HOW = L"On a free site. It builds ships, starting with a survey ship.";
    const RailItem before = GameApp::HintRailItem(first, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Your first build: a Shipyard"), before.title);
    Assert::AreEqual(std::wstring(HOW), before.detail);

    CommonLogic::Order order;
    order.id = 1;
    order.kind = CommonLogic::OrderKind::AnswerRequest;
    bench.view.Record(order, {});
    const RailItem after = GameApp::HintRailItem(first, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(HOW), after.detail);
  }

  TEST_METHOD(ASiegesSackAndOutputsReturnFollowFromWhatTheSeatHeard)
  {
    // C-06: the hour the raiders take the stores is the siege's start and the home's 7-day clock; the
    // hour output returns is the fall and SACK_OUTPUT_STOP_DAYS. Neither needs a report of its own.
    RaidBench bench;
    const SimTime arrived = bench.situation.opened + SimDuration::Hours(20);
    CommonLogic::SettlementReport besieged;
    besieged.settlement = bench.cradle;
    besieged.at = arrived;
    besieged.siegeSince = arrived;
    CommonLogic::Message laid;
    laid.payload = besieged;
    bench.view.Receive(laid, arrived);
    bench.later = arrived + SimDuration::Hours(20);

    const std::optional<GameApp::StandingSiege> siege = GameApp::StandingSiegeAt(bench.Feed(), bench.cradle);
    Assert::IsTrue(siege.has_value());
    Assert::IsTrue(siege.value_or(GameApp::StandingSiege{}).since == arrived);
    const SimTime sack = arrived + SimDuration::Days(CommonLogic::HOME_PLUNDER_CLOCK_DAYS);
    Assert::IsTrue(siege.value_or(GameApp::StandingSiege{}).sack == sack, L"A home's clock is 7 days");
    Assert::AreEqual(std::size_t{1}, GameApp::StandingSieges(bench.Feed()).size());
    Assert::IsTrue(GameApp::Recoveries(bench.Feed()).empty(), L"Nothing has fallen yet");

    // The sack: the siege ends, and output stops until it returns.
    CommonLogic::SettlementReport lifted = besieged;
    lifted.at = sack;
    lifted.siegeSince.reset();
    CommonLogic::Message ended;
    ended.payload = lifted;
    bench.view.Receive(ended, sack);
    CommonLogic::LastTransmission plundered;
    plundered.settlement = bench.cradle;
    plundered.fell = sack;
    plundered.plundered = true;
    CommonLogic::Message last;
    last.payload = plundered;
    bench.view.Receive(last, sack);
    bench.later = sack + SimDuration::Days(1);
    Assert::IsFalse(GameApp::StandingSiegeAt(bench.Feed(), bench.cradle).has_value(), L"The siege ended with the sack");
    const std::optional<GameApp::Recovery> recovery = GameApp::RecoveryAt(bench.Feed(), bench.cradle);
    Assert::IsTrue(recovery.has_value());
    Assert::IsTrue(recovery.value_or(GameApp::Recovery{}).returns == sack + SimDuration::Days(CommonLogic::SACK_OUTPUT_STOP_DAYS));

    bench.later = sack + SimDuration::Days(CommonLogic::SACK_OUTPUT_STOP_DAYS);
    Assert::IsFalse(GameApp::RecoveryAt(bench.Feed(), bench.cradle).has_value(), L"Output has returned");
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
    Assert::IsTrue(items[0].section == RailSection::Offer && items[0].expires); // its own group, uncounted (D265)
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
    Assert::IsTrue(bench.origins[0] == CommonLogic::OrderOrigin::Offer, L"an offer taken began from its card (C-01)");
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

// The rail's requests (D114, D243, SB.6, ADR-062): a governor's request heard is a decision until the
// seat answers it; its sheet offers the drafted order to send as it is, alter or refuse.
TEST_CLASS(RequestRailTests)
{
public:
  static constexpr CommonLogic::PlaceId COLONY{1};

  /// A request from the colony at Marrow, heard an hour before the bench's now.
  static CommonLogic::RequestReport HearRequest(RaidBench& _bench, std::uint32_t _index, CommonLogic::RequestKind _kind)
  {
    CommonLogic::RequestReport report;
    report.request = _index;
    report.about.kind = _kind;
    report.about.region = COLONY;
    report.about.drafted = _bench.Now() - SimDuration::Hours(2);
    report.about.heard = _bench.Now() - SimDuration::Hours(1);
    report.about.module = CommonLogic::ModuleKind::Depot;
    report.about.level = 2;
    report.body = _bench.valen.FindBody("Marrow").value_or(CommonLogic::BodyId{});
    CommonLogic::Message message;
    message.payload = report;
    _bench.view.Receive(message, report.about.heard);
    return report;
  }

  /// The seat's answer to _request, recorded in its view as a sent order is.
  static void RecordAnswer(RaidBench& _bench, std::uint32_t _request, CommonLogic::RequestAnswer _answer)
  {
    CommonLogic::Order order;
    order.id = 40;
    order.kind = CommonLogic::OrderKind::AnswerRequest;
    order.recipient = COLONY;
    order.request = _request;
    order.answer = _answer;
    _bench.view.Record(order, {});
  }

  TEST_METHOD(AHeardRequestIsADecisionUntilItIsAnswered)
  {
    RaidBench bench;
    const CommonLogic::RequestReport report = HearRequest(bench, 2, CommonLogic::RequestKind::Project);
    const std::vector<RailItem> items = GameApp::RequestRailItems(bench.Feed(), bench.Feed().startSinceMonday);
    Assert::AreEqual(std::size_t{1}, items.size());
    Assert::IsTrue(items[0].section == RailSection::Decision && !items[0].decideBy.has_value());
    Assert::AreEqual(std::wstring(L"Marrow asks for a new project"), items[0].title);
    Assert::IsTrue(items[0].jump == GameApp::RailJump{GameApp::RailJump::Kind::Request, 2, report.body});

    // Its card: the drafted plan, and Send carries the order and then the answer.
    GameApp::BaseOrders orders;
    GameApp::AddRequestOrders(orders, bench.Feed(), bench.Orders(), RaidBench::START);
    const std::optional<GameApp::RequestCard> card = orders.RequestCardFor(2);
    if (!card.has_value() || !card->drafted.has_value())
    {
      Assert::Fail(L"The request has no card with a drafted order.");
      return;
    }
    const CommonLogic::OrderRequest drafted = *card->drafted;
    Assert::IsTrue(card->answerable && !card->lands.empty() && !card->offers.empty());
    Assert::IsTrue(drafted.kind == CommonLogic::OrderKind::SetPlan && drafted.recipient == COLONY);
    Assert::IsTrue(drafted.plan.project == CommonLogic::ModuleKind::Depot && drafted.plan.projectLevel == 2);
    Assert::IsTrue(orders.SendForRequest(2, drafted));
    Assert::AreEqual(std::size_t{2}, bench.sent.size());
    Assert::IsTrue(bench.sent[0].kind == CommonLogic::OrderKind::SetPlan);
    Assert::IsTrue(bench.sent[1].kind == CommonLogic::OrderKind::AnswerRequest && bench.sent[1].request == 2 &&
                   bench.sent[1].answer == CommonLogic::RequestAnswer::Sent && bench.sent[1].recipient == COLONY);
    // C-01: the drafted order and its answer both began from the request's card.
    Assert::IsTrue(bench.origins[0] == CommonLogic::OrderOrigin::Request && bench.origins[1] == CommonLogic::OrderOrigin::Request);
    Assert::IsFalse(orders.RequestCardFor(3).has_value());

    // Answered, it leaves the rail and is answered no more.
    RecordAnswer(bench, report.request, CommonLogic::RequestAnswer::Sent);
    Assert::IsTrue(GameApp::RequestRailItems(bench.Feed(), bench.Feed().startSinceMonday).empty());
    GameApp::BaseOrders later;
    GameApp::AddRequestOrders(later, bench.Feed(), bench.Orders(), RaidBench::START);
    const std::optional<GameApp::RequestCard> answered = later.RequestCardFor(2);
    Assert::IsTrue(answered.has_value() && !answered->answerable);
    Assert::IsFalse(later.SendForRequest(2, drafted));
    Assert::IsFalse(later.AnswerRequest(2, CommonLogic::RequestAnswer::Refused));
    Assert::AreEqual(std::size_t{2}, bench.sent.size());
  }

  // D431: Defences asked for against a raid are decided by when their governor takes them; then they are in
  // its hands; and once it says so they are news, whose card changes the plan over the colony alone.
  // The raid's hour in a request's words is read on the run's own clock, not on the feed's default start.
  TEST_METHOD(ARequestTellsTheRaidsHourOnTheRunsClock)
  {
    RaidBench bench;
    const CommonLogic::RequestReport report = HearRequest(bench, 2, CommonLogic::RequestKind::Reinforcements);
    for (const SimDuration start : {SimDuration::Hours(7), SimDuration::Hours(19)})
    {
      const std::vector<RailItem> items = GameApp::RequestRailItems(bench.Feed(), start);
      Assert::AreEqual(std::size_t{1}, items.size());
      Assert::IsTrue(items[0].detail.contains(GameApp::DayClockText(report.about.raidArrives, start)));
    }
  }

  TEST_METHOD(ARequestItsGovernorTakesIsNewsToKeepOrChange)
  {
    RaidBench bench;
    CommonLogic::RequestReport report;
    report.request = 4;
    report.about.kind = CommonLogic::RequestKind::Project;
    report.about.region = COLONY;
    report.about.raidPoints = 1;
    report.about.drafted = bench.Now() - SimDuration::Hours(2);
    report.about.heard = bench.Now() - SimDuration::Hours(1);
    report.about.raidArrives = bench.Now() + SimDuration::Days(2);
    report.about.module = CommonLogic::ModuleKind::Defenses;
    report.about.level = 1;
    report.body = bench.valen.FindBody("Marrow").value_or(CommonLogic::BodyId{});
    const auto hear = [&](SimTime _at)
    {
      CommonLogic::Message message;
      message.payload = report;
      bench.view.Receive(message, _at);
    };
    hear(report.about.heard);
    std::vector<RailItem> items = GameApp::RequestRailItems(bench.Feed(), bench.Feed().startSinceMonday);
    const SimTime until = report.about.heard + SimDuration::Hours(CommonLogic::GOVERNOR_TAKES_AFTER_HOURS);
    Assert::IsTrue(items.size() == 1 && items[0].section == RailSection::Decision && items[0].decideBy == until);
    GameApp::SeatFeed feed = bench.Feed();
    feed.now = until;
    items = GameApp::RequestRailItems(feed, feed.startSinceMonday);
    Assert::IsTrue(items.size() == 1 && items[0].section == RailSection::InFlight && items[0].at == until + SimDuration::Hours(2));
    Assert::AreEqual(std::wstring(L"Marrow's governor decides"), items[0].title);
    std::optional<GameApp::RequestCard> card = GameApp::RequestCardFor(feed, bench.Orders(), 4, RaidBench::START);
    Assert::IsTrue(card.has_value() && !card->answerable && !card->taken && card->standing == L"With its governor");

    report.about.state = CommonLogic::RequestState::Closed;
    report.about.answer = CommonLogic::RequestAnswer::Taken;
    report.taken = until + SimDuration::Hours(1);
    report.plan.project = CommonLogic::ModuleKind::Defenses;
    report.plan.projectLevel = 1;
    feed.now = until + SimDuration::Hours(2);
    hear(feed.now);
    items = GameApp::RequestRailItems(feed, feed.startSinceMonday);
    Assert::IsTrue(items.size() == 1 && items[0].section == RailSection::News && items[0].headline && items[0].at == feed.now);
    Assert::AreEqual(std::wstring(L"Marrow: Shield 1 ordered by your governor"), items[0].title);
    card = GameApp::RequestCardFor(feed, bench.Orders(), 4, RaidBench::START);
    Assert::IsTrue(card.has_value() && card->taken && !card->answerable && !card->alterable);
    CommonLogic::OutpostReport colony;
    colony.region = COLONY;
    card = GameApp::RequestCardFor(feed, bench.Orders(), 4, RaidBench::START, &colony);
    Assert::IsTrue(card.has_value() && card->alterable && card->drafted.has_value());
    feed.now = feed.now + SimDuration::Days(8);
    Assert::IsTrue(GameApp::RequestRailItems(feed, feed.startSinceMonday).empty(), L"Old news");
  }

  // D433: reinforcements home sent by its guard orders are news, with a card that has nothing to answer.
  TEST_METHOD(ARequestHomeRelievedIsNews)
  {
    RaidBench bench;
    CommonLogic::RequestReport report = HearRequest(bench, 6, CommonLogic::RequestKind::Reinforcements);
    report.about.state = CommonLogic::RequestState::Closed;
    report.about.answer = CommonLogic::RequestAnswer::Relieved;
    report.taken = bench.Now();
    report.relief = 2;
    CommonLogic::Message message;
    message.payload = report;
    bench.view.Receive(message, bench.Now());
    GameApp::SeatFeed feed = bench.Feed();
    const std::vector<RailItem> items = GameApp::RequestRailItems(feed, feed.startSinceMonday);
    Assert::IsTrue(items.size() == 1 && items[0].section == RailSection::News && items[0].headline);
    Assert::AreEqual(std::wstring(L"Home sent 2 guard ships to Marrow"), items[0].title);
    const std::optional<GameApp::RequestCard> card = GameApp::RequestCardFor(feed, bench.Orders(), 6, RaidBench::START);
    Assert::IsTrue(card.has_value() && !card->answerable && !card->taken && !card->drafted.has_value() && card->offers.empty());
    Assert::IsTrue(card.has_value() && card->standing == L"Answered by your guard orders");
    feed.now = feed.now + SimDuration::Days(8);
    Assert::IsTrue(GameApp::RequestRailItems(feed, feed.startSinceMonday).empty(), L"Old news");
  }

  TEST_METHOD(WithNothingToSendARequestCanOnlyBeRefused)
  {
    RaidBench bench;
    static_cast<void>(HearRequest(bench, 0, CommonLogic::RequestKind::Goods));
    GameApp::BaseOrders orders;
    GameApp::AddRequestOrders(orders, bench.Feed(), bench.Orders(), RaidBench::START);
    const std::optional<GameApp::RequestCard> card = orders.RequestCardFor(0);
    if (!card.has_value())
    {
      Assert::Fail(L"The request has no card.");
      return;
    }
    Assert::IsTrue(card->answerable && !card->drafted.has_value());
    Assert::AreEqual(std::wstring(L"No freighter is docked at a base with goods to spare."), card->offers);
    // A goods request takes no grant; a refusal goes alone.
    Assert::IsFalse(orders.AnswerRequest(0, CommonLogic::RequestAnswer::Granted));
    Assert::IsTrue(orders.AnswerRequest(0, CommonLogic::RequestAnswer::Refused));
    Assert::AreEqual(std::size_t{1}, bench.sent.size());
    Assert::IsTrue(bench.sent[0].kind == CommonLogic::OrderKind::AnswerRequest &&
                   bench.sent[0].answer == CommonLogic::RequestAnswer::Refused && bench.sent[0].request == 0);
    Assert::IsTrue(bench.origins[0] == CommonLogic::OrderOrigin::Request);
  }

  // D243: leave to found is not drafted; it is granted or refused, and nothing else.
  TEST_METHOD(LeaveToFoundIsGrantedOrRefused)
  {
    RaidBench bench;
    static_cast<void>(HearRequest(bench, 3, CommonLogic::RequestKind::Found));
    GameApp::BaseOrders orders;
    GameApp::AddRequestOrders(orders, bench.Feed(), bench.Orders(), RaidBench::START);
    const std::optional<GameApp::RequestCard> card = orders.RequestCardFor(3);
    if (!card.has_value())
    {
      Assert::Fail(L"The request has no card.");
      return;
    }
    Assert::IsTrue(card->answerable && !card->drafted.has_value() && !card->alterable);
    Assert::AreEqual(std::wstring(L"Marrow asks to found"), card->title);
    Assert::AreEqual(std::wstring(L"Grant its governor leave to found."), card->offers);
    Assert::IsFalse(orders.AnswerRequest(3, CommonLogic::RequestAnswer::Sent));
    Assert::IsTrue(orders.AnswerRequest(3, CommonLogic::RequestAnswer::Granted));
    Assert::AreEqual(std::size_t{1}, bench.sent.size());
    Assert::IsTrue(bench.sent[0].kind == CommonLogic::OrderKind::AnswerRequest &&
                   bench.sent[0].answer == CommonLogic::RequestAnswer::Granted && bench.sent[0].request == 3 &&
                   bench.sent[0].recipient == COLONY);
  }

  TEST_METHOD(GrantOnTheSheetAnswersLeaveToFound)
  {
    BaseHarness harness(BASE_DESKTOP);
    std::vector<std::pair<std::uint32_t, CommonLogic::RequestAnswer>> answers;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.requestCard = [](std::uint32_t _request) -> std::optional<GameApp::RequestCard>
        {
          GameApp::RequestCard card;
          card.request = _request;
          card.kind = CommonLogic::RequestKind::Found;
          card.title = L"Marrow asks to found";
          card.offers = L"Grant its governor leave to found.";
          card.answerable = true;
          return card;
        };
        _orders.answerRequest = [&](std::uint32_t _request, CommonLogic::RequestAnswer _answer)
        {
          answers.emplace_back(_request, _answer);
          return true;
        };
      });
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Request, 6});
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Grant") && harness.Shows(L"Refuse"));
    Assert::IsFalse(harness.Shows(L"Send") || harness.Shows(L"Alter"));
    static_cast<void>(harness.Tap(L"Grant"));
    Assert::AreEqual(std::size_t{1}, answers.size());
    Assert::IsTrue(answers[0].first == 6 && answers[0].second == CommonLogic::RequestAnswer::Granted);
    Assert::IsFalse(harness.Screen().Requesting().has_value());
  }

  TEST_METHOD(StageBsHintsSayWhereAndLandThere)
  {
    // SB.11, ADR-070: B's hints name their bodies from the map, never in fixed text, and land where
    // what they point at is: a project request on its colony's screen, as its rail item does.
    RaidBench bench;
    const CommonLogic::RequestReport report = HearRequest(bench, 2, CommonLogic::RequestKind::Project);
    const CommonLogic::BodyId marrow = report.body;
    CommonLogic::ChamberlainHint request;
    request.kind = CommonLogic::HintKind::FirstRequest;
    request.point = CommonLogic::HintPoint::Request;
    request.request = 2;
    request.to = marrow;
    const RailItem asked = GameApp::HintRailItem(request, bench.Feed(), RaidBench::START);
    Assert::IsTrue(asked.section == RailSection::Hint);
    // The request's own jump, marked as a hint's (C-01, D280).
    GameApp::RailJump expected = GameApp::RequestJump(report);
    expected.fromHint = true;
    Assert::IsTrue(asked.jump == expected && asked.jump.body == marrow);
    Assert::IsTrue(asked.detail.starts_with(L"Marrow's governor has asked"));

    CommonLogic::ChamberlainHint found;
    found.kind = CommonLogic::HintKind::Charter;
    found.point = CommonLogic::HintPoint::Send;
    found.ship = 4;
    found.from = bench.cradle;
    found.to = marrow;
    found.shipKind = CommonLogic::ShipKind::Settler;
    found.errand = CommonLogic::ShipErrand::Found;
    RailItem item = GameApp::HintRailItem(found, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Found a colony at Marrow"), item.title);
    Assert::IsTrue(item.detail.starts_with(L"It flies "));
    Assert::IsTrue(item.jump.kind == GameApp::RailJump::Kind::Ship && item.jump.index == 4u);
    Assert::IsTrue(item.jump.to == marrow, L"C-04: the send sheet lists Marrow first");
    found.waiting = true;
    found.materialsTenths = 400;
    found.propellantTenths = 215;
    item = GameApp::HintRailItem(found, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"The settler waits for goods to found at Marrow"), item.title);
    Assert::AreEqual(std::wstring(L"Founding takes 40 materials and 21.5 propellant from home, above its reserve."), item.detail);

    CommonLogic::ChamberlainHint convoy;
    convoy.kind = CommonLogic::HintKind::FirstConvoy;
    convoy.point = CommonLogic::HintPoint::Outpost;
    convoy.to = marrow;
    convoy.at = bench.Now() + SimDuration::Hours(30);
    convoy.materialsTenths = 50;
    convoy.propellantTenths = 20;
    item = GameApp::HintRailItem(convoy, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"A freighter is on its way to Marrow"), item.title);
    Assert::IsTrue(item.detail.ends_with(L"with 5 materials and 2 propellant."));
    Assert::IsTrue(item.jump == GameApp::RailJump{GameApp::RailJump::Kind::Place, 0, marrow, true});
  }

  // C-04: a hint to build or raise a module opens its site's sheet on that module; one to research, or to
  // build a ship, opens the site as it stands; one to send a ship names the body its sends list first.
  TEST_METHOD(AHintOpensOnTheModuleOrTheBodyItNames)
  {
    RaidBench bench;
    const auto moduleHint = [&bench](CommonLogic::HintKind _kind, ModuleKind _module, std::int32_t _site)
    {
      CommonLogic::ChamberlainHint hint;
      hint.kind = _kind;
      hint.point = CommonLogic::HintPoint::Module;
      hint.module = _module;
      hint.site = _site;
      return GameApp::HintRailItem(hint, bench.Feed(), RaidBench::START).jump;
    };
    for (const auto& [kind, module] :
         {std::pair{CommonLogic::HintKind::FirstBuild, ModuleKind::Shipyard}, std::pair{CommonLogic::HintKind::Lab, ModuleKind::Lab},
          std::pair{CommonLogic::HintKind::Array, ModuleKind::Array}, std::pair{CommonLogic::HintKind::Charter, ModuleKind::Lab},
          std::pair{CommonLogic::HintKind::DugIn, ModuleKind::Lab}})
    {
      const GameApp::RailJump jump = moduleHint(kind, module, 3);
      Assert::IsTrue(jump.kind == GameApp::RailJump::Kind::Site && jump.index == 3u && jump.module == module);
    }
    Assert::IsTrue(moduleHint(CommonLogic::HintKind::Shield, ModuleKind::Defenses, CommonLogic::NO_SITE).module == ModuleKind::Defenses);

    CommonLogic::ChamberlainHint research;
    research.kind = CommonLogic::HintKind::Research;
    research.point = CommonLogic::HintPoint::Research;
    research.research = CommonLogic::FIRST_SESSION_RESEARCH.front();
    research.site = 3;
    Assert::IsFalse(GameApp::HintRailItem(research, bench.Feed(), RaidBench::START).jump.module.has_value(),
                    L"Research opens on the Lab's research");

    CommonLogic::ChamberlainHint onward;
    onward.kind = CommonLogic::HintKind::SurveyOnward;
    onward.point = CommonLogic::HintPoint::Send;
    onward.ship = 2;
    onward.from = bench.cradle;
    onward.to = CommonLogic::BodyId{2};
    const GameApp::RailJump send = GameApp::HintRailItem(onward, bench.Feed(), RaidBench::START).jump;
    Assert::IsTrue(send.kind == GameApp::RailJump::Kind::Ship && send.index == 2u && send.to == CommonLogic::BodyId{2});
  }

  TEST_METHOD(TheShieldHintsSayWhatEachStepIsFor)
  {
    // D261: the Shield against the first threat and the raid after it, and the Ice Works on the
    // charter's way, in words; a level they need first says what for; the Shield lands on its walls.
    RaidBench bench;
    CommonLogic::ChamberlainHint shield;
    shield.kind = CommonLogic::HintKind::Shield;
    shield.module = ModuleKind::Defenses;
    RailItem item = GameApp::HintRailItem(shield, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Raise the Shield"), item.title);
    Assert::IsTrue(item.jump.kind == GameApp::RailJump::Kind::Site && item.jump.index == GameApp::WALLS,
                   L"The Shield takes no site (D131)");
    shield.module = ModuleKind::Habitat;
    shield.site = 5;
    item = GameApp::HintRailItem(shield, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Raise the Habitat for the Shield"), item.title);
    Assert::AreEqual(std::wstring(L"The Shield needs more staff first."), item.detail);
    Assert::IsTrue(item.jump.kind == GameApp::RailJump::Kind::Site && item.jump.index == 5u);

    CommonLogic::ChamberlainHint hardened;
    hardened.kind = CommonLogic::HintKind::DugIn;
    hardened.point = CommonLogic::HintPoint::Research;
    hardened.research = CommonLogic::ResearchItem::DugInDefenses;
    hardened.site = 2;
    item = GameApp::HintRailItem(hardened, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Research hardened shield"), item.title);
    Assert::IsTrue(item.detail.starts_with(L"It lets the Shield rise past level 1."));
    hardened.point = CommonLogic::HintPoint::Module;
    hardened.module = ModuleKind::Defenses;
    hardened.site = CommonLogic::NO_SITE;
    hardened.waiting = true;
    item = GameApp::HintRailItem(hardened, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"The Shield is being raised"), item.title);

    CommonLogic::ChamberlainHint ice;
    ice.kind = CommonLogic::HintKind::Charter;
    ice.module = ModuleKind::IceWorks;
    ice.site = 3;
    item = GameApp::HintRailItem(ice, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Raise the Ice works for the governor's charter"), item.title);
    Assert::IsTrue(item.detail.starts_with(L"More propellant"));
    ice.module = ModuleKind::Command;
    item = GameApp::HintRailItem(ice, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"The governor's charter needs a higher Command first."), item.detail);
  }

  TEST_METHOD(AProjectIsAlteredOnlyOverItsOwnColony)
  {
    // SB.9: a project is altered on its colony's plan sheet, so its sheet opens on the colony's planet
    // screen, and only there does it offer Alter. Other requests open on the screen they are tapped on.
    RaidBench bench;
    const CommonLogic::RequestReport project = HearRequest(bench, 2, CommonLogic::RequestKind::Project);
    static_cast<void>(HearRequest(bench, 1, CommonLogic::RequestKind::Reinforcements));
    for (const RailItem& item : GameApp::RequestRailItems(bench.Feed(), bench.Feed().startSinceMonday))
    {
      Assert::IsTrue(item.jump.index == 2 ? item.jump.body == project.body : !item.jump.body.has_value());
    }
    CommonLogic::OutpostReport colony;
    colony.region = COLONY;
    colony.body = project.body;
    CommonLogic::OutpostReport home = colony;
    home.region = RaidBench::REGION;
    const std::optional<GameApp::RequestCard> there = GameApp::RequestCardFor(bench.Feed(), bench.Orders(), 2, RaidBench::START, &colony);
    const std::optional<GameApp::RequestCard> elsewhere = GameApp::RequestCardFor(bench.Feed(), bench.Orders(), 2, RaidBench::START, &home);
    const std::optional<GameApp::RequestCard> nowhere = GameApp::RequestCardFor(bench.Feed(), bench.Orders(), 2, RaidBench::START);
    Assert::IsTrue(there.has_value() && there->drafted.has_value() && there->alterable);
    Assert::IsTrue(elsewhere.has_value() && !elsewhere->alterable);
    Assert::IsTrue(nowhere.has_value() && !nowhere->alterable);
  }

  TEST_METHOD(AGuardIsAlteredOnlyOverItsOwnBase)
  {
    RaidBench bench;
    const CommonLogic::RequestReport report = HearRequest(bench, 1, CommonLogic::RequestKind::Reinforcements);
    CommonLogic::OutpostReport home;
    home.region = RaidBench::REGION;
    home.body = bench.cradle;
    home.fleet = {{.ship = 5, .kind = CommonLogic::ShipKind::Guard, .status = CommonLogic::ShipStatus::Docked, .body = bench.cradle}};
    CommonLogic::Message message;
    message.payload = home;
    bench.view.Receive(message, bench.Now());

    const std::optional<GameApp::RequestCard> card = GameApp::RequestCardFor(bench.Feed(), bench.Orders(), 1, RaidBench::START, &home);
    if (!card.has_value() || !card->drafted.has_value())
    {
      Assert::Fail(L"The request has no card with a drafted order.");
      return;
    }
    const CommonLogic::OrderRequest& drafted = *card->drafted;
    Assert::IsTrue(drafted.kind == CommonLogic::OrderKind::SendShip && drafted.ship == 5 && drafted.recipient == RaidBench::REGION &&
                   drafted.site == report.body);
    Assert::IsTrue(card->alterable);
    // Over another base, or none, the send sheet would read another fleet: Send and Refuse only.
    CommonLogic::OutpostReport colony = home;
    colony.region = COLONY;
    const std::optional<GameApp::RequestCard> elsewhere =
      GameApp::RequestCardFor(bench.Feed(), bench.Orders(), 1, RaidBench::START, &colony);
    const std::optional<GameApp::RequestCard> nowhere = GameApp::RequestCardFor(bench.Feed(), bench.Orders(), 1, RaidBench::START);
    Assert::IsTrue(elsewhere.has_value() && !elsewhere->alterable);
    Assert::IsTrue(nowhere.has_value() && !nowhere->alterable);
  }

  TEST_METHOD(AlterOnReinforcementsSendsFromTheSendSheetAndAnswers)
  {
    BaseHarness harness(BASE_DESKTOP);
    const CommonLogic::BodyId marrow{3};
    std::vector<std::uint32_t> shipsSent;
    std::vector<std::pair<std::uint32_t, CommonLogic::RequestAnswer>> answers;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.requestCard = [marrow](std::uint32_t _request) -> std::optional<GameApp::RequestCard>
        {
          GameApp::RequestCard card;
          card.request = _request;
          card.title = L"Marrow asks for reinforcements";
          CommonLogic::OrderRequest send;
          send.kind = CommonLogic::OrderKind::SendShip;
          send.ship = 5;
          send.site = marrow;
          card.drafted = send;
          card.answerable = true;
          card.alterable = true;
          return card;
        };
        _orders.sendOptions = [marrow](const GameApp::SendRequest& _request)
        {
          GameApp::SendOption option;
          option.ship = _request.ship.value_or(0);
          option.kind = CommonLogic::ShipKind::Guard;
          option.to = marrow;
          option.toPlace = L"Marrow";
          return std::vector<GameApp::SendOption>{option};
        };
        _orders.sendShip = [&](std::uint32_t _ship, CommonLogic::BodyId, CommonLogic::ShipErrand, CommonLogic::Temperament, std::int32_t)
        {
          shipsSent.push_back(_ship);
          return true;
        };
        _orders.answerRequest = [&](std::uint32_t _request, CommonLogic::RequestAnswer _answer)
        {
          answers.emplace_back(_request, _answer);
          return true;
        };
      });
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Request, 7});
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.Tap(L"Alter"));
    Assert::IsTrue(harness.Screen().Sending().has_value() && harness.Screen().Sending()->ship == 5u);
    Assert::IsTrue(answers.empty());
    static_cast<void>(harness.Tap(L"Send"));
    Assert::AreEqual(std::size_t{1}, shipsSent.size());
    Assert::AreEqual(5u, shipsSent[0]);
    Assert::AreEqual(std::size_t{1}, answers.size());
    Assert::IsTrue(answers[0].first == 7 && answers[0].second == CommonLogic::RequestAnswer::Sent);
  }

  TEST_METHOD(AlterOnACargoSendsTheSplitLoad)
  {
    BaseHarness harness(BASE_DESKTOP);
    std::vector<CommonLogic::OrderRequest> sent;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.requestCard = [](std::uint32_t _request) -> std::optional<GameApp::RequestCard>
        {
          GameApp::RequestCard card;
          card.request = _request;
          card.kind = CommonLogic::RequestKind::Goods;
          card.title = L"Marrow asks for goods";
          CommonLogic::OrderRequest cargo;
          cargo.kind = CommonLogic::OrderKind::SendCargo;
          cargo.ship = 2;
          cargo.cargoMaterialsTenths = 50;
          cargo.cargoPropellantTenths = 20;
          card.drafted = cargo;
          card.offers = L"Send a freighter.";
          card.answerable = true;
          card.alterable = true;
          card.mostMaterialsTenths = 250;
          card.mostPropellantTenths = 120;
          return card;
        };
        _orders.sendForRequest = [&](std::uint32_t, const CommonLogic::OrderRequest& _order)
        {
          sent.push_back(_order);
          return true;
        };
      });
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Request, 4});
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.Tap(L"Alter"));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("request-sheet-more", 0)));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("request-sheet-less", 1)));
    Assert::IsTrue(sent.empty());
    static_cast<void>(harness.Tap(L"Send"));
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::SendCargo && sent[0].ship == 2);
    Assert::AreEqual(std::uint32_t{60}, sent[0].cargoMaterialsTenths);
    Assert::AreEqual(std::uint32_t{10}, sent[0].cargoPropellantTenths);
    Assert::IsFalse(harness.Screen().Requesting().has_value());
  }

  TEST_METHOD(TheCargoIsDraftedFromTheFirstBaseThatCanPayTheFlight)
  {
    RaidBench bench;
    const CommonLogic::RequestReport report = HearRequest(bench, 0, CommonLogic::RequestKind::Goods);
    const CommonLogic::BodyId veil = bench.valen.FindBody("Veil").value_or(CommonLogic::BodyId{});
    // Two bases of the home region, each with a freighter docked: the first holds its propellant at
    // its reserve, so it cannot pay the flight; the second has goods to spare.
    const auto base = [&](std::uint32_t _outpost, CommonLogic::BodyId _body, std::uint32_t _ship, std::int64_t _propellantTenths)
    {
      CommonLogic::OutpostReport outpost;
      outpost.outpost = _outpost;
      outpost.region = RaidBench::REGION;
      outpost.body = _body;
      outpost.stores = {{.resource = CommonLogic::Resource::Materials, .amountTenths = 800, .reserveTenths = 200},
                        {.resource = CommonLogic::Resource::Propellant, .amountTenths = _propellantTenths, .reserveTenths = 200}};
      outpost.fleet = {{.ship = _ship, .kind = CommonLogic::ShipKind::Freighter, .status = CommonLogic::ShipStatus::Docked, .body = _body}};
      CommonLogic::Message message;
      message.payload = outpost;
      bench.view.Receive(message, bench.Now());
    };
    base(0, bench.cradle, 1, 200);
    base(1, veil, 2, 900);

    const std::optional<CommonLogic::OrderRequest> drafted = CommonLogic::DraftedOrderFor(report, bench.view, bench.valen, bench.Now());
    if (!drafted.has_value())
    {
      Assert::Fail(L"No cargo was drafted.");
      return;
    }
    Assert::IsTrue(drafted->kind == CommonLogic::OrderKind::SendCargo);
    Assert::AreEqual(std::uint32_t{2}, drafted->ship);
    Assert::IsTrue(drafted->site == report.body && drafted->cargoMaterialsTenths > 0 && drafted->cargoPropellantTenths > 0);
  }

  TEST_METHOD(TheLoadSplitIsHeldToWhatTheBaseSparesAndToAHold)
  {
    GameApp::RequestCard card;
    card.kind = CommonLogic::RequestKind::Goods;
    CommonLogic::OrderRequest cargo;
    cargo.kind = CommonLogic::OrderKind::SendCargo;
    cargo.ship = 4;
    cargo.cargoMaterialsTenths = 50;
    cargo.cargoPropellantTenths = 20;
    card.drafted = cargo;
    card.mostMaterialsTenths = 250;
    card.mostPropellantTenths = 120;
    const std::int64_t hold = CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TENTHS_PER_UNIT;

    CommonLogic::OrderRequest split = GameApp::RequestSheet::Split(card, 300, 300);
    Assert::AreEqual(std::uint32_t{250}, split.cargoMaterialsTenths);
    Assert::AreEqual(static_cast<std::uint32_t>(std::min<std::int64_t>(120, hold - 250)), split.cargoPropellantTenths);
    Assert::IsTrue(split.kind == CommonLogic::OrderKind::SendCargo && split.ship == 4);
    split = GameApp::RequestSheet::Split(card, -10, 70);
    Assert::AreEqual(std::uint32_t{0}, split.cargoMaterialsTenths);
    Assert::AreEqual(std::uint32_t{70}, split.cargoPropellantTenths);
  }
};

namespace
{

/// An order to build _module on _site of the outpost of _report.
[[nodiscard]] CommonLogic::Order BuildOrder(const CommonLogic::OutpostReport& _report, std::uint64_t _id, ModuleKind _module,
                                            std::uint32_t _site)
{
  CommonLogic::Order order;
  order.id = _id;
  order.kind = CommonLogic::OrderKind::Build;
  order.recipient = _report.region;
  order.sent = _report.asOf;
  order.outpost = _report.outpost;
  order.module = _module;
  order.outpostSite = static_cast<std::int32_t>(_site);
  return order;
}

/// The moments of an order that lands at _lands, ten minutes of light away.
[[nodiscard]] CommonLogic::OrderMoments Moments(SimTime _lands)
{
  CommonLogic::OrderMoments moments;
  moments.lands = _lands;
  moments.acknowledged = _lands + SimDuration::Minutes(10);
  moments.done = _lands;
  moments.resultKnown = _lands + SimDuration::Minutes(10);
  return moments;
}

} // namespace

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
    Assert::AreEqual(std::wstring(L"Day 2 01:00"),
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
    std::vector<CommonLogic::OrderOrigin> origins;
    GameApp::SeatOrders seat;
    seat.submit = [&sent, &origins](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin _origin)
    {
      sent.push_back(_request);
      origins.push_back(_origin);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::IsTrue(orders.Enqueue(3, ModuleKind::Lab));
    Assert::IsTrue(orders.Enqueue(1, ModuleKind::Mine));
    Assert::IsTrue(orders.Cancel(ModuleKind::Lab));
    Assert::AreEqual(std::size_t{3}, sent.size());
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::Build && sent[0].module == ModuleKind::Lab && sent[0].outpostSite == 3);
    Assert::IsTrue(sent[0].recipient == CommonLogic::PlaceId{2} && sent[0].outpost == 4);
    Assert::AreEqual(1, sent[1].outpostSite); // a works names its site, so the first is told from a second (D392)
    Assert::IsTrue(sent[2].kind == CommonLogic::OrderKind::CancelBuild && sent[2].module == ModuleKind::Lab);
    // C-01: the base's own sheets are the player's.
    Assert::IsTrue(
      std::ranges::all_of(origins, [](CommonLogic::OrderOrigin _origin) { return _origin == CommonLogic::OrderOrigin::Player; }));
  }

  TEST_METHOD(AFreeSiteAtHomeOffersASecondWorks)
  {
    // D392: at the home settlement a free site takes a second Mine, at the first's cost, and its order names the site.
    BaseFixture fixture(BaseFixture::Moment::Start);
    const CommonLogic::OutpostReport report = fixture.Report();
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    const std::uint32_t free = FreeSite(feed.Snapshot(report.asOf));
    const std::vector<GameApp::SiteOffer> offers = feed.Offers(free, report.asOf);
    const auto mine = std::ranges::find(offers, ModuleKind::Mine, &GameApp::SiteOffer::kind);
    Assert::IsTrue(mine != offers.end() && mine->Allowed());
    Assert::AreEqual(1, mine->level);
    Assert::IsTrue(mine->cost == CommonLogic::BuildCost(ModuleKind::Mine, 1));
    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    Assert::IsTrue(feed.Orders(seat, report.asOf).Enqueue(free, ModuleKind::Mine));
    Assert::AreEqual(static_cast<std::int32_t>(free), sent.front().outpostSite);
  }

  TEST_METHOD(AWorksCarriesItsRunAndIsSetOnOneByItsSite)
  {
    // C-59, D378: the report's run reaches the works' site, which reads idle once it has ended, and the seat sets
    // another by the works' site, refused before it is sent where the server would refuse it.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.outpost = 4;
    report.region = CommonLogic::PlaceId{2};
    const std::optional<std::int32_t> mine = report.state.SiteOf(ModuleKind::Mine);
    Assert::IsTrue(mine.has_value());
    const auto site = static_cast<std::uint32_t>(*mine);
    const CommonLogic::SimTime ends = report.asOf + CommonLogic::SimDuration::Hours(14);
    report.state.ground.fieldCount = 2;
    report.state.ground.works[0] = {*mine, 0, false, CommonLogic::FIRST_RUN, ends};
    report.state.ground.worksCount = 1;
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);

    const GameApp::BaseSnapshot going = feed.Snapshot(report.asOf);
    const std::optional<GameApp::WorksRun>& run = going.sites[site].run;
    Assert::IsTrue(run.has_value() && run->until == ends);
    Assert::IsFalse(going.sites[0].run.has_value()); // Command is no works
    Assert::IsTrue(GameApp::FacilityStateOf(going, site) == GameApp::FacilityState::Operational);
    Assert::IsTrue(GameApp::FacilityStateOf(feed.Snapshot(ends), site) == GameApp::FacilityState::Idle);

    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, ends);
    Assert::IsTrue(orders.SetRun(site, 4));
    Assert::IsFalse(orders.SetRun(0, CommonLogic::FIRST_RUN));                                 // NoWorksThere
    Assert::IsFalse(orders.SetRun(site, static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS))); // NoSuchRun
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::SetRun && sent[0].recipient == CommonLogic::PlaceId{2} && sent[0].outpost == 4);
    Assert::AreEqual(*mine, sent[0].outpostSite);
    Assert::AreEqual(4u, sent[0].pool);
  }

  // The board (Game/Station-Work.md, C-62): every kind and each level its table has, and what holds each.
  TEST_METHOD(TheBoardShowsEveryLevelAndWhatHoldsIt)
  {
    BaseFixture fixture(BaseFixture::Moment::WeekOne);
    const std::vector<GameApp::BoardRow> board = fixture.Orders().Board();
    Assert::AreEqual(GameApp::ALL_MODULE_KINDS.size(), board.size());
    const auto rowOf = [&board](ModuleKind _kind) { return *std::ranges::find(board, _kind, &GameApp::BoardRow::kind); };
    for (const GameApp::BoardRow& row : board)
    {
      Assert::AreEqual(static_cast<std::size_t>(CommonLogic::HighestLevel(row.kind)), row.levels.size(),
                       std::wstring(GameApp::ModuleLabel(row.kind)).c_str());
    }

    // Mine 3 stands, Mine 4 is queued, 5 follows it, and 6 is past Command 2's reach.
    const GameApp::BoardRow mine = rowOf(ModuleKind::Mine);
    Assert::IsTrue(mine.standing == std::vector<std::int32_t>{3});
    Assert::IsTrue(mine.levels[2].step == GameApp::BoardStep::Standing && mine.levels[3].step == GameApp::BoardStep::Queued);
    Assert::IsTrue(mine.levels[4].step == GameApp::BoardStep::Later);
    Assert::IsTrue(mine.levels[5].step == GameApp::BoardStep::Locked && mine.levels[5].lock == GameApp::BuildRefusal::TooFarAboveCommand);
    Assert::AreEqual(3, mine.levels[5].commandLevelNeeded);
    const BaseSnapshot snapshot = fixture.Snapshot();
    Assert::AreEqual(std::wstring(L"Level 4 is in the queue. Level 6 needs Command 3."), GameApp::BoardRowText(mine, snapshot));

    // Command 3 can be queued now; a new Depot waits on a site; the Shipyard's third level on research.
    Assert::IsTrue(rowOf(ModuleKind::Command).levels[2].step == GameApp::BoardStep::Now);
    const GameApp::BoardRow depot = rowOf(ModuleKind::Depot);
    Assert::IsTrue(depot.standing.empty() && depot.levels[0].step == GameApp::BoardStep::Waiting);
    Assert::IsTrue(depot.next.has_value() && depot.next->refusal == GameApp::BuildRefusal::NoFreeSite);
    const GameApp::BoardRow shipyard = rowOf(ModuleKind::Shipyard);
    Assert::IsTrue(shipyard.levels[2].step == GameApp::BoardStep::Locked &&
                   shipyard.levels[2].lock == GameApp::BuildRefusal::NotResearched);
    Assert::AreEqual(std::wstring(L"Level 3 needs Freighter researched at the Lab."), GameApp::BoardRowText(shipyard, snapshot));
  }

  TEST_METHOD(TheBoardShowsEachOfSeveralWorks)
  {
    // D392: a second Mine stands on its own site, and the board names both and raises the higher.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.state.levels[static_cast<std::size_t>(ModuleKind::Mine)] = 2;
    report.state.queuedLevels[static_cast<std::size_t>(ModuleKind::Mine)] = 2;
    report.state.extraWorks[0] = {ModuleKind::Mine, 1, 1, 3};
    report.state.extraWorksCount = 1;
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    const std::vector<GameApp::BoardRow> board = feed.Board(report.asOf);
    const GameApp::BoardRow mine = *std::ranges::find(board, ModuleKind::Mine, &GameApp::BoardRow::kind);
    Assert::IsTrue(mine.standing == std::vector<std::int32_t>{2, 1});
    Assert::AreEqual(std::wstring(L"Mine 2 · 1"), GameApp::BoardRowName(mine));
    Assert::AreEqual(1u, mine.site);
    Assert::IsTrue(mine.next.has_value() && mine.next->level == 3);
    // A colony's Lab is locked to the home settlement.
    report.state.atHome = false;
    feed.Read(report, report.asOf);
    const std::vector<GameApp::BoardRow> away = feed.Board(report.asOf);
    const GameApp::BoardRow lab = *std::ranges::find(away, ModuleKind::Lab, &GameApp::BoardRow::kind);
    Assert::IsTrue(lab.levels[0].step == GameApp::BoardStep::Locked && lab.levels[0].lock == GameApp::BuildRefusal::NotAtHome);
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

  TEST_METHOD(ASentBuildHoldsItsSiteUntilAReportShowsWhatItDid)
  {
    // D464: from the send until a report made after the order landed, the site says what was sent and nothing offers it again.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const std::uint32_t free = FreeSite(fixture.Snapshot());
    CommonLogic::PlaceView view;
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.view = &view;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    view.Record(BuildOrder(report, 11, ModuleKind::Depot, free), Moments(report.asOf + SimDuration::Minutes(10)));

    const SimTime now = report.asOf + SimDuration::Minutes(1);
    const BaseSnapshot sent = feed.Snapshot(now);
    const GameApp::SentBuild* build = sent.SentFor(free);
    if (build == nullptr)
    {
      Assert::Fail(L"The site says nothing of its order.");
      return;
    }
    Assert::IsTrue(build->kind == ModuleKind::Depot && build->level == 1 && !build->cancels && !build->SoonHeard(now));
    Assert::IsTrue(sent.queue.size() == report.queue.size()); // no slot holds it before the outpost says so
    const std::vector<GameApp::SiteOffer> offers = feed.Offers(free, now);
    const auto depot = std::ranges::find(offers, ModuleKind::Depot, &GameApp::SiteOffer::kind);
    Assert::IsTrue(depot != offers.end() && depot->sent && !depot->Allowed());
    Assert::AreEqual(std::wstring(L"An order for it is on its way."), GameApp::RefusalText(*depot, sent));

    // A report made before it landed changes nothing; one made after it does, whatever it shows.
    report.asOf = report.asOf + SimDuration::Minutes(9);
    feed.Read(report, report.asOf);
    Assert::IsTrue(feed.Snapshot(report.asOf).SentFor(free) != nullptr);
    report.asOf = report.asOf + SimDuration::Minutes(1);
    feed.Read(report, report.asOf);
    Assert::IsTrue(feed.Snapshot(report.asOf).SentFor(free) == nullptr);
  }

  TEST_METHOD(ARefusedBuildStandsOnItsSiteUntilAnotherOrderOrADayHasPassed)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    const CommonLogic::OutpostReport report = fixture.Report();
    const std::uint32_t free = FreeSite(fixture.Snapshot());
    CommonLogic::PlaceView view;
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.view = &view;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    view.Record(BuildOrder(report, 11, ModuleKind::Depot, free), Moments(report.asOf + SimDuration::Minutes(10)));
    CommonLogic::OrderResult result;
    result.order = 11;
    result.lapsed = true;
    result.refusal = GameApp::BuildRefusal::SiteOccupied;
    CommonLogic::Message message;
    message.payload = result;
    const SimTime heard = report.asOf + SimDuration::Minutes(20);
    view.Receive(message, heard);

    const BaseSnapshot refused = feed.Snapshot(heard);
    Assert::IsTrue(refused.SentFor(free) == nullptr);
    const GameApp::RefusedBuild* build = refused.RefusedOn(free);
    if (build == nullptr)
    {
      Assert::Fail(L"The site says nothing of the refusal.");
      return;
    }
    Assert::AreEqual(std::wstring(L"Something else stands on this site."), build->reason);
    Assert::IsTrue(feed.Snapshot(heard + SimDuration::Days(1)).RefusedOn(free) == nullptr);

    view.Record(BuildOrder(report, 12, ModuleKind::Habitat, free), Moments(heard + SimDuration::Minutes(10)));
    const BaseSnapshot again = feed.Snapshot(heard);
    Assert::IsTrue(again.RefusedOn(free) == nullptr && again.SentFor(free) != nullptr);
  }

  TEST_METHOD(TheGroundShowsEachFieldWithItsReadingItsWorksAndTheFoot)
  {
    // C-61: three fields, the foot on the first, the Mine on the second with a day's run, and the third
    // read at Array 1 two hours ago. The view carries each as the report has it, and its words say so.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const std::int32_t mineSite = report.state.sites[static_cast<std::size_t>(ModuleKind::Mine)];
    CommonLogic::GroundState& ground = report.state.ground;
    ground.fieldCount = 3;
    ground.fields[0] = {0, 0};
    ground.fields[1] = {500, 0};
    ground.fields[2] = {-500, 300};
    ground.foot = 0;
    ground.works[0] = {mineSite, 1, false, 1, report.asOf + SimDuration::Days(1)};
    ground.worksCount = 1;
    ground.readings[2] = CommonLogic::FieldReading{report.asOf - SimDuration::Hours(2), false, 1300, 700};
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf);
    const GameApp::GroundView view = feed.Ground(report.asOf);
    Assert::AreEqual(std::size_t{3}, view.fields.size());
    Assert::IsTrue(view.fields[0].foot && !view.fields[1].foot);
    Assert::IsTrue(view.fields[1].works.has_value() && view.fields[1].works.value_or(GameApp::GroundWorks{}).kind == ModuleKind::Mine);
    Assert::AreEqual(std::wstring(L"The foot stands here"), GameApp::FieldWorksText(view.fields[0], snapshot));
    const std::wstring works = GameApp::FieldWorksText(view.fields[1], snapshot);
    Assert::IsTrue(works.starts_with(L"Runs to "), works.c_str());
    Assert::AreEqual(std::wstring(L"Not read"), GameApp::FieldReadingText(view.fields[0], report.asOf));
    Assert::AreEqual(std::wstring(L"Ore rich · Ice poor · read 2 h ago"), GameApp::FieldReadingText(view.fields[2], report.asOf));
    // A free field offers a look, a Mine and an Ice works, the Mine's move and the foot's.
    const auto kinds = [](const GameApp::GroundField& _field)
    {
      std::vector<GameApp::GroundActionKind> all;
      all.reserve(_field.actions.size());
      for (const GameApp::GroundAction& action : _field.actions)
      {
        all.push_back(action.kind);
      }
      return all;
    };
    using enum GameApp::GroundActionKind;
    Assert::IsTrue(kinds(view.fields[2]) == std::vector{Prospect, Build, Build, MoveWorks, MoveFoot});
    Assert::AreEqual(std::wstring(L"Prospect"), GameApp::GroundActionName(view.fields[2].actions[0]));
    Assert::AreEqual(std::wstring(L"Build an Ice works"), GameApp::GroundActionName(view.fields[2].actions[2]));
    Assert::AreEqual(std::format(L"Move the Mine on site {} here", mineSite + 1), GameApp::GroundActionName(view.fields[2].actions[3]));
  }

  TEST_METHOD(WithEverySiteTakenTheGroundSaysANewWorksNeedsASite)
  {
    // C-61: with no site free a new works on a field is refused for the site, and never stands for the
    // next level of the works already built, which a build with no site would name.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.state.fewerSites = report.state.Sites() - report.state.SitesUsed();
    CommonLogic::GroundState& ground = report.state.ground;
    ground.fieldCount = 2;
    ground.fields[0] = {0, 0};
    ground.fields[1] = {500, 0};
    ground.foot = 0;
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    const GameApp::GroundView view = feed.Ground(report.asOf);
    const auto build =
      std::ranges::find_if(view.fields[1].actions, [](const GameApp::GroundAction& _action)
                           { return _action.kind == GameApp::GroundActionKind::Build && _action.module == ModuleKind::IceWorks; });
    Assert::IsTrue(build != view.fields[1].actions.end());
    Assert::IsTrue(build->refusal == CommonLogic::BuildRefusal::NoFreeSite);
    const std::wstring words = GameApp::GroundRefusalText(*build, feed.Snapshot(report.asOf));
    Assert::IsTrue(words.find(L"part") == std::wstring::npos, words.c_str());
  }

  TEST_METHOD(AFourthLevelAtHomeShowsItsPartsAndWhyNot)
  {
    // C-67: a level from the fourth up at home carries its parts on the site's sheet, and is refused
    // for want of them, in words that say what it needs and holds.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const auto mine = static_cast<std::size_t>(ModuleKind::Mine);
    const auto command = static_cast<std::size_t>(ModuleKind::Command);
    report.state.levels[command] = 3;
    report.state.queuedLevels[command] = 3;
    report.state.levels[mine] = 3;
    report.state.queuedLevels[mine] = 3;
    const std::int32_t site = report.state.sites[mine];
    GameApp::BaseFeed feed;
    feed.Read(report, report.asOf);
    const std::vector<GameApp::SiteOffer> offers = feed.Offers(static_cast<std::uint32_t>(site), report.asOf);
    const auto offer = std::ranges::find(offers, ModuleKind::Mine, &GameApp::SiteOffer::kind);
    Assert::IsTrue(offer != offers.end());
    Assert::AreEqual(4, offer->level);
    Assert::AreEqual(1, offer->parts);
    Assert::IsTrue(offer->refusal == CommonLogic::BuildRefusal::PartsShort);
    Assert::AreEqual(std::wstring(L"Needs 1 part; 0 held. The Shipyard makes them."),
                     GameApp::RefusalText(*offer, feed.Snapshot(report.asOf)));

    report.state.parts = 1;
    feed.Read(report, report.asOf);
    const std::vector<GameApp::SiteOffer> held = feed.Offers(static_cast<std::uint32_t>(site), report.asOf);
    const auto next = std::ranges::find(held, ModuleKind::Mine, &GameApp::SiteOffer::kind);
    Assert::IsTrue(next != held.end() && next->refusal != CommonLogic::BuildRefusal::PartsShort);
    Assert::AreEqual(1, feed.Snapshot(report.asOf).parts);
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
    Assert::AreEqual(std::size_t{5}, offers.size());
    Assert::IsTrue(offers[0].kind == CommonLogic::ShipKind::Survey && offers[0].Allowed());
    // At home a batch of parts is offered last, by the same rules (C-67).
    Assert::IsTrue(offers[4].parts == 1 && offers[4].Allowed());
    Assert::IsTrue(offers[4].cost == CommonLogic::PartsBatchCost(1));
    Assert::IsTrue(offers[4].finishes == report.ships[0].finishes + CommonLogic::PartsBatchDuration());
    // The freighter is B's (SB.4): Shipyard 3 builds it.
    Assert::IsTrue(offers[3].kind == CommonLogic::ShipKind::Freighter && !offers[3].Allowed());
    // A new ship is done after the one under way.
    Assert::IsTrue(offers[0].finishes == report.ships[0].finishes + CommonLogic::ShipBuildDuration(CommonLogic::ShipKind::Survey));
    Assert::IsTrue(offers[1].refusal == CommonLogic::ShipRefusal::NotResearched);
    Assert::AreEqual(std::wstring(L"Needs Settler ship researched at the Lab."), GameApp::ShipRefusalText(offers[1], snapshot));

    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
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
    Assert::IsTrue(orders.OrderParts());
    Assert::IsTrue(sent[2].kind == CommonLogic::OrderKind::BuildParts && sent[2].recipient == report.region &&
                   sent[2].outpost == report.outpost);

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
    {
      // Each way has a Send of its own, and none of them is the screen's one Primary (UIDesignSystem.md 6.6).
      NeuronClient::Ui ui(HalfEmMeasure);
      NeuronClient::DrawList draw;
      GameApp::SendSheet sheet;
      sheet.Open({7, std::nullopt});
      ui.Begin({BASE_TABLET, {PIXELS_PER_MILLIMETER, true}, {}}, draw);
      static_cast<void>(sheet.Show(ui, ui.Bounds(), snapshot, fromShip, std::vector<std::int32_t>{CommonLogic::OWN_THRUST}));
      ui.End();
      Assert::IsTrue(ui.PrimaryCount() <= 1);
    }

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
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::AreEqual(std::size_t{6}, orders.SendOptions({7, std::nullopt}).size());
    Assert::IsTrue(orders.SendShip(7, veil, CommonLogic::ShipErrand::Survey));
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::SendShip && sent[0].ship == 7 && sent[0].site == veil);
    Assert::IsTrue(sent[0].errand == CommonLogic::ShipErrand::Survey && sent[0].recipient == report.region);
    Assert::IsTrue(sent[0].thrustMilliG == CommonLogic::OWN_THRUST && orders.sendThrusts == std::vector{CommonLogic::OWN_THRUST});

    // D425: another thrust needs its drive, whose name the refusal gives.
    const auto at = [&](std::uint32_t _ship, std::int32_t _thrustMilliG)
    { return feed.SendOptions({_ship, std::nullopt, std::nullopt, _thrustMilliG}, report.asOf); };
    Assert::IsTrue(at(7, 300)[0].refusal == CommonLogic::SendRefusal::DriveNeeded);
    Assert::AreEqual(std::wstring(L"Needs Low-thrust drive researched at the Lab."), GameApp::SendRefusalText(at(7, 300)[0]));
    Assert::IsTrue(at(7, 1'000)[0].Allowed() && at(7, 1'000)[0].thrustMilliG == CommonLogic::OWN_THRUST);

    report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::LowThrustDrive)] = true;
    report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::HardBurnDrive)] = true;
    feed.Read(report, report.asOf);
    Assert::IsTrue(feed.Orders(seat, report.asOf).sendThrusts == std::vector{CommonLogic::OWN_THRUST, 1'000, 300, 100});
    const std::vector<GameApp::SendOption> slow = at(7, 100);
    Assert::IsTrue(slow[0].Allowed() && slow[0].lands > fromShip[0].lands);
    Assert::IsTrue(slow[0].propellantTenths <= fromShip[0].propellantTenths);
    Assert::IsTrue(
      feed.Orders(seat, report.asOf).SendShip(7, veil, CommonLogic::ShipErrand::Survey, CommonLogic::Temperament::Steady, 100));
    Assert::AreEqual(100, sent[1].thrustMilliG);
  }

  // D425: with more than one thrust to send at, a row chooses among them; the ways to go are then asked for at the
  // one chosen, and the send carries it. With its own alone, no row.
  TEST_METHOD(TheSendSheetChoosesAThrustOnceADriveGivesOne)
  {
    for (const bool drive : {false, true})
    {
      BaseHarness harness(BASE_DESKTOP);
      const CommonLogic::BodyId marrow{3};
      std::vector<std::int32_t> thrustsSent;
      harness.Amend(
        [&](GameApp::BaseOrders& _orders)
        {
          if (drive)
          {
            _orders.sendThrusts = {CommonLogic::OWN_THRUST, 300, 100};
          }
          _orders.sendOptions = [marrow](const GameApp::SendRequest& _request)
          {
            GameApp::SendOption option;
            option.ship = _request.ship.value_or(0);
            option.kind = CommonLogic::ShipKind::Survey;
            option.to = marrow;
            option.toPlace = L"Marrow";
            option.thrustMilliG = _request.thrustMilliG;
            return std::vector<GameApp::SendOption>{option};
          };
          _orders.sendShip =
            [&](std::uint32_t, CommonLogic::BodyId, CommonLogic::ShipErrand, CommonLogic::Temperament, std::int32_t _thrustMilliG)
          {
            thrustsSent.push_back(_thrustMilliG);
            return true;
          };
        });
      harness.EditScreen().OpenSend({7, std::nullopt});
      static_cast<void>(harness.Frame());
      Assert::AreEqual(drive, harness.Shows(L"THRUST") && harness.Shows(L"As built") && harness.Shows(L"0.1 g"));
      Assert::IsFalse(harness.Shows(L"1 g"), L"The Hard-burn drive is not there");
      if (drive)
      {
        static_cast<void>(harness.Tap(L"0.3 g"));
        static_cast<void>(harness.Frame());
        const std::optional<GameApp::SendRequest>& asked = harness.Screen().Sending();
        Assert::IsTrue(asked.has_value() && asked->thrustMilliG == 300);
      }
      static_cast<void>(harness.Tap(L"Send"));
      Assert::IsTrue(thrustsSent == std::vector<std::int32_t>{drive ? 300 : CommonLogic::OWN_THRUST});
    }
  }

  TEST_METHOD(ASurveyShipSurveysOnlyWhatIsNotKnown)
  {
    // D233: a survey ship docked at Veil is offered no survey of Cradle, the base's own body, nor of
    // Marrow once the seat has heard it surveyed; it may still go to either.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::BodyId cradle{0};
    const CommonLogic::BodyId veil{1};
    const CommonLogic::BodyId marrow{2};
    report.body = cradle;
    report.fleet.push_back(
      {7, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Docked, veil, veil, std::nullopt, CommonLogic::ShipErrand::Survey});
    CommonLogic::PlaceView view;
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.system = &valen;
    names.view = &view;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    const auto offered = [&](CommonLogic::BodyId _to, CommonLogic::ShipErrand _errand)
    {
      const std::vector<GameApp::SendOption> options = feed.SendOptions({7, std::nullopt}, report.asOf);
      return std::ranges::any_of(options,
                                 [&](const GameApp::SendOption& _option) { return _option.to == _to && _option.errand == _errand; });
    };
    Assert::IsFalse(offered(cradle, CommonLogic::ShipErrand::Survey), L"No survey of the base's own body");
    Assert::IsTrue(offered(cradle, CommonLogic::ShipErrand::Move), L"It may go home");
    Assert::IsTrue(offered(marrow, CommonLogic::ShipErrand::Survey), L"Marrow is not surveyed yet");
    CommonLogic::Message heard;
    heard.payload = CommonLogic::SurveyReport{marrow, report.asOf, std::nullopt};
    view.Receive(heard, report.asOf);
    Assert::IsFalse(offered(marrow, CommonLogic::ShipErrand::Survey), L"No survey of a body heard surveyed");
    Assert::IsTrue(offered(marrow, CommonLogic::ShipErrand::Move));

    // The ships list says where the ship is docked.
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf);
    Assert::AreEqual(std::wstring(L"Veil"), snapshot.ships[0].place);
  }

  // C-04: a hint that names a body opens the send sheet with that body's sends first; every other
  // send stays, in its order.
  TEST_METHOD(TheBodyAHintNamesIsListedFirstAndTheRestStay)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::BodyId cradle{0};
    const CommonLogic::BodyId veil{1};
    const CommonLogic::BodyId marrow{2};
    report.body = cradle;
    report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::GovernorsCharter)] = true;
    report.fleet.push_back(
      {8, CommonLogic::ShipKind::Settler, CommonLogic::ShipStatus::Docked, cradle, cradle, std::nullopt, CommonLogic::ShipErrand::Move});
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.system = &valen;
    feed.SetNames(names);
    feed.Read(report, report.asOf);

    const std::vector<GameApp::SendOption> plain = feed.SendOptions({8, std::nullopt}, report.asOf);
    const std::vector<GameApp::SendOption> first = feed.SendOptions({8, std::nullopt, marrow}, report.asOf);
    Assert::IsTrue(!plain.empty() && plain.front().to == veil, L"Without a body named, Veil comes first, as the system lists it");
    Assert::AreEqual(plain.size(), first.size(), L"No send is left out");
    const auto toMarrow = [marrow](const GameApp::SendOption& _option) { return _option.to == marrow; };
    const std::size_t marrows = static_cast<std::size_t>(std::ranges::count_if(plain, toMarrow));
    Assert::IsTrue(marrows > 0);
    Assert::IsTrue(std::all_of(first.begin(), first.begin() + static_cast<std::ptrdiff_t>(marrows), toMarrow), L"Marrow's sends first");
    Assert::IsTrue(std::none_of(first.begin() + static_cast<std::ptrdiff_t>(marrows), first.end(), toMarrow));
    Assert::IsTrue(std::ranges::any_of(first, [veil](const GameApp::SendOption& _option) { return _option.to == veil; }),
                   L"Veil's sends are still there");
    // The rest keep their order, and so do Marrow's own.
    const auto same = [](const GameApp::SendOption& _a, const GameApp::SendOption& _b)
    { return _a.to == _b.to && _a.errand == _b.errand && _a.temperament == _b.temperament; };
    std::vector<GameApp::SendOption> marrowFirst;
    marrowFirst.reserve(plain.size());
    std::ranges::copy_if(plain, std::back_inserter(marrowFirst), toMarrow);
    std::ranges::copy_if(plain, std::back_inserter(marrowFirst), [&](const GameApp::SendOption& _option) { return !toMarrow(_option); });
    Assert::IsTrue(std::ranges::equal(first, marrowFirst, same));
  }

  TEST_METHOD(TheCharterOffersAColonyUnderEachTemperament)
  {
    // SB.3, D90, D156: with the Governor's charter researched, a settler may found outside the home
    // group, once for each temperament of the governor it carries, with the colony's cargo (D146).
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::BodyId cradle{0};
    const CommonLogic::BodyId marrow{2};
    report.body = cradle;
    report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::GovernorsCharter)] = true;
    report.fleet.push_back(
      {8, CommonLogic::ShipKind::Settler, CommonLogic::ShipStatus::Docked, cradle, cradle, std::nullopt, CommonLogic::ShipErrand::Move});
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.system = &valen;
    feed.SetNames(names);
    feed.Read(report, report.asOf);

    std::vector<GameApp::SendOption> founds = feed.SendOptions({8, marrow}, report.asOf);
    std::erase_if(founds, [](const GameApp::SendOption& _option) { return _option.errand != CommonLogic::ShipErrand::Found; });
    Assert::AreEqual(std::size_t{CommonLogic::TEMPERAMENT_COUNT}, founds.size());
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
      valen, cradle, marrow, report.asOf, {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Settler), std::nullopt});
    Assert::IsTrue(flight.has_value());
    const std::int64_t propellant = CommonLogic::PropellantChargeTenths(
      flight.value_or(CommonLogic::Flight{}), std::max(1, CommonLogic::ShipStrengthPoints(CommonLogic::ShipKind::Settler)));
    for (std::size_t index = 0; index < founds.size(); ++index)
    {
      const GameApp::SendOption& option = founds[index];
      Assert::IsTrue(option.temperament == CommonLogic::TEMPERAMENTS[index]);
      Assert::IsTrue(option.refusal != CommonLogic::SendRefusal::OutsideHomeGroup);
      Assert::AreEqual(CommonLogic::COLONY_CARGO_MATERIALS * CommonLogic::TENTHS_PER_UNIT, option.materialsTenths);
      Assert::AreEqual(propellant + CommonLogic::COLONY_CARGO_PROPELLANT * CommonLogic::TENTHS_PER_UNIT, option.propellantTenths);
    }
    Assert::AreEqual(std::wstring(L"Cautious colony on Marrow"), GameApp::SendErrandText(founds[0]));

    // The send carries the governor's temperament.
    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::IsTrue(orders.SendShip(8, marrow, CommonLogic::ShipErrand::Found, CommonLogic::Temperament::Bold));
    Assert::IsTrue(sent.size() == 1 && sent[0].temperament == CommonLogic::Temperament::Bold);
  }

  TEST_METHOD(ASettlerWithTheCargoAboardPaysForItNoMore)
  {
    // D146, D447: once sent under the charter, a settler has the colony's cargo aboard. Docked where its founding
    // was prevented, it is offered the founding there, for nothing, and elsewhere the flight's propellant alone.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::BodyId cradle{0};
    const CommonLogic::BodyId marrow{2};
    const CommonLogic::BodyId tessaly{3};
    report.body = cradle;
    report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::GovernorsCharter)] = true;
    report.fleet = {
      {8, CommonLogic::ShipKind::Settler, CommonLogic::ShipStatus::Docked, marrow, marrow, std::nullopt, CommonLogic::ShipErrand::Move}};
    for (CommonLogic::StoreReport& store : report.stores)
    {
      store.amountTenths = store.reserveTenths;
      store.ratePerDayTenths = 0;
    }
    CommonLogic::PlaceView view;
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.system = &valen;
    names.view = &view;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    const auto founds = [&](CommonLogic::BodyId _to)
    {
      std::vector<GameApp::SendOption> options = feed.SendOptions({8, _to}, report.asOf);
      std::erase_if(options, [](const GameApp::SendOption& _option) { return _option.errand != CommonLogic::ShipErrand::Found; });
      return options;
    };
    Assert::IsTrue(founds(marrow).front().refusal == CommonLogic::SendRefusal::AlreadyThere, L"Moved there, it has no cargo");
    Assert::IsTrue(founds(tessaly).front().materialsTenths > 0);

    CommonLogic::Order sent;
    sent.id = 1;
    sent.kind = CommonLogic::OrderKind::SendShip;
    sent.errand = CommonLogic::ShipErrand::Found;
    sent.ship = 8;
    sent.site = marrow;
    view.Record(sent, {});
    const std::vector<GameApp::SendOption> here = founds(marrow);
    Assert::AreEqual(std::size_t{CommonLogic::TEMPERAMENT_COUNT}, here.size());
    Assert::IsTrue(here.front().Allowed() && here.front().founded == report.asOf + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
    Assert::IsTrue(here.front().materialsTenths == 0 && here.front().propellantTenths == 0);
    Assert::AreEqual(std::int64_t{0}, founds(tessaly).front().materialsTenths);
    const std::vector<GameApp::SendOption> all = feed.SendOptions({8, std::nullopt}, report.asOf);
    Assert::IsTrue(std::ranges::any_of(all, [](const GameApp::SendOption& _option) { return _option.founded.has_value(); }),
                   L"The ship's own sheet offers it too");

    GameApp::SendOption raided = here.front();
    raided.refusal = CommonLogic::SendRefusal::HostilesThere;
    raided.toPlace = L"Marrow";
    Assert::AreEqual(std::wstring(L"Raiders are at Marrow: a settler can found there once they have left."),
                     GameApp::SendRefusalText(raided));
  }

  TEST_METHOD(AShipFromHomeCarriesANewGovernor)
  {
    // SB.7, D113, D157: a ship of the home base docked at home is offered a new governor of each
    // temperament for each colony the seat has heard from, with no colony's cargo, and the send
    // carries the temperament. Nothing is offered to a body without a colony, nor away from home.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::BodyId cradle{0};
    const CommonLogic::BodyId veil{1};
    const CommonLogic::BodyId marrow{2};
    report.body = cradle;
    report.state.atHome = true;
    report.fleet.push_back(
      {7, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Docked, cradle, cradle, std::nullopt, CommonLogic::ShipErrand::Move});
    CommonLogic::PlaceView view;
    CommonLogic::OutpostReport colony = report;
    colony.outpost = report.outpost + 1;
    colony.region = CommonLogic::PlaceId{static_cast<std::uint16_t>(report.region.index + 1)};
    colony.body = marrow;
    colony.state.atHome = false;
    colony.fleet.clear();
    CommonLogic::Message heard;
    heard.payload = colony;
    view.Receive(heard, report.asOf);
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.system = &valen;
    names.view = &view;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    const auto governs = [&](CommonLogic::BodyId _to)
    {
      std::vector<GameApp::SendOption> options = feed.SendOptions({7, _to}, report.asOf);
      std::erase_if(options, [](const GameApp::SendOption& _option) { return _option.errand != CommonLogic::ShipErrand::Govern; });
      return options;
    };

    const std::vector<GameApp::SendOption> toMarrow = governs(marrow);
    Assert::AreEqual(std::size_t{CommonLogic::TEMPERAMENT_COUNT}, toMarrow.size());
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
      valen, cradle, marrow, report.asOf, {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Survey), std::nullopt});
    Assert::IsTrue(flight.has_value());
    const std::int64_t propellant = CommonLogic::PropellantChargeTenths(
      flight.value_or(CommonLogic::Flight{}), std::max(1, CommonLogic::ShipStrengthPoints(CommonLogic::ShipKind::Survey)));
    for (std::size_t index = 0; index < toMarrow.size(); ++index)
    {
      Assert::IsTrue(toMarrow[index].temperament == CommonLogic::TEMPERAMENTS[index]);
      Assert::IsFalse(toMarrow[index].refusal.has_value());
      Assert::AreEqual(std::int64_t{0}, toMarrow[index].materialsTenths);
      Assert::AreEqual(propellant, toMarrow[index].propellantTenths);
    }
    Assert::AreEqual(std::wstring(L"Carry a bold governor to Marrow"), GameApp::SendErrandText(toMarrow[2]));
    Assert::IsTrue(governs(veil).empty(), L"Veil holds no colony");

    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::IsTrue(orders.SendShip(7, marrow, CommonLogic::ShipErrand::Govern, CommonLogic::Temperament::Cautious));
    Assert::IsTrue(sent.size() == 1 && sent[0].errand == CommonLogic::ShipErrand::Govern &&
                   sent[0].temperament == CommonLogic::Temperament::Cautious);

    // Docked away from home, the ship carries none.
    report.fleet[0].body = veil;
    report.fleet[0].to = veil;
    report.asOf = report.asOf + CommonLogic::SimDuration::Seconds(1);
    feed.Read(report, report.asOf);
    Assert::IsTrue(governs(marrow).empty(), L"Not docked at home");
  }

  TEST_METHOD(AColonysBaseIsItsGovernors)
  {
    // SB.3, D101: the seat builds nothing at a governed colony's base; every offer says why.
    BaseFixture fixture(BaseFixture::Moment::Start);
    const CommonLogic::OutpostReport report = fixture.Report();
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.governed = true;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf);
    const GameApp::BaseOrders orders = feed.Orders(GameApp::SeatOrders{}, report.asOf);
    const std::vector<GameApp::SiteOffer> offers = orders.Offers(0);
    Assert::IsFalse(offers.empty());
    for (const GameApp::SiteOffer& offer : offers)
    {
      Assert::IsTrue(offer.refusal == CommonLogic::BuildRefusal::Governed);
      Assert::AreEqual(std::wstring(L"Its governor builds here, as its plan says."), GameApp::RefusalText(offer, snapshot));
    }
  }

  /// The colony's plan in _snapshot, failing the test when it has none.
  [[nodiscard]] static GameApp::ColonyPlan PlanIn(const BaseSnapshot& _snapshot)
  {
    Assert::IsTrue(_snapshot.plan.has_value(), L"The snapshot has no plan.");
    return _snapshot.plan.value_or(GameApp::ColonyPlan{});
  }

  TEST_METHOD(AColonysPlanIsReadFromTheSeatsOwnRecords)
  {
    // SB.9, ADR-056: the plan as sent and as confirmed. Before any is taken, the founding's, sending
    // home; one sent and not yet heard of is sent; one taken is in force; one that lapsed is news and
    // leaves the plan in force standing.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.region = CommonLogic::PlaceId{3};
    constexpr CommonLogic::PlaceId HOME{1};
    CommonLogic::PlaceView view;
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.governed = true;
    names.homeRegion = HOME;
    names.view = &view;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    GameApp::ColonyPlan plan = PlanIn(feed.Snapshot(report.asOf));
    Assert::IsTrue(!plan.confirmed && !plan.sent.has_value());
    Assert::IsTrue(plan.inForce.sendTo == HOME, L"The founding's plan sends home");
    Assert::IsTrue(plan.inForce.dial == CommonLogic::Dial::Grow && plan.inForce.project == ModuleKind::Mine);
    Assert::AreEqual(std::wstring(L"home"), plan.sendTo);

    const auto record = [&](std::uint64_t _id, CommonLogic::Dial _dial)
    {
      CommonLogic::Order order;
      order.id = _id;
      order.kind = CommonLogic::OrderKind::SetPlan;
      order.recipient = report.region;
      order.plan = plan.inForce;
      order.plan.dial = _dial;
      view.Record(order, CommonLogic::OrderMoments{});
    };
    record(1, CommonLogic::Dial::Arm);
    plan = PlanIn(feed.Snapshot(report.asOf));
    Assert::IsTrue(plan.sent.has_value() && plan.sent->dial == CommonLogic::Dial::Arm && !plan.confirmed, L"Sent");
    const auto hear = [&](const CommonLogic::OrderResult& _result, SimTime _at)
    {
      CommonLogic::Message message;
      message.payload = _result;
      view.Receive(message, _at);
    };
    hear(CommonLogic::OrderResult{1}, report.asOf + SimDuration::Hours(1));
    plan = PlanIn(feed.Snapshot(report.asOf));
    Assert::IsTrue(plan.confirmed && plan.inForce.dial == CommonLogic::Dial::Arm && !plan.sent.has_value(), L"Confirmed");

    record(2, CommonLogic::Dial::Grow);
    CommonLogic::OrderResult lapsed{2};
    lapsed.lapsed = true;
    hear(lapsed, report.asOf + SimDuration::Hours(2));
    feed.ReadOrders(view.Orders());
    feed.ReadOrders(view.Orders()); // heard once
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf + SimDuration::Hours(2));
    const GameApp::ColonyPlan stands = PlanIn(snapshot);
    Assert::IsTrue(stands.inForce.dial == CommonLogic::Dial::Arm && !stands.sent.has_value(), L"The plan in force stands");
    Assert::AreEqual(std::ptrdiff_t{1}, static_cast<std::ptrdiff_t>(std::ranges::count_if(
                                          snapshot.rail, [](const RailItem& _item) { return _item.title == L"Your plan was not taken"; })));
  }

  TEST_METHOD(AColonysPlanGoesToItsGovernorAndItsQueueIsNotTheSeats)
  {
    // SB.9, D101: the plan is sent whole to the colony's region as SB.5's order; the seat cancels
    // nothing there; and a base the seat runs itself has no plan.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.region = CommonLogic::PlaceId{3};
    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/) -> std::optional<std::uint64_t>
    {
      sent.push_back(_request);
      return sent.size();
    };
    seat.draft = [](const CommonLogic::OrderRequest&) -> std::optional<CommonLogic::OrderMoments> { return CommonLogic::OrderMoments{}; };
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.governed = true;
    names.homeRegion = CommonLogic::PlaceId{1};
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::IsFalse(orders.PlanLands().empty());
    CommonLogic::GovernorPlan plan = PlanIn(feed.Snapshot(report.asOf)).inForce;
    plan.dial = CommonLogic::Dial::Arm;
    Assert::IsTrue(orders.SetPlan(plan));
    Assert::IsFalse(orders.Cancel(ModuleKind::Mine), L"The governor's queue");
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::SetPlan && sent[0].recipient == CommonLogic::PlaceId{3});
    Assert::IsTrue(sent[0].plan == plan && sent[0].plan.sendTo == CommonLogic::PlaceId{1});

    GameApp::BaseFeed home;
    home.Read(fixture.Report(), report.asOf);
    Assert::IsFalse(home.Snapshot(report.asOf).plan.has_value());
    Assert::IsFalse(home.Orders(seat, report.asOf).SetPlan(plan));
  }
  TEST_METHOD(HomesSupplyRuleIsKnownFromItsOrdersAndSentToItsRegion)
  {
    // SB.4, D148, ADR-057: at home, once the seat knows a colony, its supply rule is offered with that
    // colony to send to. None is in force until one is taken; one sent and not heard of is sent; one taken
    // is in force; one that lapsed is news and leaves the rule in force standing. The order goes to home's
    // own region with a plan the server takes. Nowhere else, and not before a colony is known.
    BaseFixture fixture(BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    report.body = CommonLogic::BodyId{0};
    report.state.atHome = true;
    CommonLogic::PlaceView view;
    GameApp::BaseFeed feed;
    GameApp::BaseFeed::Names names;
    names.system = &valen;
    names.view = &view;
    feed.SetNames(names);
    feed.Read(report, report.asOf);
    Assert::IsFalse(feed.Snapshot(report.asOf).supply.has_value(), L"No colony is known");

    CommonLogic::OutpostReport colony = report;
    colony.outpost = report.outpost + 1;
    colony.region = CommonLogic::PlaceId{static_cast<std::uint16_t>(report.region.index + 1)};
    colony.body = CommonLogic::BodyId{2};
    colony.state.atHome = false;
    CommonLogic::Message heard;
    heard.payload = colony;
    view.Receive(heard, report.asOf);
    std::optional<GameApp::SupplyRuleKnown> supply = feed.Snapshot(report.asOf).supply;
    Assert::IsTrue(supply.has_value());
    const GameApp::SupplyRuleKnown offered = supply.value_or(GameApp::SupplyRuleKnown{});
    Assert::AreEqual(std::size_t{1}, offered.targets.size());
    Assert::IsTrue(offered.targets[0].region == colony.region);
    Assert::AreEqual(std::wstring(L"Marrow"), offered.targets[0].name);
    Assert::IsTrue(!offered.inForce.has_value() && !offered.sent.has_value(), L"None in force");

    std::vector<CommonLogic::OrderRequest> sent;
    GameApp::SeatOrders seat;
    seat.submit = [&sent](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    seat.draft = [](const CommonLogic::OrderRequest&) -> std::optional<CommonLogic::OrderMoments> { return CommonLogic::OrderMoments{}; };
    const GameApp::BaseOrders orders = feed.Orders(seat, report.asOf);
    Assert::IsFalse(orders.SupplyRuleLands().empty());
    Assert::IsTrue(orders.SetSupplyRule(4, colony.region));
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::IsTrue(sent[0].kind == CommonLogic::OrderKind::SetSupplyRule && sent[0].recipient == report.region);
    Assert::IsTrue(sent[0].plan.keepDays == 4 && sent[0].plan.sendTo == colony.region);
    Assert::IsTrue(CommonLogic::IsValidPlan(sent[0].plan), L"A plan the server takes");

    const auto record = [&](std::uint64_t _id, std::int32_t _keepDays)
    {
      CommonLogic::Order order;
      order.id = _id;
      order.kind = CommonLogic::OrderKind::SetSupplyRule;
      order.recipient = report.region;
      order.plan.keepDays = _keepDays;
      order.plan.sendTo = colony.region;
      view.Record(order, CommonLogic::OrderMoments{});
    };
    const auto hear = [&](const CommonLogic::OrderResult& _result, SimTime _at)
    {
      CommonLogic::Message message;
      message.payload = _result;
      view.Receive(message, _at);
    };
    record(1, 4);
    supply = feed.Snapshot(report.asOf).supply;
    Assert::IsTrue(supply.has_value() && supply->sent.has_value() && supply->sent->keepDays == 4 && !supply->inForce.has_value(), L"Sent");
    hear(CommonLogic::OrderResult{1}, report.asOf + SimDuration::Hours(1));
    supply = feed.Snapshot(report.asOf).supply;
    Assert::IsTrue(supply.has_value() && supply->inForce.has_value() && supply->inForce->keepDays == 4 && !supply->sent.has_value(),
                   L"Taken");

    record(2, 7);
    CommonLogic::OrderResult lapsed{2};
    lapsed.lapsed = true;
    hear(lapsed, report.asOf + SimDuration::Hours(2));
    feed.ReadOrders(view.Orders());
    feed.ReadOrders(view.Orders()); // heard once
    const BaseSnapshot snapshot = feed.Snapshot(report.asOf + SimDuration::Hours(2));
    Assert::IsTrue(snapshot.supply.has_value() && snapshot.supply->inForce.has_value() && snapshot.supply->inForce->keepDays == 4 &&
                     !snapshot.supply->sent.has_value(),
                   L"The rule in force stands");
    Assert::AreEqual(std::ptrdiff_t{1},
                     static_cast<std::ptrdiff_t>(std::ranges::count_if(snapshot.rail, [](const RailItem& _item)
                                                                       { return _item.title == L"Your supply rule was not taken"; })));

    // D260: a rule taken that lifts it leaves none in force.
    record(3, CommonLogic::SUPPLY_RULE_LIFTED_DAYS);
    supply = feed.Snapshot(report.asOf).supply;
    Assert::IsTrue(supply.has_value() && supply->sent.has_value() && supply->sent->keepDays == CommonLogic::SUPPLY_RULE_LIFTED_DAYS,
                   L"Lifting");
    hear(CommonLogic::OrderResult{3}, report.asOf + SimDuration::Hours(3));
    supply = feed.Snapshot(report.asOf).supply;
    Assert::IsTrue(supply.has_value() && !supply->inForce.has_value() && !supply->sent.has_value(), L"Lifted");

    // D433: its guard orders come with a half of them researched, are known the same way, and go to the
    // same region; one that lapsed is news.
    Assert::IsFalse(feed.Snapshot(report.asOf).guards.has_value(), L"Nothing researched");
    report.state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::ReliefStandingOrder)] = true;
    feed.Read(report, report.asOf);
    std::optional<GameApp::GuardOrdersKnown> guards = feed.Snapshot(report.asOf).guards;
    Assert::IsTrue(guards.has_value() && guards->relief && !guards->escort && guards->Chosen() == CommonLogic::GuardOrders{});
    const GameApp::BaseOrders guarding = feed.Orders(seat, report.asOf);
    Assert::IsFalse(guarding.GuardOrdersLand().empty());
    Assert::IsTrue(guarding.SetGuardOrders({1, 0}));
    Assert::IsTrue(sent.back().kind == CommonLogic::OrderKind::SetGuardOrders && sent.back().recipient == report.region &&
                   sent.back().guards == CommonLogic::GuardOrders{1, 0});
    const auto recordGuards = [&](std::uint64_t _id, const CommonLogic::GuardOrders& _guards)
    {
      CommonLogic::Order order;
      order.id = _id;
      order.kind = CommonLogic::OrderKind::SetGuardOrders;
      order.recipient = report.region;
      order.guards = _guards;
      view.Record(order, CommonLogic::OrderMoments{});
    };
    recordGuards(4, {1, 0});
    guards = feed.Snapshot(report.asOf).guards;
    Assert::IsTrue(guards.has_value() && guards->sent == CommonLogic::GuardOrders{1, 0} && !guards->inForce.Relieves());
    hear(CommonLogic::OrderResult{4}, report.asOf + SimDuration::Hours(4));
    guards = feed.Snapshot(report.asOf).guards;
    Assert::IsTrue(guards.has_value() && !guards->sent.has_value() && guards->inForce == CommonLogic::GuardOrders{1, 0});
    recordGuards(5, {0, 2});
    CommonLogic::OrderResult notTaken{5};
    notTaken.lapsed = true;
    hear(notTaken, report.asOf + SimDuration::Hours(5));
    feed.ReadOrders(view.Orders());
    const BaseSnapshot after = feed.Snapshot(report.asOf + SimDuration::Hours(5));
    Assert::IsTrue(after.guards.has_value() && after.guards->Chosen() == CommonLogic::GuardOrders{1, 0});
    Assert::IsTrue(
      std::ranges::any_of(after.rail, [](const RailItem& _item) { return _item.title == L"Your guard orders were not taken"; }));

    // A base away from home has none, nor does a colony's, and neither sends one.
    GameApp::BaseFeed away;
    away.SetNames(names);
    CommonLogic::OutpostReport veil = report;
    veil.state.atHome = false;
    away.Read(veil, report.asOf);
    Assert::IsFalse(away.Snapshot(report.asOf).supply.has_value());
    Assert::IsFalse(away.Orders(seat, report.asOf).SetSupplyRule(4, colony.region));
    GameApp::BaseFeed governed;
    names.governed = true;
    governed.SetNames(names);
    governed.Read(colony, report.asOf);
    Assert::IsFalse(governed.Snapshot(report.asOf).supply.has_value());
    Assert::IsFalse(governed.Orders(seat, report.asOf).SetSupplyRule(4, report.region));
    Assert::IsFalse(governed.Snapshot(report.asOf).guards.has_value());
    Assert::AreEqual(std::size_t{2}, sent.size());
  }
};

// The rail (SA.6, D92), as the Operations panel groups it (ADR-047): decisions first, then in flight,
// coming up, news and the next news; no time it shows is its own, and every fact from afar carries its age.
TEST_CLASS(EventRailTests)
{
public:
  TEST_METHOD(SectionsComeInTheOrderOfTheOperationsPanel)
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
    // What requires attention, then what is active, what is upcoming, the log, and the next news.
    const std::vector<std::wstring> expected = {L"Urgent", L"Open", L"Flying", L"Due", L"Newer", L"Older", L"Flying"};
    Assert::AreEqual(expected.size(), titles.size());
    for (std::size_t i = 0; i < expected.size(); ++i)
    {
      Assert::AreEqual(expected[i], titles[i]);
    }
    Assert::IsTrue(cards.back().heading == RailHeading::NextNews);
    Assert::AreEqual(std::wstring(L"No deadline"), cards[1].when);
    Assert::IsTrue(cards[0].when.starts_with(L"Decide by"));
  }

  // A build sets the next news, and the queue stands on the panel as one active card that jumps to the
  // queue's panel, which lists the builds; the panel does not list them again (ADR-047, D180).
  TEST_METHOD(TheQueueIsOneActiveCardAndSetsTheNextNews)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    Assert::IsTrue(GameApp::RailCards(fixture.Snapshot()).back().title == L"Nothing is due");
    Assert::IsTrue(fixture.Enqueue(FreeSite(fixture.Snapshot()), ModuleKind::Lab));
    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(fixture.Snapshot());
    Assert::IsFalse(std::ranges::any_of(cards, [](const GameApp::RailCard& _card)
                                        { return _card.heading == RailHeading::ComingUp && _card.title == L"Lab 1 ends"; }));
    const auto queue = std::ranges::find(cards, std::wstring(L"Construction · 1 job"), &GameApp::RailCard::title);
    Assert::IsTrue(queue != cards.end());
    Assert::IsTrue(queue->heading == RailHeading::InFlight && queue->jump.kind == GameApp::RailJump::Kind::Queue);
    // D313: what is still to come ends; nothing is "finished" before it is.
    Assert::AreEqual(std::wstring(L"next ends 07:08"), queue->when);
    Assert::IsTrue(queue->detail.empty());
    Assert::AreEqual(std::wstring(L"Lab 1 ends"), cards.back().title);
    Assert::AreEqual(std::wstring(L"07:08"), cards.back().when);
  }

  // The Lab's queue is set in motion like a build (D50): it counts in the queue's card, and the soonest
  // item is the next news, where the rail said "Nothing is due" before (SA.7).
  TEST_METHOD(ResearchCountsInTheQueueAndSetsTheNextNews)
  {
    BaseFixture fixture(BaseFixture::Moment::Start);
    BaseSnapshot base = fixture.Snapshot();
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
    const auto queue = std::ranges::find(cards, std::wstring(L"Construction · 2 jobs"), &GameApp::RailCard::title);
    Assert::IsTrue(queue != cards.end());
    Assert::IsTrue(queue->when.starts_with(L"next ends "));
    Assert::IsTrue(cards.back().heading == RailHeading::NextNews);
    Assert::AreEqual(std::wstring(L"Settler ship research ends"), cards.back().title);
  }

  // A card that says the same as one before it is dropped (ADR-047).
  TEST_METHOD(TheSameNewsTwiceIsShownOnce)
  {
    BaseSnapshot base;
    base.now = At(60);
    base.rail = {Item(RailSection::News, L"Trader docked", At(50)), Item(RailSection::News, L"Trader docked", At(50)),
                 Item(RailSection::News, L"Trader docked", At(55))};
    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(base);
    Assert::AreEqual(std::ptrdiff_t{2}, std::ranges::count(cards, std::wstring(L"Trader docked"), &GameApp::RailCard::title),
                     L"The same news at another time is another fact");
  }

  // ADR-047: folded, the panel gives the world its room and keeps its counts; it opens by itself when
  // more comes to require attention, so folding never hides a decision that comes after.
  TEST_METHOD(AFoldedPanelOpensWhenMoreRequiresAttention)
  {
    BaseSnapshot quiet;
    quiet.now = At(60);
    quiet.rail = {Item(RailSection::News, L"Trader docked", At(50))};
    BaseSnapshot asked = quiet;
    asked.rail.push_back(Item(RailSection::Decision, L"Unknown ships"));
    GameApp::EventRail rail;
    rail.Prepare(quiet);
    rail.SetCollapsed(true);
    rail.Prepare(quiet);
    Assert::IsTrue(rail.Collapsed(), L"Nothing new: it stays folded");
    rail.Prepare(asked);
    Assert::IsFalse(rail.Collapsed(), L"A new decision opens it");
    rail.SetCollapsed(true);
    rail.Prepare(asked);
    Assert::IsTrue(rail.Collapsed(), L"The same decision does not open it again");
  }

  // ADR-047: what appears while the player is looking is marked new for a while, and what was there
  // when they arrived is not.
  TEST_METHOD(AnExpiringOfferCannotPassItsPressToAnIncomingDecision)
  {
    BaseSnapshot base;
    base.now = At(60);
    RailItem offer = Item(RailSection::Offer, L"Supplies");
    offer.jump = {GameApp::RailJump::Kind::Opportunity, 3};
    base.rail = {offer};
    NeuronClient::Ui ui(HalfEmMeasure);
    NeuronClient::DrawList draw;
    GameApp::EventRail rail;
    const auto frame = [&](std::int64_t _time, const std::vector<NeuronClient::InputEvent>& _input)
    {
      draw.Clear();
      ui.Begin({BASE_TABLET, {PIXELS_PER_MILLIMETER, true}, _input, _time}, draw);
      rail.SetClock(static_cast<double>(_time) / 1000.0);
      const auto jump = rail.Show(ui, {1'800.0f, 0.0f, 2'750.0f, 1'830.0f}, base, GameApp::RailForm::Column);
      ui.End();
      return jump;
    };
    Assert::IsFalse(frame(0, {}).has_value());
    const auto text = std::ranges::find(draw.Texts(), std::wstring(L"Supplies"), &NeuronClient::TextItem::text);
    Assert::IsTrue(text != draw.Texts().end());
    NeuronClient::InputEvent event;
    event.kind = NeuronClient::InputKind::Press;
    event.position = text->bounds.Center();
    Assert::IsFalse(frame(10, {event}).has_value());
    RailItem decision = Item(RailSection::Decision, L"Reinforcements");
    decision.jump = {GameApp::RailJump::Kind::Answer, 7};
    base.rail = {decision, offer};
    Assert::IsFalse(frame(20, {}).has_value());
    base.rail = {decision};
    Assert::IsFalse(frame(30, {}).has_value());
    Assert::IsFalse(frame(40, {}).has_value());
    Assert::IsFalse(std::ranges::any_of(draw.Texts(), [](const auto& _item) { return _item.text == L"Reinforcements"; }));
    event.kind = NeuronClient::InputKind::Tap;
    Assert::IsFalse(frame(50, {event}).has_value());
    Assert::IsTrue(std::ranges::any_of(draw.Texts(), [](const auto& _item) { return _item.text == L"Reinforcements"; }));
  }

  TEST_METHOD(AnOfferKeepsItsIdentityWhenItsWordsChange)
  {
    GameApp::RailCard card;
    card.heading = GameApp::RailHeading::Offer;
    card.jump = {GameApp::RailJump::Kind::Opportunity, 3};
    card.title = L"Spare parts";
    const auto key = card.Key();
    card.detail = L"Ready for collection";
    Assert::IsTrue(key == card.Key());
    ++card.jump.index;
    Assert::IsTrue(key != card.Key());
  }

  TEST_METHOD(ACardThatAppearsIsMarkedNewForAWhile)
  {
    BaseSnapshot before;
    before.now = At(60);
    before.rail = {Item(RailSection::News, L"Trader docked", At(50))};
    BaseSnapshot after = before;
    after.rail.push_back(Item(RailSection::News, L"Survey of Veil heard", At(59)));
    NeuronClient::Ui ui(HalfEmMeasure);
    NeuronClient::DrawList draw;
    GameApp::EventRail rail;
    const auto frame = [&](const BaseSnapshot& _base, double _seconds)
    {
      draw.Clear();
      ui.Begin({BASE_TABLET, {PIXELS_PER_MILLIMETER, true}, {}}, draw);
      rail.SetClock(_seconds);
      static_cast<void>(rail.Show(ui, {1'800.0f, 0.0f, 2'750.0f, 1'830.0f}, _base, GameApp::RailForm::Column));
      ui.End();
      return GameApp::RailCards(_base);
    };
    const std::vector<GameApp::RailCard> first = frame(before, 100.0);
    Assert::IsFalse(rail.MarkedNew(first[0].Key()), L"What was there on arrival is not new");
    Assert::IsFalse(rail.Marking());
    const std::vector<GameApp::RailCard> second = frame(after, 101.0);
    const auto survey = std::ranges::find(second, std::wstring(L"Survey of Veil heard"), &GameApp::RailCard::title);
    Assert::IsTrue(rail.MarkedNew(survey->Key()));
    Assert::IsTrue(rail.Marking());
    Assert::IsTrue(std::ranges::any_of(draw.Texts(), [](const NeuronClient::TextItem& _item) { return _item.text == L"NEW"; }));
    static_cast<void>(frame(after, 101.0 + NeuronClient::MOTION_NEW_ITEM_SECONDS));
    Assert::IsFalse(rail.MarkedNew(survey->Key()), L"Seen long enough");
    Assert::IsFalse(rail.Marking());
  }

  TEST_METHOD(FoldingThePanelGivesTheWorldItsRoom)
  {
    BaseHarness harness(BASE_DESKTOP);
    static_cast<void>(harness.Frame());
    const NeuronClient::Rect open = harness.Screen().Layout().rail;
    const NeuronClient::Rect body = harness.Screen().Layout().body;
    static_cast<void>(harness.Tap(L"›"));
    Assert::IsTrue(harness.Screen().RailCollapsed());
    const NeuronClient::Rect folded = harness.Screen().Layout().rail;
    Assert::IsTrue(folded.Width() < open.Width() * 0.3f);
    Assert::IsTrue(harness.Screen().Layout().body.Center().x > body.Center().x, L"The body moves into the room");
    Assert::IsFalse(harness.Shows(L"OPERATIONS"));
    static_cast<void>(harness.TapAt(folded.Center()));
    Assert::IsFalse(harness.Screen().RailCollapsed());
    Assert::IsTrue(harness.Shows(L"OPERATIONS"));
  }

  TEST_METHOD(AttentionCountsDecisionsAndLossesButNotHints)
  {
    std::vector<GameApp::RailCard> cards(4);
    cards[0].heading = RailHeading::NeedsYou;
    cards[1].heading = RailHeading::Hint;
    cards[2].heading = RailHeading::InFlight;
    cards[3].heading = RailHeading::NeedsYou;
    Assert::AreEqual(std::size_t{2}, GameApp::AttentionCount(cards));
    Assert::AreEqual(std::wstring(L"2 NEED YOU"), GameApp::AttentionText(2));
    Assert::AreEqual(std::wstring(L"1 NEEDS YOU"), GameApp::AttentionText(1));
    Assert::AreEqual(std::wstring(L"ALL CLEAR"), GameApp::AttentionText(0));
  }

  TEST_METHOD(OnlyOneReadySurveyLeadsAnAllClearPanel)
  {
    BaseSnapshot base;
    RailItem survey = Item(RailSection::Hint, L"Survey Marrow");
    survey.surveyReady = true;
    survey.detail = L"Flight 4 h · Arrives Day 2 09:00";
    base.rail = {Item(RailSection::Offer, L"A trader"), Item(RailSection::Hint, L"Build a Lab"), survey};
    const auto calm = GameApp::RailCards(base);
    Assert::IsTrue(calm.size() >= 3 && calm[0].surveyReady && calm[1].heading == RailHeading::Offer && calm[2].title == L"Build a Lab");
    Assert::IsTrue(std::ranges::count(calm, true, &GameApp::RailCard::surveyReady) == 1);
    base.rail.back().detail = L"Flight 4 h · Arrives Day 2 09:01";
    Assert::IsTrue(calm.front().Key() == GameApp::RailCards(base).front().Key());
    base.rail.push_back(Item(RailSection::Decision, L"Unknown ships"));
    const auto urgent = GameApp::RailCards(base);
    Assert::IsTrue(urgent.size() >= 4 && urgent.front().heading == RailHeading::NeedsYou && urgent[1].heading == RailHeading::Offer &&
                   urgent[3].surveyReady);
  }

  TEST_METHOD(EachHeadingHasItsGroup)
  {
    Assert::IsTrue(GameApp::GroupOf(RailHeading::NeedsYou) == GameApp::OperationsGroup::Attention);
    Assert::IsTrue(GameApp::GroupOf(RailHeading::InFlight) == GameApp::OperationsGroup::Active);
    Assert::IsTrue(GameApp::GroupOf(RailHeading::ComingUp) == GameApp::OperationsGroup::Upcoming);
    Assert::IsTrue(GameApp::GroupOf(RailHeading::News) == GameApp::OperationsGroup::Log);
    Assert::IsTrue(GameApp::GroupOf(RailHeading::Hint) == GameApp::OperationsGroup::Guidance);
    Assert::IsTrue(GameApp::GroupOf(RailHeading::Offer) == GameApp::OperationsGroup::Offers);
    Assert::AreEqual(std::wstring(L"REQUIRES ATTENTION"), std::wstring(GameApp::GroupName(GameApp::OperationsGroup::Attention)));
    Assert::AreEqual(std::wstring(L"OFFERS"), std::wstring(GameApp::GroupName(GameApp::OperationsGroup::Offers)));
  }

  // C-05, D265: an open offer is in a group of its own, under what needs the player and above the hints;
  // it is not counted in "N need you", and its expiry is a plain fact.
  TEST_METHOD(OffersAreAGroupOfTheirOwnAndUncounted)
  {
    BaseSnapshot base;
    base.now = At(60);
    RailItem offer = Item(RailSection::Offer, L"A trader offers propellant");
    offer.decideBy = At(600);
    offer.expires = true;
    RailItem later = Item(RailSection::Offer, L"A derelict near Marrow");
    later.decideBy = At(900);
    later.expires = true;
    base.rail = {later, Item(RailSection::Hint, L"Your first build: a Shipyard"), offer, Item(RailSection::Decision, L"Unknown ships")};
    const std::vector<GameApp::RailCard> cards = GameApp::RailCards(base);
    Assert::IsTrue(cards.size() >= 4);
    Assert::IsTrue(cards[0].heading == RailHeading::NeedsYou && cards[0].title == L"Unknown ships");
    Assert::IsTrue(cards[1].heading == RailHeading::Offer && cards[1].title == L"A trader offers propellant",
                   L"The soonest to expire first");
    Assert::IsTrue(cards[2].heading == RailHeading::Offer && cards[2].title == L"A derelict near Marrow");
    Assert::IsTrue(cards[3].heading == RailHeading::Hint, L"Above the hints");
    Assert::IsTrue(cards[1].when.starts_with(L"Expires "));
    Assert::AreEqual(std::size_t{1}, GameApp::AttentionCount(cards), L"Only the decision needs the player");

    // With no decision, the header reads all clear above the offers.
    base.rail = {offer, later};
    Assert::AreEqual(std::wstring(L"ALL CLEAR"), GameApp::AttentionText(GameApp::AttentionCount(GameApp::RailCards(base))));
  }

  // C-05, D265: with nothing needing the player and offers open, the panel's heading reads all clear and a
  // line under it says how many offers are open; with none, all clear alone; with a decision, its count.
  TEST_METHOD(AllClearSaysHowManyOffersAreOpen)
  {
    Assert::AreEqual(std::wstring(L"1 offer is open."), GameApp::OffersOpenText(1));
    Assert::AreEqual(std::wstring(L"2 offers are open."), GameApp::OffersOpenText(2));
    const auto offer = [](std::wstring _title)
    {
      RailItem item = Item(RailSection::Offer, std::move(_title));
      item.expires = true;
      return item;
    };
    BaseHarness harness(BASE_TABLET);
    std::vector<RailItem> extra = {offer(L"A trader offers propellant"), offer(L"A derelict near Marrow")};
    harness.AmendBase([&extra](BaseSnapshot& _base) { _base.rail.insert(_base.rail.end(), extra.begin(), extra.end()); });
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"ALL CLEAR") && harness.Shows(L"2 offers are open."));
    Assert::IsTrue(harness.Shows(L"OFFERS"), L"Their group's heading");
    extra.pop_back();
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"1 offer is open."));
    extra.clear();
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"ALL CLEAR"));
    Assert::IsFalse(harness.ShowsStarting(L"1 offer") || harness.ShowsStarting(L"2 offers"), L"No offers: all clear alone");
    extra = {offer(L"A trader offers propellant"), Item(RailSection::Decision, L"Unknown ships")};
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"1 NEEDS YOU"));
    Assert::IsFalse(harness.Shows(L"1 offer is open."), L"Only under all clear");
  }

  // C-05, D265: a new offer does not open the folded panel, which opens only when more needs the player.
  TEST_METHOD(ANewOfferDoesNotOpenTheFoldedPanel)
  {
    BaseSnapshot quiet;
    quiet.now = At(60);
    quiet.rail = {Item(RailSection::News, L"Trader docked", At(50))};
    BaseSnapshot offered = quiet;
    RailItem offer = Item(RailSection::Offer, L"A trader offers propellant");
    offer.decideBy = At(600);
    offer.expires = true;
    offered.rail.push_back(offer);
    GameApp::EventRail rail;
    rail.Prepare(quiet);
    rail.SetCollapsed(true);
    rail.Prepare(offered);
    Assert::IsTrue(rail.Collapsed(), L"An offer does not need the player");
    BaseSnapshot asked = offered;
    asked.rail.push_back(Item(RailSection::Decision, L"Unknown ships"));
    rail.Prepare(asked);
    Assert::IsFalse(rail.Collapsed(), L"A decision still opens it");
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
        Assert::IsTrue(layout.rail.bottom == viewport.height);
      }
      Assert::IsTrue(harness.Shows(L"OPERATIONS"));
      Assert::IsTrue(harness.Shows(L"LIVE"));
    }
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

  TEST_METHOD(OnAPhoneEveryShipOfTheShipyardCanBeReached)
  {
    // D432: with six ships to order, a phone's sheet pages them under its queue, and the cue counts the rest.
    BaseHarness harness(BASE_PHONE);
    std::vector<GameApp::ShipOffer> offers(CommonLogic::SHIP_KIND_COUNT);
    for (std::size_t index = 0; index < offers.size(); ++index)
    {
      offers[index].kind = static_cast<CommonLogic::ShipKind>(index);
      offers[index].duration = SimDuration::Hours(4);
      if (index % 2 == 0)
      {
        offers[index].refusal = CommonLogic::ShipRefusal::NotResearched;
      }
    }
    // The trader's ship is never built here.
    offers.erase(offers.begin() + static_cast<std::ptrdiff_t>(CommonLogic::ShipKind::Trader));
    std::vector<CommonLogic::ShipKind> ordered;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.shipOffers = [&offers] { return offers; };
        _orders.orderShip = [&ordered](CommonLogic::ShipKind _kind)
        {
          ordered.push_back(_kind);
          return true;
        };
      });
    Build(harness.Fixture(), ModuleKind::Shipyard);
    static_cast<void>(harness.Frame());
    const std::uint32_t yard = SiteOf(harness.Fixture().Snapshot(), ModuleKind::Shipyard).value_or(0);
    static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[yard].Center()));
    Assert::IsTrue(harness.Shows(L"ORDER A SHIP"));

    std::vector<bool> seen(offers.size(), false);
    for (std::size_t page = 0; page < offers.size(); ++page)
    {
      Assert::IsTrue(harness.ShowsStarting(L"SHIPYARD QUEUE"), L"The queue stays above");
      std::size_t reached = 0;
      for (std::size_t index = 0; index < offers.size(); ++index)
      {
        seen[index] = seen[index] || harness.Shows(GameApp::ShipLabel(offers[index].kind));
        reached += seen[index] ? 1 : 0;
      }
      if (reached == offers.size())
      {
        break;
      }
      const std::wstring more = std::format(L"SHIPS · {} MORE ▼", offers.size() - reached);
      Assert::IsTrue(harness.Shows(more), more.c_str());
      static_cast<void>(harness.Tap(more));
    }
    Assert::IsTrue(std::ranges::all_of(seen, [](bool _seen) { return _seen; }), L"Every ship reached");
    Assert::IsFalse(harness.ShowsStarting(L"SHIPS · ") && harness.Shows(GameApp::ShipLabel(offers.front().kind)));
    Assert::IsTrue(harness.ShowsStarting(L"SHIPS · "), L"And a way back above");
  }

  TEST_METHOD(AnIdleWorksSheetOpensOnItsRunAndSetsOne)
  {
    // C-59, D378: until the ground's view (C-61), a works' run is set from its site's sheet, the next level a tab away.
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET})
    {
      BaseHarness harness(viewport);
      const GameApp::BaseSnapshot base = harness.Fixture().Snapshot();
      const auto found = std::ranges::find(base.sites, std::optional<ModuleKind>{ModuleKind::Mine}, &GameApp::BaseSite::kind);
      Assert::IsTrue(found != base.sites.end());
      const auto mine = static_cast<std::uint32_t>(found - base.sites.begin());
      harness.AmendBase([mine](GameApp::BaseSnapshot& _base)
                        { _base.sites[mine].run = GameApp::WorksRun{CommonLogic::FIRST_RUN, std::nullopt, false}; });
      std::vector<std::pair<std::uint32_t, std::int32_t>> set;
      harness.Amend(
        [&set](GameApp::BaseOrders& _orders)
        {
          _orders.setRun = [&set](std::uint32_t _site, std::int32_t _run)
          {
            set.emplace_back(_site, _run);
            return true;
          };
        });
      static_cast<void>(harness.Frame());
      static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[mine].Center()));
      Assert::IsTrue(harness.Screen().SheetSite() == mine);
      Assert::IsTrue(harness.Shows(L"Run ended · makes nothing")); // the site's label
      Assert::IsTrue(harness.Shows(std::format(L"Site {} · run ended", mine + 1)));
      Assert::IsTrue(harness.Shows(L"RUN ENDED"));
      Assert::IsTrue(harness.Shows(L"Half a day · 100%") && harness.Shows(L"A week · 50%"));

      const GameApp::BaseScreenResult result = harness.Tap(L"Set");
      Assert::IsTrue(result.queued);
      Assert::AreEqual(std::size_t{1}, set.size());
      Assert::AreEqual(mine, set.front().first);
      Assert::AreEqual(CommonLogic::FIRST_RUN, set.front().second);
      Assert::IsTrue(harness.Screen().SheetSite() == mine); // the sheet stays, as a ship's order leaves it

      static_cast<void>(harness.Tap(L"Upgrade"));
      Assert::IsTrue(harness.ShowsStarting(L"Upgrade to"));
    }
  }

  TEST_METHOD(AWorksTappedOpensTheGroundOnItsFieldWhereItIsUpgraded)
  {
    // D440 and D442: a Mine tapped opens the ground over the whole screen, with the card of the field it stands on.
    // Upgrade there says what the next level takes, and the button beneath queues it. While a build is queued there, the
    // tile opens the Mine's own sheet, and closed, the sheet goes back to the ground, as its Ground tab does. The power,
    // which opens the ground too, carries a chevron (D417).
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET})
    {
      BaseHarness harness(viewport);
      const GameApp::BaseSnapshot base = harness.Fixture().Snapshot();
      const auto found = std::ranges::find(base.sites, std::optional<ModuleKind>{ModuleKind::Mine}, &GameApp::BaseSite::kind);
      Assert::IsTrue(found != base.sites.end());
      const auto mine = static_cast<std::uint32_t>(found - base.sites.begin());
      harness.AmendBase(
        [mine](GameApp::BaseSnapshot& _base)
        {
          _base.sites[mine].run = GameApp::WorksRun{CommonLogic::FIRST_RUN, std::nullopt, false};
          _base.powerUsedTenths = 86;
          _base.powerHeldTenths = 100;
        });
      harness.Amend(
        [mine](GameApp::BaseOrders& _orders)
        {
          _orders.ground = [mine]
          {
            GameApp::GroundView view;
            for (std::int32_t index = 0; index < 8; ++index)
            {
              GameApp::GroundField field;
              field.index = index;
              field.place = {(index * 100) - 400, 0};
              if (index == 5)
              {
                field.works = GameApp::GroundWorks{ModuleKind::Mine, static_cast<std::int32_t>(mine), 1};
              }
              view.fields.push_back(field);
            }
            view.powerUsedTenths = 86;
            view.powerHeldTenths = 100;
            return view;
          };
        });
      static_cast<void>(harness.Frame());
      // The phone's stats are one line, with no power in it: there the works and the board open the ground.
      Assert::IsTrue(viewport.width < BASE_TABLET.width || harness.Shows(L"8.6 / 10 ›"), L"The power opens the ground, and says so");
      static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[mine].Center()));
      Assert::IsFalse(harness.Screen().SheetSite().has_value(), L"The ground, and not the site's sheet");
      Assert::IsTrue(harness.Screen().GroundOpen() && harness.Shows(L"No run set · draws 0"), L"With the works' own card");
      Assert::IsFalse(harness.Shows(L"Operations"), L"Nothing of the station's panels stands over it");

      static_cast<void>(harness.Tap(L"Upgrade"));
      static_cast<void>(harness.Frame());
      Assert::IsTrue(harness.ShowsStarting(L"Mine 2: "), L"What the next level takes, before it is asked for");
      Assert::IsTrue(harness.Tap(L"Build it").queued);
      Assert::IsTrue(harness.Screen().GroundOpen(), L"The ground stays for the next");
      static_cast<void>(harness.Frame());

      static_cast<void>(harness.Tap(L"Building"));
      static_cast<void>(harness.Frame());
      Assert::IsTrue(harness.Screen().SheetSite() == mine, L"The build under way is on the Mine's own sheet");
      static_cast<void>(harness.TapClose("site-sheet"));
      static_cast<void>(harness.Frame());
      Assert::IsFalse(harness.Screen().SheetSite().has_value());
      Assert::IsTrue(harness.Screen().GroundOpen(), L"Closed, it goes back to the ground");

      static_cast<void>(harness.Tap(L"Building"));
      static_cast<void>(harness.Frame());
      static_cast<void>(harness.Tap(L"Ground"));
      static_cast<void>(harness.Frame());
      Assert::IsFalse(harness.Screen().SheetSite().has_value());
      Assert::IsTrue(harness.Screen().GroundOpen());

      // Back, the station stands again.
      static_cast<void>(harness.TapClose("ground-sheet"));
      static_cast<void>(harness.Frame());
      Assert::IsFalse(harness.Screen().GroundOpen());
      Assert::IsTrue(mine < harness.Screen().Layout().siteMarks.size());
    }
  }

  TEST_METHOD(AFieldOfTheGroundIsActedOnFromItsCard)
  {
    // D442: a field tapped has a card with a tile for each thing that can be done there. A look is spent at once. What
    // costs goods says so and waits for its button; what cannot be done says why, and has no button. A tap on bare
    // ground puts the card away, and Escape puts it away before it closes the ground.
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET})
    {
      BaseHarness harness(viewport);
      std::vector<std::pair<std::int32_t, GameApp::GroundActionKind>> sent;
      harness.AmendBase(
        [](GameApp::BaseSnapshot& _base)
        {
          _base.powerUsedTenths = 86;
          _base.powerHeldTenths = 100;
        });
      harness.Amend(
        [&sent](GameApp::BaseOrders& _orders)
        {
          _orders.ground = []
          {
            GameApp::GroundView view;
            for (std::int32_t index = 0; index < 3; ++index)
            {
              GameApp::GroundField field;
              field.index = index;
              field.place = {(index * 700) - 700, 700 - (index * 700)};
              field.foot = index == 1;
              GameApp::GroundAction look;
              GameApp::GroundAction build;
              build.kind = GameApp::GroundActionKind::Build;
              build.cost.materialsTenths = 400;
              GameApp::GroundAction foot;
              foot.kind = GameApp::GroundActionKind::MoveFoot;
              foot.refusal = GameApp::BuildRefusal::QueueFull;
              field.actions = {look, build, foot};
              view.fields.push_back(field);
            }
            return view;
          };
          _orders.groundAct = [&sent](std::int32_t _field, const GameApp::GroundAction& _action)
          {
            sent.emplace_back(_field, _action.kind);
            return true;
          };
        });
      static_cast<void>(harness.Frame());
      harness.EditScreen().Jump({GameApp::RailJump::Kind::Ground, 2, std::nullopt});
      static_cast<void>(harness.Frame());
      static_cast<void>(harness.Frame());
      Assert::IsTrue(harness.Shows(L"Field 3") && harness.Shows(L"Not read"));

      Assert::IsTrue(harness.Tap(L"Look").queued);
      Assert::IsTrue(sent.size() == 1 && sent.back() == std::pair{2, GameApp::GroundActionKind::Prospect});

      Assert::IsFalse(harness.Tap(L"Mine").queued, L"It says what it takes first");
      static_cast<void>(harness.Frame());
      Assert::IsTrue(harness.ShowsStarting(L"40 materials"));
      Assert::IsTrue(harness.Tap(L"Build it here").queued);
      Assert::IsTrue(sent.size() == 2 && sent.back() == std::pair{2, GameApp::GroundActionKind::Build});

      static_cast<void>(harness.Tap(L"Foot"));
      static_cast<void>(harness.Frame());
      Assert::IsTrue(harness.ShowsStarting(L"The queue is full") && !harness.Shows(L"Move it here"));

      static_cast<void>(harness.TapAt({4.0f, viewport.height * 0.5f}));
      static_cast<void>(harness.Frame());
      Assert::IsTrue(harness.Screen().GroundOpen() && !harness.Shows(L"Field 3"), L"Bare ground puts the card away");
      static_cast<void>(harness.TapClose("ground-sheet"));
      Assert::IsFalse(harness.Screen().GroundOpen());
      Assert::AreEqual(std::size_t{2}, sent.size());
    }
  }

  TEST_METHOD(WhereTheMiddleIsShortOfRoomASheetTakesTheRailsPlace)
  {
    // D440: on a 13-inch laptop, whose keyboard gives it the desktop's three panes (ADR-048), a sheet beside the rail
    // left the station a strip whose marks fell under the panels at the left. It takes the rail's place, as on a tablet.
    BaseHarness harness(BASE_TABLET);
    harness.UseMouse();
    static_cast<void>(harness.Frame());
    const std::uint32_t free = FreeSite(harness.Fixture().Snapshot());
    static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[free].Center()));
    Assert::IsTrue(harness.Screen().SheetSite() == free);
    const GameApp::BaseLayout& open = harness.Screen().Layout();
    Assert::IsTrue(open.sheet.has_value());
    Assert::IsTrue(open.sheet.value_or(NeuronClient::Rect{}) == open.rail);
    Assert::IsFalse(harness.Shows(L"OPERATIONS"));
    for (const NeuronClient::Rect& mark : open.siteMarks)
    {
      Assert::IsTrue(mark.left >= open.queue.right || mark.bottom <= open.queue.top, L"No mark under the queue");
      Assert::IsTrue(mark.right <= open.rail.left, L"nor under the sheet");
    }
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
      static_cast<void>(harness.TapClose("send-sheet"));
      Assert::IsFalse(harness.Screen().Sending().has_value());

      harness.EditScreen().OpenSend({std::nullopt, CommonLogic::BodyId{1}});
      static_cast<void>(harness.Frame());
      harness.EditScreen().Jump({GameApp::RailJump::Kind::Site, 0});
      static_cast<void>(harness.Frame());
      Assert::IsFalse(harness.Screen().Sending().has_value());
      Assert::IsTrue(harness.Screen().SheetSite() == 0u);
    }
  }

  TEST_METHOD(AShieldHintsJumpOpensTheWallsSheet)
  {
    // D261: a tap on the Shield hint opens the walls' sheet, which offers Shield 1 (D131, D133).
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    CommonLogic::ChamberlainHint shield;
    shield.kind = CommonLogic::HintKind::Shield;
    shield.module = ModuleKind::Defenses;
    RaidBench bench;
    harness.EditScreen().Jump(GameApp::HintRailItem(shield, bench.Feed(), RaidBench::START).jump);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().SheetSite() == GameApp::WALLS);
    Assert::IsTrue(harness.Shows(L"Shield"));
  }

  // C-01, D280: what is sent from a sheet a hint opened, the hint prompted, while that sheet stays open on
  // what the hint named. Closed, or opened another way, it is the player's; a decision's sheet is its card's.
  TEST_METHOD(ASheetAHintOpenedIsTheHintsUntilItCloses)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    CommonLogic::ChamberlainHint shield;
    shield.kind = CommonLogic::HintKind::Shield;
    shield.module = ModuleKind::Defenses;
    RaidBench bench;
    const GameApp::RailJump jump = GameApp::HintRailItem(shield, bench.Feed(), RaidBench::START).jump;
    Assert::IsTrue(jump.fromHint);
    harness.EditScreen().Jump(jump);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().HintPrompts());

    NeuronClient::InputEvent escape;
    escape.kind = NeuronClient::InputKind::KeyDown;
    escape.key = NeuronClient::Key::Escape;
    static_cast<void>(harness.Frame({escape}));
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().HintPrompts());

    // The same sheet, opened by an event card's jump and not a hint's.
    harness.EditScreen().Jump(jump);
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Site, GameApp::WALLS});
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().SheetSite() == GameApp::WALLS);
    Assert::IsFalse(harness.Screen().HintPrompts());

    // Another site's sheet opened over the hint's.
    harness.EditScreen().Jump(jump);
    static_cast<void>(harness.Frame());
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Site, 0});
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().HintPrompts());

    // A hint that opens a decision leaves what is sent from it the decision card's.
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Answer, 0, std::nullopt, true});
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().HintPrompts());
  }

  // C-63: the ground's firsts say what each is for, and open the ground on the field they name, where
  // what is sent is the hint's while it stays on that field.
  TEST_METHOD(TheGroundsFirstsOpenTheGroundOnTheirField)
  {
    RaidBench bench;
    CommonLogic::ChamberlainHint run;
    run.kind = CommonLogic::HintKind::FirstRun;
    run.point = CommonLogic::HintPoint::Run;
    run.module = ModuleKind::Mine;
    run.site = 2;
    run.field = 4;
    run.run = CommonLogic::FIRST_RUN;
    RailItem item = GameApp::HintRailItem(run, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Set the Mine on a run"), item.title);
    Assert::IsTrue(item.detail.starts_with(L"It makes nothing once its run ends. Half a day lasts 14 h"), item.detail.c_str());
    Assert::IsTrue(item.jump.kind == GameApp::RailJump::Kind::Ground && item.jump.index == 4u && item.jump.fromHint);

    CommonLogic::ChamberlainHint look;
    look.kind = CommonLogic::HintKind::FirstLook;
    look.point = CommonLogic::HintPoint::Look;
    look.field = 6;
    item = GameApp::HintRailItem(look, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Read the ground with the Array"), item.title);
    Assert::IsTrue(item.detail.starts_with(L"Field 7 has not been read."));
    Assert::IsTrue(item.jump.kind == GameApp::RailJump::Kind::Ground && item.jump.index == 6u);

    CommonLogic::ChamberlainHint move;
    move.kind = CommonLogic::HintKind::FirstMove;
    move.point = CommonLogic::HintPoint::Move;
    move.module = ModuleKind::IceWorks;
    move.site = 3;
    move.field = 1;
    item = GameApp::HintRailItem(move, bench.Feed(), RaidBench::START);
    Assert::AreEqual(std::wstring(L"Move the Ice works to field 2"), item.title);
    Assert::IsTrue(item.detail.starts_with(L"It was read richer in ice than the field the works stands on."), item.detail.c_str());
    Assert::IsTrue(item.jump.kind == GameApp::RailJump::Kind::Ground && item.jump.index == 1u);

    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    harness.EditScreen().Jump(item.jump);
    Assert::IsTrue(harness.Screen().HintPrompts(), L"The ground on the hint's field is the hint's");
    static_cast<void>(harness.Frame());
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Site, 0});
    Assert::IsFalse(harness.Screen().HintPrompts());
  }

  // C-01, D280: orders a hint prompted are the hint's, and a card's stay the card's.
  TEST_METHOD(AnOrderAHintPromptedIsTheHintsAndACardsStaysTheCards)
  {
    std::vector<CommonLogic::OrderOrigin> origins;
    GameApp::SeatOrders seat;
    seat.submit = [&origins](const CommonLogic::OrderRequest& /*_request*/, CommonLogic::OrderOrigin _origin)
    {
      origins.push_back(_origin);
      return std::optional<std::uint64_t>{origins.size()};
    };
    const GameApp::SeatOrders prompted = GameApp::PromptedByHint(seat);
    const CommonLogic::OrderRequest request;
    Assert::IsTrue(prompted.Submit(request, CommonLogic::OrderOrigin::Player).has_value());
    Assert::IsTrue(prompted.Submit(request, CommonLogic::OrderOrigin::Request).has_value());
    Assert::IsTrue(prompted.Submit(request, CommonLogic::OrderOrigin::Report).has_value());
    Assert::IsTrue(seat.Submit(request, CommonLogic::OrderOrigin::Player).has_value());
    Assert::IsTrue(origins == std::vector<CommonLogic::OrderOrigin>{CommonLogic::OrderOrigin::Hint, CommonLogic::OrderOrigin::Request,
                                                                    CommonLogic::OrderOrigin::Report, CommonLogic::OrderOrigin::Player});
    Assert::IsFalse(GameApp::PromptedByHint(GameApp::SeatOrders{}).Submit(request, CommonLogic::OrderOrigin::Player).has_value());

    // Named orders only: a plan the hint's planet screen sends is the hint's, a build there the player's.
    origins.clear();
    const GameApp::SeatOrders plans = GameApp::PromptedByHint(seat, [](const CommonLogic::OrderRequest& _request)
                                                              { return _request.kind == CommonLogic::OrderKind::SetPlan; });
    CommonLogic::OrderRequest plan;
    plan.kind = CommonLogic::OrderKind::SetPlan;
    CommonLogic::OrderRequest build;
    build.kind = CommonLogic::OrderKind::Build;
    Assert::IsTrue(plans.Submit(plan, CommonLogic::OrderOrigin::Player).has_value());
    Assert::IsTrue(plans.Submit(build, CommonLogic::OrderOrigin::Player).has_value());
    Assert::IsTrue(origins == std::vector<CommonLogic::OrderOrigin>{CommonLogic::OrderOrigin::Hint, CommonLogic::OrderOrigin::Player});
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

  TEST_METHOD(EscapeClosesTheSheet)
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
  }

  /// A governed colony's base on a tablet's planet screen, its plan the founding's and sending home.
  static void Govern(BaseHarness& _harness, std::optional<CommonLogic::GovernorPlan> _sent = std::nullopt)
  {
    _harness.EditScreen().OfferSystem(true);
    _harness.AmendBase(
      [_sent](BaseSnapshot& _base)
      {
        GameApp::ColonyPlan plan;
        plan.inForce.sendTo = CommonLogic::PlaceId{1};
        plan.sent = _sent;
        plan.sendTo = L"home";
        _base.plan = plan;
      });
  }

  TEST_METHOD(AColonysPlanIsEditedAndSentWhole)
  {
    // SB.9, D101, D110, D112: in place of "+ Queue construction", the plan in a line; its sheet edits the
    // dial, the project and the supply rule's days, and sends them as one plan, where the surplus goes
    // kept as it stands. The project skips the Lab, which stands at home only.
    BaseHarness harness(BASE_TABLET);
    Govern(harness);
    std::vector<CommonLogic::GovernorPlan> sent;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.planLands = [] { return std::wstring(L"Arrives there 10:12. You hear the result from 10:24."); };
        _orders.setPlan = [&](const CommonLogic::GovernorPlan& _plan)
        {
          sent.push_back(_plan);
          return true;
        };
      });
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Shows(L"Queue construction"), L"No build site by site");
    Assert::IsTrue(harness.Shows(L"Plan: Grow · Mine 3 · keep 2 d"));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-plan")));
    Assert::IsTrue(harness.Screen().PlanOpen());
    Assert::IsTrue(harness.Shows(L"Arrives there 10:12. You hear the result from 10:24."));

    static_cast<void>(harness.Tap(L"Send to the governor"));
    Assert::IsTrue(sent.empty(), L"Nothing changed, nothing sent");
    static_cast<void>(harness.Tap(L"Arm"));
    for (int step = 0; step < 4; ++step)
    {
      static_cast<void>(harness.TapTarget(NeuronClient::MakeId("plan-sheet-project", 1))); // Ice works, Depot, Habitat, then past the Lab
    }
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("plan-sheet-level", 1)));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("plan-sheet-keep", 1)));
    static_cast<void>(harness.Tap(L"Send to the governor"));
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::IsTrue(sent[0].dial == CommonLogic::Dial::Arm);
    Assert::IsTrue(sent[0].project == ModuleKind::Shipyard, L"The Lab is skipped");
    Assert::AreEqual(std::min(4, CommonLogic::HighestLevel(ModuleKind::Shipyard)), sent[0].projectLevel);
    Assert::AreEqual(4, sent[0].keepDays);
    Assert::IsTrue(sent[0].sendTo == CommonLogic::PlaceId{1}, L"Where the surplus goes stands");
    Assert::IsFalse(harness.Screen().PlanOpen());
  }

  TEST_METHOD(UndoTakesTheEditBackToThePlanLastSent)
  {
    // SB.9: a plan on its way is shown as sent, beside the one in force; an edit starts from it, and Undo
    // takes the edit back to it, so that nothing is sent.
    BaseHarness harness(BASE_TABLET);
    CommonLogic::GovernorPlan arm;
    arm.dial = CommonLogic::Dial::Arm;
    arm.sendTo = CommonLogic::PlaceId{1};
    Govern(harness, arm);
    std::vector<CommonLogic::GovernorPlan> sent;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.setPlan = [&](const CommonLogic::GovernorPlan& _plan)
        {
          sent.push_back(_plan);
          return true;
        };
      });
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Plan: Arm · Mine 3 · keep 2 d · sent"));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-plan")));
    Assert::IsTrue(harness.ShowsStarting(L"Sent, not yet confirmed: Arm"));
    Assert::IsTrue(harness.ShowsStarting(L"In force since the founding: Grow"));
    static_cast<void>(harness.Tap(L"Grow"));
    static_cast<void>(harness.Tap(L"Undo"));
    static_cast<void>(harness.Tap(L"Send to the governor"));
    Assert::IsTrue(sent.empty());
  }

  /// A project request's card, its plan drafted to Depot 2, as RequestCardFor gives it over its colony.
  [[nodiscard]] static GameApp::RequestCard ProjectCard(std::uint32_t _request, bool _answerable)
  {
    GameApp::RequestCard card;
    card.request = _request;
    card.kind = CommonLogic::RequestKind::Project;
    card.title = L"Marrow asks for a new project";
    CommonLogic::OrderRequest plan;
    plan.kind = CommonLogic::OrderKind::SetPlan;
    plan.recipient = CommonLogic::PlaceId{2};
    plan.plan.sendTo = CommonLogic::PlaceId{1};
    plan.plan.project = ModuleKind::Depot;
    plan.plan.projectLevel = 2;
    card.drafted = plan;
    card.answerable = _answerable;
    card.alterable = true;
    return card;
  }

  TEST_METHOD(AlterOnAProjectSendsThePlanAndAnswers)
  {
    // SB.9, D243: Alter on a project opens the colony's plan sheet with the project asked for, over the
    // plan last sent rather than the one the governor drafted from; what it sends answers the request.
    BaseHarness harness(BASE_TABLET);
    CommonLogic::GovernorPlan arm;
    arm.dial = CommonLogic::Dial::Arm;
    arm.sendTo = CommonLogic::PlaceId{1};
    Govern(harness, arm);
    std::vector<std::pair<std::uint32_t, CommonLogic::OrderRequest>> answered;
    std::vector<CommonLogic::GovernorPlan> alone;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.requestCard = [](std::uint32_t _request) -> std::optional<GameApp::RequestCard> { return ProjectCard(_request, true); };
        _orders.sendForRequest = [&](std::uint32_t _request, const CommonLogic::OrderRequest& _order)
        {
          answered.emplace_back(_request, _order);
          return true;
        };
        _orders.setPlan = [&](const CommonLogic::GovernorPlan& _plan)
        {
          alone.push_back(_plan);
          return true;
        };
      });
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Request, 7});
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.Tap(L"Alter"));
    Assert::IsTrue(harness.Screen().PlanOpen() && !harness.Screen().Requesting().has_value());
    Assert::IsTrue(harness.Shows(L"Its governor asked for this project. Sending the plan answers the request."));
    Assert::IsTrue(harness.Screen().PlanEdit().project == ModuleKind::Depot && harness.Screen().PlanEdit().projectLevel == 2);
    Assert::IsTrue(harness.Screen().PlanEdit().dial == CommonLogic::Dial::Arm, L"Over the plan last sent");
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("plan-sheet-level", 1)));
    static_cast<void>(harness.Tap(L"Send to the governor"));
    Assert::IsTrue(alone.empty());
    Assert::AreEqual(std::size_t{1}, answered.size());
    const auto& [request, order] = answered[0];
    Assert::AreEqual(7u, request);
    Assert::IsTrue(order.kind == CommonLogic::OrderKind::SetPlan && order.recipient == CommonLogic::PlaceId{2});
    Assert::IsTrue(order.plan.dial == CommonLogic::Dial::Arm && order.plan.project == ModuleKind::Depot && order.plan.projectLevel == 3);
    Assert::IsFalse(harness.Screen().PlanOpen());

    // Opened from the plan's line, the sheet answers nothing.
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-plan")));
    Assert::IsTrue(harness.Screen().PlanOpen());
    Assert::IsFalse(harness.Shows(L"Its governor asked for this project."));
  }

  TEST_METHOD(APlanAlteredFromARequestAnsweredMeanwhileGoesAlone)
  {
    // SB.9: if the request was answered while its plan was edited, the plan is sent alone, and no second answer.
    BaseHarness harness(BASE_TABLET);
    Govern(harness);
    bool answerable = true;
    std::size_t answers = 0;
    std::vector<CommonLogic::GovernorPlan> alone;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.requestCard = [&](std::uint32_t _request) -> std::optional<GameApp::RequestCard>
        { return ProjectCard(_request, answerable); };
        _orders.sendForRequest = [&](std::uint32_t, const CommonLogic::OrderRequest&)
        {
          ++answers;
          return true;
        };
        _orders.setPlan = [&](const CommonLogic::GovernorPlan& _plan)
        {
          alone.push_back(_plan);
          return true;
        };
      });
    harness.EditScreen().Jump({GameApp::RailJump::Kind::Request, 7});
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.Tap(L"Alter"));
    answerable = false;
    static_cast<void>(harness.Tap(L"Send to the governor"));
    Assert::AreEqual(std::size_t{0}, answers);
    Assert::AreEqual(std::size_t{1}, alone.size());
    Assert::IsTrue(alone[0].project == ModuleKind::Depot && alone[0].projectLevel == 2);
  }

  /// Home's planet screen on a tablet, its supply rule _supply, with two colonies to send to: Marrow
  /// in region 3 and Splint in region 4.
  static void AtHome(BaseHarness& _harness, std::optional<CommonLogic::GovernorPlan> _inForce = std::nullopt,
                     std::optional<GameApp::GuardOrdersKnown> _guards = std::nullopt)
  {
    _harness.EditScreen().OfferSystem(true);
    _harness.AmendBase(
      [_inForce, _guards](BaseSnapshot& _base)
      {
        _base.home = true;
        GameApp::SupplyRuleKnown supply;
        supply.inForce = _inForce;
        supply.targets = {{CommonLogic::PlaceId{3}, L"Marrow"}, {CommonLogic::PlaceId{4}, L"Splint"}};
        _base.supply = supply;
        _base.guards = _guards;
      });
  }

  TEST_METHOD(HomesSupplyRuleIsSetFromUnderItsShips)
  {
    // SB.4, D148, ADR-057: at home, under the ships, the supply rule in a line; its sheet edits the days
    // home keeps and the colony the rest goes to, and sends them as one rule. A first starts from the
    // most days (D259); with nothing changed, nothing is sent; with none chosen, there is nothing to lift
    // (D260).
    BaseHarness harness(BASE_TABLET);
    AtHome(harness);
    std::vector<std::pair<std::int32_t, CommonLogic::PlaceId>> sent;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.supplyRuleLands = [] { return std::wstring(L"Arrives there 10:00. You hear the result from 10:00."); };
        _orders.setSupplyRule = [&](std::int32_t _keepDays, CommonLogic::PlaceId _sendTo)
        {
          sent.emplace_back(_keepDays, _sendTo);
          return true;
        };
      });
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Supply rule: none"));
    const GameApp::BaseLayout& layout = harness.Screen().Layout();
    Assert::IsTrue(layout.supplyRule.has_value() && layout.ships.has_value());
    const NeuronClient::Rect row = layout.supplyRule.value_or(NeuronClient::Rect{});
    const NeuronClient::Rect ships = layout.ships.value_or(NeuronClient::Rect{});
    Assert::IsTrue(row.Height() > 0.0f && row.top >= ships.top && row.bottom <= ships.bottom, L"Inside the ships panel");
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-supply-rule")));
    Assert::IsTrue(harness.Screen().SupplyOpen());
    Assert::IsTrue(harness.Shows(L"None in force: home keeps all it makes."));
    Assert::IsFalse(harness.Shows(L"Lift the rule"), L"None to lift");
    Assert::IsTrue(harness.Shows(L"Arrives there 10:00. You hear the result from 10:00."));
    Assert::AreEqual(7, harness.Screen().SupplyEdit().keepDays);
    Assert::IsTrue(harness.Screen().SupplyEdit().sendTo == CommonLogic::PlaceId{3});

    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("supply-sheet-keep", 0)));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("supply-sheet-to", 1)));
    Assert::IsTrue(harness.Shows(L"Splint"));
    static_cast<void>(harness.Tap(L"Send the rule"));
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::AreEqual(4, sent[0].first);
    Assert::IsTrue(sent[0].second == CommonLogic::PlaceId{4});
    Assert::IsFalse(harness.Screen().SupplyOpen());

    // With a rule in force, the sheet starts from it and sends nothing unchanged; the third colony past
    // the last is the first again.
    CommonLogic::GovernorPlan rule;
    rule.keepDays = 4;
    rule.sendTo = CommonLogic::PlaceId{4};
    AtHome(harness, rule);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Supply rule: keep 4 d"));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-supply-rule")));
    Assert::IsTrue(harness.Shows(L"In force: keep 4 days, send the rest to Splint."));
    static_cast<void>(harness.Tap(L"Send the rule"));
    Assert::AreEqual(std::size_t{1}, sent.size(), L"Nothing changed, nothing sent");
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("supply-sheet-to", 1)));
    Assert::IsTrue(harness.Screen().SupplyEdit().sendTo == CommonLogic::PlaceId{3});
    static_cast<void>(harness.Tap(L"Undo"));
    Assert::IsTrue(harness.Screen().SupplyEdit().sendTo == CommonLogic::PlaceId{4});
  }

  TEST_METHOD(HomesGuardOrdersAreGivenFromUnderItsShips)
  {
    // D433: under the supply rule, what home's guard ships do by themselves; its sheet shows each half
    // whose research is done, keeps its numbers to what may be sent, and sends both as one order.
    BaseHarness harness(BASE_TABLET);
    AtHome(harness);
    std::vector<CommonLogic::GuardOrders> sent;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.setGuardOrders = [&](const CommonLogic::GuardOrders& _guards)
        {
          sent.push_back(_guards);
          return true;
        };
      });
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().Layout().guardOrders.has_value(), L"Nothing researched");
    AtHome(harness, std::nullopt, GameApp::GuardOrdersKnown{{}, std::nullopt, false, true});
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Guards: no orders"));
    const GameApp::BaseLayout& layout = harness.Screen().Layout();
    const NeuronClient::Rect row = layout.guardOrders.value_or(NeuronClient::Rect{});
    const NeuronClient::Rect ships = layout.ships.value_or(NeuronClient::Rect{});
    Assert::IsTrue(row.Height() > 0.0f && row.top >= ships.top && row.bottom <= ships.bottom, L"Inside the ships panel");
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-guard-orders")));
    Assert::IsTrue(harness.Screen().GuardsOpen());
    Assert::IsTrue(harness.Shows(L"WITH A LOADED FREIGHTER"));
    Assert::IsFalse(harness.Shows(L"IF A COLONY NEEDS GUARDS"), L"Relief is not researched");
    static_cast<void>(harness.Tap(L"Send the orders"));
    Assert::IsTrue(sent.empty(), L"Nothing changed, nothing sent");
    for (std::int32_t tap = 0; tap <= CommonLogic::ESCORT_MOST_GUARDS; ++tap)
    {
      static_cast<void>(harness.TapTarget(NeuronClient::MakeId("guard-sheet-escort", 1)));
    }
    Assert::AreEqual(CommonLogic::ESCORT_MOST_GUARDS, harness.Screen().GuardsEdit().escorts);
    static_cast<void>(harness.Tap(L"Send the orders"));
    Assert::IsTrue(sent.size() == 1 && sent[0] == CommonLogic::GuardOrders{CommonLogic::RELIEF_OFF, CommonLogic::ESCORT_MOST_GUARDS});
    Assert::IsFalse(harness.Screen().GuardsOpen());

    // Both halves, from the orders in force; an undone edit sends nothing; and a sent one shows as such.
    AtHome(harness, std::nullopt, GameApp::GuardOrdersKnown{{1, 0}, CommonLogic::GuardOrders{0, 1}, true, true});
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Guards: sent"));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-guard-orders")));
    Assert::IsTrue(harness.Shows(L"In force: go to a colony that asks, keep 1."));
    Assert::IsTrue(harness.Shows(L"Sent, not yet confirmed: all go to a colony that asks, 1 with each freighter."));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("guard-sheet-relief", 0)));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("guard-sheet-relief", 0)));
    Assert::AreEqual(CommonLogic::RELIEF_OFF, harness.Screen().GuardsEdit().reliefKeeps);
    Assert::IsTrue(harness.Shows(L"Off: you are asked"));
    static_cast<void>(harness.Tap(L"Undo"));
    Assert::AreEqual(0, harness.Screen().GuardsEdit().reliefKeeps);
  }

  TEST_METHOD(HomesSupplyRuleIsLifted)
  {
    // D260: a rule in force is lifted from its sheet, as a rule of SUPPLY_RULE_LIFTED_DAYS sending where it
    // sent. On its way, the line shows none, sent, and the sheet says so, offers nothing more to lift, and
    // starts a new rule from the most days.
    BaseHarness harness(BASE_TABLET);
    CommonLogic::GovernorPlan rule;
    rule.keepDays = 4;
    rule.sendTo = CommonLogic::PlaceId{4};
    AtHome(harness, rule);
    std::vector<std::pair<std::int32_t, CommonLogic::PlaceId>> sent;
    harness.Amend(
      [&](GameApp::BaseOrders& _orders)
      {
        _orders.setSupplyRule = [&](std::int32_t _keepDays, CommonLogic::PlaceId _sendTo)
        {
          sent.emplace_back(_keepDays, _sendTo);
          return true;
        };
      });
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-supply-rule")));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("supply-sheet-lift")));
    Assert::AreEqual(std::size_t{1}, sent.size());
    Assert::AreEqual(CommonLogic::SUPPLY_RULE_LIFTED_DAYS, sent[0].first);
    Assert::IsTrue(sent[0].second == CommonLogic::PlaceId{4}, L"Where it sent stands");
    Assert::IsFalse(harness.Screen().SupplyOpen());

    harness.AmendBase(
      [](BaseSnapshot& _base)
      {
        _base.home = true;
        CommonLogic::GovernorPlan in;
        in.keepDays = 4;
        in.sendTo = CommonLogic::PlaceId{4};
        CommonLogic::GovernorPlan lift = in;
        lift.keepDays = CommonLogic::SUPPLY_RULE_LIFTED_DAYS;
        _base.supply = GameApp::SupplyRuleKnown{in, lift, {{CommonLogic::PlaceId{3}, L"Marrow"}, {CommonLogic::PlaceId{4}, L"Splint"}}};
      });
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Supply rule: none · sent"));
    static_cast<void>(harness.TapTarget(NeuronClient::MakeId("base-supply-rule")));
    Assert::IsTrue(harness.Shows(L"Sent, not yet confirmed: lift the rule."));
    Assert::IsFalse(harness.Shows(L"Lift the rule"), L"Already on its way");
    Assert::AreEqual(7, harness.Screen().SupplyEdit().keepDays);
  }

  TEST_METHOD(OnlyHomeShowsTheSupplyRule)
  {
    // SB.4: another base of home's region, and a colony's, show no supply rule; the plan's line is the colony's.
    BaseHarness harness(BASE_TABLET);
    AtHome(harness);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().Layout().supplyRule.has_value());
    harness.AmendBase(
      [](BaseSnapshot& _base)
      {
        _base.home = false;
        _base.supply = GameApp::SupplyRuleKnown{std::nullopt, std::nullopt, {{CommonLogic::PlaceId{3}, L"Marrow"}}};
      });
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.ShowsStarting(L"Supply rule"));
    Assert::IsFalse(harness.Screen().Layout().supplyRule.has_value());
  }

  TEST_METHOD(NoSiteOfAGovernedColonyTakesABuild)
  {
    // MvpPlan SB.9's test, D101: no site's sheet at a governed colony offers a build or a cancel.
    BaseHarness harness(BASE_TABLET);
    Govern(harness);
    static_cast<void>(harness.Frame());
    const std::size_t sites = harness.Screen().Layout().siteMarks.size();
    Assert::IsTrue(sites > 0);
    for (std::size_t site = 0; site < sites; ++site)
    {
      static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[site].Center()));
      Assert::IsTrue(harness.Screen().SheetSite() == static_cast<std::uint32_t>(site));
      Assert::IsFalse(harness.ShowsStarting(L"Upgrade to") || harness.Shows(L"Add to build queue") || harness.Shows(L"Cancel build"),
                      std::to_wstring(site).c_str());
      static_cast<void>(harness.TapClose("site-sheet"));
    }
  }
};

// The outcome of an order on the rail (P-06, C-07): a seat at Cradle that has heard surveys and a
// settler's landing.
TEST_CLASS(OutcomeRailTests)
{
public:
  TEST_METHOD(ASurveysResultIsALineInTheNews)
  {
    // C-07: "Veil surveyed", with what it found: its sites free in the home group, unclaimed outside
    // it, or held by another power. A body the seat's own empire holds tells it nothing new.
    namespace Cl = CommonLogic;
    const Cl::StarSystem valen = Cl::MakeSystem(Cl::SystemKind::Valen);
    const Cl::BodyId cradle = valen.FindBody("Cradle").value_or(Cl::BodyId{});
    const Cl::BodyId veil = valen.FindBody("Veil").value_or(Cl::BodyId{});
    const Cl::BodyId marrow = valen.FindBody("Marrow").value_or(Cl::BodyId{});
    Cl::SeatBrief brief;
    brief.system = Cl::SystemKind::Valen;
    brief.empire = Cl::EmpireId{0};
    Cl::PlaceView view;
    const SimTime heard = SimTime::Start() + SimDuration::Hours(30);
    const auto hear = [&](Cl::BodyId _body, std::optional<Cl::EmpireId> _settledBy, SimTime _at)
    {
      Cl::Message message;
      message.payload = Cl::SurveyReport{_body, _at - SimDuration::Minutes(10), _settledBy};
      view.Receive(message, _at);
    };
    hear(veil, std::nullopt, heard);
    hear(marrow, std::nullopt, heard + SimDuration::Hours(1));
    hear(cradle, Cl::EmpireId{0}, heard);
    GameApp::SeatFeed feed;
    feed.view = &view;
    feed.brief = &brief;
    feed.system = &valen;
    feed.now = heard + SimDuration::Hours(2);
    feed.location = {cradle, std::nullopt};

    const std::vector<RailItem> items = GameApp::OutcomeRailItems(feed, feed.startSinceMonday);
    Assert::AreEqual(std::size_t{2}, items.size(), L"None for the seat's own body");
    const auto veilLine = std::ranges::find(items, std::wstring_view(L"Veil surveyed"), &RailItem::title);
    Assert::IsTrue(veilLine != items.end());
    if (veilLine != items.end())
    {
      Assert::IsTrue(veilLine->section == RailSection::News);
      Assert::AreEqual(GameApp::FreeSitesText() + L".", veilLine->detail);
      Assert::IsTrue(veilLine->at == heard, L"When its light reached the seat");
      Assert::IsTrue(veilLine->jump.kind == GameApp::RailJump::Kind::Place && veilLine->jump.body == veil);
    }
    const auto marrowLine = std::ranges::find(items, std::wstring_view(L"Marrow surveyed"), &RailItem::title);
    Assert::IsTrue(marrowLine != items.end() && marrowLine->detail == L"Unclaimed.", L"Outside the home group");

    hear(veil, Cl::EmpireId{1}, heard + SimDuration::Hours(1));
    const std::vector<RailItem> held = GameApp::OutcomeRailItems(feed, feed.startSinceMonday);
    const auto heldLine = std::ranges::find(held, std::wstring_view(L"Veil surveyed"), &RailItem::title);
    Assert::IsTrue(heldLine != held.end() && heldLine->detail == L"Settled by another power.");
  }

  TEST_METHOD(ASettlersLandingIsALineInTheNews)
  {
    // C-07, D50, D193: "Settler landed at Marrow", dated when the news can reach the seat, the light
    // from Marrow at the landing, not the landing itself; before then it is not news. Marrow is far,
    // so the two differ by minutes.
    namespace Cl = CommonLogic;
    BaseFixture fixture(BaseFixture::Moment::Start);
    Cl::OutpostReport report = fixture.Report();
    const Cl::StarSystem valen = Cl::MakeSystem(Cl::SystemKind::Valen);
    const Cl::BodyId cradle = valen.FindBody("Cradle").value_or(Cl::BodyId{});
    const Cl::BodyId veil = valen.FindBody("Veil").value_or(Cl::BodyId{});
    const Cl::BodyId marrow = valen.FindBody("Marrow").value_or(Cl::BodyId{});
    const SimTime landed = report.asOf + SimDuration::Hours(5);
    report.body = cradle;
    report.asOf = landed;
    report.fleet.push_back({8, Cl::ShipKind::Settler, Cl::ShipStatus::Founding, marrow, marrow,
                            landed + SimDuration::Days(Cl::FOUND_BUILD_DAYS), Cl::ShipErrand::Found});
    report.fleet.push_back({7, Cl::ShipKind::Survey, Cl::ShipStatus::Docked, veil, veil, std::nullopt, Cl::ShipErrand::Survey});
    Cl::SeatBrief brief;
    brief.system = Cl::SystemKind::Valen;
    Cl::PlaceView view;
    Cl::Message message;
    message.payload = report;
    view.Receive(message, landed);
    GameApp::SeatFeed feed;
    feed.view = &view;
    feed.brief = &brief;
    feed.system = &valen;
    feed.location = {cradle, std::nullopt};
    const Cl::Vec2 from = valen.BodyPositionAt(marrow, landed.InSeconds());
    const SimTime heard =
      Cl::ArrivalAtReceiver(
        from, landed, [&](double _seconds) { return feed.location.PositionAt(valen, _seconds); }, feed.delayScaleHundredths)
        .arrival;
    Assert::IsTrue(heard - landed > SimDuration::Minutes(1), L"Marrow's light is long");

    feed.now = heard - SimDuration::Minutes(1);
    Assert::IsTrue(GameApp::OutcomeRailItems(feed, feed.startSinceMonday).empty(), L"Not news before its light reaches the seat");

    feed.now = heard + SimDuration::Hours(1);
    const std::vector<RailItem> items = GameApp::OutcomeRailItems(feed, feed.startSinceMonday);
    Assert::AreEqual(std::size_t{1}, items.size(), L"The settler only");
    if (!items.empty())
    {
      Assert::AreEqual(std::wstring(L"Settler landed at Marrow"), items.front().title);
      Assert::IsTrue(items.front().section == RailSection::News && items.front().at == heard);
      Assert::IsTrue(items.front().jump.kind == GameApp::RailJump::Kind::Place && items.front().jump.body == marrow);
      // Marrow is far: its first report comes by the daily summary, at the hour Next news gives it (C-03).
      const std::optional<SimTime> first = GameApp::FirstReportAt(feed, marrow);
      Assert::IsTrue(first.has_value(), L"A far colony's first report");
      Assert::AreEqual(L"First report about " + GameApp::DayClockText(first.value_or(SimTime{}), feed.startSinceMonday) + L".",
                       items.front().detail);
    }
  }
};

// The base as its station (D296, D303, C-16): the diagram kept as callouts beside it, a drag that turns it and changes
// nothing that can be tapped, and the body with its marks where there is no station to draw.
TEST_CLASS(BaseStationScreenTests)
{
public:
  /// A drag of one finger across the station by _dx, in one step, and the frame after it.
  static GameApp::BaseScreenResult Drag(BaseHarness& _harness, float _dx)
  {
    const NeuronClient::Point from = _harness.Screen().Layout().station.value_or(NeuronClient::Rect{}).Center();
    NeuronClient::InputEvent start;
    start.kind = NeuronClient::InputKind::PanStart;
    start.position = from;
    NeuronClient::InputEvent pan;
    pan.kind = NeuronClient::InputKind::Pan;
    pan.position = {from.x + _dx, from.y};
    pan.delta = {_dx, 0.0f};
    pan.total = pan.delta;
    return _harness.Frame({start, pan});
  }

  static GameApp::BaseScreenResult LetGo(BaseHarness& _harness)
  {
    NeuronClient::InputEvent end;
    end.kind = NeuronClient::InputKind::PanEnd;
    end.position = _harness.Screen().Layout().station.value_or(NeuronClient::Rect{}).Center();
    return _harness.Frame({end});
  }

  TEST_METHOD(EachSitesCalloutStandsBesideTheStationAndJoinsWhatItNames)
  {
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport);
      static_cast<void>(harness.Frame());
      const GameApp::BaseLayout& layout = harness.Screen().Layout();
      Assert::IsTrue(layout.station.has_value());
      Assert::AreEqual(std::size_t{1}, harness.Draw().MeshPasses().size(), L"The station is one mesh pass");
      const auto& eye = harness.Draw().MeshPasses().front().scene.eye;
      Assert::IsTrue(eye[0] != 0.0f || eye[1] != 0.0f || eye[2] != 0.0f, L"Station finishes have a viewpoint without a Shield");
      const NeuronClient::Rect station = layout.station.value_or(NeuronClient::Rect{});
      Assert::AreEqual(layout.siteMarks.size(), layout.siteTargets.size());
      for (std::size_t site = 0; site < layout.siteMarks.size(); ++site)
      {
        const NeuronClient::Rect& mark = layout.siteMarks[site];
        const NeuronClient::Point target = layout.siteTargets[site];
        if (viewport.width != BASE_PHONE.width)
        {
          // The leaning view (D455): a tag stands apart from the place it names, which its leader joins.
          Assert::IsFalse(mark.Contains(target), L"A tag stands off what it names");
          continue;
        }
        // Beside the station, not on it; and its hairline runs toward the station from the side it stands on.
        Assert::IsTrue(mark.right <= station.left || mark.left >= station.right, L"A mark stands beside the station");
        Assert::IsTrue(mark.right <= station.left ? target.x > mark.right : target.x < mark.left);
      }
      if (viewport.width != BASE_PHONE.width)
      {
        continue;
      }
      Assert::IsTrue(layout.walls.right <= station.left || layout.walls.left >= station.right);
      // Both sides of the station carry callouts.
      Assert::IsTrue(std::ranges::any_of(layout.siteMarks, [&](const NeuronClient::Rect& _mark) { return _mark.right <= station.left; }));
      Assert::IsTrue(std::ranges::any_of(layout.siteMarks, [&](const NeuronClient::Rect& _mark) { return _mark.left >= station.right; }));
    }
  }

  TEST_METHOD(NoTwoMarksStandOnOneAnotherAtAnySize)
  {
    // The callouts never crowd (C-16): every site's mark and the Shield's, in the developer's view and on the Outpost
    // tab, at the start and in the first week, on the phone, the tablet and the desktop. SystemScreenTests holds the same on
    // the system screen.
    const auto apart = [](std::vector<NeuronClient::Rect> _marks)
    {
      for (std::size_t i = 0; i < _marks.size(); ++i)
      {
        for (std::size_t j = i + 1; j < _marks.size(); ++j)
        {
          Assert::IsFalse(Overlaps(_marks[i], _marks[j]), L"Two marks overlap");
        }
      }
    };
    for (const bool outpostTab : {false, true})
    {
      for (const BaseFixture::Moment moment : {BaseFixture::Moment::Start, BaseFixture::Moment::WeekOne})
      {
        for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
        {
          BaseHarness harness(viewport, moment);
          harness.EditScreen().OfferSystem(outpostTab);
          static_cast<void>(harness.Frame());
          std::vector<NeuronClient::Rect> marks = harness.Screen().Layout().siteMarks;
          marks.push_back(harness.Screen().Layout().walls);
          apart(marks);
        }
      }
    }
  }

  TEST_METHOD(OnATabletAnOpenSheetTakesTheRailsPlaceAndTheStationKeepsItsSize)
  {
    // D311: on a tablet a sheet takes the Operations rail's place at the right, the station keeps the middle of the
    // screen at its size with no sheet, and the rail comes back when the sheet closes.
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    const GameApp::BaseLayout before = harness.Screen().Layout();
    Assert::IsTrue(before.station.has_value() && !before.sheet.has_value());
    Assert::IsTrue(harness.Shows(L"OPERATIONS"), L"With no sheet the rail is drawn");

    const auto clear = [](const NeuronClient::Rect& _rect, const NeuronClient::Rect& _sheet) { return _rect.right <= _sheet.left; };
    for (const std::uint32_t site : {FreeSite(harness.Fixture().Snapshot()), GameApp::WALLS})
    {
      static_cast<void>(harness.TapAt(site == GameApp::WALLS ? before.walls.Center() : before.siteMarks[site].Center()));
      Assert::IsTrue(harness.Screen().SheetSite() == site);
      const GameApp::BaseLayout& open = harness.Screen().Layout();
      Assert::IsTrue(open.sheet.has_value());
      const NeuronClient::Rect sheet = open.sheet.value_or(NeuronClient::Rect{});
      Assert::IsTrue(sheet == open.rail, L"The sheet is the rail's rect");
      Assert::IsTrue(open.station == before.station, L"The station keeps its frame");
      Assert::IsTrue(open.station.value_or(NeuronClient::Rect{}).right <= sheet.left, L"clear of the sheet");
      Assert::IsFalse(harness.Shows(L"OPERATIONS"), L"and the rail is not drawn under the sheet");
      for (std::size_t mark = 0; mark < open.siteMarks.size(); ++mark)
      {
        Assert::IsTrue(clear(open.siteMarks[mark], sheet), L"No mark under the sheet");
        Assert::IsTrue(open.siteTargets[mark].x < sheet.left, L"nor any hairline");
      }
      Assert::IsTrue(clear(open.walls, sheet));

      // Closed, the rail comes back where it was.
      static_cast<void>(harness.TapClose("site-sheet"));
      Assert::IsFalse(harness.Screen().SheetSite().has_value());
      Assert::IsTrue(harness.Screen().Layout().rail == before.rail);
      Assert::IsTrue(harness.Shows(L"OPERATIONS"));
    }

    // With the rail folded the station is framed wider; a sheet then takes the rail's open column, and the station and
    // its callouts stand as with the rail open, clear of it, and go back to the folded framing when it closes.
    harness.EditScreen().SetRailCollapsed(true);
    static_cast<void>(harness.Frame());
    const GameApp::BaseLayout folded = harness.Screen().Layout();
    Assert::IsTrue(folded.rail.Width() < before.rail.Width() * 0.3f);
    Assert::IsFalse(folded.station == before.station, L"Folded, the station has more room");
    static_cast<void>(harness.TapAt(folded.siteMarks[FreeSite(harness.Fixture().Snapshot())].Center()));
    const GameApp::BaseLayout& open = harness.Screen().Layout();
    Assert::IsTrue(open.sheet.has_value() && open.station.has_value());
    const NeuronClient::Rect sheet = open.sheet.value_or(NeuronClient::Rect{});
    Assert::IsTrue(sheet == before.rail, L"The sheet is the rail's open column");
    Assert::IsTrue(open.station == before.station, L"The station is framed as with the rail open");
    Assert::IsTrue(open.station.value_or(NeuronClient::Rect{}).right <= sheet.left, L"and no part of it is under the sheet");
    for (std::size_t mark = 0; mark < open.siteMarks.size(); ++mark)
    {
      Assert::IsTrue(clear(open.siteMarks[mark], sheet));
      Assert::IsTrue(open.siteTargets[mark].x < sheet.left);
    }
    Assert::IsTrue(clear(open.walls, sheet));
    static_cast<void>(harness.TapClose("site-sheet"));
    Assert::IsTrue(harness.Screen().RailCollapsed(), L"Closed, the rail is folded as it was");
    Assert::IsTrue(harness.Screen().Layout().station == folded.station);
    Assert::IsTrue(harness.Screen().Layout().rail == folded.rail);
  }

  TEST_METHOD(OnADesktopTheSheetStandsBesideTheStationAndTheRailStays)
  {
    // D311 is the tablet's: the desktop keeps its sheet between the stats and the rail.
    BaseHarness harness(BASE_DESKTOP);
    static_cast<void>(harness.Frame());
    const GameApp::BaseLayout before = harness.Screen().Layout();
    static_cast<void>(harness.TapAt(before.siteMarks[FreeSite(harness.Fixture().Snapshot())].Center()));
    const GameApp::BaseLayout& open = harness.Screen().Layout();
    Assert::IsTrue(open.sheet.has_value());
    Assert::IsTrue(open.sheet.value_or(NeuronClient::Rect{}).right <= open.rail.left);
    Assert::IsTrue(open.rail == before.rail);
    Assert::IsTrue(harness.Shows(L"OPERATIONS"));
  }

  TEST_METHOD(ADragTurnsTheStationAndMovesNothingThatIsTapped)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    const GameApp::BaseLayout before = harness.Screen().Layout();
    // The parts are given in the station's own space, and the pass's frame turns them (ADR-078).
    const auto frame = [&]() { return harness.Draw().MeshPasses().front().frame; };
    const NeuronClient::MeshTransform rested = frame();
    static_cast<void>(Drag(harness, 300.0f));
    Assert::IsTrue(std::abs(harness.Screen().StationTurnRadians()) > 0.1, L"The drag turns it");
    Assert::IsFalse(frame() == rested, L"The station is drawn turned");
    const GameApp::BaseLayout& turned = harness.Screen().Layout();
    for (std::size_t site = 0; site < before.siteMarks.size(); ++site)
    {
      Assert::IsTrue(turned.siteMarks[site] == before.siteMarks[site] && turned.siteLabels[site] == before.siteLabels[site]);
      Assert::AreEqual(before.siteTargets[site].x, turned.siteTargets[site].x, 0.01f);
      Assert::AreEqual(before.siteTargets[site].y, turned.siteTargets[site].y, 0.01f);
    }
    Assert::IsTrue(turned.walls == before.walls);
    // A tap on a mark still opens its sheet.
    const std::uint32_t free = FreeSite(harness.Fixture().Snapshot());
    static_cast<void>(LetGo(harness));
    static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[free].Center()));
    Assert::IsTrue(harness.Screen().SheetSite() == free);
  }

  TEST_METHOD(LetGoItEasesBackAndThenAsksForNoFrame)
  {
    BaseHarness harness(BASE_TABLET);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    const GameApp::BaseScreenResult rest = harness.Frame();
    Assert::IsFalse(rest.redrawAfterMilliseconds.has_value(), L"At rest the screen asks for nothing");
    static_cast<void>(Drag(harness, -400.0f));
    const GameApp::BaseScreenResult released = LetGo(harness);
    Assert::IsTrue(released.redrawAfterMilliseconds == GameApp::STATION_HOLD_MILLISECONDS, L"It holds its turn first");
    const double held = harness.Screen().StationTurnRadians();
    Assert::IsTrue(std::abs(held) > 0.1);
    int frames = 0;
    for (std::optional<std::int64_t> next = released.redrawAfterMilliseconds; next.has_value() && frames < 1'000; ++frames)
    {
      now += *next;
      harness.EditScreen().SetClock(now);
      next = harness.Frame().redrawAfterMilliseconds;
    }
    Assert::IsTrue(frames < 1'000, L"It comes to rest and stops asking");
    Assert::AreEqual(0.0, harness.Screen().StationTurnRadians());
  }

  TEST_METHOD(ABuiltShieldIsDrawnWithACoilALevelAndDriftsAtFifteenFramesASecond)
  {
    // C-21, D305: the Shield is its field's glow round the station and a coil a level. D306: while it is in view the
    // screen draws fifteen frames a second for its drift, and never rests; without it the screen rests as before.
    BaseHarness harness(BASE_TABLET);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    const auto count = [&](StationPart _part)
    {
      return std::ranges::count_if(harness.Draw().Meshes(), [&](const NeuronClient::MeshInstance& _instance)
                                   { return StationTable().parts[_instance.part].partId == static_cast<std::uint32_t>(_part); });
    };
    Assert::IsFalse(harness.Frame().redrawAfterMilliseconds.has_value(), L"No Shield built: at rest the screen asks for nothing");
    Assert::AreEqual(std::ptrdiff_t{0}, count(StationPart::ShieldField));

    harness.AmendBase([](GameApp::BaseSnapshot& _base) { _base.walls = 3; });
    GameApp::BaseScreenResult result = harness.Frame();
    Assert::AreEqual(std::ptrdiff_t{1}, count(StationPart::ShieldField));
    Assert::AreEqual(std::ptrdiff_t{3}, count(StationPart::ShieldCoil), L"Shield 3: three coils");
    Assert::IsTrue(harness.Screen().ShieldOnScreen());
    const NeuronClient::MeshScene scene = harness.Draw().MeshPasses().front().scene;
    Assert::AreEqual(GameApp::ShieldGlowAtRest(3), scene.glowColor[3], L"Its glow is sent to the pass");
    Assert::IsTrue(scene.glowStrike[3] < 0.0f, L"and no strike");
    for (int frame = 0; frame < 30; ++frame)
    {
      Assert::IsTrue(result.redrawAfterMilliseconds == std::int64_t{67}, L"A fifteenth of a second, frame after frame");
      now += *result.redrawAfterMilliseconds;
      harness.EditScreen().SetClock(now);
      result = harness.Frame();
    }
    Assert::AreEqual(2.01f, harness.Draw().MeshPasses().front().scene.glowField[3] - scene.glowField[3], 0.01f,
                     L"The plasma drifts by the clock");

    // Without a clock nothing drifts, and the screen rests.
    harness.EditScreen().SetClock(std::nullopt);
    Assert::IsFalse(harness.Frame().redrawAfterMilliseconds.has_value());
  }

  TEST_METHOD(AStrikeOnTheShieldIsDrawnEveryFrameForASecond)
  {
    BaseHarness harness(BASE_TABLET);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    harness.AmendBase([](GameApp::BaseSnapshot& _base) { _base.walls = 5; });
    harness.EditScreen().StrikeShield(1.3, 0.5f, now);
    GameApp::BaseScreenResult result = harness.Frame();
    Assert::IsTrue(result.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS, L"A strike is drawn at the display's pace");
    Assert::AreEqual(0.0f, harness.Draw().MeshPasses().front().scene.glowStrike[3], 1e-6f);
    int frames = 0;
    while (result.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS && frames < 1'000)
    {
      now += *result.redrawAfterMilliseconds;
      harness.EditScreen().SetClock(now);
      result = harness.Frame();
      ++frames;
    }
    Assert::IsTrue(frames > 55 && frames < 70, L"for its second");
    Assert::IsTrue(result.redrawAfterMilliseconds == std::int64_t{67}, L"then the drift's pace again");
    Assert::IsTrue(harness.Draw().MeshPasses().front().scene.glowStrike[3] < 0.0f, L"and the strike is gone");
  }

  TEST_METHOD(ADragLeavesThePinchOutToTheMap)
  {
    BaseHarness harness(BASE_TABLET);
    harness.EditScreen().OfferSystem(true);
    static_cast<void>(harness.Frame());
    static_cast<void>(Drag(harness, 200.0f));
    static_cast<void>(LetGo(harness));
    NeuronClient::InputEvent press;
    press.kind = NeuronClient::InputKind::Press;
    press.position = harness.Screen().Layout().station.value_or(NeuronClient::Rect{}).Center();
    NeuronClient::InputEvent pinch;
    pinch.kind = NeuronClient::InputKind::Pinch;
    pinch.position = press.position;
    pinch.pinchScale = 0.5f;
    const GameApp::BaseScreenResult out = harness.Frame({press, pinch});
    Assert::IsTrue(out.system.has_value() && out.system->gesture == GameApp::OutGesture::Pinch);
  }

  TEST_METHOD(ADragOnASheetDoesNotTurnTheStation)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    static_cast<void>(harness.TapAt(harness.Screen().Layout().siteMarks[0].Center()));
    const NeuronClient::Rect sheet = harness.Screen().Layout().sheet.value_or(NeuronClient::Rect{});
    NeuronClient::InputEvent start;
    start.kind = NeuronClient::InputKind::PanStart;
    start.position = sheet.Center();
    NeuronClient::InputEvent pan = start;
    pan.kind = NeuronClient::InputKind::Pan;
    pan.delta = {300.0f, 0.0f};
    static_cast<void>(harness.Frame({start, pan}));
    Assert::AreEqual(0.0, harness.Screen().StationTurnRadians());
  }

  /// The sky drawn behind the station in the last frame: each backdrop's rectangle, its tint and the basis it is laid on.
  static std::vector<std::pair<NeuronClient::ShapeInstance, NeuronClient::ViewBasis>> Skies(BaseHarness& _harness)
  {
    std::vector<std::pair<NeuronClient::ShapeInstance, NeuronClient::ViewBasis>> skies;
    for (const NeuronClient::Batch& batch : _harness.Draw().Batches())
    {
      for (std::size_t index = 0; batch.kind == NeuronClient::BatchKind::Backdrop && index < batch.count; ++index)
      {
        skies.emplace_back(_harness.Draw().Shapes()[batch.first + index], _harness.Draw().BasisAt(batch.basis));
      }
    }
    return skies;
  }

  TEST_METHOD(TheSkyBehindTheStationIsTheMapsAndADragLeavesItsStarsWhereTheyAre)
  {
    // D307: at every size the system map's sky fills the screen behind the station, on the station camera's basis and
    // about its axis, no brighter than the map's and dimmed by the lit limb and station (D193). A drag turns the station
    // and not the camera (D193), so the sky is drawn the same: every star where it was, as Hollin, the limb and the light.
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport);
      static_cast<void>(harness.Frame());
      const auto rested = Skies(harness);
      Assert::IsFalse(rested.empty(), L"The sky is drawn");
      const NeuronClient::ShapeInstance& sky = rested.front().first;
      Assert::IsTrue(sky.x0 == 0.0f && sky.y0 == 0.0f && sky.x1 == viewport.width && sky.y1 == viewport.height, L"Over the screen");
      Assert::IsTrue(sky.color[0] > 0.1f && sky.color[0] < 1.0f && sky.color[3] == 1.0f, L"Opaque, and dimmed by what is lit");
      Assert::IsTrue(rested.front().second.axisOffsetPixels != std::array<float, 2>{}, L"About the station camera's own axis");
      static_cast<void>(Drag(harness, 300.0f));
      Assert::IsTrue(std::abs(harness.Screen().StationTurnRadians()) > 0.1, L"The drag turns the station");
      const auto turned = Skies(harness);
      Assert::AreEqual(rested.size(), turned.size());
      for (std::size_t index = 0; index < rested.size(); ++index)
      {
        // The same rectangle, focal length, star cell, tint, basis and axis: every star at the same pixel.
        const NeuronClient::ShapeInstance& before = rested[index].first;
        const NeuronClient::ShapeInstance& after = turned[index].first;
        Assert::IsTrue(before.x0 == after.x0 && before.y0 == after.y0 && before.x1 == after.x1 && before.y1 == after.y1);
        Assert::IsTrue(before.radius == after.radius && before.thickness == after.thickness && before.color == after.color);
        Assert::IsTrue(rested[index].second == turned[index].second, L"The drag leaves the sky's basis and axis as they were");
      }
    }
  }

  /// How many of the last frame's solids are the part _part.
  static std::size_t Drawn(const BaseHarness& _harness, NeuronClient::StationPart _part)
  {
    return static_cast<std::size_t>(
      std::ranges::count_if(_harness.Draw().Meshes(), [&](const NeuronClient::MeshInstance& _instance)
                            { return StationTable().parts[_instance.part].partId == static_cast<std::uint32_t>(_part); }));
  }

  TEST_METHOD(ASiegeStandsItsRaidersOffAndItsFireLandsOnTheShield)
  {
    // C-17: under siege the raiders stand off beyond the station at their true scale, and do not turn with it. Their
    // fire is not drawn (D193); where it lands on a built Shield the glow is struck, once in SIEGE_STRIKE's six seconds,
    // and the screen draws every frame only while a strike is seen, at the drift's pace otherwise (D306).
    BaseHarness harness(BASE_TABLET);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    harness.AmendBase(
      [](BaseSnapshot& _base)
      {
        _base.siegeSince = _base.now;
        _base.walls = 1;
      });
    const GameApp::BaseScreenResult struck = harness.Frame();
    Assert::AreEqual(std::size_t{3}, Drawn(harness, NeuronClient::StationPart::Raider));
    for (const NeuronClient::MeshInstance& instance : harness.Draw().Meshes())
    {
      if (StationTable().parts[instance.part].partId == static_cast<std::uint32_t>(NeuronClient::StationPart::Raider))
      {
        const float away = std::hypot(instance.world[3], instance.world[11]);
        Assert::IsTrue(away > 500.0f && away < 1'200.0f, L"Standing off, hundreds of metres from the station and not kilometres");
        Assert::AreEqual(0.0f, instance.lamp, L"No light of their own");
      }
    }
    Assert::IsTrue(struck.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS, L"A strike is seen at the display's pace");

    now += 2'000;
    harness.EditScreen().SetClock(now);
    const GameApp::BaseScreenResult drifting = harness.Frame();
    Assert::IsTrue(drifting.redrawAfterMilliseconds.value_or(0) > GameApp::STATION_FRAME_MILLISECONDS,
                   L"Between strikes, the drift's pace");

    now += 4'500;
    harness.EditScreen().SetClock(now);
    Assert::IsTrue(harness.Frame().redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS, L"The next strike, six seconds on");

    // A drag turns the station and not the raiders: where the pass's frame puts each of them in the world stays.
    const auto standing = [&]()
    {
      std::vector<std::array<float, 3>> places;
      const NeuronClient::MeshTransform frame = harness.Draw().MeshPasses().front().frame;
      for (const NeuronClient::MeshInstance& instance : harness.Draw().Meshes())
      {
        if (StationTable().parts[instance.part].partId == static_cast<std::uint32_t>(NeuronClient::StationPart::Raider))
        {
          places.push_back(NeuronClient::MeshPointAt(frame, {instance.world[3], instance.world[7], instance.world[11]}));
        }
      }
      return places;
    };
    const std::vector<std::array<float, 3>> before = standing();
    static_cast<void>(Drag(harness, 300.0f));
    const std::vector<std::array<float, 3>> after = standing();
    Assert::AreEqual(before.size(), after.size());
    for (std::size_t index = 0; index < before.size(); ++index)
    {
      for (std::size_t axis = 0; axis < 3; ++axis)
      {
        Assert::AreEqual(before[index][axis], after[index][axis], 0.05f);
      }
    }
  }

  TEST_METHOD(ASiegeWithoutAShieldDrawsItsRaidersAndNoStrike)
  {
    BaseHarness harness(BASE_TABLET);
    harness.EditScreen().SetClock(1'000'000);
    harness.AmendBase([](BaseSnapshot& _base) { _base.siegeSince = _base.now; });
    const GameApp::BaseScreenResult result = harness.Frame();
    Assert::AreEqual(std::size_t{3}, Drawn(harness, NeuronClient::StationPart::Raider));
    Assert::IsFalse(result.redrawAfterMilliseconds.has_value(), L"Nothing moves: the screen rests");
    BaseHarness peace(BASE_TABLET);
    static_cast<void>(peace.Frame());
    Assert::AreEqual(std::size_t{0}, Drawn(peace, NeuronClient::StationPart::Raider));
  }

  TEST_METHOD(ABuildUnderWayIsFramedOnTheStation)
  {
    BaseHarness harness(BASE_TABLET);
    static_cast<void>(harness.Frame());
    Assert::AreEqual(std::size_t{0}, Drawn(harness, NeuronClient::StationPart::BuildFrame));
    const std::uint32_t free = FreeSite(harness.Fixture().Snapshot());
    Assert::IsTrue(harness.Fixture().Enqueue(free, ModuleKind::Shipyard));
    static_cast<void>(harness.Frame());
    Assert::AreEqual(std::size_t{1}, Drawn(harness, NeuronClient::StationPart::BuildFrame), L"The Shipyard rises in its frame");
    Assert::IsTrue(Drawn(harness, NeuronClient::StationPart::ShipyardBay) > 0);
  }

  /// The base's Outpost tab, as the game shows it, with two builds queued on free sites: the first under way, the second
  /// waiting its turn, which fills Command 1's two slots.
  static void QueueTwo(BaseHarness& _harness)
  {
    _harness.EditScreen().OfferSystem(true);
    for (const ModuleKind kind : {ModuleKind::Lab, ModuleKind::Shipyard})
    {
      Assert::IsTrue(_harness.Fixture().Enqueue(FreeSite(_harness.Fixture().Snapshot()), kind));
    }
    Assert::AreEqual(std::size_t{2}, _harness.Fixture().Snapshot().queue.size());
    static_cast<void>(_harness.Frame());
  }

  /// The colour the last frame drew the text _text in, if it drew it.
  static std::optional<NeuronClient::Color> ColorOf(const BaseHarness& _harness, std::wstring_view _text)
  {
    for (const NeuronClient::TextItem& item : _harness.Draw().Texts())
    {
      if (item.text == _text)
      {
        return item.color;
      }
    }
    return std::nullopt;
  }

  TEST_METHOD(TheFiguresUnderTheNameStandInOneRowAndOpenTheirViews)
  {
    // D459: the level, the sites, the staff and the power stand side by side under the name, clear of one another. The
    // sites and the staff open the board of modules, and the power opens the ground, each as a target of its own.
    for (const NeuronClient::Size viewport : {BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport);
      harness.EditScreen().OfferSystem(true);
      harness.AmendBase(
        [](GameApp::BaseSnapshot& _base)
        {
          _base.powerUsedTenths = 86;
          _base.powerHeldTenths = 100;
        });
      static_cast<void>(harness.Frame());
      const std::optional<NeuronClient::Rect> budgets = harness.Screen().Layout().budgets;
      const std::optional<NeuronClient::Rect> power = harness.Screen().Layout().power;
      Assert::IsTrue(budgets.has_value() && power.has_value());
      const NeuronClient::Rect board = budgets.value_or(NeuronClient::Rect{});
      const NeuronClient::Rect ground = power.value_or(NeuronClient::Rect{});
      Assert::AreEqual(board.top, ground.top, 0.5f, L"One row");
      Assert::IsFalse(Overlaps(board, ground), L"Two targets");
      float right = 0.0f;
      for (const std::wstring_view name : {L"COMMAND", L"SITES", L"STAFF", L"POWER ›"})
      {
        const auto found = std::ranges::find(harness.Draw().Texts(), name, &NeuronClient::TextItem::text);
        Assert::IsTrue(found != harness.Draw().Texts().end() && found->bounds.left >= right, L"In order, clear of the one before");
        right = found->bounds.right;
      }
      static_cast<void>(harness.TapAt(board.Center()));
      Assert::IsTrue(harness.Shows(L"Modules"), L"The sites and the staff open the board");
    }
  }

  TEST_METHOD(AFullConstructionSectionSaysSoInPlaceOfItsAction)
  {
    // D313: the queue's Construction section counts its own slots, and while they are full it says so where its action
    // stood. With a slot free, the action stands. D459: it stands at the heading's line, which names it; D465: on a phone
    // it is its plus alone.
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
    {
      const bool phone = viewport.width == BASE_PHONE.width;
      BaseHarness open(viewport);
      open.EditScreen().OfferSystem(true);
      static_cast<void>(open.Frame());
      Assert::IsTrue(open.Shows(L"Queue") == !phone, L"With a slot free, the action");
      Assert::IsFalse(open.Shows(L"Full"));
      Assert::IsTrue(open.Screen().Layout().queueConstruction.has_value(), L"The action's place");

      BaseHarness full(viewport);
      QueueTwo(full);
      Assert::IsTrue(full.Shows(L"Full"), L"Full, it says so");
      Assert::IsFalse(full.Shows(L"Queue"), L"and offers no action");
      Assert::IsFalse(full.Screen().Layout().queueConstruction.has_value());
      Assert::IsTrue(full.ShowsStarting(L"CONSTRUCTION") || full.ShowsStarting(L"BUILD"), L"The section's name");
      Assert::IsTrue(full.ShowsStarting(L"2 / 2"), L"Its count, with the phone's count of the rest after it");
    }
  }

  TEST_METHOD(AJobWaitingItsTurnIsQueuedAndEndsAndItsMarkHasNoPlace)
  {
    // D313: one word for a job waiting its turn, "queued", on its queue row and under its callout's name; a time to come
    // "ends", never "done"; and no queue-place badge on the mark.
    BaseHarness harness(BASE_DESKTOP);
    QueueTwo(harness);
    const BaseSnapshot base = harness.Fixture().Snapshot();
    const GameApp::BaseQueueEntry& waiting = base.queue[1];
    Assert::IsFalse(waiting.UnderWay());
    Assert::IsTrue(harness.Count(L"queued") >= 2, L"The row and the callout both say queued");
    Assert::IsTrue(harness.ShowsStarting(L"ends " + GameApp::ClockText(waiting.finishes, base.now, base.startSinceMonday)) ||
                   harness.ShowsStarting(L"queued · ends "));
    Assert::IsFalse(harness.ShowsStarting(L"done "), L"A time to come is never done");
    Assert::IsFalse(harness.Shows(L"Waiting"));
    Assert::IsFalse(harness.Shows(GameApp::QueuePlaceText(2)), L"No 2nd on the mark");
  }

  TEST_METHOD(ARunningTimerIsInTheTextsColorNotAmber)
  {
    // D313: a timer is in the text's colour or the accent; amber stays for what needs the player.
    BaseHarness harness(BASE_DESKTOP);
    QueueTwo(harness);
    const BaseSnapshot base = harness.Fixture().Snapshot();
    const std::optional<NeuronClient::Color> timer = ColorOf(harness, GameApp::DurationText(base.queue[0].finishes - base.now));
    Assert::IsTrue(timer.has_value(), L"The job under way shows its time left");
    Assert::IsTrue(*timer == NeuronClient::DEFAULT_THEME.text || *timer == NeuronClient::DEFAULT_THEME.accent);
    Assert::IsFalse(*timer == NeuronClient::DEFAULT_THEME.needs);
  }

  TEST_METHOD(NoTwoWordsOfTheQueuePanelOverlap)
  {
    // D313, as C-18 laid out the Ships panel: in both sections of the queue panel, the headings' names and counts and each
    // row's name, time, state and end stand apart, at the narrowest phone, the tablet and the desktop.
    const auto apart = [](const NeuronClient::Rect& _a, const NeuronClient::Rect& _b)
    {
      constexpr float SLACK = 0.01f;
      return _a.right <= _b.left + SLACK || _b.right <= _a.left + SLACK || _a.bottom <= _b.top + SLACK || _b.bottom <= _a.top + SLACK;
    };
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport);
      harness.AmendBase(
        [](BaseSnapshot& _base)
        {
          // A Lab, and its two slots full: the settler ship under way, the guard ship waiting.
          for (GameApp::BaseSite& site : _base.sites)
          {
            if (!site.kind.has_value() && _base.QueuedOn(static_cast<std::uint32_t>(&site - _base.sites.data())) == nullptr)
            {
              site.kind = ModuleKind::Lab;
              site.level = 1;
              break;
            }
          }
          GameApp::BaseResearchEntry settler;
          settler.item = CommonLogic::ResearchItem::SettlerShip;
          settler.duration = CommonLogic::SimDuration::Hours(12);
          settler.done = _base.now + CommonLogic::SimDuration::Hours(11);
          settler.finishes = *settler.done;
          GameApp::BaseResearchEntry guard = settler;
          guard.item = CommonLogic::ResearchItem::GuardShip;
          guard.done.reset();
          guard.finishes = settler.finishes + settler.duration;
          _base.research = {settler, guard};
        });
      QueueTwo(harness);
      Assert::IsTrue(harness.ShowsStarting(L"RESEARCH"), L"Both sections");
      const NeuronClient::Rect panel = harness.Screen().Layout().queue;
      std::vector<NeuronClient::TextItem> words;
      for (const NeuronClient::TextItem& item : harness.Draw().Texts())
      {
        if (!item.text.empty() && item.bounds.Center().x > panel.left && item.bounds.Center().x < panel.right &&
            item.bounds.Center().y > panel.top && item.bounds.Center().y < panel.bottom)
        {
          words.push_back(item);
        }
      }
      Assert::IsTrue(words.size() >= 8, L"The panel's words");
      for (std::size_t i = 0; i < words.size(); ++i)
      {
        for (std::size_t j = i + 1; j < words.size(); ++j)
        {
          Assert::IsTrue(apart(words[i].bounds, words[j].bounds), (words[i].text + L" overlaps " + words[j].text).c_str());
        }
      }
    }
  }

  TEST_METHOD(LightToAPlaceExplainsItselfWhenTapped)
  {
    // D313: "Light to Veil" opens a note on what light delay is, when tapped or clicked, the same on every device.
    for (const NeuronClient::Size viewport : {BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport);
      harness.EditScreen().OfferSystem(true);
      static_cast<void>(harness.Frame());
      Assert::IsFalse(harness.ShowsStarting(L"Light takes"), L"Closed at first");
      const std::optional<NeuronClient::Rect> row = harness.Screen().Layout().lightNote;
      Assert::IsTrue(row.has_value(), L"The row of the light to the nearest place");
      static_cast<void>(harness.TapAt(row.value_or(NeuronClient::Rect{}).Center()));
      Assert::IsTrue(harness.ShowsStarting(L"Light takes "), L"Its note, open");
    }
  }

  TEST_METHOD(TheShieldsHairlineEndsOnItsCoilAndATurnLeavesItThere)
  {
    // D313: a built Shield's callout ends on the rim of its coil nearest the keel, not at the keel; the coil is a ring
    // round the spire, so turning the station leaves the end where it was.
    BaseHarness bare(BASE_DESKTOP);
    bare.EditScreen().OfferSystem(true);
    static_cast<void>(bare.Frame());
    const NeuronClient::Point keel = bare.Screen().Layout().wallsTarget;

    BaseHarness shielded(BASE_DESKTOP);
    shielded.EditScreen().OfferSystem(true);
    shielded.AmendBase([](BaseSnapshot& _base) { _base.walls = 2; });
    static_cast<void>(shielded.Frame());
    const NeuronClient::Point coil = shielded.Screen().Layout().wallsTarget;
    Assert::IsTrue(std::hypot(coil.x - keel.x, coil.y - keel.y) > 5.0f, L"The line ends on the coil, not at the keel");
    const NeuronClient::Rect station = shielded.Screen().Layout().station.value_or(NeuronClient::Rect{});
    Assert::IsTrue(coil.y > station.top && coil.y < station.bottom, L"On the station's height, where a coil stands");
    Assert::IsTrue(std::abs(coil.x - station.Center().x) > 1.0f, L"On the coil's rim, off the axis");
    static_cast<void>(Drag(shielded, 300.0f));
    Assert::IsTrue(std::abs(shielded.Screen().StationTurnRadians()) > 0.1);
    Assert::AreEqual(coil.x, shielded.Screen().Layout().wallsTarget.x, 0.01f);
    Assert::AreEqual(coil.y, shielded.Screen().Layout().wallsTarget.y, 0.01f);
  }

  /// The first week with a Dock of 2 on a free site and _ships docked here, the seat docked too (C-18).
  static void DockWith(BaseHarness& _harness, std::vector<GameApp::BaseShip>& _ships)
  {
    _harness.AmendBase(
      [&_ships](BaseSnapshot& _base)
      {
        for (GameApp::BaseSite& site : _base.sites)
        {
          if (!site.kind.has_value())
          {
            site.kind = ModuleKind::Dock;
            site.level = 2;
            break;
          }
        }
        for (GameApp::BaseShip ship : _ships)
        {
          ship.place = ship.status == CommonLogic::ShipStatus::Docked ? _base.place : ship.place;
          ship.toPlace = ship.status == CommonLogic::ShipStatus::Flying && ship.toPlace.empty() ? _base.place : ship.toPlace;
          _base.ships.push_back(ship);
        }
        _base.seatDocked = true;
      });
  }

  [[nodiscard]] static GameApp::BaseShip ShipOf(std::uint32_t _ship, CommonLogic::ShipKind _kind,
                                                CommonLogic::ShipStatus _status = CommonLogic::ShipStatus::Docked)
  {
    GameApp::BaseShip ship;
    ship.ship = _ship;
    ship.kind = _kind;
    ship.status = _status;
    return ship;
  }

  TEST_METHOD(EachShipWaitsAtTheStationAsItsOwnHullAndTheSeatsAtTheLock)
  {
    // C-18, Design/Game/Station.md section 4: each docked ship is its own hull at its true scale (D302), the trader's while it
    // calls, and the seat's own at Command's lock while the seat is here. A tap on one of the base's opens its send
    // sheet, as tapping a dart did; the trader's and the seat's are not the base's to send.
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
    {
      BaseHarness harness(viewport, BaseFixture::Moment::WeekOne);
      std::vector<GameApp::BaseShip> ships = {ShipOf(7, CommonLogic::ShipKind::Survey), ShipOf(8, CommonLogic::ShipKind::Guard),
                                              ShipOf(9, CommonLogic::ShipKind::Settler), ShipOf(10, CommonLogic::ShipKind::Freighter)};
      DockWith(harness, ships);
      static_cast<void>(harness.Frame());
      for (const NeuronClient::StationPart hull :
           {NeuronClient::StationPart::SurveyShip, NeuronClient::StationPart::GuardShip, NeuronClient::StationPart::Settler,
            NeuronClient::StationPart::Freighter, NeuronClient::StationPart::SeatShip})
      {
        Assert::AreEqual(std::size_t{1}, Drawn(harness, hull));
      }
      Assert::AreEqual(std::size_t{0}, Drawn(harness, NeuronClient::StationPart::Trader), L"No trader has called");
      const std::vector<GameApp::BaseLayout::DockShip> touches = harness.Screen().Layout().dockShips;
      Assert::AreEqual(std::size_t{4}, touches.size());
      for (const GameApp::BaseLayout::DockShip& touch : touches)
      {
        const float least = static_cast<float>(NeuronClient::MINIMUM_TARGET_MILLIMETERS * PIXELS_PER_MILLIMETER) - 0.5f;
        Assert::IsTrue(touch.touch.Width() >= least && touch.touch.Height() >= least, L"A full target at the least");
      }
      // At rest a ship is a few pixels at its true scale, and a mark beside the station takes a tap over it; at the Dock
      // a ship at each arm is a target of its own. More, in line beyond them, can be smaller than a finger on a phone,
      // and the Ships panel's rows send them.
      std::vector<GameApp::BaseShip> two = {ShipOf(7, CommonLogic::ShipKind::Survey), ShipOf(8, CommonLogic::ShipKind::Guard)};
      BaseHarness docked(viewport, BaseFixture::Moment::WeekOne);
      DockWith(docked, two);
      docked.EditScreen().OpenDock(true);
      static_cast<void>(docked.Frame());
      Assert::AreEqual(std::size_t{2}, docked.Screen().Layout().dockShips.size());
      for (const GameApp::BaseLayout::DockShip& touch : docked.Screen().Layout().dockShips)
      {
        BaseHarness tapped(viewport, BaseFixture::Moment::WeekOne);
        DockWith(tapped, two);
        tapped.EditScreen().OpenDock(true);
        static_cast<void>(tapped.Frame());
        static_cast<void>(tapped.TapAt(touch.touch.Center()));
        Assert::IsTrue(tapped.Screen().Sending().value_or(GameApp::SendRequest{}).ship == touch.ship, L"Its own send sheet");
      }
    }

    // The trader's ship, for an hour after it docks (D125); the seat's ship only while the seat is here.
    BaseHarness harness(BASE_TABLET, BaseFixture::Moment::WeekOne);
    std::optional<CommonLogic::SimTime> docked;
    bool seat = false;
    harness.AmendBase(
      [&](BaseSnapshot& _base)
      {
        const auto open = std::ranges::find_if(_base.sites, [](const GameApp::BaseSite& _site) { return !_site.kind.has_value(); });
        *open = {ModuleKind::Dock, 1};
        _base.traderDocked = docked;
        _base.seatDocked = seat;
      });
    docked = harness.Fixture().Snapshot().now;
    static_cast<void>(harness.Frame());
    Assert::AreEqual(std::size_t{1}, Drawn(harness, NeuronClient::StationPart::Trader));
    Assert::AreEqual(std::size_t{0}, Drawn(harness, NeuronClient::StationPart::SeatShip), L"The seat is away");
    Assert::IsTrue(harness.Screen().Layout().dockShips.empty(), L"The trader's is not the base's to send");
    for (const NeuronClient::MeshInstance& instance : harness.Draw().Meshes())
    {
      if (StationTable().parts[instance.part].partId == static_cast<std::uint32_t>(NeuronClient::StationPart::Trader))
      {
        Assert::IsTrue((instance.flags & NeuronClient::MESH_INSTANCE_HIGHLIGHTS) != 0, L"A docked ship has the station's finish (D458)");
      }
    }
    docked = *docked - CommonLogic::SimDuration::Minutes(61);
    static_cast<void>(harness.Frame());
    Assert::AreEqual(std::size_t{0}, Drawn(harness, NeuronClient::StationPart::Trader), L"Gone an hour after it docked");
  }

  TEST_METHOD(OpeningTheShipsPanelGlidesTheCameraToTheDockAndBack)
  {
    // C-18, D302: the Ships panel's heading opens it, and the camera glides to the Dock, where the ships are larger; at
    // the display's pace while it glides, then at rest (D306). The marks give way there; closed, it glides back.
    BaseHarness harness(BASE_TABLET, BaseFixture::Moment::WeekOne);
    std::vector<GameApp::BaseShip> ships = {ShipOf(7, CommonLogic::ShipKind::Survey), ShipOf(8, CommonLogic::ShipKind::Settler)};
    DockWith(harness, ships);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    const GameApp::BaseScreenResult rest = harness.Frame();
    Assert::IsTrue(rest.redrawAfterMilliseconds != GameApp::STATION_FRAME_MILLISECONDS, L"At rest, no frame is asked for");
    const NeuronClient::Rect before = harness.Screen().Layout().dockShips.front().touch;
    Assert::IsTrue(harness.Screen().Layout().shipsHeading.has_value());

    const GameApp::BaseScreenResult tapped = harness.TapAt(harness.Screen().Layout().shipsHeading.value_or(NeuronClient::Rect{}).Center());
    Assert::IsTrue(harness.Screen().DockOpen());
    Assert::IsTrue(tapped.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS, L"It glides at the display's pace");
    now += 600;
    harness.EditScreen().SetClock(now);
    const GameApp::BaseScreenResult half = harness.Frame();
    Assert::IsTrue(harness.Screen().DockShare() > 0.0f && harness.Screen().DockShare() < 1.0f);
    Assert::IsTrue(half.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS);
    now += 700;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::AreEqual(1.0f, harness.Screen().DockShare());
    const GameApp::BaseScreenResult there = harness.Frame();
    Assert::IsTrue(there.redrawAfterMilliseconds != GameApp::STATION_FRAME_MILLISECONDS, L"There, the view rests");
    const NeuronClient::Rect after = harness.Screen().Layout().dockShips.front().touch;
    Assert::IsTrue(after.Width() * after.Height() > before.Width() * before.Height(), L"The ship is larger at the Dock");
    Assert::IsTrue(
      std::ranges::all_of(harness.Screen().Layout().siteMarks, [](const NeuronClient::Rect& _mark) { return _mark.Width() == 0.0f; }),
      L"The marks give way at the Dock");

    // A ship tapped there opens its send sheet, and the camera stays while it is open.
    static_cast<void>(harness.TapAt(after.Center()));
    Assert::IsTrue(harness.Screen().Sending().value_or(GameApp::SendRequest{}).ship == 7u);
    harness.EditScreen().OpenDock(false);
    now += 2'000;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::AreEqual(1.0f, harness.Screen().DockShare(), L"At the Dock while the ship's send sheet is open");

    // Without a clock, it is there or back at once.
    BaseHarness still(BASE_TABLET, BaseFixture::Moment::WeekOne);
    DockWith(still, ships);
    still.EditScreen().OpenDock(true);
    static_cast<void>(still.Frame());
    Assert::AreEqual(1.0f, still.Screen().DockShare());
    still.EditScreen().OpenDock(false);
    static_cast<void>(still.Frame());
    Assert::AreEqual(0.0f, still.Screen().DockShare());
  }

  TEST_METHOD(TheStarsMapIsMadeAgainByADragAndNotByTheGlideToTheDockOrAFrameAtRest)
  {
    // D321: the star's map is kept by its key, the star's direction in the station's own space and what stands in it. A
    // frame at rest and the glide to the Dock move nothing in that space, and the camera is in no key; a drag turns the
    // station under the star, so its every frame makes the map again.
    BaseHarness harness(BASE_TABLET, BaseFixture::Moment::WeekOne);
    std::vector<GameApp::BaseShip> ships = {ShipOf(7, CommonLogic::ShipKind::Survey)};
    DockWith(harness, ships);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    const auto key = [&]()
    {
      const NeuronClient::MeshPass& pass = harness.Draw().MeshPasses().front();
      const std::span<const NeuronClient::MeshInstance> instances = std::span(harness.Draw().Meshes()).subspan(pass.first, pass.count);
      return NeuronClient::MeshStarShadowKey(NeuronClient::MeshStarInStation(pass.scene.starToward, pass.frame), instances,
                                             StationTable().parts);
    };
    const std::uint64_t rest = key();
    static_cast<void>(harness.Frame());
    Assert::AreEqual(rest, key(), L"A frame at rest makes nothing");
    const NeuronClient::ClipTransform restClip = harness.Draw().MeshPasses().front().scene.clip;
    static_cast<void>(harness.TapAt(harness.Screen().Layout().shipsHeading.value_or(NeuronClient::Rect{}).Center()));
    now += 600;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().DockShare() > 0.0f && harness.Screen().DockShare() < 1.0f);
    Assert::IsFalse(harness.Draw().MeshPasses().front().scene.clip == restClip, L"The camera has moved");
    Assert::AreEqual(rest, key(), L"Halfway to the Dock: the glide moves the camera alone");
    now += 700;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::AreEqual(1.0f, harness.Screen().DockShare());
    Assert::AreEqual(rest, key(), L"At the Dock");
    std::uint64_t last = key();
    for (const float step : {120.0f, 240.0f})
    {
      static_cast<void>(Drag(harness, step));
      Assert::AreNotEqual(last, key(), L"Each frame of a drag turns the star in the station's space");
      last = key();
    }
  }

  TEST_METHOD(AShipSentBacksOffItsArmAndLeavesAndOneArrivingComesIn)
  {
    // C-18, Design/Game/Station.md section 4: a ship the report has newly flying from here backs off its arm and leaves along
    // its course over SHIP_LEAVE_SECONDS, drawn at the display's pace, before the map takes it over; a ship newly docked
    // from a flight here does the same backwards. The others keep their berths. A screen that was away replays nothing.
    BaseHarness harness(BASE_TABLET, BaseFixture::Moment::WeekOne);
    std::vector<GameApp::BaseShip> ships = {ShipOf(7, CommonLogic::ShipKind::Survey), ShipOf(8, CommonLogic::ShipKind::Guard),
                                            ShipOf(9, CommonLogic::ShipKind::Freighter, CommonLogic::ShipStatus::Flying)};
    ships[2].place = L"Veil";
    DockWith(harness, ships);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    const auto worldOf = [&](NeuronClient::StationPart _hull)
    {
      for (const NeuronClient::MeshInstance& instance : harness.Draw().Meshes())
      {
        if (StationTable().parts[instance.part].partId == static_cast<std::uint32_t>(_hull))
        {
          return std::optional<NeuronClient::MeshTransform>{instance.world};
        }
      }
      return std::optional<NeuronClient::MeshTransform>{};
    };
    const NeuronClient::MeshTransform berth = worldOf(NeuronClient::StationPart::SurveyShip).value_or(NeuronClient::MeshTransform{});
    const NeuronClient::MeshTransform guard = worldOf(NeuronClient::StationPart::GuardShip).value_or(NeuronClient::MeshTransform{});
    Assert::IsFalse(worldOf(NeuronClient::StationPart::Freighter).has_value(), L"The freighter is still on its way");
    // The camera at rest frames the ships waiting, and eases to a new frame as they come and go: it never jumps.
    NeuronClient::Rect framed = harness.Screen().Layout().station.value_or(NeuronClient::Rect{});
    const auto steady = [&]
    {
      const NeuronClient::Rect now = harness.Screen().Layout().station.value_or(NeuronClient::Rect{});
      const bool close = std::abs(now.left - framed.left) < 2.0f && std::abs(now.top - framed.top) < 2.0f &&
                         std::abs(now.right - framed.right) < 2.0f && std::abs(now.bottom - framed.bottom) < 2.0f;
      framed = now;
      return close;
    };

    // The survey ship sent, and the freighter in.
    ships[0].status = CommonLogic::ShipStatus::Flying;
    ships[0].toPlace = L"Veil";
    ships[2].status = CommonLogic::ShipStatus::Docked;
    now += 16;
    harness.EditScreen().SetClock(now);
    const GameApp::BaseScreenResult leaving = harness.Frame();
    Assert::IsTrue(leaving.redrawAfterMilliseconds == GameApp::STATION_FRAME_MILLISECONDS);
    Assert::IsTrue(worldOf(NeuronClient::StationPart::GuardShip) == guard, L"The guard ship keeps its berth");
    Assert::IsTrue(steady(), L"The frame does not jump as one leaves and one comes");
    Assert::IsTrue(worldOf(NeuronClient::StationPart::Freighter).has_value(), L"The freighter coming in");
    Assert::IsFalse(std::ranges::contains(harness.Screen().Layout().dockShips, 9u, &GameApp::BaseLayout::DockShip::ship),
                    L"Not at its berth until it is in");
    now += 2'500;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    const std::optional<NeuronClient::MeshTransform> midway = worldOf(NeuronClient::StationPart::SurveyShip);
    Assert::IsTrue(midway.has_value(), L"Leaving");
    framed = harness.Screen().Layout().station.value_or(NeuronClient::Rect{});
    const NeuronClient::MeshTransform away = midway.value_or(berth);
    Assert::IsTrue(std::hypot(away[3], away[11]) > std::hypot(berth[3], berth[11]) + 50.0f, L"Backed off and away");
    now += 2'600;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsFalse(worldOf(NeuronClient::StationPart::SurveyShip).has_value(), L"The map has it");
    Assert::IsTrue(std::ranges::contains(harness.Screen().Layout().dockShips, 9u, &GameApp::BaseLayout::DockShip::ship), L"In");
    Assert::IsTrue(steady(), L"Nor when it has gone");
    // The frame eases to the ships now waiting over the glide's time, and then the view rests.
    now += GameApp::STATION_FRAME_MILLISECONDS + 1'200;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Frame().redrawAfterMilliseconds != GameApp::STATION_FRAME_MILLISECONDS, L"Then the view rests");

    // Sent while the screen was away, an hour of the game's time: it is simply gone.
    ships[1].status = CommonLogic::ShipStatus::Flying;
    ships[1].toPlace = L"Veil";
    harness.Fixture().AdvanceTo(harness.Fixture().Now() + CommonLogic::SimDuration::Hours(1));
    now += 16;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsFalse(worldOf(NeuronClient::StationPart::GuardShip).has_value());
  }

  TEST_METHOD(AShipLeavingIsHeardOnItsThrustersThenItsDriveAndOneArrivingComesToItsBerth)
  {
    // C-40 (D329): the view lets the player hear what it draws: a ship leaving from where it is drawn, on its thrusters for
    // its back-off and on its drive beyond; one arriving on its drive and then its thrusters, ending at its berth. The ear
    // is the view's camera.
    BaseHarness harness(BASE_TABLET, BaseFixture::Moment::WeekOne);
    std::vector<GameApp::BaseShip> ships = {ShipOf(7, CommonLogic::ShipKind::Survey),
                                            ShipOf(9, CommonLogic::ShipKind::Freighter, CommonLogic::ShipStatus::Flying)};
    ships[1].place = L"Veil";
    DockWith(harness, ships);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().Hearing().moves.empty(), L"Nothing moves, nothing is heard");
    const GameApp::BaseHearing& resting = harness.Screen().Hearing();
    Assert::AreEqual(1.0, std::hypot(resting.earForward[0], resting.earForward[1], resting.earForward[2]), 1e-5);
    Assert::AreEqual(
      0.0, resting.earForward[0] * resting.earUp[0] + resting.earForward[1] * resting.earUp[1] + resting.earForward[2] * resting.earUp[2],
      1e-5, L"Up is square to forward");

    ships[0].status = CommonLogic::ShipStatus::Flying;
    ships[0].toPlace = L"Veil";
    ships[1].status = CommonLogic::ShipStatus::Docked;
    now += 16;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    const std::vector<GameApp::HeardShipMove> first = harness.Screen().Hearing().moves;
    Assert::AreEqual(std::size_t{2}, first.size());
    const auto leaving = std::ranges::find(first, false, &GameApp::HeardShipMove::arriving);
    const auto arriving = std::ranges::find(first, true, &GameApp::HeardShipMove::arriving);
    Assert::IsTrue(leaving != first.end() && arriving != first.end());
    Assert::IsFalse(leaving->drive, L"Backing off its berth on its thrusters");
    Assert::IsTrue(arriving->drive, L"Coming in on its drive");
    const auto distance = [](const std::array<double, 3>& _a, const std::array<double, 3>& _b)
    { return std::hypot(_a[0] - _b[0], _a[1] - _b[1], _a[2] - _b[2]); };
    Assert::IsTrue(distance(leaving->place, leaving->berth) < 1.0, L"Heard from its berth as it starts");
    Assert::IsTrue(distance(arriving->place, arriving->berth) > 50.0, L"Heard from far off as it comes");

    now += 2'500;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    const std::vector<GameApp::HeardShipMove> midway = harness.Screen().Hearing().moves;
    Assert::AreEqual(std::size_t{2}, midway.size());
    for (const GameApp::HeardShipMove& move : midway)
    {
      Assert::IsTrue(std::ranges::contains(first, move.key, &GameApp::HeardShipMove::key), L"The same move, frame to frame");
      Assert::IsTrue(move.drive, L"Midway, each on its drive");
    }

    // The freighter's last moment: on its thrusters, at its berth.
    now += 2'500 - 30;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    const std::vector<GameApp::HeardShipMove> last = harness.Screen().Hearing().moves;
    const auto coming = std::ranges::find(last, true, &GameApp::HeardShipMove::arriving);
    Assert::IsTrue(coming != last.end());
    Assert::IsFalse(coming->drive, L"Its thrusters bring it in");
    Assert::IsTrue(distance(coming->place, coming->berth) < 1.0);

    now += 100;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().Hearing().moves.empty(), L"The map has one, the other is in");
  }

  TEST_METHOD(AStrikeOnTheShieldIsHeardWhereItLandsWhileItsLightLasts)
  {
    BaseHarness harness(BASE_TABLET);
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    harness.AmendBase([](GameApp::BaseSnapshot& _base) { _base.walls = 5; });
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().Hearing().strike.has_value());
    harness.EditScreen().StrikeShield(1.3, 0.5f, now);
    static_cast<void>(harness.Frame());
    const std::optional<GameApp::HeardStrike> strike = harness.Screen().Hearing().strike;
    Assert::IsTrue(strike.has_value() && strike->atMilliseconds == now);
    const std::array<double, 3> place = strike.value_or(GameApp::HeardStrike{}).place;
    Assert::IsTrue(std::hypot(place[0], place[2]) > 10.0, L"On the field, out from the spire's axis");
    now += 900;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Screen().Hearing().strike.has_value(), L"While its light lasts");
    now += 200;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().Hearing().strike.has_value(), L"Not once it is gone");
  }

  TEST_METHOD(AShipsNameAndWhereItIsNeverOverlapInTheShipsPanel)
  {
    // C-18: on the Outpost tab's Ships panel the ship's name is whole and where it is stands apart from it, beside it
    // where it fits and under it on a phone or a tablet where it does not; the heading's title and count stand apart the
    // same way. At the narrowest phone, the tablet and the desktop, for the longest of the base's names and its status.
    const auto apart = [](const NeuronClient::Rect& _a, const NeuronClient::Rect& _b)
    {
      // Apart, or touching to within a hundredth of a pixel of rounding.
      constexpr float SLACK = 0.01f;
      return _a.right <= _b.left + SLACK || _b.right <= _a.left + SLACK || _a.bottom <= _b.top + SLACK || _b.bottom <= _a.top + SLACK;
    };
    for (const NeuronClient::Size viewport : {BASE_PHONE, BASE_TABLET, BASE_DESKTOP})
    {
      for (const CommonLogic::ShipKind kind :
           {CommonLogic::ShipKind::Survey, CommonLogic::ShipKind::Guard, CommonLogic::ShipKind::Settler, CommonLogic::ShipKind::Freighter})
      {
        BaseHarness harness(viewport, BaseFixture::Moment::WeekOne);
        harness.EditScreen().OfferSystem(true);
        std::vector<GameApp::BaseShip> ships = {ShipOf(7, kind)};
        DockWith(harness, ships);
        static_cast<void>(harness.Frame());
        const std::wstring name = GameApp::ShipLabel(kind);
        const auto drawn = [&](const auto& _match) -> std::optional<NeuronClient::TextItem>
        {
          for (const NeuronClient::TextItem& item : harness.Draw().Texts())
          {
            if (_match(item.text))
            {
              return item;
            }
          }
          return std::nullopt;
        };
        const std::optional<NeuronClient::TextItem> named = drawn([&](const std::wstring& _text) { return _text == name; });
        const std::optional<NeuronClient::TextItem> where =
          drawn([](const std::wstring& _text) { return _text.starts_with(L"Docked") || _text.starts_with(L"Dock"); });
        Assert::IsTrue(named.has_value(), L"The ship's name, whole");
        Assert::IsTrue(where.has_value(), L"Where it is");
        Assert::IsTrue(apart(named.value_or(NeuronClient::TextItem{}).bounds, where.value_or(NeuronClient::TextItem{}).bounds),
                       L"The name and where it is apart");
        const std::optional<NeuronClient::TextItem> title = drawn([](const std::wstring& _text) { return _text == L"SHIPS"; });
        const std::optional<NeuronClient::TextItem> count =
          drawn([](const std::wstring& _text) { return _text.find(L"DOCK") != std::wstring::npos || _text.starts_with(L"1 /"); });
        Assert::IsTrue(title.has_value() && count.has_value());
        Assert::IsTrue(apart(title.value_or(NeuronClient::TextItem{}).bounds, count.value_or(NeuronClient::TextItem{}).bounds),
                       L"The heading's title and count apart");
        if (viewport.width == BASE_PHONE.width)
        {
          // D313: on a phone the count stands whole, without its word.
          Assert::AreEqual(std::wstring(L"1 / 1"), count.value_or(NeuronClient::TextItem{}).text);
        }
      }
    }
  }

  TEST_METHOD(OnAPhoneTheMarksStandUnderTheStationAndLeaveItClear)
  {
    // D465: on the Outpost tab a phone's marks stand in rows at the foot of the view, each a full target inside the screen,
    // none on another and none on the station, whether the base is idle or busy.
    for (const BaseFixture::Moment moment : {BaseFixture::Moment::Start, BaseFixture::Moment::WeekOne})
    {
      BaseHarness harness(BASE_PHONE, moment);
      harness.EditScreen().OfferSystem(true);
      static_cast<void>(harness.Frame());
      const GameApp::BaseLayout& layout = harness.Screen().Layout();
      const NeuronClient::Rect station = layout.station.value_or(NeuronClient::Rect{});
      Assert::IsTrue(station.Height() >= static_cast<float>(12.0 * PIXELS_PER_MILLIMETER), L"The station has room of its own");
      std::vector<NeuronClient::Rect> marks = layout.siteMarks;
      marks.push_back(layout.walls);
      const float target = static_cast<float>(NeuronClient::MINIMUM_TARGET_MILLIMETERS * PIXELS_PER_MILLIMETER);
      for (std::size_t index = 0; index < marks.size(); ++index)
      {
        const NeuronClient::Rect& mark = marks[index];
        Assert::IsTrue(mark.Width() >= target - 0.5f && mark.Height() >= target - 0.5f, L"A full target");
        Assert::IsTrue(mark.left >= 0.0f && mark.right <= BASE_PHONE.width, L"Inside the screen");
        Assert::IsTrue(mark.top >= station.bottom && mark.bottom <= layout.queue.top, L"Between the station and the queue");
        for (std::size_t other = index + 1; other < marks.size(); ++other)
        {
          Assert::IsFalse(Overlaps(mark, marks[other]), L"Two marks overlap");
        }
      }
    }
  }

  TEST_METHOD(OnAPhoneAJobStandsInItsSectionsLine)
  {
    // D465: a busy queue is no taller than an idle one, and the job's line opens its site.
    BaseHarness idle(BASE_PHONE);
    idle.EditScreen().OfferSystem(true);
    static_cast<void>(idle.Frame());
    BaseHarness busy(BASE_PHONE);
    QueueTwo(busy);
    Assert::AreEqual(idle.Screen().Layout().queue.Height(), busy.Screen().Layout().queue.Height(), 0.5f, L"The panel's height");
    const std::vector<GameApp::BaseScreen::QueueRow> rows = GameApp::BaseScreen::QueueRows(busy.Fixture().Snapshot(), false);
    Assert::IsTrue(!rows.empty() && busy.Shows(rows.front().title));
    static_cast<void>(busy.Tap(rows.front().title));
    Assert::IsTrue(busy.Screen().SheetSite() == rows.front().site);
  }

  TEST_METHOD(AtRestAStationWithNoShipIsFramedAsBeforeItHadShips)
  {
    // C-18: a station with no ship docked is framed at rest as C-19 framed it, to the hundredth of a pixel: the
    // station's box and the horizon, on the developer's view at the start (Command 1, no Dock). A phone alone still has
    // that upright view (D455), and on the Outpost tab D465 frames it over the marks' rows.
    struct Framing
    {
      bool system;
      NeuronClient::Size viewport;
      NeuronClient::Rect station;
      NeuronClient::Rect body;
    };
    const std::array<Framing, 1> framings = {{
      {false, BASE_PHONE, {189.548126f, 312.000031f, 520.451904f, 740.789978f}, {-2194.965332f, 733.556885f, 2904.965332f, 5833.487305f}},
    }};
    const auto equal = [](const NeuronClient::Rect& _a, const NeuronClient::Rect& _b, float _tolerance)
    {
      return std::abs(_a.left - _b.left) < _tolerance && std::abs(_a.top - _b.top) < _tolerance &&
             std::abs(_a.right - _b.right) < _tolerance && std::abs(_a.bottom - _b.bottom) < _tolerance;
    };
    for (const Framing& framing : framings)
    {
      BaseHarness harness(framing.viewport);
      harness.EditScreen().OfferSystem(framing.system);
      static_cast<void>(harness.Frame());
      Assert::IsTrue(equal(harness.Screen().Layout().station.value_or(NeuronClient::Rect{}), framing.station, 0.01f), L"The station's box");
      // The horizon: the top of the limb's disc where it crosses the station's axis, and the disc's middle across. Its
      // radius follows the area the screen gives the body, which C-26's frame changed, and not the camera.
      const NeuronClient::Rect body = harness.Screen().Layout().body;
      Assert::AreEqual(framing.body.top, body.top, 0.05f, L"The horizon");
      Assert::AreEqual(framing.body.Center().x, body.Center().x, 0.05f, L"The limb's middle");
    }
  }

  TEST_METHOD(TheLeaningStationFillsTheRoomTheScreenLeavesItOverItsGround)
  {
    // D455: on a tablet and a desktop the station leans across the room between the stats and the rail, large in it, with
    // the ground under it, and every tag whole in that room.
    for (const bool system : {false, true})
    {
      for (const NeuronClient::Size viewport : {BASE_TABLET, BASE_DESKTOP})
      {
        BaseHarness harness(viewport);
        harness.EditScreen().OfferSystem(system);
        static_cast<void>(harness.Frame());
        const GameApp::BaseLayout& layout = harness.Screen().Layout();
        const NeuronClient::Rect station = layout.station.value_or(NeuronClient::Rect{});
        Assert::IsTrue(station.Height() > viewport.height * 0.6f || station.Width() > viewport.width * 0.35f, L"Large");
        Assert::IsTrue(layout.body.bottom > station.Center().y && layout.body.top < station.bottom, L"Over its ground");
        std::vector<NeuronClient::Rect> tags = layout.siteMarks;
        tags.push_back(layout.walls);
        for (const NeuronClient::Rect& tag : tags)
        {
          Assert::IsTrue(tag.left >= 0.0f && tag.top >= 0.0f && tag.right <= viewport.width && tag.bottom <= viewport.height, L"Whole");
          Assert::IsTrue(!layout.title.has_value() || !Overlaps(tag, *layout.title), L"Off the name and its stats");
        }
      }
    }
  }

  TEST_METHOD(AShipComingOrGoingEasesTheFrameAtRestAndNeverJumps)
  {
    // C-18: a ship docking widens the frame at rest only as much as it needs, over the glide's time and never in a step;
    // gone, the frame eases back to the station's own.
    BaseHarness harness(BASE_TABLET);
    std::vector<GameApp::BaseShip> ships;
    harness.AmendBase(
      [&ships](BaseSnapshot& _base)
      {
        for (GameApp::BaseShip ship : ships)
        {
          ship.place = _base.place;
          _base.ships.push_back(ship);
        }
      });
    std::int64_t now = 1'000'000;
    harness.EditScreen().SetClock(now);
    static_cast<void>(harness.Frame());
    const NeuronClient::Rect alone = harness.Screen().Layout().station.value_or(NeuronClient::Rect{});
    const auto box = [&] { return harness.Screen().Layout().station.value_or(NeuronClient::Rect{}); };

    // A settler built at the Shipyard, docked at Command's berth: no flight, so no arrival, and the frame eases.
    ships.push_back(ShipOf(7, CommonLogic::ShipKind::Settler));
    NeuronClient::Rect last = alone;
    for (int step = 0; step <= 14; ++step)
    {
      now += 100;
      harness.EditScreen().SetClock(now);
      static_cast<void>(harness.Frame());
      const NeuronClient::Rect seen = box();
      Assert::IsTrue(std::abs(seen.Width() - last.Width()) < 0.25f * alone.Width(), L"Never a step");
      last = seen;
    }
    const NeuronClient::Rect withShip = box();
    Assert::IsTrue(withShip.Width() > alone.Width() || withShip.Height() < alone.Height(), L"The frame has made room for it");
    Assert::IsTrue(harness.Frame().redrawAfterMilliseconds != GameApp::STATION_FRAME_MILLISECONDS, L"Then it rests");

    // Sent away: it leaves, and then the frame eases back to the station's own.
    ships[0].status = CommonLogic::ShipStatus::Flying;
    ships[0].toPlace = L"Veil";
    for (int step = 0; step <= 70; ++step)
    {
      now += 100;
      harness.EditScreen().SetClock(now);
      static_cast<void>(harness.Frame());
      const NeuronClient::Rect seen = box();
      Assert::IsTrue(std::abs(seen.Width() - last.Width()) < 0.25f * alone.Width(), L"Never a step");
      last = seen;
    }
    const NeuronClient::Rect back = box();
    Assert::IsTrue(std::abs(back.left - alone.left) < 0.01f && std::abs(back.top - alone.top) < 0.01f &&
                     std::abs(back.right - alone.right) < 0.01f && std::abs(back.bottom - alone.bottom) < 0.01f,
                   L"Back to the station's own frame");
  }

  TEST_METHOD(WithNoStationNothingOfTheBaseIsDrawn)
  {
    // D308: the station is the one base screen, and the client does not start without its table. A screen given none
    // draws no base, no mark and no pass, and the rest of the screen stands.
    BaseHarness harness(BASE_TABLET);
    harness.EditScreen().SetStation(nullptr);
    static_cast<void>(harness.Frame());
    Assert::IsFalse(harness.Screen().Layout().station.has_value());
    Assert::IsTrue(harness.Screen().Layout().siteMarks.empty());
    Assert::IsTrue(harness.Draw().MeshPasses().empty());
    Assert::IsTrue(harness.Shows(L"OPERATIONS"));
  }
};

} // namespace GameAppTests
