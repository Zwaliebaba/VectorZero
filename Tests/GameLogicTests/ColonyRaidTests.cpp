#include "pch.h"

#include "Colony.h"
#include "FirstWeek.h"
#include "GovernorPlan.h"
#include "GovernorRequest.h"
#include "Ids.h"
#include "Module.h"
#include "Order.h"
#include "Outpost.h"
#include "PlaceView.h"
#include "RaidPlan.h"
#include "ResearchTree.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Temperament.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
using CommonLogic::ShipErrand;
using CommonLogic::ShipKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Temperament;
using GameLogic::FirstWeekTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261211;
constexpr std::uint64_t STREAM = 5;

[[nodiscard]] CommonLogic::BodyId Body(const GameLogic::Universe& _universe, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _universe.System().FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Valen has no such body.");
  }
  return *body;
}

/// Valen, with a home on Cradle at Command 2, Shipyard 2 and Dock 1, its sensor and the seat there,
/// the settler, the guard ship and the charter researched, and of the first week's raids only B's raid
/// on the colony (SB.10). The colony is founded on Marrow by a settler sent at once.
struct Game
{
  GameLogic::Universe universe{CommonLogic::SystemKind::Valen, SEED, STREAM};
  CommonLogic::PlaceId region;
  std::uint32_t outpost = 0;
  CommonLogic::SeatId seat;
  CommonLogic::BodyId marrow;
  GameLogic::RaiderForces raiders;

  [[nodiscard]] const GameLogic::Colony& Colony() const
  {
    if (universe.Colonies().empty())
    {
      throw std::logic_error("No colony was founded.");
    }
    return universe.Colonies()[0];
  }
  [[nodiscard]] const GameLogic::Settlement& ColonySettlement() const
  {
    return universe.Truth().SettlementAt(universe.Outposts()[Colony().outpost].SettlementOf());
  }
  [[nodiscard]] const GameLogic::Force& Raid() const
  {
    return universe.Truth().ForceAt(raiders.raids.at(0));
  }
  [[nodiscard]] SimTime RaidLands() const
  {
    const GameLogic::Force& raid = Raid();
    if (!raid.flight.has_value())
    {
      throw std::logic_error("The raid is not flying.");
    }
    return raid.flight->arrival;
  }
};

[[nodiscard]] Game MakeGame()
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  const CommonLogic::BodyId cradle = Body(universe, "Cradle");
  game.marrow = Body(universe, "Marrow");
  game.region = universe.AddRegion(GameLogic::PLAYER_EMPIRE, cradle);
  const std::uint32_t materials = universe.AddPool(150 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  const std::uint32_t propellant = universe.AddPool(60 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(game.region, materials) && universe.AssignPool(game.region, propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    universe.AddSettlement(GameLogic::PLAYER_EMPIRE, cradle, game.region, CommonLogic::SettlementKind::Home, {});
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(GameLogic::PLAYER_EMPIRE, cradle);
  if (!assigned || !settlement.has_value() || !seat.has_value() ||
      !universe.AddSensor(GameLogic::PLAYER_EMPIRE, cradle, game.region, GameLogic::PaleHarborReach()).has_value())
  {
    throw std::logic_error("The home was refused.");
  }
  game.seat = *seat;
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

  universe.SetHostile(GameLogic::PLAYER_EMPIRE, GameLogic::RAIDER_EMPIRE);
  GameLogic::RaidPlan plan = GameLogic::FirstWeekRaidPlan(universe.System(), SEED);
  plan.raids = {plan.raids.at(GameLogic::FIRST_WEEK_COLONY_RAID)};
  game.raiders = GameLogic::ApplyFirstWeekRaids(universe, plan);

  if (!universe.OrderShip(game.outpost, ShipKind::Settler).has_value() || !universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(7)))
  {
    throw std::logic_error("The settler was refused.");
  }
  const auto lands = universe.SendShip(0, game.marrow, ShipErrand::Found, Temperament::Steady);
  if (!lands.has_value() || !universe.AdvanceTo(*lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS)) || universe.Colonies().empty())
  {
    throw std::logic_error("The colony was not founded on Marrow.");
  }
  return game;
}

/// A plan order to the colony of _region.
[[nodiscard]] CommonLogic::OrderRequest PlanOrder(CommonLogic::PlaceId _region, const CommonLogic::GovernorPlan& _plan)
{
  CommonLogic::OrderRequest request;
  request.kind = CommonLogic::OrderKind::SetPlan;
  request.recipient = _region;
  request.plan = _plan;
  return request;
}

} // namespace

TEST_CLASS(ColonyRaidTests)
{
public:
  // D150, D213, D431: against a colony whose ruler refused it Defences, and with no guard, the raid lays siege as it lands,
  // and when the outpost's clock runs out sacks it: its output stops for SACK_OUTPUT_STOP_DAYS. While
  // it is stopped its governor builds nothing (StageB.py's "a sacked colony waits"): a plan turned to
  // arm lands, and no Defences are queued until the output resumes, though the stores could pay.
  TEST_METHOD(AColonyThatNeitherDigsInNorIsReinforcedIsSacked)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    const SimTime lands = game.RaidLands();
    Assert::IsTrue(universe.AdvanceTo(lands - SimDuration::Days(2)));
    const std::span<const CommonLogic::GovernorRequest> requests = universe.Requests();
    const auto asked = std::ranges::find_if(requests, &CommonLogic::IsTakenUnanswered);
    Assert::IsTrue(asked != requests.end());
    CommonLogic::OrderRequest refusal;
    refusal.kind = CommonLogic::OrderKind::AnswerRequest;
    refusal.recipient = game.Colony().region;
    refusal.request = static_cast<std::uint32_t>(asked - requests.begin());
    refusal.answer = CommonLogic::RequestAnswer::Refused;
    Assert::IsTrue(universe.Submit(game.seat, refusal).has_value());
    Assert::IsTrue(universe.AdvanceTo(lands + SimDuration::Minutes(1)));
    Assert::AreEqual(0, universe.Outposts()[game.Colony().outpost].Level(ModuleKind::Defenses));
    Assert::IsTrue(game.ColonySettlement().siegeSince.has_value());

    const SimTime sacked = lands + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS) + SimDuration::Minutes(1);
    Assert::IsTrue(universe.AdvanceTo(sacked));
    Assert::IsTrue(game.ColonySettlement().OutputStoppedAt(universe.Now()));
    const std::optional<SimTime> resumes = game.ColonySettlement().outputStoppedUntil;
    Assert::IsTrue(resumes.has_value());

    CommonLogic::GovernorPlan plan = game.Colony().plan;
    plan.dial = CommonLogic::Dial::Arm;
    const std::optional<std::uint64_t> sent = universe.Submit(game.seat, PlanOrder(game.Colony().region, plan));
    const CommonLogic::OrderRecord* record = universe.View(game.seat).FindOrder(sent.value_or(0));
    Assert::IsTrue(record != nullptr);
    const SimTime resumed = resumes.value_or(sacked);
    Assert::IsTrue(record != nullptr && record->drafted.lands < resumed);
    const auto defences = [&] { return universe.Outposts()[game.Colony().outpost].QueuedLevel(ModuleKind::Defenses); };
    Assert::IsTrue(universe.AdvanceTo(resumed - SimDuration::Minutes(1)));
    Assert::IsTrue(game.Colony().plan == plan);
    Assert::AreEqual(0, defences());
    Assert::IsTrue(universe.AdvanceTo(resumed + SimDuration::Minutes(CommonLogic::GOVERNOR_LOOKS_EVERY_MINUTES)));
    Assert::IsTrue(defences() >= 1);
  }

  // D213: a colony dug in behind Defences 1 holds. The seat turns its plan's dial to arm soon after the
  // founding, and the governor builds Defences before the raid lands.
  TEST_METHOD(ADugInColonyHolds)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    CommonLogic::GovernorPlan plan = game.Colony().plan;
    plan.dial = CommonLogic::Dial::Arm;
    Assert::IsTrue(universe.Submit(game.seat, PlanOrder(game.Colony().region, plan)).has_value());

    const SimTime lands = game.RaidLands();
    Assert::IsTrue(universe.AdvanceTo(lands - SimDuration::Minutes(1)));
    Assert::IsTrue(universe.Outposts()[game.Colony().outpost].Level(ModuleKind::Defenses) >= 1);
    Assert::IsTrue(universe.AdvanceTo(lands + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS) + SimDuration::Minutes(1)));
    Assert::IsFalse(game.ColonySettlement().siegeSince.has_value());
    Assert::IsFalse(game.ColonySettlement().OutputStoppedAt(universe.Now()));
  }

  // D213: a colony reinforced by one guard ship from home holds. The guard is built at home and sent
  // to Marrow before the raid lands.
  TEST_METHOD(AReinforcedColonyHolds)
  {
    Game game = MakeGame();
    GameLogic::Universe& universe = game.universe;
    Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(20, 12)));
    Assert::IsTrue(universe.OrderShip(game.outpost, ShipKind::Guard).has_value());
    Assert::IsTrue(universe.AdvanceTo(universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Guard)));
    Assert::AreEqual(std::size_t{2}, universe.Ships().size());
    Assert::IsTrue(universe.Ships()[1].kind == ShipKind::Guard && universe.Ships()[1].state == GameLogic::ShipState::Docked);
    const auto arrives = universe.SendShip(1, game.marrow, ShipErrand::Move);
    Assert::IsTrue(arrives.has_value());

    const SimTime lands = game.RaidLands();
    Assert::IsTrue(arrives.value_or(lands) < lands);
    Assert::IsTrue(universe.AdvanceTo(lands + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS) + SimDuration::Minutes(1)));
    Assert::IsFalse(game.ColonySettlement().siegeSince.has_value());
    Assert::IsFalse(game.ColonySettlement().OutputStoppedAt(universe.Now()));
  }
};

} // namespace GameLogicTests
