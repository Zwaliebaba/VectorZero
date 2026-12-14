#include "pch.h"

#include "AnswerComparison.h"
#include "Catalogue.h"
#include "Doctrine.h"
#include "Fight.h"
#include "Flight.h"
#include "Governor.h"
#include "Message.h"
#include "Order.h"
#include "PlaceView.h"
#include "Report.h"
#include "ResponseBudget.h"
#include "RulersDesk.h"
#include "Sensing.h"
#include "Settlement.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Track.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::GuardRule;
using CommonLogic::Response;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Situation;
using CommonLogic::SituationKind;
using GameLogic::RulersDesk;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 100;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

// The set of nights (the owner's answer of 5 December 2026). Each is section 14's raid on a guarded
// settlement: on Tuesday night the Vesper Guard of 3 and the court ship of 1, which carries the seat
// and docked on Tuesday at 07:00, are at Vesper Works, and a raider flies in from Ashfall at 1 g. The
// set spans when it arrives and how strong it is. The run starts on Monday at 07:00.
struct Arrival
{
  SimDuration sinceStart;
  const char* name;
};

constexpr std::array<Arrival, 3> ARRIVALS = {{
  {SimDuration::Hours(39) + SimDuration::Minutes(15), "Tuesday 22:15"},   // just after the last evening visit
  {SimDuration::Hours(42) + SimDuration::Minutes(20), "Wednesday 01:20"}, // deep in the night
  {SimDuration::Hours(47) + SimDuration::Minutes(45), "Wednesday 06:45"}, // just before the morning visit
}};

// The guard and the court ship count 4, and 5 dug in. Without the dug-in point they accept a contact
// counted at up to 6, and dug in up to 7. On this stream the sensors count every raider of the set a
// point high: 6, 7 and 9.
constexpr std::array<std::int32_t, 3> RAIDER_POINTS = {
  5, // at the guard's acceptance without its dug-in point: doctrine stands to, and the guard fights
  6, // above it: doctrine shadows, and the guard left behind refuses
  8  // above it, at double the guard's strength: the scripted night of section 14
};

constexpr std::array<GuardRule, 2> GUARD_RULES = {GuardRule::InsideTheWalls, GuardRule::Withdraw};

constexpr int DEPARTURE_CORRECTIONS = 4;

// The run goes on for a day after the raider arrives. On every night of the set the raid is over
// by then: bought off or beaten, the raider is home, and what is lost no longer moves until the
// following Tuesday's convoy (Design/Playtests/Rules1-Checks.md).
constexpr SimDuration AFTER_ARRIVAL = SimDuration::Days(1);

// The local time of day at sim time 0, and the rulers' habits, in minutes of the local day.
constexpr std::int64_t MINUTES_PER_HOUR = 60;
constexpr std::int64_t MINUTES_PER_DAY = 24 * MINUTES_PER_HOUR;
constexpr std::int64_t START_MINUTE_OF_DAY = 7 * MINUTES_PER_HOUR;
constexpr std::array<std::int64_t, 4> FOUR_VISITS_MINUTE_OF_DAY = {7 * MINUTES_PER_HOUR, 12 * MINUTES_PER_HOUR, 17 * MINUTES_PER_HOUR,
                                                                   22 * MINUTES_PER_HOUR};
constexpr std::int64_t AWAKE_FROM_MINUTE_OF_DAY = 7 * MINUTES_PER_HOUR;
constexpr std::int64_t AWAKE_UNTIL_MINUTE_OF_DAY = 23 * MINUTES_PER_HOUR;
constexpr std::int64_t CHECK_INTERVAL_MINUTES = 30;

// The run is stepped a minute at a time: the ruler who never leaves looks at every step, and the
// use that rationing saves is counted at every step.
constexpr SimDuration STEP = SimDuration::Minutes(1);

// D57: what is lost for good, in materials. A point of strength is 20, a unit of propellant 3.
constexpr std::int64_t MATERIALS_PER_POINT = 20;
constexpr std::int64_t MATERIALS_PER_PROPELLANT = 3;
constexpr std::int64_t TENTHS = 10;

// G1 (MvpPlan section 15): what is lost for good differs between the rulers by under a tenth of a
// week's output of the region struck.
constexpr std::int64_t DAYS_PER_WEEK = 7;

enum class Ruler : std::uint8_t
{
  FourVisitsADay, // at 07:00, 12:00, 17:00 and 22:00
  EveryHalfHour,  // every half hour from 07:00 to 23:00, and asleep until 07:00
  NeverLeaves     // at every step
};

constexpr std::array<Ruler, 3> RULERS = {Ruler::FourVisitsADay, Ruler::EveryHalfHour, Ruler::NeverLeaves};

// The set's measured shape (Design/Playtests/Rules1-Checks.md): for each night, the points of
// strength each ruler loses, in the order of RULERS and the same under either guard rule, and
// whether G1's criterion holds under each.
struct Shape
{
  std::array<std::int32_t, RULERS.size()> pointsLost;
  bool g1Holds;
};

constexpr std::array<std::array<Shape, RAIDER_POINTS.size()>, ARRIVALS.size()> SHAPES = {{
  {{{{2, 2, 2}, true}, {{0, 0, 0}, true}, {{0, 0, 0}, true}}}, // Tuesday 22:15
  {{{{2, 2, 2}, true}, {{0, 0, 0}, true}, {{0, 0, 0}, true}}}, // Wednesday 01:20
  {{{{2, 2, 2}, true}, {{0, 0, 0}, true}, {{0, 0, 0}, true}}}, // Wednesday 06:45
}};

/// Whether _ruler looks at the desk at _now.
[[nodiscard]] bool Looks(Ruler _ruler, SimTime _now) noexcept
{
  const std::int64_t minuteOfDay = (_now.InMilliseconds() / CommonLogic::MILLISECONDS_PER_MINUTE + START_MINUTE_OF_DAY) % MINUTES_PER_DAY;
  switch (_ruler)
  {
  case Ruler::FourVisitsADay:
    return std::ranges::find(FOUR_VISITS_MINUTE_OF_DAY, minuteOfDay) != FOUR_VISITS_MINUTE_OF_DAY.end();
  case Ruler::EveryHalfHour:
    return minuteOfDay >= AWAKE_FROM_MINUTE_OF_DAY && minuteOfDay <= AWAKE_UNTIL_MINUTE_OF_DAY && minuteOfDay % CHECK_INTERVAL_MINUTES == 0;
  case Ruler::NeverLeaves:
    return true;
  }
  return false;
}

/// Whether the seat's last report of one of its forces puts it docked at _body at _now: it was there
/// and had not left, or the flight it last heard of ends there and has arrived.
[[nodiscard]] bool ReportedAt(const CommonLogic::ForceReport& _report, BodyId _body, SimTime _now, const CommonLogic::StarSystem& _system)
{
  if (!_report.flight.has_value())
  {
    return _report.body == _body;
  }
  if (_report.flight->to != _body)
  {
    return false;
  }
  const std::optional<CommonLogic::Flight> flight =
    CommonLogic::PlanFlight(_system, _report.body, _report.flight->to, _report.flight->departure, _report.flight->profile);
  return flight.has_value() && flight->arrival <= _now;
}

/// The rulers' one fixed rule, read from the seat's view and nothing else. Unknown contact inbound
/// is answered by covering the approach where the guard, as the seat last heard of it, would accept
/// the contact as the seat's track counts it without its dug-in point, and by a shadow otherwise. A
/// settlement under assault is answered by buying them off. The other three situations are left to
/// doctrine. A governor applies the default where the answer's own condition does not hold.
[[nodiscard]] std::optional<Response> Rule(const CommonLogic::PlaceView& _view, const Situation& _situation, SimTime _now,
                                           const CommonLogic::StarSystem& _system)
{
  switch (_situation.about.kind)
  {
  case SituationKind::UnknownContactInbound:
  {
    const BodyId settlement{static_cast<std::uint16_t>(_situation.about.subject)};
    std::int32_t guardPoints = 0;
    for (const CommonLogic::ForceReading& reading : _view.OwnForces())
    {
      if (ReportedAt(reading.report, settlement, _now, _system))
      {
        guardPoints += reading.report.strengthPoints;
      }
    }
    std::int32_t contactPoints = 0;
    const CommonLogic::Track* track = _situation.contact.has_value() ? _view.Find(*_situation.contact) : nullptr;
    if (track != nullptr && track->Current().report.brightness != CommonLogic::Brightness::Coasting)
    {
      const CommonLogic::TrackReport& report = track->Current().report;
      contactPoints = std::max(1, (report.strengthLowPoints + report.strengthHighPoints) / 2);
    }
    const bool covers = guardPoints > 0 && CommonLogic::Accepts(CommonLogic::DEFAULT_ACCEPTED_ODDS, guardPoints, contactPoints);
    return covers ? Response::CoverTheApproach : Response::Shadow;
  }
  case SituationKind::SettlementUnderAssault:
    return Response::BuyThemOff;
  case SituationKind::SettlementThreatened:
  case SituationKind::ConvoyThreatened:
  case SituationKind::SupplyLow:
    return std::nullopt;
  }
  return std::nullopt;
}

/// Each open situation the seat's view shows that _answered does not hold yet is answered by the
/// rule, unless what was done already is what the rule would do, and is added to _answered.
void Look(RulersDesk& _desk, std::vector<std::pair<std::uint16_t, std::uint32_t>>& _answered)
{
  const CommonLogic::PlaceView& view = _desk.universe.View(_desk.seat);
  std::vector<CommonLogic::OrderRequest> answers;
  for (const CommonLogic::SituationReading& reading : view.Situations())
  {
    const Situation& situation = reading.report.situation;
    const std::pair<std::uint16_t, std::uint32_t> key{reading.report.region.index, situation.id};
    if (situation.ended.has_value() || std::ranges::find(_answered, key) != _answered.end())
    {
      continue;
    }
    _answered.push_back(key);
    const std::optional<Response> response = Rule(view, situation, _desk.universe.Now(), _desk.universe.System());
    if (!response.has_value() || situation.applied == response)
    {
      continue;
    }
    CommonLogic::OrderRequest answer{CommonLogic::OrderKind::Answer, reading.report.region};
    answer.response = *response;
    answer.premise = situation.about;
    answers.push_back(answer);
  }
  // Sent once the view has been read: each order the seat sends is recorded in its own view.
  for (const CommonLogic::OrderRequest& answer : answers)
  {
    if (!_desk.universe.Submit(_desk.seat, answer).has_value())
    {
      throw std::logic_error("An answer could not be sent.");
    }
  }
}

/// What the empire holds at the end of a night, as SweepTests counts it for D57. Use that rationing
/// saved is counted apart and taken off: the stores hold it only because the region went without.
struct Ledger
{
  std::int64_t strengthPoints = 0;
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
  // Tenths of a unit times percent times milliseconds, divided out once at the end.
  std::int64_t savedMaterials = 0;
  std::int64_t savedPropellant = 0;
};

[[nodiscard]] bool IsMaterials(const RulersDesk& _desk, std::uint32_t _pool) noexcept
{
  return _pool == _desk.homeMaterials || _pool == _desk.vesperMaterials || _pool == _desk.paleMaterials;
}

/// Adds to _ledger the use that rationing saves from now until _next.
void CountRationing(const RulersDesk& _desk, SimTime _next, Ledger& _ledger)
{
  const std::int64_t stepMilliseconds = (_next - _desk.universe.Now()).InMilliseconds();
  for (const GameLogic::Settlement& settlement : _desk.universe.Truth().Settlements())
  {
    const GameLogic::Governor* governor = _desk.universe.GovernorOf(settlement.region);
    if (governor == nullptr || !governor->IsRationing())
    {
      continue;
    }
    for (const GameLogic::Share& share : settlement.shares)
    {
      if (share.ratePerDayTenths < 0)
      {
        const std::int64_t saved = -share.ratePerDayTenths * (100 - CommonLogic::RATION_PERCENT) * stepMilliseconds;
        (IsMaterials(_desk, share.pool) ? _ledger.savedMaterials : _ledger.savedPropellant) += saved;
      }
    }
  }
}

void Tally(const RulersDesk& _desk, Ledger& _ledger)
{
  const GameLogic::World& world = _desk.universe.Truth();
  for (std::size_t index = 0; index < world.ForceCount(); ++index)
  {
    const GameLogic::Force& force = world.ForceAt(ForceId{static_cast<std::uint16_t>(index)});
    if (force.empire == GameLogic::PLAYER_EMPIRE)
    {
      _ledger.strengthPoints += force.strengthPoints;
    }
  }
  for (const std::uint32_t pool : {_desk.homeMaterials, _desk.vesperMaterials, _desk.paleMaterials})
  {
    _ledger.materialsTenths += _desk.universe.PoolAmountTenths(pool);
  }
  for (const std::uint32_t pool : {_desk.homePropellant, _desk.vesperPropellant, _desk.palePropellant})
  {
    _ledger.propellantTenths += _desk.universe.PoolAmountTenths(pool);
  }
}

/// What a night lost for good against _base, in tenths of a material (D57).
[[nodiscard]] std::int64_t LossTenths(const Ledger& _base, const Ledger& _run) noexcept
{
  constexpr std::int64_t SAVED_DIVISOR = 100 * CommonLogic::MILLISECONDS_PER_DAY;
  const auto held = [](std::int64_t _storeTenths, std::int64_t _saved) { return _storeTenths - _saved / SAVED_DIVISOR; };
  return MATERIALS_PER_POINT * TENTHS * (_base.strengthPoints - _run.strengthPoints) +
         (held(_base.materialsTenths, _base.savedMaterials) - held(_run.materialsTenths, _run.savedMaterials)) +
         MATERIALS_PER_PROPELLANT *
           (held(_base.propellantTenths, _base.savedPropellant) - held(_run.propellantTenths, _run.savedPropellant));
}

/// What a night ends with: what the empire holds, and whether the raider, if there was one, is home.
struct Outcome
{
  Ledger ledger;
  bool raiderHome = false;
};

/// The scenario of section 12, its convoys sailing, under _rule, until a day after _arrival. With
/// _ruler, a raider of _raiderPoints arrives at Vesper Works at _arrival and _ruler looks at the desk
/// by its habit; without, the same days pass with no raid and nobody looks, which is what every night
/// is measured against.
[[nodiscard]] Outcome Night(GuardRule _rule, SimDuration _arrival, std::optional<Ruler> _ruler, std::int32_t _raiderPoints)
{
  RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
  desk.universe.SetGuardRule(_rule);
  GameLogic::AddConvoys(desk);

  const SimTime arrival = SimTime::Start() + _arrival;
  SimTime departure = arrival;
  for (int correction = 0; correction < DEPARTURE_CORRECTIONS; ++correction)
  {
    const std::optional<CommonLogic::Flight> flight =
      CommonLogic::PlanFlight(desk.universe.System(), ASHFALL, VESPER_WORKS, departure, ONE_G);
    if (!flight.has_value())
    {
      throw std::logic_error("The raid cannot be flown.");
    }
    departure = departure + (arrival - flight->arrival);
  }

  Outcome outcome;
  std::optional<ForceId> raider;
  std::vector<std::pair<std::uint16_t, std::uint32_t>> answered;
  const SimTime end = arrival + AFTER_ARRIVAL;
  while (desk.universe.Now() < end)
  {
    const SimTime next = desk.universe.Now() + STEP;

    // The raider is placed in the step in which it lights its drives. Docked at Ashfall and dark
    // until then, it is seen by no sensor, and placing it at the start gives the same figures over
    // the set at three times the cost: every sweep of every sensor solves for it.
    if (_ruler.has_value() && !raider.has_value() && next > departure)
    {
      raider = desk.universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, _raiderPoints, ASHFALL, VESPER_WORKS, departure, ONE_G);
      if (!raider.has_value() || !desk.universe.SetHome(*raider, ASHFALL))
      {
        throw std::logic_error("The raider could not be placed.");
      }
    }
    CountRationing(desk, next, outcome.ledger);
    static_cast<void>(desk.universe.AdvanceTo(next));
    if (_ruler.has_value() && Looks(*_ruler, next))
    {
      Look(desk, answered);
    }
  }
  Tally(desk, outcome.ledger);

  if (raider.has_value())
  {
    const GameLogic::Force& force = desk.universe.Truth().ForceAt(*raider);
    outcome.raiderHome =
      force.flight.has_value() ? force.flight->to == ASHFALL && force.flight->arrival <= desk.universe.Now() : force.body == ASHFALL;
  }
  return outcome;
}

/// A tenth of a week of what the settlements of _region make, priced by D57, in tenths of a material.
[[nodiscard]] std::int64_t TenthOfAWeeksOutputTenths(const RulersDesk& _desk, CommonLogic::PlaceId _region)
{
  std::int64_t perDayTenths = 0;
  for (const GameLogic::Settlement& settlement : _desk.universe.Truth().Settlements())
  {
    for (const GameLogic::Share& share : settlement.shares)
    {
      if (settlement.region == _region && share.ratePerDayTenths > 0)
      {
        perDayTenths += share.ratePerDayTenths * (IsMaterials(_desk, share.pool) ? 1 : MATERIALS_PER_PROPELLANT);
      }
    }
  }
  return perDayTenths * DAYS_PER_WEEK / TENTHS;
}

// D56 on the scripted nights (Plan N-11; D271). The Home group's raid: a raider flies in from
// Ashfall at 1 g, 4.4 days out, to Brask, an outpost with a 24-hour clock and no guard, or to Tuve,
// developed, with a 72-hour clock. Home's reserve, the Home Squadron of 6 and the escort of 2, is
// docked at Halla, 3.5 hours from Brask and 4.5 from Tuve. Home stands on one of the two reliefs,
// and nobody looks: what is measured is the answer, not the ruler. The raid's line reads as inbound
// to Brask and to Tuve alike, so a raid on Tuve is, to relief at once, the feint D56 names.
//
// A night at Brask is run, as the set above, for a day after the raider arrives. A night at Tuve is
// run for its 72-hour clock and a day more: a day leaves its clock running, and would read a relief
// that has not yet cost Tuve anything as one that saved it.
constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId TUVE{2};

// The same three hours of the night as the set above, on the Saturday night: the raider lights its
// drives on Tuesday about 12:00.
constexpr std::array<Arrival, 3> RELIEF_ARRIVALS = {{
  {SimDuration::Hours(135) + SimDuration::Minutes(15), "Saturday 22:15"},
  {SimDuration::Hours(138) + SimDuration::Minutes(20), "Sunday 01:20"},
  {SimDuration::Hours(143) + SimDuration::Minutes(45), "Sunday 06:45"},
}};

struct ReliefTarget
{
  BodyId body;
  const char* name;
  SimDuration afterArrival; // how long its nights run after the raider arrives
};

constexpr std::array<ReliefTarget, 2> RELIEF_TARGETS = {
  {{BRASK, "Brask", AFTER_ARRIVAL}, {TUVE, "Tuve", CommonLogic::SiegeClock(CommonLogic::SettlementKind::Developed) + AFTER_ARRIVAL}}};

// The reserve counts 8, and 9 dug in. At one and a half to one it goes against a contact counted at
// up to 12. On this stream the sensors count the raider of 12 a point high, at 13.
constexpr std::array<std::int32_t, 5> RELIEF_RAIDER_POINTS = {
  3,  // the reserve wins either way, and the raider refuses it
  6,  // the reserve wins either way, and loses points doing it
  8,  // the reserve's own strength: dug in it holds the field, arriving after it does not
  10, // above it: the reserve goes, and loses
  12  // counted 13, beyond the odds: the reserve does not go
};

constexpr std::array<Response, 2> RELIEFS = {Response::RelieveWhenTheClockStarts, Response::RelieveAtOnce};

// The set's measured shape (Design/Playtests/Rules1-Checks.md), the same on every arrival: for each
// target, strength and relief, in the order of the arrays above, the points of strength lost, where
// the reserve went, and how the struck settlement ends the night. A reserve that stays goes nowhere.
struct ReliefShape
{
  std::int32_t pointsLost;
  std::optional<BodyId> reserveTo;
  bool sacked;   // its clock ran out within the night
  bool besieged; // its clock still runs at the end of the night
};

constexpr std::array<std::array<std::array<ReliefShape, RELIEFS.size()>, RELIEF_RAIDER_POINTS.size()>, RELIEF_TARGETS.size()>
  RELIEF_SHAPES = {{
    // Brask: relief at once is its guard 4.3 days before the raider comes.
    {{
      {{{0, BRASK, false, false}, {0, BRASK, false, false}}},
      {{{3, BRASK, false, false}, {3, BRASK, false, false}}},
      {{{4, BRASK, true, false}, {4, BRASK, false, false}}}, // the one night on which the two differ at Brask
      {{{6, BRASK, true, false}, {6, BRASK, true, false}}},
      {{{0, std::nullopt, true, false}, {0, std::nullopt, true, false}}},
    }},
    // Tuve: relief at once goes to Brask, which falls first, and stays there, and Tuve falls at
    // every strength. Relief when the clock starts saves it against 3 and 6, and loses it, and the
    // reserve's points, against 8 and 10.
    {{
      {{{0, TUVE, false, false}, {0, BRASK, true, false}}},
      {{{3, TUVE, false, false}, {0, BRASK, true, false}}},
      {{{4, TUVE, true, false}, {0, BRASK, true, false}}},
      {{{6, TUVE, true, false}, {0, BRASK, true, false}}},
      {{{0, std::nullopt, true, false}, {0, std::nullopt, true, false}}},
    }},
  }};

/// What a relief night ends with, and how the reserve and the seat behaved on the way.
struct ReliefOutcome
{
  Ledger ledger;
  SimTime raiderArrives;
  std::optional<SimTime> opened;              // Home's governor raised "settlement threatened" at the target
  std::optional<SimTime> siegeSince;          // the target's clock started
  std::optional<CommonLogic::Flight> reserve; // the Home Squadron's flight, once it left Halla
  std::optional<BodyId> reserveAtArrival;     // where the Home Squadron was docked a step before the raider arrived
  bool offered = false;                       // the seat was offered the three answers, both reliefs among them
  bool sacked = false;
  bool besieged = false;
};

/// Section 12's desk, its convoys sailing and Home standing on _relief, until _afterArrival after _arrival.
/// With _raiderPoints, a raider of that strength arrives at _target at _arrival; without, the same
/// days pass with no raid, which is what each night is measured against. Nobody looks.
[[nodiscard]] ReliefOutcome ReliefNight(Response _relief, SimDuration _arrival, SimDuration _afterArrival, BodyId _target,
                                        std::optional<std::int32_t> _raiderPoints)
{
  RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
  GameLogic::AddConvoys(desk);
  CommonLogic::Doctrine doctrine;
  doctrine.Stand(_relief);
  if (!desk.universe.SetDoctrine(desk.home, doctrine))
  {
    throw std::logic_error("Home's doctrine could not be set.");
  }

  ReliefOutcome outcome;
  outcome.raiderArrives = SimTime::Start() + _arrival;
  SimTime departure = outcome.raiderArrives;
  for (int correction = 0; correction < DEPARTURE_CORRECTIONS; ++correction)
  {
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(desk.universe.System(), ASHFALL, _target, departure, ONE_G);
    if (!flight.has_value())
    {
      throw std::logic_error("The raid cannot be flown.");
    }
    departure = departure + (outcome.raiderArrives - flight->arrival);
  }

  const GameLogic::Governor* governor = desk.universe.GovernorOf(desk.home);
  const std::optional<GameLogic::SettlementId> struck = desk.universe.Truth().SettlementAtBody(_target);
  if (governor == nullptr || !struck.has_value())
  {
    throw std::logic_error("The Home group is not as section 12 has it.");
  }
  std::optional<ForceId> raider;
  const SimTime end = outcome.raiderArrives + _afterArrival;
  while (desk.universe.Now() < end)
  {
    const SimTime next = desk.universe.Now() + STEP;
    if (_raiderPoints.has_value() && !raider.has_value() && next > departure)
    {
      raider = desk.universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, *_raiderPoints, ASHFALL, _target, departure, ONE_G);
      if (!raider.has_value() || !desk.universe.SetHome(*raider, ASHFALL))
      {
        throw std::logic_error("The raider could not be placed.");
      }
    }
    CountRationing(desk, next, outcome.ledger);
    static_cast<void>(desk.universe.AdvanceTo(next));

    const GameLogic::World& world = desk.universe.Truth();
    if (const std::optional<CommonLogic::Flight>& flight = world.ForceAt(desk.homeSquadron).flight;
        !outcome.reserve.has_value() && flight.has_value())
    {
      outcome.reserve = flight;
    }
    if (!outcome.reserveAtArrival.has_value() && next >= outcome.raiderArrives - STEP)
    {
      outcome.reserveAtArrival = world.DockedAt(desk.homeSquadron, next);
    }
    if (!outcome.siegeSince.has_value())
    {
      outcome.siegeSince = world.SettlementAt(*struck).siegeSince;
    }
    for (const Situation& situation : governor->Situations())
    {
      if (!outcome.opened.has_value() && situation.about.kind == SituationKind::SettlementThreatened &&
          situation.about.subject == _target.index)
      {
        outcome.opened = situation.opened;
      }
    }

    // What the seat is offered, read once, from the first report it hears of the threat.
    const CommonLogic::PlaceView& view = desk.universe.View(desk.seat);
    for (const CommonLogic::SituationReading& reading : view.Situations())
    {
      const Situation& situation = reading.report.situation;
      if (outcome.offered || reading.report.region != desk.home || situation.about.kind != SituationKind::SettlementThreatened ||
          situation.about.subject != _target.index)
      {
        continue;
      }
      const std::array<CommonLogic::AnswerComparison, CommonLogic::RESPONSES_PER_SITUATION> answers =
        CommonLogic::CompareAnswers(CommonLogic::CompareInputsFor(view, situation, HALLA, CommonLogic::DEFAULT_ACCEPTED_ODDS));
      // The default first, then relief at once, then Stay. The reserve leaves in both reliefs, and
      // only relief at once is counted dug in.
      outcome.offered = answers[0].response == Response::RelieveWhenTheClockStarts && answers[1].response == Response::RelieveAtOnce &&
                        answers[2].response == Response::Stay && !answers[0].dugIn && answers[1].dugIn &&
                        answers[0].leavingPoints == answers[1].leavingPoints && answers[1].leavingPoints > 0;
      if (!outcome.offered)
      {
        throw std::logic_error("The seat was not offered both reliefs.");
      }
    }
  }
  Tally(desk, outcome.ledger);
  const GameLogic::Settlement& settlement = desk.universe.Truth().SettlementAt(*struck);
  outcome.sacked = settlement.outputStoppedUntil.has_value();
  outcome.besieged = settlement.siegeSince.has_value();
  return outcome;
}

/// Hours from _from to _to, negative where _to comes first.
[[nodiscard]] double HoursBetween(SimTime _from, SimTime _to) noexcept
{
  return (_to - _from).InHours();
}

} // namespace

// S4.11 and G1: every night of the set, for a ruler who visits four times a day, one who checks
// every half hour and one who never leaves, under each guard rule (D54). What each loses for good is
// written to Design/Playtests/Rules1-Checks.md with how it was measured, and why any night that fails
// G1 fails; a failure is a finding for the owner, and is held as measured.
TEST_CLASS(NightTests)
{
public:
  TEST_METHOD(EachNightOfTheSetKeepsItsMeasuredShape)
  {
    const RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const std::int64_t tenthOfAWeekTenths = TenthOfAWeeksOutputTenths(desk, desk.vesper);

    for (std::size_t arrival = 0; arrival < ARRIVALS.size(); ++arrival)
    {
      // What each ruler loses on each night, under each guard rule.
      std::array<std::array<std::array<std::int64_t, RULERS.size()>, RAIDER_POINTS.size()>, GUARD_RULES.size()> losses{};
      for (std::size_t rule = 0; rule < GUARD_RULES.size(); ++rule)
      {
        const Ledger base = Night(GUARD_RULES[rule], ARRIVALS[arrival].sinceStart, std::nullopt, 0).ledger;
        for (std::size_t strength = 0; strength < RAIDER_POINTS.size(); ++strength)
        {
          const Shape& shape = SHAPES[arrival][strength];
          for (std::size_t ruler = 0; ruler < RULERS.size(); ++ruler)
          {
            const Outcome night = Night(GUARD_RULES[rule], ARRIVALS[arrival].sinceStart, RULERS[ruler], RAIDER_POINTS[strength]);
            losses[rule][strength][ruler] = LossTenths(base, night.ledger);
            Assert::IsTrue(night.raiderHome, L"The raid was not over a day after the raider arrived.");
            Assert::AreEqual(shape.pointsLost[ruler], static_cast<std::int32_t>(base.strengthPoints - night.ledger.strengthPoints),
                             L"A ruler lost other than the measured strength.");
          }

          const std::array<std::int64_t, RULERS.size()>& lost = losses[rule][strength];
          const auto [least, most] = std::ranges::minmax(lost);
          const bool holds = most - least < tenthOfAWeekTenths;
          const std::string line =
            std::format("Night of {}, a raider of {}, {}: lost for good {:.1f}, {:.1f} and {:.1f} materials; G1 {} (a tenth of a "
                        "week of Vesper's output is {:.1f})",
                        ARRIVALS[arrival].name, RAIDER_POINTS[strength],
                        GUARD_RULES[rule] == GuardRule::InsideTheWalls ? "inside the walls" : "withdraw",
                        static_cast<double>(lost[0]) / TENTHS, static_cast<double>(lost[1]) / TENTHS, static_cast<double>(lost[2]) / TENTHS,
                        holds ? "holds" : "fails", static_cast<double>(tenthOfAWeekTenths) / TENTHS);
          Logger::WriteMessage(line.c_str());

          // G1: the rulers differ by under a tenth of a week's output, or do not, as measured.
          Assert::AreEqual(shape.g1Holds, holds, L"G1's verdict on a night is not the measured one.");
        }
      }

      // D54: on no night of the set does the guard rule change what any ruler loses within the day.
      for (std::size_t strength = 0; strength < RAIDER_POINTS.size(); ++strength)
      {
        Assert::IsTrue(losses[0][strength] == losses[1][strength], L"The guard rule changed what a ruler lost.");
      }
    }
  }

  // D56 and N-11: both reliefs, on every night of the relief set, with nobody looking. Relief when
  // the clock starts leaves on the clock and arrives after the raider; relief at once leaves on the
  // sighting and is the settlement's guard before the raider comes, unless the settlement that falls
  // first draws it off. What each night costs, and how the struck settlement ends the night, is
  // written to Design/Playtests/Rules1-Checks.md; the figures are held as measured.
  // Split by arrival, so that each night of the set is a test of its own and a CI shard of its own.
  static_assert(RELIEF_ARRIVALS.size() == 3, "Each arrival of RELIEF_ARRIVALS needs a test method of its own below.");
  TEST_METHOD(EachReliefNightKeepsItsMeasuredShapeOnSaturdayAt2215)
  {
    ReliefNightsKeepTheirShape(RELIEF_ARRIVALS[0]);
  }

  TEST_METHOD(EachReliefNightKeepsItsMeasuredShapeOnSundayAt0120)
  {
    ReliefNightsKeepTheirShape(RELIEF_ARRIVALS[1]);
  }

  TEST_METHOD(EachReliefNightKeepsItsMeasuredShapeOnSundayAt0645)
  {
    ReliefNightsKeepTheirShape(RELIEF_ARRIVALS[2]);
  }

private:
  /// The relief set's nights of _arrival.
  static void ReliefNightsKeepTheirShape(const Arrival& _arrival)
  {
    for (std::size_t relief = 0; relief < RELIEFS.size(); ++relief)
    {
      for (std::size_t target = 0; target < RELIEF_TARGETS.size(); ++target)
      {
        const ReliefTarget& struck = RELIEF_TARGETS[target];
        const Ledger base = ReliefNight(RELIEFS[relief], _arrival.sinceStart, struck.afterArrival, struck.body, std::nullopt).ledger;
        for (std::size_t strength = 0; strength < RELIEF_RAIDER_POINTS.size(); ++strength)
        {
          const ReliefShape& shape = RELIEF_SHAPES[target][strength][relief];
          const ReliefOutcome night =
            ReliefNight(RELIEFS[relief], _arrival.sinceStart, struck.afterArrival, struck.body, RELIEF_RAIDER_POINTS[strength]);
          const std::int64_t lost = LossTenths(base, night.ledger);

          Assert::IsTrue(night.offered, L"The seat was not offered both reliefs.");
          Assert::IsTrue(night.opened.has_value(), L"Home's governor did not raise the threat.");
          Assert::AreEqual(shape.pointsLost, static_cast<std::int32_t>(base.strengthPoints - night.ledger.strengthPoints),
                           L"A relief lost other than the measured strength.");
          Assert::AreEqual(shape.sacked, night.sacked, L"The struck settlement did not end the day as measured.");
          Assert::AreEqual(shape.besieged, night.besieged, L"The struck settlement did not end the day as measured.");
          Assert::IsTrue(shape.reserveTo == (night.reserve.has_value() ? std::optional<BodyId>{night.reserve->to} : std::nullopt),
                         L"The reserve did not go where it was measured going.");

          std::string went = "the reserve stays at Halla";
          if (night.reserve.has_value())
          {
            const CommonLogic::Flight& flight = *night.reserve;
            if (RELIEFS[relief] == Response::RelieveWhenTheClockStarts)
            {
              // It leaves on the clock, once the word has reached Halla, and arrives after the raider.
              Assert::IsTrue(night.reserveAtArrival == HALLA, L"Relief when the clock starts left before the clock.");
              Assert::IsTrue(night.siegeSince.has_value() && flight.departure >= *night.siegeSince &&
                               flight.departure - *night.siegeSince < SimDuration::Minutes(1),
                             L"Relief when the clock starts did not leave on the clock.");
              Assert::IsTrue(flight.arrival > night.raiderArrives, L"Relief when the clock starts arrived first.");
            }
            else
            {
              // It leaves on the sighting, days before the raider comes, and is docked where it went
              // a step before the raider arrives.
              Assert::IsTrue(night.opened.has_value() && flight.departure >= *night.opened &&
                               flight.departure - *night.opened < SimDuration::Minutes(1),
                             L"Relief at once did not leave on the sighting.");
              Assert::IsTrue(flight.arrival < night.raiderArrives && night.reserveAtArrival == flight.to,
                             L"Relief at once was not there first.");
            }
            const double leaves = HoursBetween(flight.departure, night.raiderArrives);
            const double arrives = HoursBetween(night.raiderArrives, flight.arrival);
            went = std::format("the reserve leaves {:.2f} h {} the raider arrives, for {}, and arrives {:.2f} h {} it", std::abs(leaves),
                               leaves > 0.0 ? "before" : "after", flight.to == BRASK ? "Brask" : "Tuve", std::abs(arrives),
                               arrives < 0.0 ? "before" : "after");
          }
          const std::string line =
            std::format("Relief night of {}, a raider of {} at {}, {}: {}; {} {}; lost for good {:.1f} materials, {} points", _arrival.name,
                        RELIEF_RAIDER_POINTS[strength], RELIEF_TARGETS[target].name,
                        RELIEFS[relief] == Response::RelieveAtOnce ? "relieve at once" : "relieve when the clock starts", went,
                        RELIEF_TARGETS[target].name, night.sacked ? "falls" : (night.besieged ? "is still besieged" : "holds"),
                        static_cast<double>(lost) / TENTHS, shape.pointsLost);
          Logger::WriteMessage(line.c_str());
        }
      }
    }
  }
};

} // namespace GameLogicTests
