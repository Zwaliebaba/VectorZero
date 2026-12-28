#include "pch.h"

#include "Fight.h"
#include "Module.h"
#include "Outpost.h"
#include "PlaceView.h"
#include "Pool.h"
#include "Random.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Units.h"
#include "Universe.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
using CommonLogic::SendRefusal;
using CommonLogic::ShipErrand;
using CommonLogic::ShipKind;
using CommonLogic::ShipRefusal;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261207;
constexpr std::uint64_t STREAM = 3;
constexpr CommonLogic::EmpireId EMPIRE{0};
constexpr CommonLogic::EmpireId RAIDERS{1};

// The test layout (SA.3): SA.4 builds Valen's. Arden's Halla and Brask are 400,000 km apart, as 3.1
// puts Cradle and Veil, and Tuve is a third body of their group; Vesper Works is a far body of
// another group, 2.4 AU out at the start.
[[nodiscard]] CommonLogic::BodyId Body(const GameLogic::Universe& _universe, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _universe.System().FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body.");
  }
  return *body;
}

/// Levels in the order of ModuleKind: Command, Mine, Ice works, Depot, Habitat, Lab, Shipyard, Array,
/// Defences, Dock.
[[nodiscard]] constexpr GameLogic::ModuleLevels Levels(std::int32_t _command, std::int32_t _shipyard, std::int32_t _dock = 0,
                                                       std::int32_t _defenses = 0, std::int32_t _mine = 1, std::int32_t _iceWorks = 1)
{
  return {_command, _mine, _iceWorks, 0, 0, 0, _shipyard, 0, _defenses, _dock};
}

/// An outpost on Halla, standing for Cradle, at the levels given, its stores holding _materials and
/// _propellant units, and a seat at Halla.
struct Game
{
  GameLogic::Universe universe{SEED, STREAM};
  CommonLogic::PlaceId region;
  std::uint32_t materials = 0;
  std::uint32_t propellant = 0;
  GameLogic::SettlementId settlement;
  std::uint32_t outpost = 0;
  CommonLogic::SeatId seat;

  [[nodiscard]] CommonLogic::BodyId Cradle() const
  {
    return Body(universe, "Halla");
  }
  [[nodiscard]] CommonLogic::BodyId Veil() const
  {
    return Body(universe, "Brask");
  }
  [[nodiscard]] CommonLogic::BodyId Far() const
  {
    return Body(universe, "Vesper Works");
  }
  [[nodiscard]] std::int64_t Materials() const
  {
    return universe.PoolAmountTenths(materials);
  }
  [[nodiscard]] std::int64_t Propellant() const
  {
    return universe.PoolAmountTenths(propellant);
  }
  [[nodiscard]] const GameLogic::Ship& ShipAt(std::size_t _ship) const
  {
    return universe.Ships()[_ship];
  }
  std::expected<std::size_t, ShipRefusal> Order(ShipKind _kind)
  {
    return universe.OrderShip(outpost, _kind);
  }
  void At(SimDuration _since)
  {
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + _since));
  }
  void AtTime(SimTime _time)
  {
    static_cast<void>(universe.AdvanceTo(_time));
  }
};

[[nodiscard]] Game MakeGame(const GameLogic::ModuleLevels& _levels, std::int64_t _materials = 150, std::int64_t _propellant = 60,
                            bool _researched = true)
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  const CommonLogic::BodyId cradle = game.Cradle();
  game.region = universe.AddRegion(EMPIRE, cradle);
  game.materials = universe.AddPool(_materials * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  game.propellant = universe.AddPool(_propellant * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(game.region, game.materials) && universe.AssignPool(game.region, game.propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    universe.AddSettlement(EMPIRE, cradle, game.region, CommonLogic::SettlementKind::Home, {});
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(EMPIRE, cradle);
  if (!assigned || !settlement.has_value() || !seat.has_value())
  {
    throw std::logic_error("The outpost's settlement was refused.");
  }
  game.settlement = *settlement;
  game.seat = *seat;
  const std::optional<std::uint32_t> added = universe.AddOutpost({*settlement, 0, 5, _levels});
  if (!added.has_value())
  {
    throw std::logic_error("The outpost was refused.");
  }
  game.outpost = *added;
  // The settler and the guard ship need their research (D108); the empire has both unless asked not to.
  if (_researched && (!universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::SettlerShip) ||
                      !universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::GuardShip)))
  {
    throw std::logic_error("The research was refused.");
  }
  return game;
}

[[nodiscard]] bool Refused(const std::expected<std::size_t, ShipRefusal>& _result, ShipRefusal _why)
{
  return !_result.has_value() && _result.error() == _why;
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

/// When a flying ship's flight arrives.
[[nodiscard]] SimTime ArrivalOf(const GameLogic::Ship& _ship)
{
  if (!_ship.flight.has_value())
  {
    throw std::logic_error("The ship is not flying.");
  }
  return _ship.flight->arrival;
}

/// A ship's flight, from its departure to its arrival, in seconds.
[[nodiscard]] double FlightSeconds(const GameLogic::Ship& _ship)
{
  if (!_ship.flight.has_value())
  {
    throw std::logic_error("The ship is not flying.");
  }
  return (_ship.flight->arrival - _ship.flight->departure).InSeconds();
}

/// A raider of _points that leaves its home on Veil now for the base on Cradle, at _odds or the
/// default; it arrives in about three and a half hours.
CommonLogic::ForceId SendRaider(Game& _game, std::int32_t _points, std::optional<CommonLogic::AcceptedOdds> _odds)
{
  _game.universe.SetHostile(EMPIRE, RAIDERS);
  const std::optional<CommonLogic::ForceId> raider = _game.universe.AddForceInFlight(
    RAIDERS, _points, _game.Veil(), _game.Cradle(), _game.universe.Now(), {CommonLogic::MILLI_G_PER_G, std::nullopt});
  if (!raider.has_value() || !_game.universe.SetHome(*raider, _game.Veil()) ||
      (_odds.has_value() && !_game.universe.SetAcceptedOdds(*raider, *_odds)))
  {
    throw std::logic_error("The raider was refused.");
  }
  return *raider;
}

/// What Halla told its seat of the last fight there (D427).
[[nodiscard]] std::optional<CommonLogic::SettlementFight> FightTold(Game& _game)
{
  const CommonLogic::SettlementReading* const reading = _game.universe.View(_game.seat).FindSettlement(_game.Cradle());
  return reading != nullptr ? reading->report.fight : std::nullopt;
}

void AssertFight(const CommonLogic::SettlementFight& _expected, Game& _game)
{
  const std::optional<CommonLogic::SettlementFight> told = FightTold(_game);
  Assert::IsTrue(told.has_value());
  CommonLogic::SettlementFight expected = _expected;
  expected.at = told.value_or(expected).at;
  Assert::IsTrue(told == expected);
}

/// The first days of ships at a base, each step given at its time: what the catch-up test plays.
void Step(Game& _game, int _step)
{
  bool done = true;
  switch (_step)
  {
  case 0:
    done = _game.Order(ShipKind::Survey).has_value() && _game.Order(ShipKind::Settler).has_value() &&
           _game.universe.DispatchTrader(_game.outpost, Body(_game.universe, "Tuve"), {{0, 40}, {60, 0}}).has_value();
    break;
  case 1:
    done = _game.universe.SendShip(1, _game.Veil(), ShipErrand::Survey).has_value() &&
           _game.universe.SendShip(2, _game.Veil(), ShipErrand::Found).has_value() && _game.Order(ShipKind::Guard).has_value();
    break;
  case 2:
    done = _game.universe.SendShip(1, Body(_game.universe, "Tuve"), ShipErrand::Survey).has_value();
    break;
  default:
    break;
  }
  if (!done)
  {
    throw std::logic_error("A step of the first days was refused.");
  }
}

[[nodiscard]] Game PlayFirstDays(const std::vector<SimDuration>& _reloads)
{
  const std::vector<SimDuration> steps = {SimDuration::Minutes(0), SimDuration::Hours(7), SimDuration::Days(1)};
  const SimDuration until = SimDuration::Days(4);
  Game game = MakeGame(Levels(2, 2, 1));
  std::size_t reload = 0;
  const auto runTo = [&](SimDuration _to)
  {
    for (; reload < _reloads.size() && _reloads[reload] <= _to; ++reload)
    {
      game.At(_reloads[reload]);
      game.universe = SaveAndLoad(game.universe);
    }
    game.At(_to);
  };
  for (std::size_t step = 0; step < steps.size(); ++step)
  {
    runTo(steps[step]);
    Step(game, static_cast<int>(step));
  }
  runTo(until);
  return game;
}

} // namespace

TEST_CLASS(ShipTests)
{
public:
  // MvpPlan SA.3, 3.1: each ship builds in its time, one at a time, and is paid for when ordered.
  TEST_METHOD(EachShipBuildsInItsTime)
  {
    Game game = MakeGame(Levels(2, 2, 1));
    Assert::IsTrue(game.Order(ShipKind::Survey).value_or(9) == 0);
    Assert::IsTrue(game.Order(ShipKind::Settler).value_or(9) == 1);
    Assert::AreEqual(std::int64_t{1'500 - 40 - 400}, game.Materials());
    Assert::AreEqual(std::int64_t{600 - 10 - 100}, game.Propellant());

    game.At(SimDuration::Minutes(20) - SimDuration::Milliseconds(1));
    Assert::IsTrue(game.universe.Ships().empty());
    game.At(SimDuration::Minutes(20));
    Assert::AreEqual(std::size_t{1}, game.universe.Ships().size());
    Assert::IsTrue(game.ShipAt(0).kind == ShipKind::Survey && game.ShipAt(0).state == GameLogic::ShipState::Docked);
    Assert::IsTrue(game.ShipAt(0).body == game.Cradle());

    // The settler starts when the survey ship is done, and takes six hours.
    game.At(SimDuration::Minutes(20) + SimDuration::Hours(6) - SimDuration::Milliseconds(1));
    Assert::AreEqual(std::size_t{1}, game.universe.Ships().size());
    game.At(SimDuration::Minutes(20) + SimDuration::Hours(6));
    Assert::AreEqual(std::size_t{2}, game.universe.Ships().size());
    Assert::IsTrue(game.ShipAt(1).kind == ShipKind::Settler);

    // The guard ship takes twelve hours, and is a force of one point docked at its base (D123).
    const SimDuration ordered = SimDuration::Minutes(20) + SimDuration::Hours(6);
    Assert::IsTrue(game.Order(ShipKind::Guard).has_value());
    game.At(ordered + SimDuration::Hours(12) - SimDuration::Milliseconds(1));
    Assert::AreEqual(std::size_t{2}, game.universe.Ships().size());
    game.At(ordered + SimDuration::Hours(12));
    Assert::AreEqual(std::size_t{3}, game.universe.Ships().size());
    const GameLogic::Ship& guard = game.ShipAt(2);
    Assert::IsTrue(guard.kind == ShipKind::Guard && guard.force.has_value());
    const CommonLogic::ForceId guardForce = guard.force.value_or(CommonLogic::ForceId{});
    Assert::AreEqual(1, game.universe.Truth().ForceAt(guardForce).strengthPoints);
    Assert::IsTrue(game.universe.Truth().DockedAt(guardForce, game.universe.Now()) == game.Cradle());
    Assert::IsTrue(game.universe.ShipQueue(game.outpost).empty());
  }

  // A ship needs its Shipyard level (3.1): the survey ship Shipyard 1, the settler and the guard ship
  // Shipyard 2. A trader's ship is not built at all.
  TEST_METHOD(AShipIsRefusedWithoutItsShipyardLevel)
  {
    Game none = MakeGame(Levels(1, 0));
    Assert::IsTrue(Refused(none.Order(ShipKind::Survey), ShipRefusal::ShipyardTooLow));
    Assert::IsTrue(Refused(none.Order(ShipKind::Trader), ShipRefusal::NotBuiltHere));
    Assert::IsTrue(Refused(none.universe.OrderShip(7, ShipKind::Survey), ShipRefusal::NoSuchOutpost));

    Game first = MakeGame(Levels(1, 1));
    Assert::IsTrue(Refused(first.Order(ShipKind::Settler), ShipRefusal::ShipyardTooLow));
    Assert::IsTrue(Refused(first.Order(ShipKind::Guard), ShipRefusal::ShipyardTooLow));
    Assert::IsTrue(first.Order(ShipKind::Survey).has_value());
    Assert::IsTrue(first.universe.IsShipUnlocked(EMPIRE, ShipKind::Settler));

    Game second = MakeGame(Levels(1, 2));
    Assert::IsTrue(second.Order(ShipKind::Settler).has_value());
    Assert::IsTrue(second.Order(ShipKind::Guard).has_value());
  }

  // The settler needs the Settler ship item and the guard ship the Guard ship item (D108); the
  // survey ship needs no research. A Shipyard refuses a locked kind.
  TEST_METHOD(AShipIsRefusedWithoutItsResearch)
  {
    Game game = MakeGame(Levels(1, 2), 150, 60, false);
    Assert::IsFalse(game.universe.IsShipUnlocked(EMPIRE, ShipKind::Settler));
    Assert::IsFalse(game.universe.IsShipUnlocked(EMPIRE, ShipKind::Guard));
    Assert::IsTrue(game.universe.IsShipUnlocked(EMPIRE, ShipKind::Survey));
    Assert::IsTrue(Refused(game.Order(ShipKind::Settler), ShipRefusal::NotResearched));
    Assert::IsTrue(Refused(game.Order(ShipKind::Guard), ShipRefusal::NotResearched));
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());

    Assert::IsTrue(game.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::SettlerShip));
    Assert::IsFalse(game.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::SettlerShip));
    Assert::IsTrue(game.Order(ShipKind::Settler).has_value());
    Assert::IsTrue(Refused(game.Order(ShipKind::Guard), ShipRefusal::NotResearched));
  }

  // Berths limit the ships a base supports (D97): Command's two, and a Dock's beyond them. A ship
  // away holds its berth; one ordered holds it from the order.
  TEST_METHOD(AShipIsRefusedWithoutAFreeBerth)
  {
    Game game = MakeGame(Levels(2, 1));
    Assert::AreEqual(2, game.universe.BerthsOf(game.outpost));
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    Assert::IsTrue(Refused(game.Order(ShipKind::Survey), ShipRefusal::QueueFull));
    game.At(SimDuration::Hours(1));
    Assert::AreEqual(2, game.universe.BerthsUsed(game.outpost));
    Assert::IsTrue(Refused(game.Order(ShipKind::Survey), ShipRefusal::NoFreeBerth));
    Assert::IsTrue(game.universe.SendShip(0, game.Veil()).has_value());
    Assert::IsTrue(Refused(game.Order(ShipKind::Survey), ShipRefusal::NoFreeBerth));

    Game docked = MakeGame(Levels(2, 1, 1));
    Assert::AreEqual(4, docked.universe.BerthsOf(docked.outpost));
    for (int ship = 0; ship < 4; ++ship)
    {
      Assert::IsTrue(docked.Order(ShipKind::Survey).has_value());
      docked.At(SimDuration::Hours(ship + 1));
    }
    Assert::IsTrue(Refused(docked.Order(ShipKind::Survey), ShipRefusal::NoFreeBerth));
  }

  // A ship is paid for when it is ordered, from above the reserves (D45, D126), and an order is
  // refused, with nothing paid, when the stores do not hold its cost.
  TEST_METHOD(AShipIsRefusedWhenGoodsAreShort)
  {
    // Command's reserve is 30 materials and 15 propellant: 69 materials leave 39 above it.
    Game game = MakeGame(Levels(1, 2), 69, 60);
    Assert::IsTrue(Refused(game.Order(ShipKind::Settler), ShipRefusal::GoodsShort));
    Assert::AreEqual(std::int64_t{690}, game.Materials());
    Assert::AreEqual(std::int64_t{600}, game.Propellant());
    Assert::IsTrue(game.Order(ShipKind::Guard).has_value());
  }

  // A canceled ship gives back all of its cost while it waits, and half once it is under way (D126);
  // the next starts at once.
  TEST_METHOD(ACanceledShipGivesBackItsCost)
  {
    Game game = MakeGame(Levels(2, 2, 1));
    Assert::IsTrue(game.Order(ShipKind::Guard).has_value());
    Assert::IsTrue(game.Order(ShipKind::Settler).has_value());
    game.At(SimDuration::Hours(1));
    const std::int64_t materials = game.Materials();
    const std::int64_t propellant = game.Propellant();

    const auto waiting = game.universe.CancelShip(game.outpost, 1);
    Assert::IsTrue(waiting.has_value() && *waiting == CommonLogic::ModuleCost{400, 100});
    Assert::AreEqual(materials + 400, game.Materials());
    Assert::AreEqual(propellant + 100, game.Propellant());

    const auto underWay = game.universe.CancelShip(game.outpost, 0);
    Assert::IsTrue(underWay.has_value() && *underWay == CommonLogic::ModuleCost{150, 0});
    Assert::IsTrue(game.universe.ShipQueue(game.outpost).empty());
    Assert::IsFalse(game.universe.CancelShip(game.outpost, 0).has_value());
    game.At(SimDuration::Days(1));
    Assert::IsTrue(game.universe.Ships().empty());

    // The next order starts as soon as the one under way is canceled.
    Assert::IsTrue(game.Order(ShipKind::Guard).has_value());
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    Assert::IsTrue(game.universe.CancelShip(game.outpost, 0).has_value());
    Assert::IsTrue(game.universe.ShipQueue(game.outpost)[0].completion.has_value());
    game.At(SimDuration::Days(1) + SimDuration::Minutes(20));
    Assert::AreEqual(std::size_t{1}, game.universe.Ships().size());
    Assert::IsTrue(game.ShipAt(0).kind == ShipKind::Survey);
  }

  // 3.1: Cradle to Veil, 400,000 km, takes 3 h 33 at 1 g and 6 h 29 at 0.3 g.
  TEST_METHOD(CradleToVeilMatchesTheTables)
  {
    Game game = MakeGame(Levels(2, 2, 1));
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    Assert::IsTrue(game.Order(ShipKind::Settler).has_value());
    game.At(SimDuration::Hours(7));
    const std::int64_t propellant = game.Propellant();

    const auto survey = game.universe.SendShip(0, game.Veil());
    Assert::IsTrue(survey.has_value());
    Assert::AreEqual(3.0 * 3'600.0 + 33.0 * 60.0, FlightSeconds(game.ShipAt(0)), 60.0);
    const auto settler = game.universe.SendShip(1, game.Veil());
    Assert::IsTrue(settler.has_value());
    Assert::AreEqual(6.0 * 3'600.0 + 29.0 * 60.0, FlightSeconds(game.ShipAt(1)), 60.0);
    // Each pays the listed cost of one point inside a group: 0.2 at 1 g, 0.1 at 0.3 g.
    Assert::AreEqual(propellant - 3, game.Propellant());

    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Cradle(), ShipErrand::Move) == SendRefusal::NotDocked);
    game.AtTime(*survey - SimDuration::Milliseconds(1));
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Flying);
    game.AtTime(*survey);
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Docked && game.ShipAt(0).body == game.Veil());
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Veil(), ShipErrand::Move) == SendRefusal::AlreadyThere);
    // D233: a survey finds only what the empire does not know: not its own base, nor what it surveyed.
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Cradle(), ShipErrand::Survey) == SendRefusal::Settled);
    Assert::IsFalse(game.universe.SendRefusalAt(0, game.Cradle(), ShipErrand::Move).has_value());
    game.AtTime(*settler);
    Assert::IsTrue(game.ShipAt(1).state == GameLogic::ShipState::Docked && game.ShipAt(1).body == game.Veil());
  }

  // D425: the Low-thrust drive sends a ship slower and cheaper than it is built for, and the Hard-burn drive a
  // settler faster and dearer. Each is refused until it is researched, and a ship's own thrust never is.
  TEST_METHOD(TheDrivesSendAShipSlowerOrFaster)
  {
    Game game = MakeGame(Levels(2, 2, 1));
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    Assert::IsTrue(game.Order(ShipKind::Settler).has_value());
    game.At(SimDuration::Hours(7));
    const auto why = [&](std::uint32_t _ship, std::int32_t _thrustMilliG)
    { return game.universe.SendRefusalAt(_ship, game.Far(), ShipErrand::Move, _thrustMilliG); };
    Assert::IsFalse(why(0, CommonLogic::OWN_THRUST).has_value() || why(0, 1'000).has_value() || why(1, 300).has_value());
    Assert::IsTrue(why(0, 300) == SendRefusal::DriveNeeded && why(1, 100) == SendRefusal::DriveNeeded);
    Assert::IsTrue(why(1, 1'000) == SendRefusal::DriveNeeded);
    Assert::IsFalse(game.universe.SendShip(0, game.Far(), ShipErrand::Move, CommonLogic::Temperament::Steady, 100).has_value());

    Assert::IsTrue(game.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::LowThrustDrive));
    Assert::IsFalse(why(0, 300).has_value() || why(0, 100).has_value() || why(1, 100).has_value());
    Assert::IsTrue(why(1, 1'000) == SendRefusal::DriveNeeded, L"The other drive's");
    Assert::IsTrue(game.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::HardBurnDrive));
    Assert::IsFalse(why(1, 1'000).has_value());
    Assert::IsTrue(why(0, 500) == SendRefusal::DriveNeeded || why(0, 500) == SendRefusal::NoFlight);

    // What each costs and takes, against the same ship sent as it is built.
    struct Leg
    {
      SimTime lands;
      std::int64_t paidTenths = 0;
    };
    const auto send = [&](std::uint32_t _ship, std::int32_t _thrustMilliG)
    {
      GameLogic::Universe copy = SaveAndLoad(game.universe);
      const std::int64_t held = copy.PoolAmountTenths(game.propellant);
      const auto lands = copy.SendShip(_ship, game.Far(), ShipErrand::Move, CommonLogic::Temperament::Steady, _thrustMilliG);
      if (!lands.has_value())
      {
        throw std::logic_error("The ship was not sent.");
      }
      // The flight's thrust is kept in the save, so it lands when it was to.
      GameLogic::Universe loaded = SaveAndLoad(copy);
      static_cast<void>(loaded.AdvanceTo(*lands - SimDuration::Milliseconds(1)));
      Assert::IsTrue(loaded.Ships()[_ship].state == GameLogic::ShipState::Flying);
      static_cast<void>(loaded.AdvanceTo(*lands));
      Assert::IsTrue(loaded.Ships()[_ship].state == GameLogic::ShipState::Docked && loaded.Ships()[_ship].body == game.Far());
      return Leg{*lands, held - copy.PoolAmountTenths(game.propellant)};
    };
    const Leg built = send(0, CommonLogic::OWN_THRUST);
    const Leg slow = send(0, 100);
    Assert::IsTrue(slow.lands > built.lands && slow.paidTenths < built.paidTenths);
    const Leg settler = send(1, CommonLogic::OWN_THRUST);
    const Leg hard = send(1, 1'000);
    Assert::IsTrue(hard.lands < settler.lands && hard.paidTenths > settler.paidTenths);
    Assert::IsTrue(hard.lands == built.lands, L"1 g is 1 g, whatever flies at it");
  }

  // The same through a seat's order: it carries the thrust, and one whose drive is missing comes back refused.
  TEST_METHOD(ASendOrderCarriesItsThrust)
  {
    Game game = MakeGame(Levels(2, 2, 1));
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    game.At(SimDuration::Hours(7));
    CommonLogic::OrderRequest request{CommonLogic::OrderKind::SendShip, game.region};
    request.ship = 0;
    request.site = game.Far();
    request.errand = ShipErrand::Move;
    request.thrustMilliG = 300;
    const std::optional<std::uint64_t> refused = game.universe.Submit(game.seat, request);
    game.AtTime(game.universe.Now() + SimDuration::Minutes(1));
    const auto record = game.universe.View(game.seat).FindOrder(refused.value_or(0));
    Assert::IsTrue(record != nullptr && record->sendRefusal == SendRefusal::DriveNeeded);
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Docked);

    Assert::IsTrue(game.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::LowThrustDrive));
    Assert::IsTrue(game.universe.Submit(game.seat, request).has_value());
    game.universe = SaveAndLoad(game.universe);
    game.AtTime(game.universe.Now() + SimDuration::Minutes(1));
    const std::optional<CommonLogic::Flight>& flight = game.ShipAt(0).flight;
    Assert::IsTrue(flight.has_value() && flight->profile.thrustMilliG == 300);
  }

  // S3.2: a survey's report leaves the body when the ship gets there, and the seat hears of it only
  // when the light arrives: 1.3 s from Veil, and about twenty minutes from a far body.
  TEST_METHOD(TheSurveyReportArrivesAfterItsLightDelay)
  {
    Game game = MakeGame(Levels(2, 1, 1));
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    game.At(SimDuration::Hours(1));

    const struct
    {
      std::uint32_t ship;
      CommonLogic::BodyId body;
    } legs[] = {{0, game.Veil()}, {1, game.Far()}};
    for (std::size_t leg = 0; leg < 2; ++leg)
    {
      const auto arrives = game.universe.SendShip(legs[leg].ship, legs[leg].body, ShipErrand::Survey);
      Assert::IsTrue(arrives.has_value());
      game.AtTime(*arrives);
      Assert::AreEqual(leg + 1, game.universe.Surveys().size());
      const GameLogic::SurveyRecord& made = game.universe.Surveys()[leg];
      Assert::IsTrue(made.report.body == legs[leg].body && made.report.surveyed == *arrives && !made.report.settledBy.has_value());
      Assert::IsFalse(made.heard.has_value());
      Assert::IsTrue(game.universe.View(game.seat).FindSurvey(legs[leg].body) == nullptr);

      // The light takes the distance between the body as the report leaves and Halla as it arrives.
      const double lightSeconds = CommonLogic::Distance(game.universe.System().BodyPositionAt(legs[leg].body, arrives->InSeconds()),
                                                        game.universe.System().BodyPositionAt(game.Cradle(), arrives->InSeconds())) /
                                  CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
      game.AtTime(*arrives + SimDuration::Days(1));
      Assert::IsTrue(game.universe.Surveys()[leg].heard.has_value());
      const SimTime heard = game.universe.Surveys()[leg].heard.value_or(SimTime{});
      Assert::AreEqual(lightSeconds, (heard - *arrives).InSeconds(), 1.0);
      const CommonLogic::SurveyReading* reading = game.universe.View(game.seat).FindSurvey(legs[leg].body);
      Assert::IsTrue(reading != nullptr && reading->received == heard && reading->report == made.report);
    }
    const auto delay = [&](std::size_t _survey)
    {
      const GameLogic::SurveyRecord& survey = game.universe.Surveys()[_survey];
      return survey.heard.value_or(SimTime{}) - survey.report.surveyed;
    };
    Assert::AreEqual(1.33, delay(0).InSeconds(), 0.01);
    Assert::IsTrue(delay(1) > SimDuration::Minutes(15));
    // D233: Veil is surveyed, so the ship at the far body may go there and not survey it again.
    Assert::IsTrue(game.universe.SendRefusalAt(1, game.Veil(), ShipErrand::Survey) == SendRefusal::Surveyed);
    Assert::IsTrue(game.universe.SendRefusalAt(1, game.Veil(), ShipErrand::Move) != SendRefusal::Surveyed);
  }

  // 3.1, D21: a settler founds a settlement on Veil two days after it lands. Veil's outpost has
  // fewer sites (D314), and its settlement is in the home region and shares its stores.
  TEST_METHOD(FoundingOnVeilTakesTwoDaysAndSharesThePool)
  {
    Game game = MakeGame(Levels(2, 2, 1));
    Assert::IsTrue(game.Order(ShipKind::Settler).has_value());
    game.At(SimDuration::Hours(6));
    Assert::AreEqual(1, game.universe.BerthsUsed(game.outpost));
    const auto lands = game.universe.SendShip(0, game.Veil(), ShipErrand::Found);
    Assert::IsTrue(lands.has_value());
    // What the home's own shares give a pool: its works make by their runs and their ground (C-59).
    const auto home = [&](std::uint32_t _pool)
    {
      std::int64_t rate = 0;
      for (const GameLogic::Share& share : game.universe.Truth().SettlementAt(game.settlement).shares)
      {
        rate += share.pool == _pool ? share.ratePerDayTenths : 0;
      }
      return rate;
    };

    const SimTime founded = *lands + SimDuration::Days(2);
    game.AtTime(founded - SimDuration::Milliseconds(1));
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Founding);
    Assert::IsFalse(game.universe.Truth().SettlementAtBody(game.Veil()).has_value());
    Assert::AreEqual(std::size_t{1}, game.universe.Outposts().size());

    game.AtTime(founded);
    const std::optional<GameLogic::SettlementId> atVeil = game.universe.Truth().SettlementAtBody(game.Veil());
    Assert::IsTrue(atVeil.has_value());
    const GameLogic::SettlementId veil = atVeil.value_or(GameLogic::SettlementId{});
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Gone);
    Assert::AreEqual(0, game.universe.BerthsUsed(game.outpost));
    const GameLogic::Settlement& settlement = game.universe.Truth().SettlementAt(veil);
    Assert::IsTrue(settlement.region == game.region && settlement.empire == EMPIRE);
    Assert::IsTrue(game.universe.StoreOf(settlement.region, CommonLogic::Resource::Materials) == game.materials);

    Assert::AreEqual(std::size_t{2}, game.universe.Outposts().size());
    const GameLogic::Outpost& outpost = game.universe.Outposts()[1];
    Assert::IsTrue(outpost.SettlementOf() == veil);
    Assert::AreEqual(1, outpost.Level(ModuleKind::Command));
    Assert::AreEqual(4, outpost.Sites());
    Assert::AreEqual(4, outpost.CommandHighestLevel());
    // Veil's industry uses a unit of the shared propellant a day.
    Assert::AreEqual(home(game.propellant) - 10, game.universe.PoolRatePerDayTenths(game.propellant));

    // Veil builds into, and pays from, the home region's stores.
    const std::int64_t materials = game.Materials();
    Assert::IsTrue(game.universe.OrderBuild(1, ModuleKind::Mine, 1).has_value());
    Assert::AreEqual(materials - 20, game.Materials());
    game.AtTime(founded + SimDuration::Minutes(8));
    Assert::AreEqual(home(game.propellant) - 10, game.universe.PoolRatePerDayTenths(game.propellant));
    // Veil's Mine 1 makes the plain rate: it stands on no ground (D375, D392).
    Assert::AreEqual(home(game.materials) + 60, game.universe.PoolRatePerDayTenths(game.materials));
  }

  // D90: founding outside the home bound group needs the charter, which is stage B's.
  TEST_METHOD(FoundingOutsideTheHomeGroupIsRefused)
  {
    Game game = MakeGame(Levels(2, 2, 1));
    Assert::IsTrue(game.Order(ShipKind::Settler).has_value());
    Assert::IsTrue(game.Order(ShipKind::Survey).has_value());
    game.At(SimDuration::Hours(7));
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Found) == SendRefusal::OutsideHomeGroup);
    Assert::IsFalse(game.universe.SendShip(0, game.Far(), ShipErrand::Found).has_value());
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Docked);
    Assert::IsTrue(game.universe.SendRefusalAt(0, Body(game.universe, "Tuve"), ShipErrand::Found) == std::nullopt);
    // A body that holds a settlement cannot be founded on; only a settler founds, and only a survey
    // ship surveys.
    Assert::IsTrue(game.universe.SendRefusalAt(1, game.Veil(), ShipErrand::Found) == SendRefusal::WrongKind);
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Veil(), ShipErrand::Survey) == SendRefusal::WrongKind);
    Assert::IsTrue(game.universe.SendRefusalAt(5, game.Veil(), ShipErrand::Move) == SendRefusal::NoSuchShip);
  }

  // D97: Defences add their dug-in points to the guard's fight at its base. A raider of one point
  // against the guard ship's one: without Defences both are lost; with Defences 1 the raider is.
  TEST_METHOD(DefensesAddToAFightAtTheOutpost)
  {
    for (const std::int32_t defenses : {0, 1})
    {
      Game game = MakeGame(Levels(2, 2, 0, defenses));
      Assert::AreEqual(CommonLogic::DefensesDugInPoints(defenses), game.universe.Truth().SettlementAt(game.settlement).dugInPoints);
      Assert::IsTrue(game.Order(ShipKind::Guard).has_value());
      game.At(SimDuration::Hours(12));
      const CommonLogic::ForceId guard = game.ShipAt(0).force.value_or(CommonLogic::ForceId{});

      game.universe.SetHostile(EMPIRE, RAIDERS);
      const std::optional<CommonLogic::ForceId> flying = game.universe.AddForceInFlight(
        RAIDERS, 1, game.Veil(), game.Cradle(), game.universe.Now(), {CommonLogic::MILLI_G_PER_G, std::nullopt});
      Assert::IsTrue(flying.has_value());
      const CommonLogic::ForceId raider = flying.value_or(CommonLogic::ForceId{});
      Assert::IsTrue(game.universe.SetAcceptedOdds(raider, CommonLogic::AcceptedOdds::Any));
      game.At(SimDuration::Hours(17));

      const GameLogic::World& world = game.universe.Truth();
      Assert::AreEqual(0, world.ForceAt(raider).strengthPoints);
      Assert::AreEqual(defenses == 0 ? 0 : 1, world.ForceAt(guard).strengthPoints);
      Assert::AreEqual(defenses == 0, game.universe.IsShipLost(0));
    }

    // A settlement with no base keeps section 13's one dug-in point.
    Assert::AreEqual(CommonLogic::DUG_IN_POINTS, GameLogic::Settlement{}.dugInPoints);
    Assert::AreEqual(5, CommonLogic::DefensesDugInPoints(5));
    Assert::AreEqual(0, CommonLogic::DefensesDugInPoints(6));
  }

  // D135: a base's Defences defend it with their dug-in points when no ship stands there. The raider
  // decides first, at its odds; a raid stronger than the walls besieges the base. A settlement with
  // no base keeps section 13's rule, where dug-in points add only to a guard.
  TEST_METHOD(TheWallsDefendABaseWithNoGuard)
  {
    // A raider of _points from its home on Veil, at _odds, and whether the base is besieged once it
    // is there.
    const auto raid = [](Game& _game, std::int32_t _points, std::optional<CommonLogic::AcceptedOdds> _odds)
    {
      _game.universe.SetHostile(EMPIRE, RAIDERS);
      const std::optional<CommonLogic::ForceId> raider = _game.universe.AddForceInFlight(
        RAIDERS, _points, _game.Veil(), _game.Cradle(), _game.universe.Now(), {CommonLogic::MILLI_G_PER_G, std::nullopt});
      Assert::IsTrue(raider.has_value() && _game.universe.SetHome(*raider, _game.Veil()));
      if (_odds.has_value())
      {
        Assert::IsTrue(_game.universe.SetAcceptedOdds(*raider, *_odds));
      }
      _game.At(SimDuration::Hours(6));
      return std::pair{*raider, _game.universe.Truth().SettlementAt(_game.settlement).siegeSince.has_value()};
    };

    // Defences 1 alone turn back a 1-point raider. At 3:2 it fights walls of its own strength, and
    // loses its point to walls that were there first; the base is not besieged.
    Game walls = MakeGame(Levels(2, 0, 0, 1));
    Assert::IsTrue(walls.universe.Truth().SettlementAt(walls.settlement).walled);
    const auto [scout, scoutBesieges] = raid(walls, 1, std::nullopt);
    Assert::IsFalse(scoutBesieges);
    Assert::AreEqual(0, walls.universe.Truth().ForceAt(scout).strengthPoints);

    // Defences 2 alone count two: at 3:2 the same raider refuses battle and goes home, whole.
    Game higher = MakeGame(Levels(2, 0, 0, 2));
    const auto [refused, refusedBesieges] = raid(higher, 1, std::nullopt);
    Assert::IsFalse(refusedBesieges);
    Assert::AreEqual(1, higher.universe.Truth().ForceAt(refused).strengthPoints);

    // Without Defences, and with no guard, the same raider besieges the base.
    Game open = MakeGame(Levels(2, 0, 0, 0));
    Assert::IsTrue(raid(open, 1, std::nullopt).second);

    // A raid stronger than the walls fights them, and besieges the base; the walls lose their point,
    // and with it their level (D136).
    Game stormed = MakeGame(Levels(2, 0, 0, 1));
    const auto [stormer, stormBesieges] = raid(stormed, 3, CommonLogic::AcceptedOdds::Any);
    Assert::IsTrue(stormBesieges);
    Assert::AreEqual(3, stormed.universe.Truth().ForceAt(stormer).strengthPoints);
    Assert::AreEqual(0, stormed.universe.Outposts()[stormed.outpost].Level(ModuleKind::Defenses));

    // With a guard there, its points and the walls' add up, as DefensesAddToAFightAtTheOutpost
    // shows; a settlement with no base has no walls, and a raider besieges it when no guard is there.
    Game arden;
    arden.region = arden.universe.AddRegion(EMPIRE, arden.Cradle());
    const std::optional<GameLogic::SettlementId> plain =
      arden.universe.AddSettlement(EMPIRE, arden.Cradle(), arden.region, CommonLogic::SettlementKind::Home, {});
    Assert::IsTrue(plain.has_value());
    arden.settlement = plain.value_or(GameLogic::SettlementId{});
    Assert::IsFalse(arden.universe.Truth().SettlementAt(arden.settlement).walled);
    Assert::IsTrue(raid(arden, 1, CommonLogic::AcceptedOdds::Any).second);
  }

  // D136: each dug-in point the walls lose in a fight takes the base's Defences down a level. A
  // scout against Defences 1 is destroyed, the walls hold, and Defences fall to 0; Defences 2 make
  // it refuse, and lose nothing.
  TEST_METHOD(AFightAtTheWallsCostsDefencesLevels)
  {
    Game scouted = MakeGame(Levels(2, 0, 0, 1));
    const std::int32_t sitesUsed = scouted.universe.Outposts()[scouted.outpost].SitesUsed();
    const CommonLogic::ForceId scout = SendRaider(scouted, 1, std::nullopt);
    scouted.At(SimDuration::Hours(6));
    const GameLogic::Settlement& place = scouted.universe.Truth().SettlementAt(scouted.settlement);
    Assert::AreEqual(0, scouted.universe.Truth().ForceAt(scout).strengthPoints);
    Assert::IsFalse(place.siegeSince.has_value());
    Assert::AreEqual(0, scouted.universe.Outposts()[scouted.outpost].Level(ModuleKind::Defenses));
    Assert::AreEqual(0, place.dugInPoints);
    Assert::IsTrue(place.walled);

    // Defences take no site (D131), so none is freed at level 0, and level 1 is ordered again with
    // none given, at its cost and time.
    Assert::IsFalse(scouted.universe.Outposts()[scouted.outpost].SiteOf(ModuleKind::Defenses).has_value());
    Assert::AreEqual(sitesUsed, scouted.universe.Outposts()[scouted.outpost].SitesUsed());
    Assert::AreEqual(1, scouted.universe.OrderBuild(scouted.outpost, ModuleKind::Defenses).value_or(0));
    AssertFight({.wallPoints = 1, .wallsLeft = 0, .raiderPoints = 1, .raidersLeft = 0, .fought = true, .held = true}, scouted);

    // Defences 2 make the same scout refuse battle: it goes home whole, and no level is lost.
    Game refused = MakeGame(Levels(2, 0, 0, 2));
    const CommonLogic::ForceId turned = SendRaider(refused, 1, std::nullopt);
    refused.At(SimDuration::Hours(6));
    Assert::AreEqual(1, refused.universe.Truth().ForceAt(turned).strengthPoints);
    Assert::AreEqual(2, refused.universe.Outposts()[refused.outpost].Level(ModuleKind::Defenses));
    Assert::AreEqual(2, refused.universe.Truth().SettlementAt(refused.settlement).dugInPoints);
    AssertFight({.wallPoints = 2, .wallsLeft = 2, .raiderPoints = 1, .raidersLeft = 1, .fought = false, .held = true}, refused);
  }

  // D136: a 2-point raid against Defences 3 alone fights at 3:2. The walls lose half its strength, a
  // point, and one more when the die goes against them; Defences fall to what is left.
  TEST_METHOD(ARaidAgainstDefencesThreeLeavesWhatTheWallsKeep)
  {
    Game game = MakeGame(Levels(2, 0, 0, 3));
    const CommonLogic::ForceId raider = SendRaider(game, 2, std::nullopt);
    game.At(SimDuration::Hours(6));

    // Nothing else in this world draws on the generator, so the die is its first throw.
    NeuronCore::Random random(SEED, STREAM);
    const std::int32_t die = CommonLogic::ThrowDie(random);
    const CommonLogic::FightResult expected = CommonLogic::Fight({3, false, true, 0}, {2, false, false}, die);
    Assert::IsTrue(expected.firstHolds && !expected.decisive);
    Assert::IsTrue(expected.firstLeft == 1 || expected.firstLeft == 2);
    const GameLogic::Settlement& place = game.universe.Truth().SettlementAt(game.settlement);
    Assert::AreEqual(expected.secondLeft, game.universe.Truth().ForceAt(raider).strengthPoints);
    Assert::AreEqual(expected.firstLeft, game.universe.Outposts()[game.outpost].Level(ModuleKind::Defenses));
    Assert::AreEqual(expected.firstLeft, place.dugInPoints);
    Assert::IsFalse(place.siegeSince.has_value());
  }

  // D136: a guard and its walls fight as one, and the losses fall on the guard's ships first, then on
  // the walls (a guess, ADR-032). Against 2 points the fight deals the guard 1, which it takes, and
  // Defences stay at 3; against 4 it deals 2, one to the guard and one to the walls, and they fall to 2.
  // The walls left standing hold the field without her (D443): as strong as the raiders, and there first.
  TEST_METHOD(AGuardTakesTheLossesBeforeTheWalls)
  {
    for (const std::int32_t points : {2, 4})
    {
      Game game = MakeGame(Levels(2, 2, 0, 3));
      Assert::IsTrue(game.Order(ShipKind::Guard).has_value());
      game.At(SimDuration::Hours(12));
      const CommonLogic::ForceId guard = game.ShipAt(0).force.value_or(CommonLogic::ForceId{});
      Assert::AreEqual(1, game.universe.Truth().ForceAt(guard).strengthPoints);

      const CommonLogic::ForceId raider = SendRaider(game, points, CommonLogic::AcceptedOdds::Any);
      game.At(SimDuration::Hours(17));
      const GameLogic::World& world = game.universe.Truth();
      const std::int32_t defenses = points == 2 ? 3 : 2;
      Assert::AreEqual(0, world.ForceAt(guard).strengthPoints);
      Assert::IsTrue(game.universe.IsShipLost(0));
      Assert::AreEqual(points == 2 ? 0 : 2, world.ForceAt(raider).strengthPoints);
      Assert::IsFalse(world.SettlementAt(game.settlement).siegeSince.has_value());
      Assert::AreEqual(defenses, game.universe.Outposts()[game.outpost].Level(ModuleKind::Defenses));
      Assert::AreEqual(defenses, world.SettlementAt(game.settlement).dugInPoints);
      AssertFight({.guardPoints = 1,
                   .guardLeft = 0,
                   .wallPoints = 3,
                   .wallsLeft = defenses,
                   .raiderPoints = points,
                   .raidersLeft = points == 2 ? 0 : 2,
                   .fought = true,
                   .held = true},
                  game);
    }
  }

  // D443: the week-2 raid's 2 points against Defences 2 with a guard ship. She is lost, and the walls,
  // whole behind her, hold the base as they do with no guard at all.
  TEST_METHOD(TheWallsHoldOnWhenTheirLastGuardIsLost)
  {
    for (const std::int32_t guards : {0, 1})
    {
      Game game = MakeGame(Levels(2, 2, 0, 2));
      if (guards > 0)
      {
        Assert::IsTrue(game.Order(ShipKind::Guard).has_value());
      }
      game.At(SimDuration::Hours(12));
      static_cast<void>(SendRaider(game, 2, std::nullopt));
      game.At(SimDuration::Hours(17));
      const GameLogic::Settlement& place = game.universe.Truth().SettlementAt(game.settlement);
      Assert::IsFalse(place.siegeSince.has_value());
      Assert::AreEqual(guards > 0 ? 2 : 1, place.dugInPoints);
      if (guards > 0)
      {
        Assert::IsTrue(game.universe.IsShipLost(0));
      }
    }
  }

  // D136: a Defences build under way when the walls lose a level is canceled as D126 cancels one,
  // with its refund; the player orders the level again.
  TEST_METHOD(AWallLossCancelsADefencesBuild)
  {
    Game game = MakeGame(Levels(2, 0, 0, 1));
    Assert::IsTrue(game.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::DugInDefenses)); // Defences 2 (D133)
    const CommonLogic::ForceId scout = SendRaider(game, 1, std::nullopt);
    game.At(SimDuration::Hours(2));
    Assert::AreEqual(2, game.universe.OrderBuild(game.outpost, ModuleKind::Defenses).value_or(0));
    Assert::IsTrue(game.universe.Outposts()[game.outpost].Queue().front().done.has_value());
    game.At(SimDuration::Hours(6));

    const GameLogic::Outpost& outpost = game.universe.Outposts()[game.outpost];
    Assert::AreEqual(0, game.universe.Truth().ForceAt(scout).strengthPoints);
    Assert::AreEqual(0, outpost.Level(ModuleKind::Defenses));
    Assert::IsTrue(outpost.Queue().empty());
    Assert::IsTrue(outpost.IsConsistent(game.universe.Now()));
  }

  // ADR-005, D136: Defences lowered by a fight, played straight through and again with the game
  // closed and opened before and after the fight, give the same state, and the dug-in points set
  // again on load are those of the lowered level. A settlement with no base loses nothing.
  TEST_METHOD(AWallLossSurvivesSaveAndReload)
  {
    const auto play = [](const std::vector<SimDuration>& _reloads)
    {
      Game game = MakeGame(Levels(2, 0, 0, 3));
      static_cast<void>(SendRaider(game, 2, std::nullopt));
      for (const SimDuration reload : _reloads)
      {
        game.At(reload);
        game.universe = SaveAndLoad(game.universe);
      }
      game.At(SimDuration::Days(1));
      return game;
    };
    const Game straight = play({});
    const Game reloaded = play({SimDuration::Hours(1), SimDuration::Hours(5)});
    Assert::AreEqual(straight.universe.StateHash(), reloaded.universe.StateHash());
    const std::int32_t level = reloaded.universe.Outposts()[reloaded.outpost].Level(ModuleKind::Defenses);
    Assert::IsTrue(level < 3);
    Assert::AreEqual(CommonLogic::DefensesDugInPoints(level), reloaded.universe.Truth().SettlementAt(reloaded.settlement).dugInPoints);
    Assert::AreEqual(straight.universe.Truth().SettlementAt(straight.settlement).dugInPoints,
                     reloaded.universe.Truth().SettlementAt(reloaded.settlement).dugInPoints);

    // Arden's settlements without an outpost keep section 13's one dug-in point through a guard's
    // fight there: they have no walls to lose.
    Game arden;
    arden.region = arden.universe.AddRegion(EMPIRE, arden.Cradle());
    const std::optional<GameLogic::SettlementId> plain =
      arden.universe.AddSettlement(EMPIRE, arden.Cradle(), arden.region, CommonLogic::SettlementKind::Home, {});
    Assert::IsTrue(plain.has_value());
    arden.settlement = plain.value_or(GameLogic::SettlementId{});
    const CommonLogic::ForceId guard = arden.universe.AddForce(EMPIRE, 3, arden.Cradle());
    static_cast<void>(SendRaider(arden, 4, CommonLogic::AcceptedOdds::Any));
    arden.At(SimDuration::Hours(6));
    Assert::IsTrue(arden.universe.Truth().ForceAt(guard).strengthPoints < 3);
    Assert::IsFalse(arden.universe.Truth().SettlementAt(arden.settlement).walled);
    Assert::AreEqual(CommonLogic::DUG_IN_POINTS, arden.universe.Truth().SettlementAt(arden.settlement).dugInPoints);
  }

  // D125: a trader's ship calls from outside, and the goods change hands through the stores when it
  // docks. Then it goes back, and is gone.
  TEST_METHOD(TheTraderDocksAndTheGoodsChangeHands)
  {
    // No Mine, so the materials do not move but by trade.
    Game game = MakeGame(Levels(1, 0, 0, 0, 0, 1), 100, 40);
    const std::optional<std::uint32_t> dispatched =
      game.universe.DispatchTrader(game.outpost, Body(game.universe, "Tuve"), {{0, 40}, {60, 0}});
    Assert::IsTrue(dispatched.has_value());
    const std::uint32_t trader = dispatched.value_or(0);
    Assert::IsFalse(game.universe.DispatchTrader(game.outpost, game.Cradle(), {}).has_value());
    const SimTime docks = ArrivalOf(game.ShipAt(trader));
    Assert::AreEqual(0, game.universe.BerthsUsed(game.outpost));

    game.AtTime(docks - SimDuration::Milliseconds(1));
    Assert::AreEqual(std::int64_t{1'000}, game.Materials());
    const std::int64_t propellant = game.Propellant();
    Assert::IsFalse(game.ShipAt(trader).traded);
    game.AtTime(docks);
    Assert::IsTrue(game.ShipAt(trader).traded);
    Assert::AreEqual(std::int64_t{940}, game.Materials());
    Assert::AreEqual(static_cast<double>(propellant + 40), static_cast<double>(game.Propellant()), 1.0);

    // It leaves for where it came from, and is gone when it is there.
    Assert::IsTrue(game.ShipAt(trader).state == GameLogic::ShipState::Flying);
    game.AtTime(ArrivalOf(game.ShipAt(trader)));
    Assert::IsTrue(game.ShipAt(trader).state == GameLogic::ShipState::Gone);

    // A trader whose price the stores do not hold above their reserves trades nothing.
    Game poor = MakeGame(Levels(1, 0, 0, 0, 0, 1), 33, 40);
    const std::optional<std::uint32_t> second = poor.universe.DispatchTrader(poor.outpost, Body(poor.universe, "Tuve"), {{0, 40}, {60, 0}});
    Assert::IsTrue(second.has_value());
    poor.AtTime(ArrivalOf(poor.ShipAt(second.value_or(0))));
    Assert::IsFalse(poor.ShipAt(second.value_or(0)).traded);
    Assert::AreEqual(std::int64_t{330}, poor.Materials());
  }

  // ADR-005: ships built, sent, founding, surveying and trading, played straight through and again
  // with the game closed and opened on the way, give the same state.
  TEST_METHOD(CatchUpAcrossSaveAndReloadGivesTheSameStateHash)
  {
    const Game straight = PlayFirstDays({});
    const Game reloaded = PlayFirstDays({SimDuration::Minutes(10), SimDuration::Hours(6) + SimDuration::Minutes(21), SimDuration::Hours(13),
                                         SimDuration::Days(1) + SimDuration::Hours(2), SimDuration::Days(2) + SimDuration::Hours(14)});
    Assert::AreEqual(straight.universe.StateHash(), reloaded.universe.StateHash());

    // The first days did what they were meant to: Veil founded, Tuve surveyed, the trade made.
    Assert::IsTrue(straight.universe.Truth().SettlementAtBody(straight.Veil()).has_value());
    Assert::AreEqual(std::size_t{2}, straight.universe.Surveys().size());
    Assert::IsTrue(straight.ShipAt(0).traded);
    Assert::IsTrue(straight.ShipAt(3).kind == ShipKind::Guard);
    Assert::AreEqual(std::size_t{2}, straight.universe.View(straight.seat).Surveys().size());

    // A save holds them all.
    const GameLogic::Universe loaded = SaveAndLoad(straight.universe);
    Assert::AreEqual(straight.universe.StateHash(), loaded.StateHash());
  }
};

} // namespace GameLogicTests
