#include "pch.h"

#include "Arden.h"
#include "Catalogue.h"
#include "Convoy.h"
#include "Desk.h"
#include "Flight.h"
#include "Governor.h"
#include "HostedRun.h"
#include "Ledger.h"
#include "Message.h"
#include "Order.h"
#include "PlaceView.h"
#include "Report.h"
#include "ResponseBudget.h"
#include "RulersDesk.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::PlaceId;
using CommonLogic::Response;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Situation;
using CommonLogic::SituationKind;
using CommonLogic::SituationSubject;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 100;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};
constexpr BodyId PALE_HARBOR{6};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

/// A raider of _points that leaves Ashfall, its home, at _departure for _to, from _from.
ForceId Raider(GameLogic::Universe& _universe, std::int32_t _points, BodyId _from, BodyId _to, SimTime _departure)
{
  const std::optional<ForceId> raider = _universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, _points, _from, _to, _departure, ONE_G);
  if (!raider.has_value() || !_universe.SetHome(*raider, ASHFALL))
  {
    throw std::logic_error("A raider could not be placed.");
  }
  return *raider;
}

/// The situation the governor of _region holds about _about for _contact, open or not.
[[nodiscard]] const Situation* Raised(const GameLogic::Universe& _universe, PlaceId _region, const SituationSubject& _about,
                                      std::optional<ForceId> _contact = std::nullopt)
{
  const GameLogic::Governor* governor = _universe.GovernorOf(_region);
  if (governor == nullptr)
  {
    throw std::logic_error("The region has no governor.");
  }
  for (const Situation& situation : governor->Situations())
  {
    if (situation.about == _about && (!_contact.has_value() || situation.contact == _contact))
    {
      return &situation;
    }
  }
  return nullptr;
}

/// What the seat has heard of the same situation, or nothing.
[[nodiscard]] const CommonLogic::SituationReading* Heard(const CommonLogic::PlaceView& _view, PlaceId _region, const Situation& _situation)
{
  for (const CommonLogic::SituationReading& reading : _view.Situations())
  {
    if (reading.report.region == _region && reading.report.situation.id == _situation.id)
    {
      return &reading;
    }
  }
  return nullptr;
}

/// Where the seat of _desk is now, as it knows itself: aboard the court ship.
[[nodiscard]] CommonLogic::SeatLocation SeatNow(const GameLogic::RulersDesk& _desk)
{
  const GameLogic::World& world = _desk.universe.Truth();
  const GameLogic::Place& seat = world.PlaceAt(world.SeatPlace(_desk.seat));
  if (!seat.aboard.has_value())
  {
    return {seat.body, std::nullopt};
  }
  const GameLogic::Force& ship = world.ForceAt(*seat.aboard);
  return {ship.body, ship.flight};
}

/// The desk of _desk's seat now, its regions in the order of section 12.
[[nodiscard]] CommonLogic::Desk ReadDesk(const GameLogic::RulersDesk& _desk)
{
  const std::array<CommonLogic::DeskRegion, 3> regions = {CommonLogic::DeskRegion{_desk.home, HALLA},
                                                          CommonLogic::DeskRegion{_desk.vesper, VESPER_WORKS},
                                                          CommonLogic::DeskRegion{_desk.pale, PALE_HARBOR}};
  CommonLogic::DeskInputs inputs;
  inputs.now = _desk.universe.Now();
  inputs.seat = SeatNow(_desk);
  inputs.delayScaleHundredths = _desk.universe.DelayScaleHundredths();
  inputs.regions = regions;
  return CommonLogic::ReadDesk(_desk.universe.View(_desk.seat), _desk.universe.System(), inputs);
}

/// The decision the desk lists for _situation of _region, or nothing.
[[nodiscard]] std::optional<CommonLogic::DecisionLine> DecisionFor(const CommonLogic::Desk& _desk, PlaceId _region,
                                                                   const Situation& _situation)
{
  for (const CommonLogic::DeskEntry& entry : _desk.entries)
  {
    if (const auto* line = std::get_if<CommonLogic::DecisionLine>(&entry);
        line != nullptr && line->region == _region && line->situation == _situation.id)
    {
      return *line;
    }
  }
  return std::nullopt;
}

/// How the desk files _situation of _region under its region, or nothing when it is a decision.
[[nodiscard]] std::optional<CommonLogic::RegionReportKind> FiledAs(const CommonLogic::Desk& _desk, const CommonLogic::PlaceView& _view,
                                                                   PlaceId _region, const Situation& _situation)
{
  for (const CommonLogic::DeskEntry& entry : _desk.entries)
  {
    const auto* line = std::get_if<CommonLogic::RegionLine>(&entry);
    if (line == nullptr || line->region != _region)
    {
      continue;
    }
    for (const CommonLogic::RegionReport& report : line->reports)
    {
      if (report.kind != CommonLogic::RegionReportKind::LastTransmission &&
          _view.Situations()[report.reading].report.situation.id == _situation.id)
      {
        return report.kind;
      }
    }
  }
  return std::nullopt;
}

/// Advances a minute at a time until the seat has heard _about for _contact from _region, and
/// returns the governor's own record of it as it stands then.
Situation UntilHeard(GameLogic::RulersDesk& _desk, PlaceId _region, const SituationSubject& _about, std::optional<ForceId> _contact,
                     SimTime _limit)
{
  for (SimTime at = _desk.universe.Now(); at <= _limit; at = at + SimDuration::Minutes(1))
  {
    static_cast<void>(_desk.universe.AdvanceTo(at));
    const Situation* situation = Raised(_desk.universe, _region, _about, _contact);
    if (situation != nullptr && Heard(_desk.universe.View(_desk.seat), _region, *situation) != nullptr)
    {
      return *situation;
    }
  }
  throw std::logic_error("The seat did not hear of the situation in time.");
}

} // namespace

// The governor's act-by reaches the seat when a situation opens and whenever it moves, and the desk
// and the ledger read it (the owner's decisions of 5 December 2026; MvpPlan 3.5, 3.11).
TEST_CLASS(ActByTests)
{
public:
  // A raider lights its drives at Ashfall for Vesper Works, three hours out at 1 g. Act-by falls
  // eleven minutes later, two hours before the soonest it could arrive at 1 g from rest. The seat,
  // aboard the court ship a light-minute or two out, hears the situation with that act-by: an order
  // sent now still lands before it, but a window of minutes is shorter than a waking gap, so it is
  // doctrine's, and the ledger says when doctrine answers, as a moment and not a "from".
  TEST_METHOD(TheOpeningReportCarriesTheActBy)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const SimTime departure = SimTime::Start() + SimDuration::Hours(1);
    static_cast<void>(desk.universe.AdvanceTo(departure));
    const ForceId raider = Raider(desk.universe, 3, ASHFALL, VESPER_WORKS, departure);
    const SituationSubject about{SituationKind::UnknownContactInbound, VESPER_WORKS.index};
    const Situation situation = UntilHeard(desk, desk.vesper, about, raider, departure + SimDuration::Hours(1));
    Assert::IsTrue(situation.actBy.has_value() && !situation.applied.has_value());
    const SimTime actBy = situation.actBy.value_or(SimTime{});

    const CommonLogic::PlaceView& view = desk.universe.View(desk.seat);
    const CommonLogic::SituationReading* reading = Heard(view, desk.vesper, situation);
    Assert::IsTrue(reading != nullptr && reading->report.situation.actBy == actBy);
    Assert::IsTrue(actBy > desk.universe.Now());
    Assert::IsTrue(actBy - situation.opened < SimDuration::Hours(CommonLogic::SHORT_WINDOW_HOURS));

    const CommonLogic::Desk read = ReadDesk(desk);
    Assert::IsFalse(DecisionFor(read, desk.vesper, situation).has_value());
    Assert::IsTrue(FiledAs(read, view, desk.vesper, situation) == CommonLogic::RegionReportKind::ShortWindow);

    const CommonLogic::SeatLink link{SeatNow(desk), VESPER_WORKS, desk.universe.DelayScaleHundredths()};
    const CommonLogic::LedgerInputs inputs{desk.universe.Now(), link, CommonLogic::SettlementKind::Developed};
    const CommonLogic::Ledger ledger = CommonLogic::ReadLedger(view, *reading, desk.universe.System(), inputs);
    std::optional<std::size_t> answered;
    for (std::size_t index = 0; index < ledger.rows.size(); ++index)
    {
      if (ledger.rows[index].event == CommonLogic::LedgerEvent::Answered)
      {
        answered = index;
      }
    }
    Assert::IsTrue(answered.has_value());
    const CommonLogic::LedgerRow& row = ledger.rows[answered.value_or(0)];
    Assert::IsTrue(row.there == actBy && !row.earliest && row.mark == CommonLogic::LedgerMark::Ahead);
    Assert::IsTrue(row.here == link.Heard(desk.universe.System(), VESPER_WORKS, actBy));

    // Still in reach: an order sent now lands before doctrine answers, by the margin the ledger gives.
    Assert::IsTrue(ledger.order.lands < actBy);
    Assert::IsTrue(ledger.reaches == answered);
    Assert::IsTrue(ledger.Margin() == actBy - ledger.order.lands);

    // One report opens it, act-by and all: run again to the moment it opens, and one report of it is
    // on its way to the seat, not one without its act-by and another with it.
    GameLogic::RulersDesk again = GameLogic::MakeRulersDesk(SEED, STREAM);
    static_cast<void>(again.universe.AdvanceTo(departure));
    static_cast<void>(Raider(again.universe, 3, ASHFALL, VESPER_WORKS, departure));
    static_cast<void>(again.universe.AdvanceTo(situation.opened));
    std::size_t onTheirWay = 0;
    for (const CommonLogic::Message& message : again.universe.Truth().Messages())
    {
      const auto* report = std::get_if<CommonLogic::SituationReport>(&message.payload);
      if (report != nullptr && report->region == again.vesper && report->situation.id == situation.id)
      {
        Assert::IsTrue(report->situation.actBy == actBy);
        ++onTheirWay;
      }
    }
    Assert::AreEqual<std::size_t>(1, onTheirWay);
  }

  // Vesper Works is besieged by a raider the guard refuses; a second raider sets out for it from
  // Halla, days away. The siege is not the second raider's arrival, and its window is the governor's:
  // days long, so the desk offers it as a decision, by the act-by the governor gave it, and the order
  // must leave by the moment that act-by gives.
  TEST_METHOD(AWindowIsReadFromTheGovernorsActBy)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    static_cast<void>(Raider(universe, 8, ASHFALL, VESPER_WORKS, SimTime::Start()));
    const SimTime besieged = SimTime::Start() + SimDuration::Hours(6);
    static_cast<void>(universe.AdvanceTo(besieged));
    const CommonLogic::SettlementReading* works = universe.View(desk.seat).FindSettlement(VESPER_WORKS);
    Assert::IsTrue(works != nullptr && works->report.siegeSince.has_value());

    const ForceId second = Raider(universe, 3, HALLA, VESPER_WORKS, besieged);
    const SituationSubject about{SituationKind::UnknownContactInbound, VESPER_WORKS.index};
    const Situation situation = UntilHeard(desk, desk.vesper, about, second, besieged + SimDuration::Days(1));
    const std::optional<SimTime> actBy = situation.actBy;
    Assert::IsTrue(actBy.has_value() && *actBy - situation.opened >= SimDuration::Hours(CommonLogic::SHORT_WINDOW_HOURS));

    const CommonLogic::Desk read = ReadDesk(desk);
    const std::optional<CommonLogic::DecisionLine> decision = DecisionFor(read, desk.vesper, situation);
    Assert::IsTrue(decision.has_value());
    const CommonLogic::DecisionLine line = decision.value_or(CommonLogic::DecisionLine{});
    Assert::IsTrue(line.actBy == actBy && !line.actByEstimated);
    const CommonLogic::SeatLink link{SeatNow(desk), VESPER_WORKS, universe.DelayScaleHundredths()};
    Assert::IsTrue(line.leaveBy == link.LeaveBy(universe.System(), actBy.value_or(SimTime{})));
    Assert::IsTrue(read.nothingNeedsYouBefore.has_value() && *read.nothingNeedsYouBefore <= line.leaveBy);
  }

  // The owner's case: the hosted fortnight at Mon 07:02:30, the seat aboard the court ship two
  // light-minutes from Vesper Works. Raiders seen there at 06:59 can arrive from 11:50, and Vesper's
  // governor acts at 09:50. The seat holds that act-by, so the ledger has doctrine answer at 09:50
  // there and 09:51 here, a moment and not a "from", and an order sent now lands 2 h 45 min before
  // it. A window of under three hours is still doctrine's, and the desk files it so.
  TEST_METHOD(TheOwnersMomentReadsTheGovernorsActBy)
  {
    GameLogic::HostedRun run;
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden(); // the client's Arden (ADR-014)
    const SimTime now = SimTime::Start() + SimDuration::Seconds(150);
    run.CatchUp(now);
    const CommonLogic::PlaceView& view = run.View();
    const CommonLogic::BriefRegion& vesper = run.Brief().regions[1];
    const CommonLogic::SituationReading* reading = nullptr;
    for (const CommonLogic::SituationReading& held : view.Situations())
    {
      if (reading == nullptr && held.report.region == vesper.region &&
          held.report.situation.about == SituationSubject{SituationKind::UnknownContactInbound, VESPER_WORKS.index})
      {
        reading = &held;
      }
    }
    Assert::IsTrue(reading != nullptr && reading->report.situation.actBy.has_value());
    const auto clock = [](SimTime _time) { return CommonLogic::FormatClock(_time, SimDuration::Hours(7)); };
    Assert::AreEqual(std::string("Mon 09:50"), clock(reading->report.situation.actBy.value_or(SimTime{})));

    const CommonLogic::SeatLink link{run.SeatNow(), vesper.governor, run.DelayScaleHundredths()};
    const CommonLogic::LedgerInputs inputs{now, link, CommonLogic::SettlementKind::Developed};
    const CommonLogic::Ledger ledger = CommonLogic::ReadLedger(view, *reading, arden, inputs);
    Assert::IsTrue(ledger.reaches.has_value());
    const CommonLogic::LedgerRow& answered = ledger.rows[ledger.reaches.value_or(0)];
    Assert::IsTrue(answered.event == CommonLogic::LedgerEvent::Answered && !answered.earliest);
    Assert::AreEqual(std::string("Mon 09:50"), clock(answered.there.value_or(SimTime{})));
    Assert::AreEqual(std::string("Mon 09:51"), clock(answered.here));
    Assert::AreEqual(std::string("2 h 45 min"), CommonLogic::FormatDuration(ledger.Margin().value_or(SimDuration{})));

    std::vector<CommonLogic::DeskRegion> regions;
    for (const CommonLogic::BriefRegion& region : run.Brief().regions)
    {
      regions.push_back({region.region, region.governor});
    }
    CommonLogic::DeskInputs deskInputs;
    deskInputs.now = now;
    deskInputs.seat = run.SeatNow();
    deskInputs.delayScaleHundredths = run.DelayScaleHundredths();
    deskInputs.regions = regions;
    const CommonLogic::Desk desk = CommonLogic::ReadDesk(view, arden, deskInputs);
    Assert::IsTrue(FiledAs(desk, view, vesper.region, reading->report.situation) == CommonLogic::RegionReportKind::ShortWindow);
  }

  // A raider bound for Halla threatens Vesper's Tuesday convoy, and act-by is two hours before the
  // convoy enters the approach. The seat makes Turn back Home's standing answer; when that lands,
  // act-by moves to before the convoy's midpoint, and the move reaches the seat before anything has
  // been applied.
  TEST_METHOD(AMovedActByReachesTheSeat)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddConvoys(desk);
    GameLogic::Universe& universe = desk.universe;
    static_cast<void>(Raider(universe, 3, ASHFALL, HALLA, SimTime::Start() + SimDuration::Days(1)));
    const std::uint32_t weekly = 2;
    const SituationSubject about{SituationKind::ConvoyThreatened, weekly};
    const SimTime tuesday = SimTime::Start() + SimDuration::Days(1);
    const Situation situation = UntilHeard(desk, desk.home, about, std::nullopt, tuesday + SimDuration::Hours(3));
    const std::optional<SimTime> before = situation.actBy;
    const SimTime entersApproach = universe.Convoys()[weekly].EntersApproach();
    const SimTime midpoint = universe.Convoys()[weekly].Midpoint();
    Assert::IsTrue(before == entersApproach - SimDuration::Hours(CommonLogic::CONVOY_ACT_BY_HOURS));
    const CommonLogic::SituationReading* reading = Heard(universe.View(desk.seat), desk.home, situation);
    Assert::IsTrue(reading != nullptr && reading->report.situation.actBy == before);

    CommonLogic::OrderRequest change{CommonLogic::OrderKind::SetStandingAnswer, desk.home};
    change.response = Response::TurnBack;
    const std::optional<CommonLogic::OrderMoments> moments = universe.Draft(desk.seat, change);
    Assert::IsTrue(moments.has_value() && universe.Submit(desk.seat, change).has_value());
    const SimTime acknowledged = moments.has_value() ? moments->acknowledged : SimTime{};
    static_cast<void>(universe.AdvanceTo(acknowledged + SimDuration::Minutes(1)));

    const Situation* moved = Raised(universe, desk.home, about);
    Assert::IsTrue(moved != nullptr && !moved->applied.has_value());
    const std::optional<SimTime> after = moved != nullptr ? moved->actBy : std::nullopt;
    Assert::IsTrue(after.has_value() && after < before && *after > universe.Now() && *after < midpoint);
    reading = Heard(universe.View(desk.seat), desk.home, situation);
    Assert::IsTrue(reading != nullptr && reading->report.situation.actBy == after && !reading->report.situation.applied.has_value());
  }
};

} // namespace GameLogicTests
