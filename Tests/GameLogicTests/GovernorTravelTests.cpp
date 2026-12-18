#include "pch.h"

#include "Colony.h"
#include "Flight.h"
#include "Ids.h"
#include "Module.h"
#include "Outpost.h"
#include "ResearchTree.h"
#include "RulersDesk.h"
#include "RunRecorder.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Temperament.h"
#include "TemperamentPreset.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SendRefusal;
using CommonLogic::ShipErrand;
using CommonLogic::ShipKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Temperament;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261211;
constexpr std::uint64_t STREAM = 7;

[[nodiscard]] CommonLogic::BodyId Body(const GameLogic::Universe& _universe, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _universe.System().FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Valen has no such body.");
  }
  return *body;
}

/// Valen, a home on Cradle with the seat, and a colony on Marrow under a steady governor (SB.3), with no
/// raids: what a new governor is sent to (SB.7).
struct Game
{
  GameLogic::Universe universe{CommonLogic::SystemKind::Valen, SEED, STREAM};
  CommonLogic::PlaceId region;
  std::uint32_t outpost = 0;
  CommonLogic::BodyId cradle;
  CommonLogic::BodyId marrow;

  [[nodiscard]] const GameLogic::Colony& Colony() const
  {
    if (universe.Colonies().empty())
    {
      throw std::logic_error("No colony was founded.");
    }
    return universe.Colonies()[0];
  }
  [[nodiscard]] const GameLogic::Place& ColonyPlace() const
  {
    return universe.Truth().PlaceAt(Colony().region);
  }
  /// Builds a ship of _kind at home, and gives its index once it is docked there.
  [[nodiscard]] std::uint32_t Build(ShipKind _kind)
  {
    if (!universe.OrderShip(outpost, _kind).has_value() ||
        !universe.AdvanceTo(universe.Now() + CommonLogic::ShipBuildDuration(_kind) + SimDuration::Minutes(1)))
    {
      throw std::logic_error("The ship was refused.");
    }
    return static_cast<std::uint32_t>(universe.Ships().size() - 1);
  }
};

[[nodiscard]] Game MakeGame()
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  game.cradle = Body(universe, "Cradle");
  game.marrow = Body(universe, "Marrow");
  game.region = universe.AddRegion(GameLogic::PLAYER_EMPIRE, game.cradle);
  const std::uint32_t materials = universe.AddPool(150 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  const std::uint32_t propellant = universe.AddPool(60 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(game.region, materials) && universe.AssignPool(game.region, propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    universe.AddSettlement(GameLogic::PLAYER_EMPIRE, game.cradle, game.region, CommonLogic::SettlementKind::Home, {});
  if (!assigned || !settlement.has_value() || !universe.AddSeat(GameLogic::PLAYER_EMPIRE, game.cradle).has_value())
  {
    throw std::logic_error("The home was refused.");
  }
  const std::optional<std::uint32_t> added =
    universe.AddOutpost({*settlement, 0, 5, GameLogic::ModuleLevels{2, 1, 1, 0, 0, 0, 2, 0, 0, 1}});
  if (!added.has_value())
  {
    throw std::logic_error("The outpost was refused.");
  }
  game.outpost = *added;
  for (const CommonLogic::ResearchItem item : {CommonLogic::ResearchItem::SettlerShip, CommonLogic::ResearchItem::GuardShip,
                                               CommonLogic::ResearchItem::Freighter, CommonLogic::ResearchItem::GovernorsCharter})
  {
    if (!universe.AddResearched(GameLogic::PLAYER_EMPIRE, item))
    {
      throw std::logic_error("The research was refused.");
    }
  }
  const std::uint32_t settler = game.Build(ShipKind::Settler);
  const auto lands = universe.SendShip(settler, game.marrow, ShipErrand::Found, Temperament::Steady);
  if (!lands.has_value() || !universe.AdvanceTo(*lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS)) || universe.Colonies().empty())
  {
    throw std::logic_error("The colony was not founded on Marrow.");
  }
  return game;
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

/// Whether the colony's governor is of _temperament: its record, its odds and its standing answers.
[[nodiscard]] bool GovernedBy(const Game& _game, Temperament _temperament)
{
  const CommonLogic::TemperamentPreset preset = CommonLogic::PresetOf(_temperament);
  return _game.Colony().temperament == _temperament && _game.ColonyPlace().odds == preset.odds &&
         _game.ColonyPlace().doctrine.standing == preset.doctrine.standing;
}

} // namespace

TEST_CLASS(GovernorTravelTests)
{
public:
  // D113, D157: a survey ship from home carries a bold governor to Marrow. Until it lands the steady one
  // keeps the colony; when it lands, the bold preset replaces the steady one, and the plan stays.
  TEST_METHOD(ANewGovernorTakesTheColonyWhenItsShipLands)
  {
    Game game = MakeGame();
    const CommonLogic::GovernorPlan plan = game.Colony().plan;
    const std::uint32_t survey = game.Build(ShipKind::Survey);
    const auto lands = game.universe.SendShip(survey, game.marrow, ShipErrand::Govern, Temperament::Bold);
    if (!lands.has_value())
    {
      Assert::Fail(L"The new governor was refused.");
      return;
    }
    Assert::AreEqual(std::size_t{1}, game.universe.Passages().size());
    Assert::IsTrue(game.universe.AdvanceTo(*lands - SimDuration::Milliseconds(1)));
    Assert::IsTrue(GovernedBy(game, Temperament::Steady));
    Assert::IsTrue(game.universe.AdvanceTo(*lands + SimDuration::Seconds(1)));
    Assert::IsTrue(GovernedBy(game, Temperament::Bold));
    Assert::IsTrue(game.Colony().plan == plan);
    Assert::IsTrue(game.universe.Passages().empty());
    Assert::IsTrue(game.universe.Ships()[survey].body == game.marrow);
  }

  // SB.12, C-42: the run's log says the governor was replaced, on a line of Events.log after the
  // ship's arrival, at the colony's body, with the new temperament and the old; and recording it
  // changes nothing in the run.
  TEST_METHOD(TheRunsLogSaysWhenAColonysGovernorIsReplaced)
  {
    Game game = MakeGame();
    Game alone = MakeGame();
    GameLogic::RunRecorder recorder(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS,
                                    CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Valen), game.universe.Truth().MessagesSent(),
                                    {}, {});
    game.universe.SetRecorder(&recorder);
    const std::uint32_t survey = game.Build(ShipKind::Survey);
    Assert::AreEqual(survey, alone.Build(ShipKind::Survey));
    const auto lands = game.universe.SendShip(survey, game.marrow, ShipErrand::Govern, Temperament::Bold);
    Assert::IsTrue(lands.has_value() && alone.universe.SendShip(survey, alone.marrow, ShipErrand::Govern, Temperament::Bold) == lands);
    const SimTime landed = lands.value_or(SimTime::Start());
    Assert::IsTrue(game.universe.AdvanceTo(landed + SimDuration::Seconds(1)) && alone.universe.AdvanceTo(landed + SimDuration::Seconds(1)));
    const std::vector<CommonLogic::TrueEventRecord>& events = recorder.Released().events;
    const auto replaced = std::ranges::find(events, std::string("governor-replaced"), &CommonLogic::TrueEventRecord::kind);
    Assert::IsTrue(replaced != events.end(), L"The change of governor is a line of its own");
    Assert::IsTrue(replaced->at == landed);
    Assert::AreEqual(std::string("Marrow"), replaced->where);
    Assert::AreEqual(std::string("a bold governor takes the colony from a steady one, landed by the survey ship"), replaced->detail);
    Assert::IsTrue(replaced != events.begin() && std::prev(replaced)->kind == "ship-arrives" && std::prev(replaced)->at == landed,
                   L"After the ship's arrival");
    Assert::AreEqual(std::size_t{1}, static_cast<std::size_t>(
                                       std::ranges::count(events, std::string("governor-replaced"), &CommonLogic::TrueEventRecord::kind)));
    Assert::IsTrue(game.universe.Save().Bytes() == alone.universe.Save().Bytes(), L"Recording it changes nothing in the run");
  }

  // D113, D157: a new governor sails from home, in a ship of the home base docked there, to the body
  // where a colony is governed.
  TEST_METHOD(ANewGovernorSailsFromHomeToAColony)
  {
    Game game = MakeGame();
    const std::uint32_t survey = game.Build(ShipKind::Survey);
    const CommonLogic::BodyId veil = Body(game.universe, "Veil");
    Assert::IsTrue(game.universe.SendRefusalAt(survey, veil, ShipErrand::Govern) == SendRefusal::NotAColony);
    Assert::IsTrue(game.universe.SendRefusalAt(survey, Body(game.universe, "Tessaly Reach"), ShipErrand::Govern) ==
                   SendRefusal::NotAColony);
    Assert::IsFalse(game.universe.SendRefusalAt(survey, game.marrow, ShipErrand::Govern).has_value());

    // Away from home, it carries none.
    const auto atVeil = game.universe.SendShip(survey, veil);
    Assert::IsTrue(atVeil.has_value() && game.universe.AdvanceTo(atVeil.value_or(game.universe.Now()) + SimDuration::Seconds(1)));
    Assert::IsTrue(game.universe.SendRefusalAt(survey, game.marrow, ShipErrand::Govern) == SendRefusal::NotFromHome);
    Assert::IsTrue(game.universe.Passages().empty());
  }

  // D113: a guard ship carrying a new governor that does not stay where it lands brings no governor,
  // and the old one keeps the colony. Raiders of five points reach Marrow half an hour before the guard
  // does. A guard that fights at any odds is destroyed, and the governor with it; one at the home's odds
  // turns back from five to one, and the governor does not land.
  TEST_METHOD(AGovernorLostOnTheWayLeavesTheOldOne)
  {
    for (const bool fights : {true, false})
    {
      LoseTheGovernor(fights);
    }
  }

  static void LoseTheGovernor(bool _fights)
  {
    Game game = MakeGame();
    const std::uint32_t guard = game.Build(ShipKind::Guard);
    game.universe.SetHostile(GameLogic::PLAYER_EMPIRE, GameLogic::RAIDER_EMPIRE);
    const std::optional<CommonLogic::ForceId> guardForce = game.universe.Ships()[guard].force;
    Assert::IsTrue(guardForce.has_value() && (!_fights || game.universe.SetAcceptedOdds(*guardForce, CommonLogic::AcceptedOdds::Any)));
    const CommonLogic::BodyId veil = Body(game.universe, "Veil");
    // Slow raiders, so that the guard can be sent after them and land just behind them.
    const std::optional<CommonLogic::ForceId> raiders = game.universe.AddForceInFlight(
      GameLogic::RAIDER_EMPIRE, 5, veil, game.marrow, game.universe.Now(), {CommonLogic::MILLI_G_PER_G / 4, std::nullopt});
    if (!raiders.has_value() || !game.universe.SetHome(*raiders, veil) ||
        !game.universe.SetAcceptedOdds(*raiders, CommonLogic::AcceptedOdds::Any))
    {
      Assert::Fail(L"The raiders were refused.");
      return;
    }
    const SimTime raidersLand = game.universe.Truth().ForceAt(*raiders).flight.value_or(CommonLogic::Flight{}).arrival;
    // The guard leaves when a flight from now would land half an hour after the raiders, as near as the
    // moving bodies allow: each try waits out what the last one fell short by.
    const auto guardLandsAt = [&](SimTime _departure)
    {
      const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
        game.universe.System(), game.cradle, game.marrow, _departure, {CommonLogic::ShipThrustMilliG(ShipKind::Guard), std::nullopt});
      return flight.has_value() ? flight->arrival : _departure;
    };
    for (int tries = 0; tries < 8 && guardLandsAt(game.universe.Now()) < raidersLand + SimDuration::Minutes(10); ++tries)
    {
      Assert::IsTrue(
        game.universe.AdvanceTo(game.universe.Now() + (raidersLand + SimDuration::Minutes(30) - guardLandsAt(game.universe.Now()))));
    }

    const auto lands = game.universe.SendShip(guard, game.marrow, ShipErrand::Govern, Temperament::Cautious);
    if (!lands.has_value())
    {
      Assert::Fail(L"The new governor was refused.");
      return;
    }
    Assert::IsTrue(*lands > raidersLand);
    Assert::IsTrue(game.universe.AdvanceTo(*lands + SimDuration::Hours(1)));
    Assert::AreEqual(_fights, game.universe.IsShipLost(guard));
    if (!_fights)
    {
      Assert::IsTrue(game.universe.Truth().DockedAt(*guardForce, game.universe.Now()) != game.marrow);
    }
    Assert::IsTrue(GovernedBy(game, Temperament::Steady));
    Assert::IsTrue(game.universe.Passages().empty());
  }

  // ADR-064: a governor on its way is saved, and a loaded run goes on to land it.
  TEST_METHOD(AGovernorOnItsWayIsSaved)
  {
    Game game = MakeGame();
    const std::uint32_t survey = game.Build(ShipKind::Survey);
    const auto lands = game.universe.SendShip(survey, game.marrow, ShipErrand::Govern, Temperament::Cautious);
    if (!lands.has_value())
    {
      Assert::Fail(L"The new governor was refused.");
      return;
    }
    Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + SimDuration::Hours(1)));
    GameLogic::Universe loaded = SaveAndLoad(game.universe);
    Assert::IsTrue(loaded.StateHash() == game.universe.StateHash());
    Assert::AreEqual(std::size_t{1}, loaded.Passages().size());
    Assert::IsTrue(loaded.Passages()[0] == game.universe.Passages()[0]);
    Assert::IsTrue(loaded.AdvanceTo(*lands + SimDuration::Seconds(1)));
    Assert::IsTrue(loaded.Colonies()[0].temperament == Temperament::Cautious);
  }
};

} // namespace GameLogicTests
