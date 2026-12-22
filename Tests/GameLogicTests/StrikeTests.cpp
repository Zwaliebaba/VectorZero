#include "pch.h"

#include "Fight.h"
#include "FirstWeek.h"
#include "Flight.h"
#include "Ids.h"
#include "Module.h"
#include "Operation.h"
#include "OperationPlan.h"
#include "Order.h"
#include "Outpost.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Pool.h"
#include "RaidPlan.h"
#include "ResearchTree.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "StrikePlan.h"
#include "Tuning.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::AcceptedOdds;
using CommonLogic::Aim;
using CommonLogic::BodyId;
using CommonLogic::EndCondition;
using CommonLogic::ForceId;
using CommonLogic::OperationMoment;
using CommonLogic::OrderRecord;
using CommonLogic::OrderRequest;
using CommonLogic::SendRefusal;
using CommonLogic::ShipErrand;
using CommonLogic::ShipKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::OperationPhase;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261222;
constexpr std::uint64_t STREAM = 3;

// What the base's region holds unless a test says otherwise, in units.
constexpr std::int64_t MATERIALS = 400;
constexpr std::int64_t PROPELLANT = 400;

[[nodiscard]] BodyId Body(const GameLogic::Universe& _universe, std::string_view _name)
{
  const std::optional<BodyId> body = _universe.System().FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Valen has no such body.");
  }
  return *body;
}

/// How a game is made: the raiders' guard and the guard ships built. The ships are the home's on
/// Cradle, or those of a second base on Marrow, in a region of its own, as a colony's are.
struct Setup
{
  std::int32_t guardPoints = CommonLogic::FIRST_WEEK_RAIDER_BASE_GUARD_POINTS;
  std::size_t ships = 3;
  bool onMarrow = false;
};

/// The first week's Valen with a home on Cradle, the seat there, the raiders hostile at their base
/// with its guard and none of the scripted raids, and guard ships built and docked at their base.
struct Game
{
  GameLogic::Universe universe{CommonLogic::SystemKind::Valen, SEED, STREAM};
  CommonLogic::SeatId seat;
  CommonLogic::PlaceId region; // the ships' base's
  std::uint32_t outpost = 0;   // the ships' base
  BodyId base;                 // where it stands
  std::uint32_t propellant = 0;
  GameLogic::RaiderForces raiders;
  std::vector<std::uint32_t> ships; // ascending

  [[nodiscard]] const GameLogic::World& Truth() const
  {
    return universe.Truth();
  }
  [[nodiscard]] ForceId ForceOf(std::uint32_t _ship) const
  {
    const std::optional<ForceId> force = universe.Ships()[_ship].force;
    if (!force.has_value())
    {
      throw std::logic_error("The ship is no guard ship.");
    }
    return *force;
  }
  [[nodiscard]] std::int32_t StrengthOf(const std::vector<std::uint32_t>& _ships) const
  {
    std::int32_t points = 0;
    for (const std::uint32_t ship : _ships)
    {
      points += Truth().ForceAt(ForceOf(ship)).strengthPoints;
    }
    return points;
  }
  [[nodiscard]] std::int32_t GuardLeft() const
  {
    return Truth().ForceAt(raiders.guard).strengthPoints;
  }
  /// Carries out what is due now: an order sent from the seat's own body lands as it is sent, and
  /// what its base then reports reaches the seat.
  void Settle()
  {
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(1)));
  }
};

/// A region on _body with its two stores, a settlement and an outpost with a Shipyard and berths for
/// eight ships.
struct Port
{
  CommonLogic::PlaceId region;
  std::uint32_t outpost = 0;
  std::uint32_t materials = 0;
  std::uint32_t propellant = 0;
};

[[nodiscard]] Port AddPort(GameLogic::Universe& _universe, BodyId _body, CommonLogic::SettlementKind _kind)
{
  Port base;
  base.region = _universe.AddRegion(GameLogic::PLAYER_EMPIRE, _body);
  base.materials = _universe.AddPool(MATERIALS * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  base.propellant = _universe.AddPool(PROPELLANT * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = _universe.AssignPool(base.region, base.materials) && _universe.AssignPool(base.region, base.propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    _universe.AddSettlement(GameLogic::PLAYER_EMPIRE, _body, base.region, _kind, {});
  if (!assigned || !settlement.has_value())
  {
    throw std::logic_error("The base was refused.");
  }
  const std::optional<std::uint32_t> added =
    _universe.AddOutpost({*settlement, 0, 5, GameLogic::ModuleLevels{2, 1, 1, 0, 0, 0, 2, 0, 0, 3}});
  if (!added.has_value())
  {
    throw std::logic_error("The outpost was refused.");
  }
  base.outpost = *added;
  return base;
}

[[nodiscard]] Game MakeGame(const Setup& _setup = {})
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  const BodyId cradle = Body(universe, "Cradle");
  const Port atHome = AddPort(universe, cradle, CommonLogic::SettlementKind::Home);
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(GameLogic::PLAYER_EMPIRE, cradle);
  if (!seat.has_value() || !universe.AddResearched(GameLogic::PLAYER_EMPIRE, CommonLogic::ResearchItem::GuardShip))
  {
    throw std::logic_error("The home was refused.");
  }
  game.seat = *seat;
  Port base = atHome;
  game.base = cradle;
  if (_setup.onMarrow)
  {
    game.base = Body(universe, "Marrow");
    base = AddPort(universe, game.base, CommonLogic::SettlementKind::Outpost);
  }
  game.region = base.region;
  game.outpost = base.outpost;
  game.propellant = base.propellant;

  universe.SetHostile(GameLogic::PLAYER_EMPIRE, GameLogic::RAIDER_EMPIRE);
  universe.SetRaider(GameLogic::RAIDER_EMPIRE);
  GameLogic::RaidPlan plan = GameLogic::FirstWeekRaidPlan(universe.System(), SEED);
  plan.base.guardPoints = _setup.guardPoints;
  plan.raids.clear();
  game.raiders = GameLogic::ApplyFirstWeekRaids(universe, plan);

  // Each ship's materials are delivered as it is ordered, so the store pays for as many as are asked.
  for (std::size_t built = 0; built < _setup.ships; ++built)
  {
    if (!universe.ScheduleDelivery(base.materials, universe.Now(), CommonLogic::ShipCost(ShipKind::Guard).materialsTenths) ||
        !universe.AdvanceTo(universe.Now()) || !universe.OrderShip(game.outpost, ShipKind::Guard).has_value() ||
        !universe.AdvanceTo(universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Guard) + SimDuration::Minutes(1)))
    {
      throw std::logic_error("The guard ship was refused.");
    }
    game.ships.push_back(static_cast<std::uint32_t>(universe.Ships().size() - 1));
  }
  // The seat has heard of every ship docked at its base, however far the base is.
  static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));
  return game;
}

/// The Drive branch researched to its end, Running dark.
void ResearchDark(Game& _game)
{
  using CommonLogic::ResearchItem;
  for (const ResearchItem item : {ResearchItem::LowThrustDrive, ResearchItem::HardBurnDrive, ResearchItem::RunningDark})
  {
    if (!_game.universe.AddResearched(GameLogic::PLAYER_EMPIRE, item))
    {
      throw std::logic_error("The drive was refused.");
    }
  }
}

/// The strike of _ships of the game's base at the raiders' base.
[[nodiscard]] OrderRequest StrikeOf(const Game& _game, std::vector<std::uint32_t> _ships, EndCondition _end = EndCondition::Stay)
{
  OrderRequest request{CommonLogic::OrderKind::Operation, _game.region};
  request.operation.aim = Aim::Strike;
  request.operation.target = _game.raiders.base;
  request.operation.end = _end;
  request.operation.ships = std::move(_ships);
  request.outpost = _game.outpost;
  return request;
}

struct Sent
{
  std::uint64_t order = 0;
  CommonLogic::OperationPreview preview;
};

/// Sends _request from the seat now, after reading what it would be shown.
[[nodiscard]] Sent Send(Game& _game, const OrderRequest& _request)
{
  const std::optional<CommonLogic::OperationPreview> preview = _game.universe.PreviewOperation(_game.seat, _request);
  const std::optional<std::uint64_t> order = _game.universe.Submit(_game.seat, _request);
  if (!preview.has_value() || !order.has_value())
  {
    throw std::logic_error("The strike could not be sent.");
  }
  return {*order, *preview};
}

[[nodiscard]] const OrderRecord& RecordOf(const Game& _game, std::uint64_t _order)
{
  const OrderRecord* record = _game.universe.View(_game.seat).FindOrder(_order);
  if (record == nullptr)
  {
    throw std::logic_error("The seat has no record of the order.");
  }
  return *record;
}

[[nodiscard]] const GameLogic::Operation& OperationFor(const GameLogic::Universe& _universe, std::uint64_t _order)
{
  for (const GameLogic::Operation& operation : _universe.Operations())
  {
    if (operation.OrderId() == _order)
    {
      return operation;
    }
  }
  throw std::logic_error("No operation carries the order.");
}

/// When the mark of _moment in _preview is expected there, and when word of it is due.
[[nodiscard]] CommonLogic::Expectation MarkOf(const CommonLogic::OperationPreview& _preview, OperationMoment _moment)
{
  const auto mark = std::ranges::find(_preview.expected, _moment, &CommonLogic::Expectation::moment);
  if (mark == _preview.expected.end())
  {
    throw std::logic_error("The preview expects no such moment.");
  }
  return *mark;
}

/// The last mark of _moment the seat holds for the order, heard or not.
[[nodiscard]] CommonLogic::Expectation LastMark(const Game& _game, std::uint64_t _order, OperationMoment _moment)
{
  const std::vector<CommonLogic::Expectation>& marks = RecordOf(_game, _order).expected;
  const auto mark = std::ranges::find(marks.rbegin(), marks.rend(), _moment, &CommonLogic::Expectation::moment);
  if (mark == marks.rend())
  {
    throw std::logic_error("The order expects no such moment.");
  }
  return *mark;
}

/// What is left of a guard of _guardPoints, cornered at its base, and of a strike of _strikePoints
/// after one fight, for each throw of the die: a guard that loses the field is destroyed.
struct Outcome
{
  std::int32_t guardLeft = 0;
  std::int32_t strikeLeft = 0;

  [[nodiscard]] friend bool operator==(const Outcome&, const Outcome&) noexcept = default;
};

[[nodiscard]] std::vector<Outcome> OneFight(std::int32_t _guardPoints, std::int32_t _strikePoints)
{
  constexpr std::int32_t DIE_FACES = 6;
  std::vector<Outcome> outcomes;
  for (std::int32_t die = 1; die <= DIE_FACES; ++die)
  {
    const CommonLogic::FightResult result = CommonLogic::Fight({_guardPoints, false, true}, {_strikePoints, false, false}, die);
    outcomes.push_back({result.firstHolds ? result.firstLeft : 0, result.secondLeft});
  }
  return outcomes;
}

[[nodiscard]] bool IsOneOf(const std::vector<Outcome>& _outcomes, const Outcome& _outcome)
{
  return std::ranges::find(_outcomes, _outcome) != _outcomes.end();
}

/// The ship of _game's base as the seat's last report of the base has it, or nothing.
[[nodiscard]] std::optional<CommonLogic::ShipReport> ReportedShip(const Game& _game, std::uint32_t _ship)
{
  const CommonLogic::OutpostReading* reading = _game.universe.View(_game.seat).FindOutpost(_game.outpost);
  if (reading == nullptr)
  {
    return std::nullopt;
  }
  const auto found = std::ranges::find(reading->report.fleet, _ship, &CommonLogic::ShipReport::ship);
  if (found == reading->report.fleet.end())
  {
    return std::nullopt;
  }
  return *found;
}

[[nodiscard]] GameLogic::Universe SaveAndLoad(const GameLogic::Universe& _universe)
{
  const NeuronCore::SaveArchive written = _universe.Save();
  auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
  std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
  if (!loaded.has_value())
  {
    throw std::logic_error("A save this build wrote was refused.");
  }
  return std::move(*loaded);
}

} // namespace

TEST_CLASS(StrikeTests)
{
public:
  // Three guard ships of the home strike the raiders' base on one order to the governor, to return
  // after the engagement. They leave on one flight as the order lands, paid for both legs over their
  // whole strength; the base reports them flying. They land at one moment and fight the guard of 2
  // once, as one side: what is left of both is what one fight leaves, for some throw of the die. On
  // this run's throw the strike holds the field, and the guard, cornered, is destroyed. Those left
  // fly home together, and the base reports where they landed. Every mark is heard when the preview
  // said it was due.
  TEST_METHOD(SeveralShipsLeaveFightOnceAsOneSideAndTheSurvivorsReturn)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    const std::int64_t held = universe.PoolAmountTenths(game.propellant);
    const Sent sent = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    game.Settle();

    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);
    for (const std::uint32_t ship : game.ships)
    {
      const std::optional<CommonLogic::Flight>& flight = game.Truth().ForceAt(game.ForceOf(ship)).flight;
      Assert::IsTrue(flight.has_value() && flight->to == game.raiders.base && flight->arrival == arrives.at);
      const std::optional<CommonLogic::ShipReport> reported = ReportedShip(game, ship);
      Assert::IsTrue(reported.has_value() && reported->status == CommonLogic::ShipStatus::Flying && reported->to == game.raiders.base);
      Assert::IsTrue(universe.SendRefusalAt(ship, Body(universe, "Veil"), ShipErrand::Move) == SendRefusal::NotDocked);
      // The seat hears of each ship by itself, so none is still shown at home.
      const CommonLogic::ForceReading* heard = universe.View(game.seat).FindForce(game.ForceOf(ship));
      Assert::IsTrue(heard != nullptr && heard->report.strengthPoints == 1 && heard->report.flight.has_value() &&
                     heard->report.flight->to == game.raiders.base);
    }
    Assert::AreEqual(sent.preview.propellantTenths, held - universe.PoolAmountTenths(game.propellant));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Outbound);
    Assert::AreEqual(std::size_t{3}, OperationFor(universe, sent.order).Members(universe).size());

    static_cast<void>(universe.AdvanceTo(arrives.at));
    const Outcome outcome{game.GuardLeft(), game.StrengthOf(game.ships)};
    Assert::IsTrue(IsOneOf(OneFight(2, 3), outcome));
    Assert::AreEqual(0, outcome.guardLeft);
    Assert::IsTrue(outcome.strikeLeft >= 1);
    const GameLogic::Operation& operation = OperationFor(universe, sent.order);
    Assert::IsTrue(operation.Engaged());
    Assert::IsTrue(operation.Phase() == OperationPhase::Returning);

    // Those that are left are on one flight home.
    const std::vector<ForceId> left = operation.Members(universe);
    Assert::AreEqual(static_cast<std::size_t>(outcome.strikeLeft), left.size());
    const std::optional<CommonLogic::Flight> home = game.Truth().ForceAt(left.front()).flight;
    if (!home.has_value())
    {
      Assert::Fail(L"The survivors are not flying.");
      return;
    }
    for (const ForceId force : left)
    {
      const std::optional<CommonLogic::Flight>& flight = game.Truth().ForceAt(force).flight;
      Assert::IsTrue(flight.has_value() && flight->to == game.base && flight->arrival == home->arrival);
    }

    // Its word gives both sides before and after (D420), and the base's list then has them coming home.
    static_cast<void>(universe.AdvanceTo(arrives.due));
    const CommonLogic::Expectation acts = LastMark(game, sent.order, OperationMoment::Acts);
    Assert::IsTrue(acts.battle == CommonLogic::BattleReport{3, outcome.strikeLeft, 2, 0, true, true});
    Assert::IsFalse(LastMark(game, sent.order, OperationMoment::Arrives).battle.has_value());
    std::int32_t coming = 0;
    for (const std::uint32_t ship : game.ships)
    {
      const std::optional<CommonLogic::ShipReport> reported = ReportedShip(game, ship);
      Assert::AreEqual(!universe.IsShipLost(ship), reported.has_value());
      coming += reported.has_value() && reported->status == CommonLogic::ShipStatus::Flying && reported->to == game.base ? 1 : 0;
    }
    Assert::AreEqual(outcome.strikeLeft, coming);

    static_cast<void>(universe.AdvanceTo(home->arrival + SimDuration::Hours(1)));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    Assert::AreEqual(outcome.strikeLeft, game.StrengthOf(game.ships));
    std::size_t docked = 0;
    for (const std::uint32_t ship : game.ships)
    {
      if (universe.IsShipLost(ship))
      {
        Assert::IsFalse(ReportedShip(game, ship).has_value());
        continue;
      }
      ++docked;
      Assert::IsTrue(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()) == game.base);
      Assert::IsFalse(game.Truth().ForceAt(game.ForceOf(ship)).odds.has_value());
      const std::optional<CommonLogic::ShipReport> reported = ReportedShip(game, ship);
      Assert::IsTrue(reported.has_value() && reported->to == game.base && reported->ends == home->arrival);
      Assert::IsTrue(reported.has_value() && CommonLogic::CanStrikeFrom(*reported, game.base, universe.Now()));
    }
    Assert::AreEqual(static_cast<std::size_t>(outcome.strikeLeft), docked);

    // Back at their base, they can be sent again.
    std::vector<std::uint32_t> back;
    std::ranges::copy_if(game.ships, std::back_inserter(back), [&](std::uint32_t _ship) { return !universe.IsShipLost(_ship); });
    Assert::IsTrue(universe.PreviewOperation(game.seat, StrikeOf(game, back)).has_value());

    // Every mark was heard when it was due, the fight was reported once, and the return was added.
    const OrderRecord& record = RecordOf(game, sent.order);
    Assert::IsFalse(record.lapsed);
    Assert::AreEqual(std::size_t{5}, record.expected.size());
    for (const CommonLogic::Expectation& mark : record.expected)
    {
      Assert::IsTrue(mark.heard.has_value() && !mark.failed && mark.heard == mark.due);
    }
    Assert::IsTrue(record.expected.back().moment == OperationMoment::Returns && record.expected.back().at == home->arrival);
  }

  // The preview the shared calculation gives the client agrees with the server's to the millisecond,
  // at each thrust and for each end condition, and with what then happens: when they land, when word
  // of the fight is heard, when they are home, and what was paid.
  TEST_METHOD(TheSharedPreviewAgreesWithTheServersAndWithWhatHappens)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    const std::int32_t points = game.StrengthOf(game.ships);
    // The strike leaves as its order lands: the moment the order's draft gives.
    const std::optional<CommonLogic::OrderMoments> drafted = universe.Draft(game.seat, StrikeOf(game, game.ships));
    if (!drafted.has_value())
    {
      Assert::Fail(L"The strike could not be drafted.");
      return;
    }
    const SimTime now = drafted->lands;
    for (const std::int32_t thrust : CommonLogic::OPERATION_THRUSTS_MILLI_G)
    {
      for (const EndCondition end : {EndCondition::Stay, EndCondition::ReturnByDate, EndCondition::ReturnAfterEngagement})
      {
        OrderRequest request = StrikeOf(game, game.ships, end);
        request.operation.thrustMilliG = thrust;
        request.operation.returnBy = now + SimDuration::Days(60);
        const std::optional<CommonLogic::OperationPreview> served = universe.PreviewOperation(game.seat, request);
        const std::optional<CommonLogic::StrikePreview> shared =
          CommonLogic::PreviewStrike(universe.System(), game.base, game.raiders.base, game.base, points, request.operation.Profile(), end,
                                     request.operation.returnBy, now);
        if (!served.has_value() || !shared.has_value())
        {
          Assert::Fail(L"A strike could not be previewed.");
          return;
        }
        Assert::IsTrue(MarkOf(*served, OperationMoment::Leaves).at == shared->leaves);
        Assert::IsTrue(MarkOf(*served, OperationMoment::TurnsRound).at == shared->turnsRound);
        Assert::IsTrue(MarkOf(*served, OperationMoment::Arrives).at == shared->arrives);
        Assert::IsTrue(MarkOf(*served, OperationMoment::Acts).at == shared->arrives);
        Assert::IsTrue(MarkOf(*served, OperationMoment::Acts).due == shared->wordDue);
        Assert::AreEqual(shared->propellantTenths, served->propellantTenths);
        Assert::IsTrue(shared->home.has_value() == (end != EndCondition::Stay));
        if (end == EndCondition::ReturnByDate)
        {
          Assert::IsTrue(shared->home == MarkOf(*served, OperationMoment::Returns).at);
          Assert::IsTrue(shared->home <= request.operation.returnBy);
        }
      }
    }

    // And running dark (D434): it burns DARK_BURN_EACH_END_HOURS and coasts, on both ways.
    {
      OrderRequest request = StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement);
      const std::optional<CommonLogic::OperationPreview> lit = universe.PreviewOperation(game.seat, request);
      request.operation.runsDark = true;
      const std::optional<CommonLogic::OperationPreview> served = universe.PreviewOperation(game.seat, request);
      const std::optional<CommonLogic::StrikePreview> dark = CommonLogic::PreviewStrike(
        universe.System(), game.base, game.raiders.base, game.base, points, request.operation.Profile(), request.operation.end, {}, now);
      if (!lit.has_value() || !served.has_value() || !dark.has_value())
      {
        Assert::Fail(L"A strike that runs dark could not be previewed.");
        return;
      }
      Assert::IsTrue(dark->turnsRound - dark->leaves == SimDuration::Hours(CommonLogic::DARK_BURN_EACH_END_HOURS));
      Assert::IsTrue(MarkOf(*served, OperationMoment::TurnsRound).at == dark->turnsRound);
      Assert::IsTrue(MarkOf(*served, OperationMoment::Arrives).at == dark->arrives);
      Assert::AreEqual(dark->propellantTenths, served->propellantTenths);
      Assert::IsTrue(MarkOf(*lit, OperationMoment::Arrives).at < dark->arrives && dark->propellantTenths < lit->propellantTenths);
    }

    const std::optional<CommonLogic::StrikePreview> shared =
      CommonLogic::PreviewStrike(universe.System(), game.base, game.raiders.base, game.base, points,
                                 {CommonLogic::MILLI_G_PER_G, std::nullopt}, EndCondition::ReturnAfterEngagement, SimTime{}, now);
    if (!shared.has_value() || !shared->home.has_value())
    {
      Assert::Fail(L"The strike could not be previewed.");
      return;
    }
    const SimTime home = *shared->home;
    const std::int64_t held = universe.PoolAmountTenths(game.propellant);
    const Sent sent = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    static_cast<void>(universe.AdvanceTo(home + SimDuration::Hours(1)));
    Assert::AreEqual(shared->propellantTenths, held - universe.PoolAmountTenths(game.propellant));
    const OrderRecord& record = RecordOf(game, sent.order);
    const auto fight = std::ranges::find(record.expected, OperationMoment::Acts, &CommonLogic::Expectation::moment);
    const auto back = std::ranges::find(record.expected, OperationMoment::Returns, &CommonLogic::Expectation::moment);
    Assert::IsTrue(fight != record.expected.end() && fight->at == shared->arrives && fight->heard == shared->wordDue);
    Assert::IsTrue(back != record.expected.end() && back->at == home);
    for (const ForceId force : OperationFor(universe, sent.order).Members(universe))
    {
      Assert::IsTrue(game.Truth().DockedAt(force, home) == game.base);
    }

    // No such flight: nothing.
    Assert::IsFalse(CommonLogic::PreviewStrike(universe.System(), game.base, game.base, game.base, points,
                                               {CommonLogic::MILLI_G_PER_G, std::nullopt}, EndCondition::Stay, SimTime{}, now)
                      .has_value());
    Assert::IsFalse(CommonLogic::PreviewStrike(universe.System(), game.base, game.raiders.base, game.base, 0,
                                               {CommonLogic::MILLI_G_PER_G, std::nullopt}, EndCondition::Stay, SimTime{}, now)
                      .has_value());
    Assert::IsFalse(CommonLogic::PreviewStrike(universe.System(), game.base, game.raiders.base, game.base, points, {500, std::nullopt},
                                               EndCondition::Stay, SimTime{}, now)
                      .has_value());
  }

  // D425: guard ships fly at their own thrust until the Low-thrust drive is researched.
  TEST_METHOD(ASlowStrikeNeedsTheLowThrustDrive)
  {
    Game game = MakeGame();
    OrderRequest request = StrikeOf(game, game.ships);
    request.operation.thrustMilliG = 300;
    const Sent refused = Send(game, request);
    game.Settle();
    Assert::IsTrue(RecordOf(game, refused.order).sendRefusal == SendRefusal::DriveNeeded);

    Assert::IsTrue(game.universe.AddResearched(GameLogic::PLAYER_EMPIRE, CommonLogic::ResearchItem::LowThrustDrive));
    const Sent sent = Send(game, request);
    game.Settle();
    Assert::IsTrue(OperationFor(game.universe, sent.order).Phase() == OperationPhase::Outbound);
  }

  // D434: guard ships run dark once that is researched, and only at their own thrust.
  TEST_METHOD(ADarkStrikeNeedsRunningDark)
  {
    Game game = MakeGame();
    OrderRequest request = StrikeOf(game, game.ships);
    request.operation.runsDark = true;
    const Sent refused = Send(game, request);
    game.Settle();
    Assert::IsTrue(RecordOf(game, refused.order).sendRefusal == SendRefusal::DriveNeeded);

    ResearchDark(game);
    const Sent sent = Send(game, request);
    game.Settle();
    Assert::IsTrue(OperationFor(game.universe, sent.order).Phase() == OperationPhase::Outbound);

    OrderRequest slow = request;
    slow.operation.thrustMilliG = 300;
    Assert::IsFalse(game.universe.PreviewOperation(game.seat, slow).has_value());
    Assert::IsFalse(game.universe.Submit(game.seat, slow).has_value());
  }

  // D434: three ships that run dark against a guard of 3 catch it cold. They count one more, so they take
  // the base on every throw but a 1, where three that the raiders see coming never do. One saved and loaded
  // while it coasts ends the same.
  TEST_METHOD(AStrikeThatRunsDarkCatchesTheRaidersCold)
  {
    constexpr std::int32_t DIE_FACES = 6;
    for (const bool dark : {false, true})
    {
      Setup even;
      even.guardPoints = 3;
      Game game = MakeGame(even);
      ResearchDark(game);
      OrderRequest request = StrikeOf(game, game.ships);
      request.operation.runsDark = dark;
      const Sent sent = Send(game, request);
      const SimTime arrives = MarkOf(sent.preview, OperationMoment::Arrives).at;
      static_cast<void>(game.universe.AdvanceTo(arrives - SimDuration::Days(1)));
      GameLogic::Universe loaded = SaveAndLoad(game.universe);
      static_cast<void>(game.universe.AdvanceTo(arrives));
      static_cast<void>(loaded.AdvanceTo(arrives));
      Assert::IsTrue(loaded.StateHash() == game.universe.StateHash());

      const std::int32_t surprise = dark ? CommonLogic::CAUGHT_COLD_POINTS : 0;
      const Outcome outcome{game.GuardLeft(), game.StrengthOf(game.ships)};
      bool seen = false;
      for (std::int32_t die = 1; die <= DIE_FACES; ++die)
      {
        const CommonLogic::FightResult result = CommonLogic::Fight({3, false, true}, {3, false, false, 0, surprise}, die);
        Assert::AreEqual(!dark || die == 1, result.firstHolds);
        seen = seen || outcome == Outcome{result.firstHolds ? result.firstLeft : 0, result.secondLeft};
      }
      Assert::IsTrue(seen);
    }
  }

  // The surprise is a point in the comparison, not a ship: one ship that runs dark against a guard of 2 counts
  // as many as it, so it costs the guard one before it is lost, where one seen coming costs it none.
  TEST_METHOD(OneDarkShipCostsAGuardOfTwoOne)
  {
    Setup weak;
    weak.guardPoints = 2;
    weak.ships = 1;
    Game game = MakeGame(weak);
    ResearchDark(game);
    OrderRequest request = StrikeOf(game, game.ships);
    request.operation.runsDark = true;
    request.operation.odds = AcceptedOdds::Any;
    const Sent sent = Send(game, request);
    static_cast<void>(game.universe.AdvanceTo(MarkOf(sent.preview, OperationMoment::Arrives).at));
    Assert::AreEqual(1, game.GuardLeft());
    Assert::AreEqual(0, game.StrengthOf(game.ships));
  }

  // A strike under way, saved in flight and loaded, ends as the one never saved does.
  TEST_METHOD(AStrikeSavedInFlightEndsAsOneNeverSaved)
  {
    Game straight = MakeGame();
    Game saved = MakeGame();
    const Sent sent = Send(straight, StrikeOf(straight, straight.ships, EndCondition::ReturnAfterEngagement));
    static_cast<void>(Send(saved, StrikeOf(saved, saved.ships, EndCondition::ReturnAfterEngagement)));
    const CommonLogic::Expectation turns = MarkOf(sent.preview, OperationMoment::TurnsRound);
    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);

    // Once before it turns round and once after.
    GameLogic::Universe loaded = SaveAndLoad(saved.universe);
    for (const SimTime at : {turns.at - SimDuration::Hours(1), turns.at + SimDuration::Hours(1)})
    {
      static_cast<void>(loaded.AdvanceTo(at));
      loaded = SaveAndLoad(loaded);
      Assert::IsTrue(OperationFor(loaded, sent.order).Phase() == OperationPhase::Outbound);
      Assert::AreEqual(std::size_t{3}, OperationFor(loaded, sent.order).Plan().ships.size());
    }

    const SimTime end = arrives.at + SimDuration::Days(4);
    static_cast<void>(straight.universe.AdvanceTo(end));
    static_cast<void>(loaded.AdvanceTo(end));
    Assert::IsTrue(OperationFor(straight.universe, sent.order).Phase() == OperationPhase::Ended);
    Assert::IsTrue(OperationFor(loaded, sent.order).Phase() == OperationPhase::Ended);
    Assert::IsTrue(straight.universe.StateHash() == loaded.StateHash());
  }

  // What the seat's own report of the base shows cannot be sent is not sent: ships out of order, one
  // named twice, more than a strike flies, a ship the base does not have, a strike at its own place,
  // and a strike of ships sent to a commander.
  TEST_METHOD(TheSeatCannotSendAStrikeItsReportsRuleOut)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    const auto refused = [&](const OrderRequest& _request)
    { return !universe.PreviewOperation(game.seat, _request).has_value() && !universe.Submit(game.seat, _request).has_value(); };

    Assert::IsTrue(refused(StrikeOf(game, {game.ships[1], game.ships[0]})));
    Assert::IsTrue(refused(StrikeOf(game, {game.ships[0], game.ships[0]})));
    Assert::IsTrue(refused(StrikeOf(game, {game.ships[0], game.ships[2] + 1})));
    std::vector<std::uint32_t> many;
    for (std::uint32_t ship = 0; ship <= CommonLogic::STRIKE_MOST_SHIPS; ++ship)
    {
      many.push_back(ship);
    }
    Assert::IsTrue(refused(StrikeOf(game, many)));

    OrderRequest atHome = StrikeOf(game, game.ships);
    atHome.operation.target = game.base;
    Assert::IsTrue(refused(atHome));
    OrderRequest reinforce = StrikeOf(game, game.ships);
    reinforce.operation.aim = Aim::Reinforce;
    Assert::IsTrue(refused(reinforce));
    OrderRequest otherBase = StrikeOf(game, game.ships);
    otherBase.outpost = game.outpost + 1;
    Assert::IsTrue(refused(otherBase));

    // A ship the seat has heard is flying cannot be named.
    Assert::IsTrue(universe.SendShip(game.ships[0], Body(universe, "Veil")).has_value());
    game.Settle();
    Assert::IsTrue(refused(StrikeOf(game, game.ships)));
    Assert::IsTrue(universe.Operations().empty());

    // The two still docked can go.
    Assert::IsTrue(universe.Submit(game.seat, StrikeOf(game, {game.ships[1], game.ships[2]})).has_value());
  }

  // A ship that left after the order was sent and before it landed: the whole order lapses, the seat
  // hears that the ship was not docked, nothing is paid and nobody leaves alone.
  TEST_METHOD(AStrikeLapsesWholeWhenOneShipIsNotDocked)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    const Sent sent = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    Assert::IsTrue(universe.SendShip(game.ships[1], Body(universe, "Veil")).has_value());
    const std::int64_t held = universe.PoolAmountTenths(game.propellant);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Minutes(1)));

    const OrderRecord& record = RecordOf(game, sent.order);
    Assert::IsTrue(record.lapsed && record.sendRefusal == SendRefusal::NotDocked);
    Assert::IsTrue(universe.Operations().empty());
    Assert::AreEqual(held, universe.PoolAmountTenths(game.propellant));
    for (const std::uint32_t ship : {game.ships[0], game.ships[2]})
    {
      Assert::IsTrue(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()) == game.base);
    }
  }

  // Propellant is taken only from above the region's reserve: a tenth short of both legs, the order
  // lapses with the goods short and the store is untouched; with exactly both legs above the reserve,
  // the strike leaves and the store is down to its reserve. To stay costs one leg.
  TEST_METHOD(AStrikeIsPaidFromAboveTheReserveOrLapses)
  {
    // The store holds _aboveTenths more than its reserve as the order lands.
    const auto holding = [](Game& _game, std::int64_t _aboveTenths)
    {
      const std::int64_t reserve = _game.universe.PoolReserveTenths(_game.propellant);
      Assert::IsTrue(reserve > 0);
      Assert::IsTrue(_game.universe.ScheduleDelivery(_game.propellant, _game.universe.Now(),
                                                     reserve + _aboveTenths - _game.universe.PoolAmountTenths(_game.propellant)));
      return reserve;
    };
    Game low = MakeGame();
    const OrderRequest request = StrikeOf(low, low.ships, EndCondition::ReturnAfterEngagement);
    const std::optional<CommonLogic::OperationPreview> price = low.universe.PreviewOperation(low.seat, request);
    const std::optional<CommonLogic::OperationPreview> oneWay = low.universe.PreviewOperation(low.seat, StrikeOf(low, low.ships));
    if (!price.has_value() || !oneWay.has_value())
    {
      Assert::Fail(L"The strike could not be previewed.");
      return;
    }
    Assert::IsTrue(price->propellantTenths > 0 && 2 * oneWay->propellantTenths == price->propellantTenths);

    const std::int64_t reserve = holding(low, price->propellantTenths - 1);
    const Sent lapsed = Send(low, request);
    static_cast<void>(low.universe.AdvanceTo(low.universe.Now()));
    Assert::AreEqual(reserve + price->propellantTenths - 1, low.universe.PoolAmountTenths(low.propellant));
    Assert::IsTrue(low.universe.Operations().empty());
    Assert::IsTrue(low.Truth().DockedAt(low.ForceOf(low.ships[0]), low.universe.Now()) == low.base);
    low.Settle();
    Assert::IsTrue(RecordOf(low, lapsed.order).lapsed && RecordOf(low, lapsed.order).sendRefusal == SendRefusal::GoodsShort);

    Game paid = MakeGame();
    Assert::AreEqual(reserve, holding(paid, price->propellantTenths));
    const Sent left = Send(paid, request);
    static_cast<void>(paid.universe.AdvanceTo(paid.universe.Now()));
    Assert::AreEqual(reserve, paid.universe.PoolAmountTenths(paid.propellant));
    Assert::IsTrue(OperationFor(paid.universe, left.order).Phase() == OperationPhase::Outbound);
    paid.Settle();
    Assert::IsFalse(RecordOf(paid, left.order).lapsed);
  }

  // A cornered guard fights: four ships against the guard of 2 is an overwhelming strike, which the
  // guard, with nowhere to fall back to, once refused by staying docked beside it. Now it accepts
  // battle at any odds and, beaten, is destroyed; the strike loses a ship and holds the base. The
  // ships stay, as ordered; while they flew none could be sent elsewhere, and now each can be sent
  // home, which takes it out of the strike, and the last ends it.
  TEST_METHOD(ACorneredGuardFightsAndIsDestroyedAndShipsThatStayCanBeSentHome)
  {
    Setup four;
    four.ships = 4;
    Game game = MakeGame(four);
    GameLogic::Universe& universe = game.universe;
    OrderRequest request = StrikeOf(game, game.ships);
    request.operation.odds = AcceptedOdds::Any;
    const Sent sent = Send(game, request);
    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);
    static_cast<void>(universe.AdvanceTo(arrives.at - SimDuration::Hours(1)));
    Assert::IsTrue(universe.SendRefusalAt(game.ships[0], game.base, ShipErrand::Move) == SendRefusal::NotDocked);

    static_cast<void>(universe.AdvanceTo(arrives.at + SimDuration::Days(2)));
    Assert::AreEqual(0, game.GuardLeft());
    Assert::AreEqual(3, game.StrengthOf(game.ships));
    Assert::IsTrue(OneFight(2, 4) == std::vector<Outcome>(6, Outcome{0, 3}));
    const GameLogic::Operation& operation = OperationFor(universe, sent.order);
    Assert::IsTrue(operation.Phase() == OperationPhase::There && operation.Engaged());
    const OrderRecord& record = RecordOf(game, sent.order);
    Assert::IsTrue(record.NextExpected() == nullptr && !record.OverdueAt(universe.Now()).has_value());

    std::vector<std::uint32_t> left;
    for (const std::uint32_t ship : game.ships)
    {
      if (!universe.IsShipLost(ship))
      {
        left.push_back(ship);
        Assert::IsTrue(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()) == game.raiders.base);
        Assert::IsTrue(game.Truth().ForceAt(game.ForceOf(ship)).odds == AcceptedOdds::Any);
      }
    }
    Assert::AreEqual(std::size_t{3}, left.size());

    SimTime home;
    for (std::size_t index = 0; index < left.size(); ++index)
    {
      Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::There);
      const auto lands = universe.SendShip(left[index], game.base);
      Assert::IsTrue(lands.has_value());
      home = lands.value_or(home);
      Assert::IsFalse(game.Truth().ForceAt(game.ForceOf(left[index])).odds.has_value());
      Assert::AreEqual(left.size() - index - 1, OperationFor(universe, sent.order).Phase() == OperationPhase::Ended
                                                  ? std::size_t{0}
                                                  : OperationFor(universe, sent.order).Members(universe).size());
    }
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    static_cast<void>(universe.AdvanceTo(home + SimDuration::Hours(1)));
    for (const std::uint32_t ship : left)
    {
      Assert::IsTrue(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()) == game.base);
    }
    Assert::IsTrue(SaveAndLoad(universe).StateHash() == universe.StateHash());
  }

  // Seven ships land at one moment, and each arrival is an event of its own; they fight once. Beside
  // the guard of 5 waits a raider with a home elsewhere, so the raiders' side is not cornered, and it
  // fights at any odds because its region says so: beaten, the raider leaves and what is left of the
  // guard, with nowhere to go, stays where it is. A second fight in the same instant would destroy
  // it and cost the strike another ship; what is left of each is what one fight leaves, for some
  // throw of the die.
  TEST_METHOD(ShipsThatLandTogetherFightOnce)
  {
    Setup seven;
    seven.guardPoints = 5;
    seven.ships = 7;
    Game game = MakeGame(seven);
    GameLogic::Universe& universe = game.universe;
    const ForceId raider = universe.AddForce(GameLogic::RAIDER_EMPIRE, 1, game.raiders.base);
    Assert::IsTrue(universe.SetHome(raider, Body(universe, "Veil")));
    Assert::IsTrue(universe.SetAcceptedOdds(game.raiders.region, AcceptedOdds::Any));
    const Sent sent = Send(game, StrikeOf(game, game.ships));
    static_cast<void>(universe.AdvanceTo(MarkOf(sent.preview, OperationMoment::Arrives).at));

    // The guard, there first and the lower force, takes its side's losses.
    constexpr std::int32_t DIE_FACES = 6;
    bool oneFight = false;
    for (std::int32_t die = 1; die <= DIE_FACES; ++die)
    {
      const CommonLogic::FightResult result = CommonLogic::Fight({6, false, true}, {7, false, false}, die);
      oneFight = oneFight || (game.GuardLeft() == result.firstLeft - 1 && game.StrengthOf(game.ships) == result.secondLeft);
    }
    Assert::IsTrue(oneFight);
    Assert::IsTrue(game.StrengthOf(game.ships) < 7);
    Assert::AreEqual(1, game.Truth().ForceAt(raider).strengthPoints);
    Assert::IsTrue(game.GuardLeft() >= 1);
    Assert::IsTrue(game.Truth().DockedAt(game.raiders.guard, universe.Now()) == game.raiders.base);
  }

  // A weaker strike loses: two ships against a guard of 3, at the odds every force starts with. One
  // fight, which the guard wins on every throw: it holds its base, and what is left of the strike
  // falls back, the engine's now, so its commander says it could not come back as it was sent. If
  // nothing is left, nothing is said.
  TEST_METHOD(AWeakerStrikeLoses)
  {
    Setup weak;
    weak.guardPoints = 3;
    weak.ships = 2;
    Game game = MakeGame(weak);
    GameLogic::Universe& universe = game.universe;
    const Sent sent = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);
    static_cast<void>(universe.AdvanceTo(arrives.at));

    const Outcome outcome{game.GuardLeft(), game.StrengthOf(game.ships)};
    Assert::IsTrue(IsOneOf(OneFight(3, 2), outcome));
    Assert::IsTrue(outcome.guardLeft >= 1 && outcome.strikeLeft <= 1);
    Assert::IsTrue(game.Truth().DockedAt(game.raiders.guard, universe.Now()) == game.raiders.base);
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    for (const std::uint32_t ship : game.ships)
    {
      Assert::IsTrue(universe.IsShipLost(ship) || !game.Truth().DockedAt(game.ForceOf(ship), universe.Now()).has_value());
    }

    static_cast<void>(universe.AdvanceTo(arrives.due + SimDuration::Days(3)));
    Assert::AreEqual(outcome.guardLeft, game.GuardLeft());
    Assert::AreEqual(outcome.strikeLeft, game.StrengthOf(game.ships));
    const OrderRecord& record = RecordOf(game, sent.order);
    Assert::IsTrue(record.NextExpected() == nullptr);
    Assert::AreEqual(1, outcome.strikeLeft);
    Assert::IsTrue(LastMark(game, sent.order, OperationMoment::Acts).battle ==
                   CommonLogic::BattleReport{2, 1, 3, outcome.guardLeft, true, false});
    Assert::IsTrue(record.expected.back().moment == OperationMoment::Returns && record.expected.back().failed &&
                   !record.expected.back().lost);
  }

  // The plan's own accepted odds are every ship's: at evens, two ships refuse a guard of 3 and fall
  // back whole, and nobody fights.
  TEST_METHOD(AStrikeRefusesBattleAtItsOwnOdds)
  {
    Setup weak;
    weak.guardPoints = 3;
    weak.ships = 2;
    Game game = MakeGame(weak);
    GameLogic::Universe& universe = game.universe;
    OrderRequest request = StrikeOf(game, game.ships);
    request.operation.odds = AcceptedOdds::Evens;
    const Sent sent = Send(game, request);
    static_cast<void>(universe.AdvanceTo(MarkOf(sent.preview, OperationMoment::Arrives).at));
    Assert::AreEqual(3, game.GuardLeft());
    Assert::AreEqual(2, game.StrengthOf(game.ships));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    for (const std::uint32_t ship : game.ships)
    {
      Assert::IsFalse(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()).has_value());
      Assert::IsFalse(game.Truth().ForceAt(game.ForceOf(ship)).odds.has_value());
    }
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));
    // Word of it says so, with the raiders as its ships counted them; that it cannot stay is a mark after it.
    const std::vector<CommonLogic::Expectation>& marks = RecordOf(game, sent.order).expected;
    const auto met = std::ranges::find_if(marks, [](const CommonLogic::Expectation& _mark) { return _mark.battle.has_value(); });
    Assert::IsTrue(met != marks.end() && met->moment == OperationMoment::Acts && !met->failed);
    const CommonLogic::BattleReport battle =
      met != marks.end() ? met->battle.value_or(CommonLogic::BattleReport{}) : CommonLogic::BattleReport{};
    Assert::IsTrue(battle.ownPoints == 2 && battle.ownLeft == 2 && !battle.fought && !battle.held);
    Assert::IsTrue(battle.enemyPoints >= 2 && battle.enemyPoints <= 4 && battle.enemyLeft == battle.enemyPoints);
  }

  // One ship against a guard of 3 is destroyed, and sends no word (D420). Nothing tells the seat before
  // word was due: the mark stays open, overdue. STRIKE_SILENCE_MINUTES later its region counts it lost,
  // which fills every mark still open and takes it off the base's list. A save made in the silence ends
  // as the run does.
  TEST_METHOD(AStrikeWithNoneLeftIsCountedLostOnceItsWordIsOverdue)
  {
    Setup alone;
    alone.guardPoints = 3;
    alone.ships = 1;
    Game game = MakeGame(alone);
    GameLogic::Universe& universe = game.universe;
    OrderRequest request = StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement);
    request.operation.odds = AcceptedOdds::Any;
    const Sent sent = Send(game, request);
    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);
    static_cast<void>(universe.AdvanceTo(arrives.at));
    Assert::AreEqual(0, game.StrengthOf(game.ships));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);

    const SimTime told = arrives.due + SimDuration::Minutes(CommonLogic::STRIKE_SILENCE_MINUTES);
    static_cast<void>(universe.AdvanceTo(told - SimDuration::Seconds(1)));
    Assert::IsTrue(RecordOf(game, sent.order).OverdueAt(universe.Now()).has_value());
    Assert::IsFalse(LastMark(game, sent.order, OperationMoment::Arrives).heard.has_value());

    GameLogic::Universe loaded = SaveAndLoad(universe);
    static_cast<void>(loaded.AdvanceTo(told + SimDuration::Hours(1)));
    static_cast<void>(universe.AdvanceTo(told + SimDuration::Hours(1)));
    Assert::IsTrue(loaded.StateHash() == universe.StateHash());

    for (const OperationMoment moment : {OperationMoment::Arrives, OperationMoment::Acts})
    {
      const CommonLogic::Expectation mark = LastMark(game, sent.order, moment);
      Assert::IsTrue(mark.heard == told && mark.failed && mark.lost && !mark.battle.has_value());
    }
    Assert::IsTrue(RecordOf(game, sent.order).NextExpected() == nullptr);
    Assert::IsFalse(ReportedShip(game, game.ships.front()).has_value());
    const CommonLogic::ForceReading* const heard = universe.View(game.seat).FindForce(game.ForceOf(game.ships.front()));
    Assert::IsTrue(heard != nullptr && heard->report.strengthPoints == 0);
  }

  // Ships that stay report each fight there: they beat a raider that comes home, and the seat hears of it
  // beside the word of their landing; then a stronger one destroys them, and the region counts them lost.
  TEST_METHOD(ShipsThatStayReportALaterFightAndAreMissedWhenLost)
  {
    Setup empty;
    empty.guardPoints = 0;
    empty.ships = 2;
    Game game = MakeGame(empty);
    GameLogic::Universe& universe = game.universe;
    OrderRequest request = StrikeOf(game, game.ships);
    request.operation.odds = AcceptedOdds::Any;
    const Sent sent = Send(game, request);
    static_cast<void>(universe.AdvanceTo(MarkOf(sent.preview, OperationMoment::Arrives).at + SimDuration::Days(1)));
    Assert::IsFalse(LastMark(game, sent.order, OperationMoment::Acts).battle.has_value());

    const auto comes = [&](std::int32_t _points)
    {
      const std::optional<ForceId> raider =
        universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, _points, Body(universe, "Veil"), game.raiders.base, universe.Now(),
                                  {CommonLogic::MILLI_G_PER_G, std::nullopt});
      if (!raider.has_value() || !universe.SetHome(*raider, game.raiders.base) || !game.Truth().ForceAt(*raider).flight.has_value())
      {
        throw std::logic_error("The raider could not be flown.");
      }
      const SimTime lands = game.Truth().ForceAt(*raider).flight->arrival;
      static_cast<void>(universe.AdvanceTo(lands + SimDuration::Hours(1)));
      return lands;
    };
    const SimTime first = comes(1);
    const CommonLogic::Expectation fought = LastMark(game, sent.order, OperationMoment::Acts);
    Assert::IsTrue(fought.at == first && fought.heard.has_value() && !fought.failed);
    Assert::IsTrue(fought.battle == CommonLogic::BattleReport{2, 2, 1, 0, true, true});
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::There);

    static_cast<void>(comes(6));
    Assert::AreEqual(0, game.StrengthOf(game.ships));
    const CommonLogic::Expectation silent = LastMark(game, sent.order, OperationMoment::Acts);
    Assert::IsTrue(silent.lost && silent.failed && silent.heard.has_value());
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
  }

  // A raider plunders Cradle and is home with what it took when the ships of Marrow strike it there. Its
  // cargo goes to a ship that is left: the word of the fight says how much, and Marrow's stores gain it as
  // that ship lands.
  TEST_METHOD(AStrikeThatWinsBringsHomeWhatTheRaidersTook)
  {
    Setup away;
    away.guardPoints = 0;
    away.onMarrow = true;
    Game game = MakeGame(away);
    GameLogic::Universe& universe = game.universe;
    const std::optional<ForceId> raider = universe.AddForceInFlight(
      GameLogic::RAIDER_EMPIRE, 1, game.raiders.base, Body(universe, "Cradle"), universe.Now(), {CommonLogic::MILLI_G_PER_G, std::nullopt});
    if (!raider.has_value() || !universe.SetHome(*raider, game.raiders.base))
    {
      Assert::Fail(L"The raider could not be flown.");
      return;
    }
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Days(14)));
    Assert::IsTrue(game.Truth().DockedAt(*raider, universe.Now()) == game.raiders.base);
    const std::int64_t materials = game.Truth().ForceAt(*raider).cargoMaterialsTenths;
    const std::int64_t propellant = game.Truth().ForceAt(*raider).cargoPropellantTenths;
    Assert::IsTrue(materials > 0 && propellant > 0);

    const Sent sent = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    static_cast<void>(universe.AdvanceTo(MarkOf(sent.preview, OperationMoment::Acts).due));
    const CommonLogic::BattleReport battle = LastMark(game, sent.order, OperationMoment::Acts).battle.value_or(CommonLogic::BattleReport{});
    Assert::IsTrue(battle.held && battle.enemyLeft == 0);
    Assert::AreEqual(materials, battle.materialsTenths);
    Assert::AreEqual(propellant, battle.propellantTenths);
    Assert::AreEqual(std::int64_t{0}, game.Truth().ForceAt(*raider).cargoMaterialsTenths);
    Assert::IsTrue(SaveAndLoad(universe).StateHash() == universe.StateHash());

    const std::int64_t held = universe.PoolAmountTenths(game.propellant);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Days(6)));
    Assert::AreEqual(std::min(held + propellant, universe.PoolLimitTenths(game.propellant)), universe.PoolAmountTenths(game.propellant));
    for (const std::uint32_t ship : game.ships)
    {
      Assert::AreEqual(std::int64_t{0}, game.Truth().ForceAt(game.ForceOf(ship)).cargoPropellantTenths);
    }
  }

  // Nobody is at the base: ships sent to return after an engagement wait there, as their end
  // condition says, for days. A raider that comes home to the base, cornered there, fights them at
  // any odds and is destroyed, and that engagement sends them home together.
  TEST_METHOD(ShipsToReturnAfterAnEngagementWaitAtAnEmptyBase)
  {
    Setup empty;
    empty.guardPoints = 0;
    empty.ships = 2;
    Game game = MakeGame(empty);
    GameLogic::Universe& universe = game.universe;
    const Sent sent = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);
    static_cast<void>(universe.AdvanceTo(arrives.at + SimDuration::Days(5)));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::There);
    Assert::IsFalse(OperationFor(universe, sent.order).Engaged());
    for (const std::uint32_t ship : game.ships)
    {
      Assert::IsTrue(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()) == game.raiders.base);
    }
    Assert::IsTrue(SaveAndLoad(universe).StateHash() == universe.StateHash());

    const std::optional<ForceId> raider = universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, 1, Body(universe, "Veil"), game.raiders.base,
                                                                    universe.Now(), {CommonLogic::MILLI_G_PER_G, std::nullopt});
    if (!raider.has_value() || !universe.SetHome(*raider, game.raiders.base))
    {
      Assert::Fail(L"The raider could not be flown.");
      return;
    }
    const std::optional<CommonLogic::Flight> flight = game.Truth().ForceAt(*raider).flight;
    if (!flight.has_value())
    {
      Assert::Fail(L"The raider is not flying.");
      return;
    }
    static_cast<void>(universe.AdvanceTo(flight->arrival));
    Assert::AreEqual(0, game.Truth().ForceAt(*raider).strengthPoints);
    Assert::AreEqual(2, game.StrengthOf(game.ships));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Returning);

    static_cast<void>(universe.AdvanceTo(flight->arrival + SimDuration::Days(4)));
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    for (const std::uint32_t ship : game.ships)
    {
      Assert::IsTrue(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()) == game.base);
    }
    const OrderRecord& record = RecordOf(game, sent.order);
    Assert::IsTrue(record.expected.back().moment == OperationMoment::Returns && record.expected.back().heard.has_value() &&
                   !record.expected.back().failed);
  }

  // To return by a date: the ships fight as they land, hold the base, and leave it as late as still
  // has them home by the date; the seat hears they are back when the preview said.
  TEST_METHOD(AStrikeToReturnByADateIsHomeByIt)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    OrderRequest request = StrikeOf(game, game.ships, EndCondition::ReturnByDate);
    request.operation.returnBy = universe.Now() + SimDuration::Days(12);
    const Sent sent = Send(game, request);
    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);
    const CommonLogic::Expectation returns = MarkOf(sent.preview, OperationMoment::Returns);
    Assert::IsTrue(returns.at <= request.operation.returnBy && returns.at > arrives.at + SimDuration::Days(4));

    static_cast<void>(universe.AdvanceTo(arrives.at + SimDuration::Days(1)));
    Assert::AreEqual(0, game.GuardLeft());
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::There);
    GameLogic::Universe loaded = SaveAndLoad(universe);

    static_cast<void>(universe.AdvanceTo(returns.due + SimDuration::Hours(1)));
    static_cast<void>(loaded.AdvanceTo(returns.due + SimDuration::Hours(1)));
    Assert::IsTrue(loaded.StateHash() == universe.StateHash());
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    const std::vector<ForceId> left = OperationFor(universe, sent.order).Members(universe);
    Assert::IsFalse(left.empty());
    for (const ForceId force : left)
    {
      Assert::IsTrue(game.Truth().DockedAt(force, returns.at) == game.base);
    }
    const OrderRecord& record = RecordOf(game, sent.order);
    Assert::IsTrue(record.NextExpected() == nullptr);
    Assert::IsTrue(record.expected.back().moment == OperationMoment::Returns && record.expected.back().heard == returns.due);
  }

  // The ships of a second base, in a region of its own as a colony's are, strike as the home's do:
  // the order goes to that region's governor, its store pays, and its ships come back to it.
  TEST_METHOD(TheShipsOfABaseInAnotherRegionStrikeAsTheHomesDo)
  {
    Setup away;
    away.onMarrow = true;
    Game game = MakeGame(away);
    GameLogic::Universe& universe = game.universe;
    Assert::IsTrue(game.base == Body(universe, "Marrow"));
    const std::int64_t held = universe.PoolAmountTenths(game.propellant);
    const Sent sent = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    const CommonLogic::Expectation leaves = MarkOf(sent.preview, OperationMoment::Leaves);
    const CommonLogic::Expectation arrives = MarkOf(sent.preview, OperationMoment::Arrives);
    Assert::IsTrue(leaves.at > universe.Now()); // the order crosses to Marrow at the speed of light

    static_cast<void>(universe.AdvanceTo(leaves.at));
    Assert::AreEqual(sent.preview.propellantTenths, held - universe.PoolAmountTenths(game.propellant));
    for (const std::uint32_t ship : game.ships)
    {
      const std::optional<CommonLogic::Flight>& flight = game.Truth().ForceAt(game.ForceOf(ship)).flight;
      Assert::IsTrue(flight.has_value() && flight->from == game.base && flight->arrival == arrives.at);
    }

    static_cast<void>(universe.AdvanceTo(arrives.at + SimDuration::Days(6)));
    Assert::AreEqual(0, game.GuardLeft());
    Assert::IsTrue(OperationFor(universe, sent.order).Phase() == OperationPhase::Ended);
    const std::vector<ForceId> left = OperationFor(universe, sent.order).Members(universe);
    Assert::IsFalse(left.empty());
    for (const ForceId force : left)
    {
      Assert::IsTrue(game.Truth().DockedAt(force, universe.Now()) == game.base);
    }
    const OrderRecord& record = RecordOf(game, sent.order);
    Assert::IsTrue(record.NextExpected() == nullptr && !record.expected.back().failed);
    for (const CommonLogic::Expectation& mark : record.expected)
    {
      Assert::IsTrue(mark.heard == mark.due);
    }
  }

  // The last part of D418: a strike by order that destroys the guard fells the base, and the base that
  // stands fourteen days later is struck by the same order, at its own body. Eight ships go: seven are
  // left by the guard of 2, and of those what one fight with the guard of 4 leaves.
  TEST_METHOD(TheBaseThatFollowsIsStruckByTheSameOrder)
  {
    Setup eight;
    eight.ships = 8;
    Game game = MakeGame(eight);
    GameLogic::Universe& universe = game.universe;
    Assert::IsTrue(universe.KeepRaiderBases(game.raiders.base, true, universe.Now() + SimDuration::Days(60)));
    const Sent first = Send(game, StrikeOf(game, game.ships, EndCondition::ReturnAfterEngagement));
    const SimTime fell = MarkOf(first.preview, OperationMoment::Arrives).at;
    Assert::IsTrue(universe.AdvanceTo(fell));
    Assert::AreEqual(0, game.GuardLeft());
    Assert::IsFalse(universe.KeptBases().Standing().has_value(), L"The base has fallen");

    Assert::IsTrue(universe.AdvanceTo(fell + SimDuration::Days(CommonLogic::RAIDER_BASE_FOLLOWS_DAYS)));
    const std::optional<BodyId> second = universe.KeptBases().Standing();
    Assert::IsTrue(second.has_value() && second != game.raiders.base);
    if (!second.has_value())
    {
      return;
    }
    std::vector<std::uint32_t> left;
    for (const std::uint32_t ship : game.ships)
    {
      if (!universe.IsShipLost(ship))
      {
        Assert::IsTrue(game.Truth().DockedAt(game.ForceOf(ship), universe.Now()) == game.base, L"The survivors are home");
        left.push_back(ship);
      }
    }
    Assert::AreEqual(std::size_t{7}, left.size());
    const std::vector<ForceId> guard = game.Truth().ForcesAt(*second, GameLogic::RAIDER_EMPIRE, universe.Now());
    Assert::AreEqual(std::size_t{1}, guard.size());
    Assert::AreEqual(4, game.Truth().ForceAt(guard.front()).strengthPoints);

    // The store is filled again: the first strike's two legs left it short of this one's flight.
    Assert::IsTrue(universe.ScheduleDelivery(game.propellant, universe.Now(), universe.PoolLimitTenths(game.propellant)));
    game.Settle();
    OrderRequest request = StrikeOf(game, left);
    request.operation.target = *second;
    request.operation.odds = AcceptedOdds::Any;
    const Sent again = Send(game, request);
    const CommonLogic::Expectation arrives = MarkOf(again.preview, OperationMoment::Arrives);
    Assert::IsTrue(universe.AdvanceTo(arrives.due));
    Assert::AreEqual(0, game.Truth().ForceAt(guard.front()).strengthPoints);
    Assert::IsFalse(universe.KeptBases().Standing().has_value(), L"And the second has fallen");
    Assert::IsTrue(IsOneOf(OneFight(4, 7), Outcome{0, game.StrengthOf(left)}));
    const std::optional<CommonLogic::BattleReport> battle = LastMark(game, again.order, OperationMoment::Acts).battle;
    Assert::IsTrue(battle.has_value() && battle->fought && battle->held && battle->enemyPoints == 4 && battle->enemyLeft == 0);
    Assert::IsTrue(SaveAndLoad(universe).StateHash() == universe.StateHash());
  }
};

} // namespace GameLogicTests
