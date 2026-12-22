#include "pch.h"

#include "Colony.h"
#include "Convoy.h"
#include "Flight.h"
#include "GovernorPlan.h"
#include "GuardOrders.h"
#include "Ids.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Supply.h"
#include "Temperament.h"
#include "Tending.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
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
constexpr std::uint64_t STREAM = 4;
constexpr CommonLogic::EmpireId EMPIRE{0};

[[nodiscard]] CommonLogic::BodyId Body(const GameLogic::Universe& _universe, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _universe.System().FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body.");
  }
  return *body;
}

/// ColonyTests' layout, with its Shipyard at _shipyard: an outpost on Halla at Command 3 and Dock 1,
/// its stores full at Command's limits, a seat at Halla, and the settler researched.
struct Game
{
  GameLogic::Universe universe{SEED, STREAM};
  CommonLogic::PlaceId region;
  std::uint32_t materials = 0;
  std::uint32_t propellant = 0;
  std::uint32_t outpost = 0;
  CommonLogic::SeatId seat;
};

[[nodiscard]] Game MakeGame(std::int32_t _shipyard)
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  const CommonLogic::BodyId cradle = Body(universe, "Halla");
  game.region = universe.AddRegion(EMPIRE, cradle);
  game.materials = universe.AddPool(150 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  game.propellant = universe.AddPool(60 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(game.region, game.materials) && universe.AssignPool(game.region, game.propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    universe.AddSettlement(EMPIRE, cradle, game.region, CommonLogic::SettlementKind::Home, {});
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(EMPIRE, cradle);
  if (!assigned || !settlement.has_value() || !seat.has_value())
  {
    throw std::logic_error("The outpost's settlement was refused.");
  }
  game.seat = *seat;
  const std::optional<std::uint32_t> added =
    universe.AddOutpost({*settlement, 0, 5, GameLogic::ModuleLevels{3, 1, 1, 0, 0, 0, _shipyard, 0, 0, 1}});
  if (!added.has_value() || !universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::SettlerShip))
  {
    throw std::logic_error("The outpost was refused.");
  }
  game.outpost = *added;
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

/// A game with Shipyard 3, the charter researched, a colony founded on Vesper Works and a freighter
/// built at home and docked there, as ship 1: the settler was ship 0.
[[nodiscard]] Game ColonyAndFreighter()
{
  Game game = MakeGame(3);
  GameLogic::Universe& universe = game.universe;
  if (!universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::Freighter) ||
      !universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::GovernorsCharter) ||
      !universe.OrderShip(game.outpost, ShipKind::Settler).has_value() || !universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(7)))
  {
    throw std::logic_error("The settler was refused.");
  }
  // The home's works are kept on their runs meanwhile, as a player's visits keep them (C-59).
  const auto lands = universe.SendShip(0, Body(universe, "Vesper Works"), ShipErrand::Found, Temperament::Steady);
  if (lands.has_value())
  {
    TendTo(universe, game.outpost, *lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
  }
  if (!lands.has_value() || universe.Colonies().empty())
  {
    throw std::logic_error("The colony was not founded.");
  }
  if (!universe.OrderShip(game.outpost, ShipKind::Freighter).has_value())
  {
    throw std::logic_error("The freighter was not built.");
  }
  TendTo(universe, game.outpost, universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Freighter));
  if (universe.Ships().size() != 2 || universe.Ships()[1].state != GameLogic::ShipState::Docked)
  {
    throw std::logic_error("The freighter was not built.");
  }
  // The player leaves the home's works on a week's run.
  SetRunsUntil(universe, game.outpost, universe.Now() + SimDuration::Days(7));
  return game;
}

/// A supply-rule order to _region, keeping _keepDays and sending to _sendTo.
[[nodiscard]] CommonLogic::OrderRequest RuleOrder(CommonLogic::PlaceId _region, std::int32_t _keepDays, CommonLogic::PlaceId _sendTo)
{
  CommonLogic::OrderRequest request;
  request.kind = CommonLogic::OrderKind::SetSupplyRule;
  request.recipient = _region;
  request.plan.keepDays = _keepDays;
  request.plan.sendTo = _sendTo;
  return request;
}

/// ColonyAndFreighter's game with Convoy escort researched, one guard ship built at home, as ship 2, and
/// home's order that _escorts of its guards fly with each freighter (D433).
[[nodiscard]] Game WithEscorts(std::int32_t _escorts)
{
  Game game = ColonyAndFreighter();
  GameLogic::Universe& universe = game.universe;
  if (!universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::GuardShip) ||
      !universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::DugInDefenses) ||
      !universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::ConvoyEscort) ||
      !universe.KeepDiscoverySites(EMPIRE, Body(universe, "Halla"), Body(universe, "Vesper Works")) ||
      !universe.OrderShip(game.outpost, ShipKind::Guard).has_value() ||
      !universe.AdvanceTo(universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Guard)))
  {
    throw std::logic_error("The guard ship was refused.");
  }
  CommonLogic::OrderRequest order;
  order.kind = CommonLogic::OrderKind::SetGuardOrders;
  order.recipient = game.region;
  order.guards.escorts = _escorts;
  if (!universe.Submit(game.seat, order).has_value() || !universe.AdvanceTo(universe.Now() + SimDuration::Minutes(1)))
  {
    throw std::logic_error("The guards' order was refused.");
  }
  return game;
}

/// The guard ship WithEscorts built.
[[nodiscard]] const GameLogic::Force& GuardOf(const Game& _game)
{
  const std::span<const GameLogic::Ship> ships = _game.universe.Ships();
  const std::optional<CommonLogic::ForceId> force = ships.size() < 3 ? std::nullopt : ships[2].force;
  if (!force.has_value())
  {
    throw std::logic_error("There is no guard ship.");
  }
  return _game.universe.Truth().ForceAt(*force);
}

} // namespace

TEST_CLASS(SupplyTests)
{
public:
  // D108: Shipyard 3 builds the freighter, once Freighter is researched; the research is asked first,
  // as for every ship (ADR-032).
  TEST_METHOD(TheFreighterIsRefusedBelowShipyardThreeAndWithoutFreighter)
  {
    Game low = MakeGame(2);
    Assert::IsTrue(low.universe.ShipRefusalAt(low.outpost, ShipKind::Freighter) == CommonLogic::ShipRefusal::NotResearched);
    Assert::IsTrue(low.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::Freighter));
    Assert::IsTrue(low.universe.ShipRefusalAt(low.outpost, ShipKind::Freighter) == CommonLogic::ShipRefusal::ShipyardTooLow);
    Assert::IsFalse(low.universe.OrderShip(low.outpost, ShipKind::Freighter).has_value());

    Game high = MakeGame(3);
    Assert::IsTrue(high.universe.ShipRefusalAt(high.outpost, ShipKind::Freighter) == CommonLogic::ShipRefusal::NotResearched);
    Assert::IsTrue(high.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::Freighter));
    Assert::IsTrue(high.universe.ShipRefusalAt(high.outpost, ShipKind::Freighter) == std::nullopt);
    const std::int64_t materials = high.universe.PoolAmountTenths(high.materials);
    Assert::IsTrue(high.universe.OrderShip(high.outpost, ShipKind::Freighter).has_value());
    Assert::AreEqual(materials - CommonLogic::ShipCost(ShipKind::Freighter).materialsTenths,
                     high.universe.PoolAmountTenths(high.materials));
    Assert::IsTrue(high.universe.AdvanceTo(SimTime::Start() + CommonLogic::ShipBuildDuration(ShipKind::Freighter)));
    Assert::AreEqual(std::size_t{1}, high.universe.Ships().size());
    Assert::IsTrue(high.universe.Ships()[0].kind == ShipKind::Freighter && high.universe.Ships()[0].state == GameLogic::ShipState::Docked);
  }

  // D148, D45, D215: once home's supply rule lands, its docked freighter loads a full cargo of what lies
  // above the keep, pays its flight as one point of strength, and its convoy lands the cargo in the
  // colony's store at the end of its flight. Empty, the freighter flies home (D217), where the rule
  // loads it again.
  TEST_METHOD(AConvoyFromHomeLandsItsCargoAtTheColony)
  {
    Game game = ColonyAndFreighter();
    GameLogic::Universe& universe = game.universe;
    const CommonLogic::PlaceId colony = universe.Colonies()[0].region;
    const std::optional<std::uint32_t> colonyMaterials = universe.StoreOf(colony, CommonLogic::Resource::Materials);
    Assert::IsTrue(colonyMaterials.has_value() && universe.SupplyRules().empty());
    const std::uint32_t colonyStore = colonyMaterials.value_or(0);

    // Home is where the seat is: the order lands as it is sent.
    const std::int64_t materials = universe.PoolAmountTenths(game.materials);
    const std::int64_t propellant = universe.PoolAmountTenths(game.propellant);
    const std::optional<std::uint64_t> sent = universe.Submit(game.seat, RuleOrder(game.region, 2, colony));
    Assert::IsTrue(sent.has_value());
    const CommonLogic::OrderRecord* record = universe.View(game.seat).FindOrder(sent.value_or(0));
    Assert::IsTrue(record != nullptr);
    Assert::IsTrue(universe.AdvanceTo(record->drafted.lands));
    Assert::AreEqual(std::size_t{1}, universe.SupplyRules().size());
    Assert::IsTrue(universe.SupplyRuleOf(game.region) == GameLogic::SupplyRule{game.region, 2, colony});

    // The full load is materials, since there are thirty of them above the keep; the flight's
    // propellant is paid at home.
    const std::int64_t loadTenths = CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TENTHS_PER_UNIT;
    Assert::AreEqual(std::size_t{1}, universe.Hauls().size());
    Assert::IsTrue(universe.Ships()[1].state == GameLogic::ShipState::Hauling);
    Assert::AreEqual(std::size_t{1}, universe.Convoys().size());
    const GameLogic::Convoy convoy = universe.Convoys()[0];
    Assert::IsTrue(convoy.state == GameLogic::ConvoyState::InFlight && convoy.toPool == colonyStore);
    Assert::AreEqual(loadTenths, convoy.cargoTenths);
    Assert::AreEqual(materials - loadTenths, universe.PoolAmountTenths(game.materials));
    Assert::IsTrue(universe.PoolAmountTenths(game.propellant) < propellant);

    Assert::IsTrue(universe.AdvanceTo(convoy.arrival - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolAmountTenths(colonyStore);
    Assert::IsTrue(universe.AdvanceTo(convoy.arrival));
    Assert::AreEqual(before + loadTenths, universe.PoolAmountTenths(colonyStore));
    Assert::IsTrue(universe.Hauls().empty());
    const GameLogic::Ship freighter = universe.Ships()[1];
    Assert::IsTrue(freighter.state == GameLogic::ShipState::Flying && freighter.errand == ShipErrand::Move);
    if (!freighter.flight.has_value())
    {
      throw std::logic_error("The freighter is not flying.");
    }
    Assert::IsTrue(freighter.flight->to == Body(universe, "Halla"));

    Assert::IsTrue(universe.AdvanceTo(freighter.flight->arrival));
    Assert::IsTrue(universe.Ships()[1].state == GameLogic::ShipState::Hauling);
    Assert::AreEqual(std::size_t{1}, universe.Hauls().size());
  }

  // SB.8, D251: a freighter on its convoy is reported flying, with when it left, and the seat plans
  // the convoy's flight again from that to the same landing.
  TEST_METHOD(AFreighterOnItsConvoyIsReportedWithItsDeparture)
  {
    Game game = ColonyAndFreighter();
    GameLogic::Universe& universe = game.universe;
    const CommonLogic::PlaceId colony = universe.Colonies()[0].region;
    const std::optional<std::uint64_t> sent = universe.Submit(game.seat, RuleOrder(game.region, 2, colony));
    const CommonLogic::OrderRecord* record = universe.View(game.seat).FindOrder(sent.value_or(0));
    Assert::IsTrue(record != nullptr && universe.AdvanceTo(record->drafted.lands + SimDuration::Minutes(1)));
    Assert::AreEqual(std::size_t{1}, universe.Convoys().size());
    const GameLogic::Convoy convoy = universe.Convoys()[0];

    const CommonLogic::OutpostReport report = universe.OutpostReportOf(game.outpost);
    const auto freighter = std::ranges::find(report.fleet, ShipKind::Freighter, &CommonLogic::ShipReport::kind);
    Assert::IsTrue(freighter != report.fleet.end());
    Assert::IsTrue(freighter->status == CommonLogic::ShipStatus::Flying && freighter->departs == convoy.departure);
    const std::optional<CommonLogic::Flight> planned =
      CommonLogic::PlanFlight(universe.System(), freighter->body, freighter->to, freighter->departs.value_or(SimTime{}),
                              {CommonLogic::ShipThrustMilliG(ShipKind::Freighter), std::nullopt});
    Assert::IsTrue(planned.has_value() && freighter->ends == planned->arrival);
  }

  // D45, D127, D148: a home store at its limit loses its output; under a supply rule its freighter
  // ships the surplus instead. Two games alike but for the rule: a week on, the one without it is
  // full and has lost what the other has in its store and on its way.
  TEST_METHOD(ASurplusUnderARuleShipsRatherThanIsLost)
  {
    Game ruled = ColonyAndFreighter();
    Game none = ColonyAndFreighter();
    Assert::IsTrue(ruled.universe.Save().Bytes() == none.universe.Save().Bytes());
    const CommonLogic::PlaceId colony = ruled.universe.Colonies()[0].region;
    Assert::IsTrue(ruled.universe.Submit(ruled.seat, RuleOrder(ruled.region, 2, colony)).has_value());

    // Both homes' works are kept on their runs, an hour at a time, until the home without a rule has
    // filled its store and lost two days' output: a week of plain output did, and the ground makes it take
    // longer (C-59). What the ruled home loads onto each convoy that leaves meanwhile is counted.
    std::map<std::int64_t, std::int64_t> shipped; // by when it left
    std::int32_t fullFor = 0;
    for (std::int32_t hour = 1; hour <= 28 * 24 && fullFor < 2 * 24; ++hour)
    {
      fullFor += none.universe.StoreIsFull(none.region, CommonLogic::Resource::Materials) ? 1 : 0;
      const SimTime hourOn = ruled.universe.Now() + SimDuration::Hours(1);
      TendTo(ruled.universe, ruled.outpost, hourOn);
      TendTo(none.universe, none.outpost, hourOn);
      for (const GameLogic::Convoy& convoy : ruled.universe.Convoys())
      {
        if (convoy.state == GameLogic::ConvoyState::InFlight)
        {
          shipped[convoy.departure.InMilliseconds()] = convoy.loadedTenths;
        }
      }
    }
    Assert::IsTrue(none.universe.StoreIsFull(none.region, CommonLogic::Resource::Materials));
    Assert::AreEqual(none.universe.PoolLimitTenths(none.materials), none.universe.PoolAmountTenths(none.materials));
    Assert::IsTrue(none.universe.Ships()[1].state == GameLogic::ShipState::Docked && none.universe.Convoys().empty());

    Assert::IsFalse(ruled.universe.StoreIsFull(ruled.region, CommonLogic::Resource::Materials));
    Assert::IsFalse(shipped.empty());
    std::int64_t loaded = 0;
    for (const auto& [left, tenths] : shipped)
    {
      loaded += tenths;
    }
    Assert::IsTrue(ruled.universe.PoolAmountTenths(ruled.materials) + loaded > none.universe.PoolAmountTenths(none.materials));
  }

  // ADR-006: the rules and the hauls under way are saved, and a game loaded mid-haul plays on as the
  // one that was not saved.
  TEST_METHOD(AHaulUnderWaySurvivesASave)
  {
    Game game = ColonyAndFreighter();
    GameLogic::Universe& universe = game.universe;
    const CommonLogic::PlaceId colony = universe.Colonies()[0].region;
    Assert::IsTrue(universe.Submit(game.seat, RuleOrder(game.region, 4, colony)).has_value());
    Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));
    Assert::AreEqual(std::size_t{1}, universe.Hauls().size());

    GameLogic::Universe loaded = SaveAndLoad(universe); // a load checks it is consistent
    Assert::IsTrue(loaded.Save().Bytes() == universe.Save().Bytes());
    Assert::AreEqual(std::size_t{1}, loaded.SupplyRules().size());
    Assert::IsTrue(loaded.SupplyRules()[0] == GameLogic::SupplyRule{game.region, 4, colony});
    Assert::IsTrue(loaded.Hauls()[0] == universe.Hauls()[0]);

    const SimTime later = universe.Convoys()[0].arrival + SimDuration::Days(1);
    Assert::IsTrue(universe.AdvanceTo(later) && loaded.AdvanceTo(later));
    Assert::IsTrue(loaded.Save().Bytes() == universe.Save().Bytes());
  }

  // D433: a freighter that leaves loaded takes a docked guard along on its own profile; once it has
  // landed, the guard flies home by itself. A game saved on the way plays on as the one that was not.
  TEST_METHOD(AGuardFliesWithTheFreighterAndComesHome)
  {
    Game game = WithEscorts(2);
    GameLogic::Universe& universe = game.universe;
    const CommonLogic::BodyId colony = Body(universe, "Vesper Works");
    Assert::IsFalse(GuardOf(game).flight.has_value());
    Assert::IsTrue(universe.Submit(game.seat, RuleOrder(game.region, 2, universe.Colonies()[0].region)).has_value());
    Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Minutes(1)));
    Assert::AreEqual(std::size_t{1}, universe.Convoys().size());
    const GameLogic::Convoy convoy = universe.Convoys()[0];
    Assert::AreEqual(std::size_t{1}, universe.Escorts().size());
    Assert::IsTrue(universe.Escorts()[0] == GameLogic::Escort{2, 1});
    const std::optional<CommonLogic::Flight> out = GuardOf(game).flight;
    Assert::IsTrue(out.has_value() && out->to == colony && out->departure == convoy.departure && out->arrival == convoy.arrival);

    GameLogic::Universe loaded = SaveAndLoad(universe);
    Assert::AreEqual(universe.StateHash(), loaded.StateHash());
    Assert::IsTrue(loaded.GuardOrdersOf(game.region) == CommonLogic::GuardOrders{CommonLogic::RELIEF_OFF, 2});

    Assert::IsTrue(universe.AdvanceTo(convoy.arrival));
    Assert::IsTrue(universe.Convoys()[0].state == GameLogic::ConvoyState::Delivered && universe.Escorts().empty());
    const std::optional<CommonLogic::Flight> back = GuardOf(game).flight;
    Assert::IsTrue(back.has_value() && back->to == Body(universe, "Halla") && back->departure == convoy.arrival);
    Assert::IsTrue(loaded.AdvanceTo(convoy.arrival));
    Assert::AreEqual(universe.StateHash(), loaded.StateHash());
  }

  // D433: a raider waiting where the cargo lands takes it from a freighter alone; an escort meets it
  // first, and the cargo is delivered.
  TEST_METHOD(AnEscortFightsForTheCargo)
  {
    const auto landed = [](std::int32_t _escorts)
    {
      Game game = WithEscorts(_escorts);
      GameLogic::Universe& universe = game.universe;
      Assert::IsTrue(universe.Submit(game.seat, RuleOrder(game.region, 2, universe.Colonies()[0].region)).has_value());
      Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Minutes(1)));
      const GameLogic::Convoy convoy = universe.Convoys()[0];
      Assert::IsTrue(universe.AdvanceTo(convoy.arrival - SimDuration::Minutes(5)));
      constexpr CommonLogic::EmpireId RAIDERS{1};
      universe.SetHostile(EMPIRE, RAIDERS);
      static_cast<void>(universe.AddForce(RAIDERS, 1, Body(universe, "Vesper Works")));
      Assert::IsTrue(universe.AdvanceTo(convoy.arrival));
      return universe.Convoys()[0].state;
    };
    Assert::IsTrue(landed(0) == GameLogic::ConvoyState::Raided);
    Assert::IsTrue(landed(1) == GameLogic::ConvoyState::Delivered);
  }

  // D433: escorts wait for Convoy escort's research, and an order that asks more guards than one may
  // send is not sent at all.
  TEST_METHOD(EscortsAskTheirResearchAndAreFew)
  {
    Game game = ColonyAndFreighter();
    Assert::IsTrue(game.universe.KeepDiscoverySites(EMPIRE, Body(game.universe, "Halla"), Body(game.universe, "Vesper Works")));
    CommonLogic::OrderRequest order;
    order.kind = CommonLogic::OrderKind::SetGuardOrders;
    order.recipient = game.region;
    order.guards.escorts = CommonLogic::ESCORT_MOST_GUARDS + 1;
    Assert::IsFalse(game.universe.Submit(game.seat, order).has_value());
    order.guards.escorts = 1;
    Assert::IsTrue(game.universe.Submit(game.seat, order).has_value());
    Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + SimDuration::Minutes(1)));
    Assert::AreEqual(0, game.universe.GuardOrdersOf(game.region).escorts);
  }

  // A rule is for a region a freighter serves from: one sent to a colony lapses, since its plan carries
  // its rule (ADR-056), as does one sending a region's surplus to itself. One keeping days the rule
  // does not offer is not sent at all.
  TEST_METHOD(ASupplyRuleTheRegionCannotTakeLapses)
  {
    Game game = ColonyAndFreighter();
    GameLogic::Universe& universe = game.universe;
    const GameLogic::Colony colony = universe.Colonies()[0];
    const std::optional<std::uint64_t> atColony = universe.Submit(game.seat, RuleOrder(colony.region, 4, game.region));
    const std::optional<std::uint64_t> toItself = universe.Submit(game.seat, RuleOrder(game.region, 2, game.region));
    Assert::IsTrue(atColony.has_value() && toItself.has_value());
    Assert::IsFalse(universe.Submit(game.seat, RuleOrder(game.region, 3, colony.region)).has_value());

    Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Hours(3)));
    for (const std::uint64_t order : {atColony.value_or(0), toItself.value_or(0)})
    {
      const CommonLogic::OrderRecord* record = universe.View(game.seat).FindOrder(order);
      Assert::IsTrue(record != nullptr && record->resultKnown.has_value() && record->lapsed);
    }
    Assert::IsTrue(universe.SupplyRules().empty());
    Assert::IsTrue(universe.Colonies()[0].plan == colony.plan);
    Assert::IsTrue(universe.Ships()[1].state == GameLogic::ShipState::Docked);
  }

  // SB.4, ADR-057: the seat knows home's rule from its own orders, as it knows a colony's plan: sent
  // until its result is heard, then in force; one that lapses leaves the rule in force standing.
  TEST_METHOD(TheSeatKnowsHomesRuleFromItsOrders)
  {
    Game game = ColonyAndFreighter();
    GameLogic::Universe& universe = game.universe;
    const CommonLogic::PlaceId colony = universe.Colonies()[0].region;
    Assert::IsTrue(!universe.View(game.seat).SupplyRuleOf(game.region).confirmed.has_value());
    const std::optional<std::uint64_t> sent = universe.Submit(game.seat, RuleOrder(game.region, 4, colony));
    Assert::IsTrue(sent.has_value());
    CommonLogic::PlaceView::PlanKnown known = universe.View(game.seat).SupplyRuleOf(game.region);
    Assert::IsTrue(known.sent.has_value() && known.sent->keepDays == 4 && !known.confirmed.has_value(), L"Sent");
    Assert::IsTrue(!universe.View(game.seat).PlanOf(game.region).sent.has_value(), L"Not a plan");

    const CommonLogic::OrderRecord* record = universe.View(game.seat).FindOrder(sent.value_or(0));
    Assert::IsTrue(record != nullptr);
    Assert::IsTrue(universe.AdvanceTo(record->drafted.resultKnown));
    known = universe.View(game.seat).SupplyRuleOf(game.region);
    Assert::IsTrue(known.confirmed.has_value() && known.confirmed->keepDays == 4 && known.confirmed->sendTo == colony, L"Taken");
    Assert::IsTrue(!known.sent.has_value());
    Assert::IsTrue(universe.SupplyRuleOf(game.region) == GameLogic::SupplyRule{game.region, 4, colony});

    // To itself, the rule lapses: the one in force stands.
    const std::optional<std::uint64_t> lapses = universe.Submit(game.seat, RuleOrder(game.region, 7, game.region));
    Assert::IsTrue(lapses.has_value());
    Assert::IsTrue(universe.AdvanceTo(universe.Now() + SimDuration::Hours(3)));
    known = universe.View(game.seat).SupplyRuleOf(game.region);
    Assert::IsTrue(known.confirmed.has_value() && known.confirmed->keepDays == 4 && !known.sent.has_value(), L"The rule in force stands");
    Assert::IsTrue(universe.SupplyRuleOf(game.region) == GameLogic::SupplyRule{game.region, 4, colony});
  }

  // D260: a rule is lifted by one of SUPPLY_RULE_LIFTED_DAYS, wherever it says to send: lifting none
  // changes nothing. Lifted, the rule stays listed with its one look, ships nothing though its freighter
  // is docked at home over the keep, and survives a save; set again, it ships again, with one look.
  TEST_METHOD(ALiftedRuleShipsNothingAndMayBeSetAgain)
  {
    Game game = ColonyAndFreighter();
    GameLogic::Universe& universe = game.universe;
    const CommonLogic::PlaceId colony = universe.Colonies()[0].region;
    const auto lands = [&](const CommonLogic::OrderRequest& _request)
    {
      const std::optional<std::uint64_t> sent = universe.Submit(game.seat, _request);
      Assert::IsTrue(sent.has_value());
      const CommonLogic::OrderRecord* record = universe.View(game.seat).FindOrder(sent.value_or(0));
      Assert::IsTrue(record != nullptr && universe.AdvanceTo(record->drafted.resultKnown));
      record = universe.View(game.seat).FindOrder(sent.value_or(0));
      Assert::IsTrue(record != nullptr && record->resultKnown.has_value());
      return record != nullptr && !record->lapsed;
    };
    Assert::IsTrue(lands(RuleOrder(game.region, CommonLogic::SUPPLY_RULE_LIFTED_DAYS, game.region)), L"Nothing to lift");
    Assert::IsTrue(universe.SupplyRules().empty());

    // Set and lifted at once: the first load goes, and then no other.
    Assert::IsTrue(universe.Submit(game.seat, RuleOrder(game.region, 4, colony)).has_value());
    Assert::IsTrue(lands(RuleOrder(game.region, CommonLogic::SUPPLY_RULE_LIFTED_DAYS, game.region)), L"Lifted, wherever it sends");
    Assert::AreEqual(std::size_t{1}, universe.SupplyRules().size());
    Assert::IsTrue(universe.SupplyRules()[0] == GameLogic::SupplyRule{game.region, CommonLogic::SUPPLY_RULE_LIFTED_DAYS, colony});
    Assert::IsFalse(universe.SupplyRuleOf(game.region).has_value());
    Assert::IsTrue(universe.IsLookedAt(game.region));
    const std::size_t convoys = universe.Convoys().size();
    Assert::AreEqual(std::size_t{1}, universe.Hauls().size());
    Assert::IsTrue(universe.AdvanceTo(universe.Convoys()[0].arrival + SimDuration::Days(10)));
    Assert::IsTrue(universe.Hauls().empty() && universe.Ships()[1].state == GameLogic::ShipState::Docked, L"Home and idle");
    Assert::AreEqual(convoys, universe.Convoys().size(), L"Nothing more shipped");
    Assert::IsTrue(universe.PoolAmountTenths(game.materials) >
                     universe.KeepTenths(game.region, CommonLogic::Resource::Materials, CommonLogic::SUPPLY_KEEP_DAYS_CHOICES.front()) +
                       CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TENTHS_PER_UNIT,
                   L"Though a rule of the fewest days would ship a load");
    GameLogic::Universe loaded = SaveAndLoad(universe); // a load checks it is consistent
    Assert::IsTrue(loaded.Save().Bytes() == universe.Save().Bytes());

    Assert::IsTrue(lands(RuleOrder(game.region, 2, colony)));
    Assert::IsTrue(universe.SupplyRuleOf(game.region) == GameLogic::SupplyRule{game.region, 2, colony});
    Assert::AreEqual(std::size_t{1}, universe.SupplyRules().size());
    Assert::AreEqual(std::size_t{1}, universe.Hauls().size(), L"Ships again");
    loaded = SaveAndLoad(universe);
    Assert::IsTrue(loaded.Save().Bytes() == universe.Save().Bytes());
  }

  // D260: only a supply rule may carry the days that lift it. A plan with them is not sent, nor written;
  // a rule with them is, and reads back the same.
  TEST_METHOD(OnlyARuleCarriesTheDaysThatLiftIt)
  {
    Game game = ColonyAndFreighter();
    CommonLogic::OrderRequest plan;
    plan.kind = CommonLogic::OrderKind::SetPlan;
    plan.recipient = game.universe.Colonies()[0].region;
    plan.plan = game.universe.Colonies()[0].plan;
    Assert::IsTrue(game.universe.Draft(game.seat, plan).has_value());
    plan.plan.keepDays = CommonLogic::SUPPLY_RULE_LIFTED_DAYS;
    Assert::IsFalse(game.universe.Submit(game.seat, plan).has_value());

    CommonLogic::Order rule;
    rule.kind = CommonLogic::OrderKind::SetSupplyRule;
    rule.plan.keepDays = CommonLogic::SUPPLY_RULE_LIFTED_DAYS;
    rule.plan.sendTo = CommonLogic::PlaceId{3};
    auto writer = NeuronCore::SaveArchive::ForWriting();
    rule.Serialize(writer);
    Assert::IsTrue(writer.IsGood());
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::Order restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd() && restored.plan == rule.plan);

    CommonLogic::Order notRule = rule;
    notRule.kind = CommonLogic::OrderKind::SetPlan;
    auto refused = NeuronCore::SaveArchive::ForWriting();
    notRule.Serialize(refused);
    Assert::IsFalse(refused.IsGood());
  }
};

} // namespace GameLogicTests
