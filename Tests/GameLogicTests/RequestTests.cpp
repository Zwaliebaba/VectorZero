#include "pch.h"

#include "Briefing.h"
#include "Colony.h"
#include "Convoy.h"
#include "FirstWeek.h"
#include "GovernorPlan.h"
#include "GovernorRequest.h"
#include "GuardOrders.h"
#include "Desk.h"
#include "HostedRun.h"
#include "Ids.h"
#include "Ledger.h"
#include "LightDelay.h"
#include "Module.h"
#include "Order.h"
#include "Pool.h"
#include "Outpost.h"
#include "PlaceView.h"
#include "RequestDraft.h"
#include "RaidPlan.h"
#include "ResearchTree.h"
#include "RulersDesk.h"
#include "RunLog.h"
#include "SaveArchive.h"
#include "SeatBrief.h"
#include "Settlement.h"
#include "Ship.h"
#include "StarSystem.h"
#include "Supply.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Temperament.h"
#include "TemperamentPreset.h"
#include "Tending.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::GovernorRequest;
using CommonLogic::ModuleKind;
using CommonLogic::RequestAnswer;
using CommonLogic::RequestKind;
using CommonLogic::RequestState;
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

/// ColonyRaidTests' game: Valen, a home on Cradle with its sensor and the seat, of the first week's
/// raids only B's raid on the colony (SB.10), and a colony on Marrow under a governor of _temperament.
struct Game
{
  explicit Game(CommonLogic::SystemKind _system)
    : universe{_system, SEED, STREAM}
  {
  }

  GameLogic::Universe universe;
  CommonLogic::PlaceId region;
  std::uint32_t outpost = 0;
  CommonLogic::SeatId seat;
  CommonLogic::BodyId cradle;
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
  [[nodiscard]] SimTime RaidLaunches() const
  {
    const GameLogic::Force& raid = universe.Truth().ForceAt(raiders.raids.at(0));
    if (!raid.flight.has_value())
    {
      throw std::logic_error("The raid is not flying.");
    }
    return raid.flight->departure;
  }
  [[nodiscard]] SimTime RaidLands() const
  {
    const GameLogic::Force& raid = universe.Truth().ForceAt(raiders.raids.at(0));
    if (!raid.flight.has_value())
    {
      throw std::logic_error("The raid is not flying.");
    }
    return raid.flight->arrival;
  }

  /// The index of the first request of _kind, about a raid or not as _aboutRaid says, advancing a
  /// minute at a time until there is one; throws when none is drafted by _until.
  [[nodiscard]] std::uint32_t AwaitRequest(RequestKind _kind, bool _aboutRaid, SimTime _until)
  {
    for (SimTime at = universe.Now(); at <= _until; at = at + SimDuration::Minutes(1))
    {
      static_cast<void>(universe.AdvanceTo(at));
      const auto requests = universe.Requests();
      for (std::uint32_t index = 0; index < requests.size(); ++index)
      {
        if (requests[index].kind == _kind && (requests[index].raidPoints > 0) == _aboutRaid)
        {
          return index;
        }
      }
    }
    throw std::logic_error("No request of the kind was drafted.");
  }
  /// How many requests are about a raid.
  [[nodiscard]] std::size_t RaidRequests() const
  {
    std::size_t count = 0;
    for (const GovernorRequest& request : universe.Requests())
    {
      count += request.raidPoints > 0 ? 1 : 0;
    }
    return count;
  }
  [[nodiscard]] const GovernorRequest& Request(std::uint32_t _index) const
  {
    return universe.Requests()[_index];
  }
  /// The order request _index drafts, as the seat's rail drafts it: from the report the seat heard and
  /// its own view (ADR-061). Nothing before the seat has heard of it.
  [[nodiscard]] std::optional<CommonLogic::OrderRequest> Drafted(std::uint32_t _index) const
  {
    const CommonLogic::RequestReading* heard = universe.View(seat).FindRequest(_index);
    return heard == nullptr ? std::nullopt
                            : CommonLogic::DraftedOrderFor(heard->report, universe.View(seat), universe.System(), universe.Now());
  }
  /// The order that answers request _index with _answer, as the rail sends it.
  [[nodiscard]] std::optional<CommonLogic::OrderRequest> Answer(std::uint32_t _index, RequestAnswer _answer) const
  {
    return AnswerFrom(universe, seat, _index, _answer);
  }
  [[nodiscard]] static std::optional<CommonLogic::OrderRequest> AnswerFrom(const GameLogic::Universe& _universe, CommonLogic::SeatId _seat,
                                                                           std::uint32_t _index, RequestAnswer _answer)
  {
    const CommonLogic::RequestReading* heard = _universe.View(_seat).FindRequest(_index);
    return heard == nullptr ? std::nullopt : CommonLogic::AnswerOrderFor(heard->report, _answer);
  }
};

[[nodiscard]] Game MakeGame(Temperament _temperament, bool _guardAtHome = false, std::int32_t _shipyard = 2,
                            CommonLogic::SystemKind _system = CommonLogic::SystemKind::Valen, bool _foundedBySeat = false)
{
  Game game{_system};
  GameLogic::Universe& universe = game.universe;
  game.cradle = Body(universe, "Cradle");
  game.marrow = Body(universe, "Marrow");
  game.region = universe.AddRegion(GameLogic::PLAYER_EMPIRE, game.cradle);
  const std::uint32_t materials = universe.AddPool(150 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  const std::uint32_t propellant = universe.AddPool(60 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(game.region, materials) && universe.AssignPool(game.region, propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    universe.AddSettlement(GameLogic::PLAYER_EMPIRE, game.cradle, game.region, CommonLogic::SettlementKind::Home, {});
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(GameLogic::PLAYER_EMPIRE, game.cradle);
  if (!assigned || !settlement.has_value() || !seat.has_value() ||
      !universe.AddSensor(GameLogic::PLAYER_EMPIRE, game.cradle, game.region, GameLogic::PaleHarborReach()).has_value())
  {
    throw std::logic_error("The home was refused.");
  }
  game.seat = *seat;
  const std::optional<std::uint32_t> added =
    universe.AddOutpost({*settlement, 0, 5, GameLogic::ModuleLevels{2, 1, 1, 0, 0, 0, _shipyard, 0, 0, 1}});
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
  if (_foundedBySeat)
  {
    // The seat's own order charters the colony, as the send sheet sends it (C-43).
    CommonLogic::OrderRequest found;
    found.kind = CommonLogic::OrderKind::SendShip;
    found.recipient = game.region;
    found.ship = 0;
    found.site = game.marrow;
    found.errand = ShipErrand::Found;
    found.temperament = _temperament;
    if (!universe.Submit(game.seat, found).has_value())
    {
      throw std::logic_error("The founding order was refused.");
    }
    for (int hour = 0; hour < 24 * 10 && universe.Colonies().empty(); ++hour)
    {
      TendTo(universe, game.outpost, universe.Now() + SimDuration::Hours(1));
    }
    if (universe.Colonies().empty())
    {
      throw std::logic_error("The colony was not founded on Marrow.");
    }
    // The player leaves the home's works on a week's run (C-59).
    SetRunsUntil(universe, game.outpost, universe.Now() + SimDuration::Days(7));
    return game;
  }
  // The home's works are kept on their runs meanwhile, as a player's visits keep them (C-59).
  const auto lands = universe.SendShip(0, game.marrow, ShipErrand::Found, _temperament);
  if (lands.has_value())
  {
    TendTo(universe, game.outpost, *lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
  }
  if (!lands.has_value() || universe.Colonies().empty())
  {
    throw std::logic_error("The colony was not founded on Marrow.");
  }
  if (_guardAtHome)
  {
    TendTo(universe, game.outpost, FirstWeekTime(20, 12));
    if (!universe.OrderShip(game.outpost, ShipKind::Guard).has_value() ||
        !universe.AdvanceTo(universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Guard)))
    {
      throw std::logic_error("The guard ship was refused.");
    }
  }
  SetRunsUntil(universe, game.outpost, universe.Now() + SimDuration::Days(7));
  return game;
}

/// Makes Depot 1 the colony's project: when it is built, its stores' reserves rise above what they
/// hold, and the governor asks for goods (D114).
void BuildADepotAtTheColony(Game& _game)
{
  CommonLogic::GovernorPlan plan = _game.Colony().plan;
  plan.project = ModuleKind::Depot;
  plan.projectLevel = 1;
  CommonLogic::OrderRequest order;
  order.kind = CommonLogic::OrderKind::SetPlan;
  order.recipient = _game.Colony().region;
  order.plan = plan;
  if (!_game.universe.Submit(_game.seat, order).has_value())
  {
    throw std::logic_error("The plan was refused.");
  }
}

/// Makes Command 2 the colony's project: when it is built, its governor asks to found (D245).
void BuildCommandTwoAtTheColony(Game& _game)
{
  CommonLogic::GovernorPlan plan = _game.Colony().plan;
  plan.project = ModuleKind::Command;
  plan.projectLevel = CommonLogic::FOUND_ASK_COMMAND_LEVEL;
  CommonLogic::OrderRequest order;
  order.kind = CommonLogic::OrderKind::SetPlan;
  order.recipient = _game.Colony().region;
  order.plan = plan;
  if (!_game.universe.Submit(_game.seat, order).has_value())
  {
    throw std::logic_error("The plan was refused.");
  }
}

/// Stage B's game, on Valen with Splint (D160): the colony on Marrow asks to found once its Command
/// reaches 2.
[[nodiscard]] Game MakeFoundingGame()
{
  Game game = MakeGame(Temperament::Steady, false, 2, CommonLogic::SystemKind::ValenWithSplint);
  BuildCommandTwoAtTheColony(game);
  return game;
}

/// Whether _universe's outpost _outpost has a settler built and not gone, or queued.
[[nodiscard]] bool HasSettler(const GameLogic::Universe& _universe, std::uint32_t _outpost)
{
  const std::span<const GameLogic::Ship> ships = _universe.Ships();
  for (std::uint32_t index = 0; index < ships.size(); ++index)
  {
    if (ships[index].kind == ShipKind::Settler && ships[index].outpost == _outpost && !_universe.IsShipLost(index))
    {
      return true;
    }
  }
  return std::ranges::any_of(_universe.ShipQueue(_outpost),
                             [](const GameLogic::ShipOrder& _order) { return _order.kind == ShipKind::Settler; });
}

[[nodiscard]] std::size_t FoundRequests(const GameLogic::Universe& _universe)
{
  return static_cast<std::size_t>(
    std::ranges::count(_universe.Requests(), RequestKind::Found, [](const GovernorRequest& _request) { return _request.kind; }));
}

/// The amount in _region's store of _resource, in tenths.
[[nodiscard]] std::int64_t StoreTenths(const GameLogic::Universe& _universe, CommonLogic::PlaceId _region, CommonLogic::Resource _resource)
{
  const std::optional<std::uint32_t> store = _universe.StoreOf(_region, _resource);
  if (!store.has_value())
  {
    throw std::logic_error("The region has no such store.");
  }
  return _universe.PoolAmountTenths(*store);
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

/// The row of Choices.csv a run hosted from _game's save writes when _answer answers request _asked,
/// which the seat has heard: _answer submits to the run, given the request's report (SB.12).
template <class Answer> [[nodiscard]] CommonLogic::ChoiceRecord RowOfAnswer(const Game& _game, std::uint32_t _asked, const Answer& _answer)
{
  GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
  Assert::IsTrue(run.Restore(_game.universe.Save().Bytes(), _game.universe.DelayScaleHundredths()));
  const CommonLogic::RequestReading* reading = run.View().FindRequest(_asked);
  if (reading == nullptr)
  {
    throw std::logic_error("The restored run has not heard the request.");
  }
  const CommonLogic::RequestReport report = reading->report;
  const std::size_t before = run.Recorded().choices.size();
  _answer(run, report);
  const std::span<const CommonLogic::ChoiceRecord> choices = run.Recorded().choices;
  Assert::AreEqual(before + 1, choices.size());
  const CommonLogic::ChoiceRecord& row = choices.back();
  Assert::IsTrue(row.maker == CommonLogic::ChoiceMaker::InPerson && row.at == run.Now());
  return row;
}

/// Sends what the request _report drafts in _run, with its answer, as the rail's Send does (ADR-062);
/// with _alter, the order is changed first.
template <class Alter>
void SendDrafted(GameLogic::HostedRun& _run, const CommonLogic::RequestReport& _report, const CommonLogic::StarSystem& _system,
                 const Alter& _alter)
{
  std::optional<CommonLogic::OrderRequest> order = CommonLogic::DraftedOrderFor(_report, _run.View(), _system, _run.Now());
  Assert::IsTrue(order.has_value());
  CommonLogic::OrderRequest sent = order.value_or(CommonLogic::OrderRequest{});
  _alter(sent);
  Assert::IsTrue(_run.Submit(sent).has_value());
  Assert::IsTrue(_run.Submit(CommonLogic::AnswerOrderFor(_report, RequestAnswer::Sent).value_or(CommonLogic::OrderRequest{})).has_value());
}

/// Orders home's guard ships to do _guards by themselves (D433), with the research it needs done where
/// _researched, and advances until the order has landed.
void OrderGuards(Game& _game, const CommonLogic::GuardOrders& _guards, bool _researched = true)
{
  GameLogic::Universe& universe = _game.universe;
  if (!universe.KeptSites().IsKept() && !universe.KeepDiscoverySites(GameLogic::PLAYER_EMPIRE, _game.cradle, Body(universe, "Veil")))
  {
    throw std::logic_error("The missing radio's sites were refused.");
  }
  for (const CommonLogic::ResearchItem item :
       {CommonLogic::ResearchItem::DugInDefenses, CommonLogic::ResearchItem::ConvoyEscort, CommonLogic::ResearchItem::ReliefStandingOrder})
  {
    if (_researched && !universe.AddResearched(GameLogic::PLAYER_EMPIRE, item))
    {
      throw std::logic_error("The research was refused.");
    }
  }
  CommonLogic::OrderRequest order;
  order.kind = CommonLogic::OrderKind::SetGuardOrders;
  order.recipient = _game.region;
  order.guards = _guards;
  if (!universe.Submit(_game.seat, order).has_value() || !universe.AdvanceTo(universe.Now() + SimDuration::Minutes(1)))
  {
    throw std::logic_error("The order was refused.");
  }
}

/// How many of home's guard ships are on their way to _body or docked there.
[[nodiscard]] std::size_t GuardsBoundFor(const GameLogic::Universe& _universe, CommonLogic::BodyId _body)
{
  std::size_t count = 0;
  for (const GameLogic::Ship& ship : _universe.Ships())
  {
    if (ship.kind == ShipKind::Guard && ship.force.has_value())
    {
      const GameLogic::Force& force = _universe.Truth().ForceAt(*ship.force);
      count += (force.flight.has_value() ? force.flight->to : force.body) == _body ? 1 : 0;
    }
  }
  return count;
}

} // namespace

TEST_CLASS(RequestTests)
{
public:
  // D111, SB.6: the governor's temperament sets the colony's odds and standing answers at founding,
  // and the colony has a lookout of the home's reach (D246).
  TEST_METHOD(EachTemperamentSetsItsPreset)
  {
    for (const Temperament temperament : CommonLogic::TEMPERAMENTS)
    {
      const Game game = MakeGame(temperament);
      const GameLogic::Place& colony = game.universe.Truth().PlaceAt(game.Colony().region);
      const CommonLogic::TemperamentPreset preset = CommonLogic::PresetOf(temperament);
      Assert::IsTrue(colony.odds == preset.odds);
      Assert::IsTrue(colony.doctrine.standing == preset.doctrine.standing);
      Assert::IsTrue(game.universe.Truth().SensorAt(game.marrow, game.Colony().region).has_value());
    }
  }

  // D114, SB.6: a colony with no defender sights the raid within the hour of its launch and asks, as
  // every temperament does, for reinforcements and for Defences as its project. The seat hears each
  // when the light from Marrow reaches Cradle.
  TEST_METHOD(AColonyWithNoDefenderAsksOnSightingAndIsHeardAtLightSpeed)
  {
    Game game = MakeGame(Temperament::Bold);
    Assert::IsTrue(game.universe.AdvanceTo(game.RaidLaunches() - SimDuration::Minutes(1)));
    Assert::AreEqual(std::size_t{0}, game.RaidRequests());
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
    const GovernorRequest reinforcements = game.Request(asked);
    Assert::IsTrue(reinforcements.region == game.Colony().region && reinforcements.seat == game.seat);
    Assert::IsTrue(reinforcements.raidPoints >= 1 && reinforcements.raidArrives > reinforcements.drafted);
    Assert::IsTrue(reinforcements.state == RequestState::OnItsWay);

    const GameLogic::World& world = game.universe.Truth();
    const CommonLogic::PlaceId seatPlace = world.SeatPlace(game.seat);
    const SimTime heard =
      CommonLogic::ArrivalAtReceiver(
        world.System().BodyPositionAt(game.marrow, reinforcements.drafted.InSeconds()), reinforcements.drafted,
        [&](double _timeSeconds) { return world.PlacePositionAt(seatPlace, _timeSeconds); }, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS)
        .arrival;
    Assert::IsTrue(reinforcements.heard == heard);
    Assert::IsTrue(heard > reinforcements.drafted);

    Assert::AreEqual(std::size_t{2}, game.RaidRequests());
    const GovernorRequest& project = game.Request(game.AwaitRequest(RequestKind::Project, true, game.universe.Now()));
    Assert::IsTrue(project.module == ModuleKind::Defenses && project.level == 1);
    Assert::IsTrue(project.contact == reinforcements.contact);

    Assert::IsTrue(game.universe.AdvanceTo(heard - SimDuration::Milliseconds(1)));
    Assert::IsTrue(game.Request(asked).state == RequestState::OnItsWay);
    Assert::IsTrue(game.universe.AdvanceTo(heard));
    Assert::IsTrue(game.Request(asked).state == RequestState::Open);

    // Asked once for the raid, however often the governor looks again.
    Assert::IsTrue(game.universe.AdvanceTo(heard + SimDuration::Hours(6)));
    Assert::AreEqual(std::size_t{2}, game.RaidRequests());
  }

  // D114: behind Defences 1, one point of walls, the colony foresees that it holds at a cost against
  // the raid's one point: only a cautious governor asks, and for reinforcements alone, since it does
  // not foresee a siege.
  TEST_METHOD(ADugInColonyAsksOnlyIfCautious)
  {
    for (const Temperament temperament : CommonLogic::TEMPERAMENTS)
    {
      Game game = MakeGame(temperament);
      CommonLogic::GovernorPlan plan = game.Colony().plan;
      plan.dial = CommonLogic::Dial::Arm;
      CommonLogic::OrderRequest order;
      order.kind = CommonLogic::OrderKind::SetPlan;
      order.recipient = game.Colony().region;
      order.plan = plan;
      Assert::IsTrue(game.universe.Submit(game.seat, order).has_value());
      Assert::IsTrue(game.universe.AdvanceTo(game.RaidLaunches() + SimDuration::Hours(2)));
      Assert::AreEqual(1, game.universe.Outposts()[game.Colony().outpost].Level(ModuleKind::Defenses));
      const bool cautious = temperament == Temperament::Cautious;
      Assert::AreEqual(std::size_t{cautious ? 1U : 0U}, game.RaidRequests());
      if (cautious)
      {
        Assert::IsTrue(game.Request(game.AwaitRequest(RequestKind::Reinforcements, true, game.universe.Now())).raidPoints == 1);
      }
    }
  }

  // ADR-061: the request's report reaches the seat's view exactly when the request is heard, as it was
  // drafted, and an answer sent at that moment is taken.
  TEST_METHOD(TheSeatHearsOfARequestWhenItIsHeard)
  {
    Game game = MakeGame(Temperament::Steady);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
    const SimTime heard = game.Request(asked).heard;
    Assert::IsTrue(game.universe.AdvanceTo(heard - SimDuration::Milliseconds(1)));
    Assert::IsTrue(game.universe.View(game.seat).FindRequest(asked) == nullptr);
    Assert::IsTrue(game.universe.AdvanceTo(heard));
    const CommonLogic::RequestReading* reading = game.universe.View(game.seat).FindRequest(asked);
    Assert::IsTrue(reading != nullptr);
    Assert::IsTrue(reading->received == heard && reading->report.request == asked);
    Assert::IsTrue(reading->report.about.kind == RequestKind::Reinforcements && reading->report.about.raidPoints == 1);
    Assert::IsTrue(reading->report.about.state == RequestState::OnItsWay && reading->report.body == game.marrow);
    Assert::IsTrue(reading->report.plan == game.Colony().plan);
    const std::optional<CommonLogic::OrderRequest> refusal = game.Answer(asked, RequestAnswer::Refused);
    Assert::IsTrue(game.universe.Submit(game.seat, refusal.value_or(CommonLogic::OrderRequest{})).has_value());
  }

  // SB.6: a refusal travels to the governor as an order, which marks the request answered when it lands.
  TEST_METHOD(ARefusalClosesTheRequestWhenItLands)
  {
    Game game = MakeGame(Temperament::Steady);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
    Assert::IsFalse(game.Answer(asked, RequestAnswer::Refused).has_value()); // the seat has not heard of it
    CommonLogic::OrderRequest early;
    early.kind = CommonLogic::OrderKind::AnswerRequest;
    early.recipient = game.Request(asked).region;
    early.request = asked;
    early.answer = RequestAnswer::Refused;
    Assert::IsFalse(game.universe.Submit(game.seat, early).has_value()); // nor will the server take one before
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));

    Assert::IsFalse(game.Answer(asked, RequestAnswer::Granted).has_value()); // only a founding is granted
    const std::optional<CommonLogic::OrderRequest> refusal = game.Answer(asked, RequestAnswer::Refused);
    const std::optional<std::uint64_t> sent = game.universe.Submit(game.seat, refusal.value_or(CommonLogic::OrderRequest{}));
    Assert::IsTrue(sent.has_value());
    Assert::IsTrue(game.Request(asked).state == RequestState::Answered && game.Request(asked).answer == RequestAnswer::Refused);
    Assert::IsFalse(game.universe.Submit(game.seat, refusal.value_or(CommonLogic::OrderRequest{})).has_value()); // answered once

    const CommonLogic::OrderRecord* record = game.universe.View(game.seat).FindOrder(sent.value_or(0));
    Assert::IsTrue(record != nullptr);
    const SimTime lands = record != nullptr ? record->drafted.lands : game.universe.Now();
    Assert::IsTrue(lands > game.universe.Now());
    Assert::IsTrue(game.universe.AdvanceTo(lands - SimDuration::Milliseconds(1)));
    Assert::IsTrue(game.Request(asked).state == RequestState::Answered);
    Assert::IsTrue(game.universe.AdvanceTo(lands + SimDuration::Seconds(1)));
    Assert::IsTrue(game.Request(asked).state == RequestState::Closed);
  }

  // SB.6: sending the drafted reinforcements sends a guard docked at home to the colony, which holds.
  TEST_METHOD(SendingTheDraftedReinforcementsHoldsTheColony)
  {
    Game game = MakeGame(Temperament::Steady, true);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
    Assert::IsFalse(game.Drafted(asked).has_value()); // nothing to send before it is heard
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));

    const std::optional<CommonLogic::OrderRequest> drafted = game.Drafted(asked);
    Assert::IsTrue(drafted.has_value());
    const CommonLogic::OrderRequest order = drafted.value_or(CommonLogic::OrderRequest{});
    Assert::IsTrue(order.kind == CommonLogic::OrderKind::SendShip && order.site == game.marrow && order.errand == ShipErrand::Move);
    Assert::IsTrue(game.universe.Ships()[order.ship].kind == ShipKind::Guard);
    Assert::IsTrue(game.universe.Submit(game.seat, order).has_value());
    const std::optional<CommonLogic::OrderRequest> answer = game.Answer(asked, RequestAnswer::Sent);
    Assert::IsTrue(game.universe.Submit(game.seat, answer.value_or(CommonLogic::OrderRequest{})).has_value());
    Assert::IsTrue(game.Request(asked).answer == RequestAnswer::Sent);

    const SimTime lands = game.RaidLands();
    Assert::IsTrue(game.universe.AdvanceTo(lands + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS) + SimDuration::Minutes(1)));
    Assert::IsTrue(game.Request(asked).state == RequestState::Closed);
    Assert::IsFalse(game.ColonySettlement().siegeSince.has_value());
    Assert::IsFalse(game.ColonySettlement().OutputStoppedAt(game.universe.Now()));
  }

  // SB.6: sending the drafted project makes Defences the colony's project when the plan lands.
  TEST_METHOD(SendingTheDraftedProjectChangesThePlan)
  {
    Game game = MakeGame(Temperament::Steady);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Project, true, game.RaidLaunches() + SimDuration::Hours(1));
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));
    const std::optional<CommonLogic::OrderRequest> drafted = game.Drafted(asked);
    Assert::IsTrue(drafted.has_value());
    const CommonLogic::OrderRequest order = drafted.value_or(CommonLogic::OrderRequest{});
    Assert::IsTrue(order.kind == CommonLogic::OrderKind::SetPlan && order.recipient == game.Colony().region);
    const std::optional<std::uint64_t> sent = game.universe.Submit(game.seat, order);
    Assert::IsTrue(sent.has_value());
    const CommonLogic::OrderRecord* record = game.universe.View(game.seat).FindOrder(sent.value_or(0));
    Assert::IsTrue(record != nullptr);
    Assert::IsTrue(game.universe.AdvanceTo((record != nullptr ? record->drafted.lands : game.universe.Now()) + SimDuration::Seconds(1)));
    Assert::IsTrue(game.Colony().plan.project == ModuleKind::Defenses && game.Colony().plan.projectLevel == 1);
  }

  // D431: a request for Defences the seat leaves unanswered for twelve hours is taken by its governor, once
  // an answer sent in time would have landed. The seat hears so by light, knows the plan then in force, and
  // the colony holds. After its time the seat can no longer answer. The run is saved at each step.
  TEST_METHOD(AnUnansweredRequestForDefencesIsTakenByItsGovernor)
  {
    Game game = MakeGame(Temperament::Steady);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Project, true, game.RaidLaunches() + SimDuration::Hours(1));
    const CommonLogic::GovernorPlan before = game.Colony().plan;
    const SimTime until = game.Request(asked).heard + SimDuration::Hours(CommonLogic::GOVERNOR_TAKES_AFTER_HOURS);
    Assert::IsTrue(CommonLogic::IsTakenUnanswered(game.Request(asked)) && CommonLogic::AnswerUntil(game.Request(asked)) == until);
    const auto standing = [&]
    {
      const CommonLogic::PlaceView& view = game.universe.View(game.seat);
      const CommonLogic::RequestReading* const reading = view.FindRequest(asked);
      return reading != nullptr ? std::optional{CommonLogic::StandingOf(view, reading->report, game.universe.Now())} : std::nullopt;
    };

    Assert::IsTrue(game.universe.AdvanceTo(until - SimDuration::Milliseconds(1)));
    Assert::IsTrue(standing() == CommonLogic::RequestStanding::Asks);
    const CommonLogic::OrderRequest refusal = game.Answer(asked, RequestAnswer::Refused).value_or(CommonLogic::OrderRequest{});
    {
      GameLogic::Universe answered = SaveAndLoad(game.universe);
      Assert::IsTrue(answered.Submit(game.seat, refusal).has_value(), L"The last moment to answer");
      Assert::IsTrue(answered.AdvanceTo(until + SimDuration::Hours(2)));
      Assert::IsTrue(answered.Requests()[asked].answer == RequestAnswer::Refused && answered.Colonies()[0].plan == before);
    }
    Assert::IsTrue(game.universe.AdvanceTo(until));
    game.universe = SaveAndLoad(game.universe);
    Assert::IsFalse(game.universe.Submit(game.seat, refusal).has_value(), L"It is the governor's now");
    Assert::IsTrue(standing() == CommonLogic::RequestStanding::WithGovernor);
    Assert::IsTrue(game.Request(asked).state == RequestState::Open && game.Colony().plan == before);

    // Marrow is about five light-minutes out: the governor has decided by then, and the word comes as far again.
    for (SimTime at = until; game.Request(asked).state == RequestState::Open && at < until + SimDuration::Hours(1);
         at = at + SimDuration::Minutes(1))
    {
      Assert::IsTrue(game.universe.AdvanceTo(at));
    }
    const SimTime takenBy = game.universe.Now();
    Assert::IsTrue(takenBy > until + SimDuration::Minutes(1) && takenBy < until + SimDuration::Minutes(20));
    Assert::IsTrue(game.Request(asked).state == RequestState::Closed && game.Request(asked).answer == RequestAnswer::Taken);
    Assert::IsTrue(game.Colony().plan.project == ModuleKind::Defenses && game.Colony().plan.projectLevel == 1);
    Assert::IsTrue(game.Colony().plan.dial == before.dial && game.Colony().plan.keepDays == before.keepDays);
    Assert::IsTrue(standing() == CommonLogic::RequestStanding::WithGovernor, L"The word of it is on its way");
    game.universe = SaveAndLoad(game.universe);
    Assert::IsTrue(game.universe.AdvanceTo(takenBy + SimDuration::Minutes(20)));
    Assert::IsTrue(standing() == CommonLogic::RequestStanding::Taken);
    const CommonLogic::RequestReading* const reading = game.universe.View(game.seat).FindRequest(asked);
    Assert::IsTrue(reading != nullptr && reading->received == game.Request(asked).heard && reading->told > reading->report.taken &&
                   reading->report.taken > until && reading->report.plan == game.Colony().plan);
    Assert::IsTrue(game.universe.View(game.seat).PlanOf(game.Colony().region).confirmed == game.Colony().plan);
    Assert::AreEqual(game.universe.StateHash(), SaveAndLoad(game.universe).StateHash());

    // A plan of the seat's that lands later is the one in force again.
    {
      GameLogic::Universe changed = SaveAndLoad(game.universe);
      CommonLogic::OrderRequest change;
      change.kind = CommonLogic::OrderKind::SetPlan;
      change.recipient = game.Colony().region;
      change.plan = before;
      Assert::IsTrue(changed.Submit(game.seat, change).has_value());
      Assert::IsTrue(changed.AdvanceTo(changed.Now() + SimDuration::Minutes(30)));
      Assert::IsTrue(changed.Colonies()[0].plan == before && changed.View(game.seat).PlanOf(change.recipient).confirmed == before);
    }

    Assert::IsTrue(game.universe.AdvanceTo(game.RaidLands() + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS)));
    Assert::AreEqual(1, game.universe.Outposts()[game.Colony().outpost].Level(ModuleKind::Defenses));
    Assert::IsFalse(game.ColonySettlement().OutputStoppedAt(game.universe.Now()) || game.ColonySettlement().siegeSince.has_value());
  }

  // D431: another project sent to the colony is the seat's answer too, and the governor leaves it. A plan
  // that keeps the project, and only turns the dial, is not.
  TEST_METHOD(AnotherProjectSentIsAnAnswerToo)
  {
    for (const bool project : {false, true})
    {
      Game game = MakeGame(Temperament::Steady);
      const std::uint32_t asked = game.AwaitRequest(RequestKind::Project, true, game.RaidLaunches() + SimDuration::Hours(1));
      Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard + SimDuration::Hours(1)));
      CommonLogic::OrderRequest change;
      change.kind = CommonLogic::OrderKind::SetPlan;
      change.recipient = game.Colony().region;
      change.plan = game.Colony().plan;
      change.plan.keepDays = 4;
      if (project)
      {
        change.plan.project = ModuleKind::Habitat;
        change.plan.projectLevel = 2;
      }
      Assert::IsTrue(game.universe.Submit(game.seat, change).has_value());
      const CommonLogic::PlaceView& view = game.universe.View(game.seat);
      Assert::IsTrue(CommonLogic::StandingOf(view, view.FindRequest(asked)->report, game.universe.Now()) ==
                     (project ? CommonLogic::RequestStanding::Answered : CommonLogic::RequestStanding::Asks));
      Assert::IsTrue(game.universe.AdvanceTo(CommonLogic::AnswerUntil(game.Request(asked)) + SimDuration::Hours(1)));
      Assert::IsTrue((game.Request(asked).answer == RequestAnswer::Taken) == !project);
      Assert::IsTrue(game.Colony().plan.project == (project ? ModuleKind::Habitat : ModuleKind::Defenses) &&
                     game.Colony().plan.keepDays == 4);
    }
  }

  // ADR-071: Send on a project request builds on the plan the seat sent since, not the governor's.
  TEST_METHOD(AProjectIsDraftedOnTheSeatsLatestPlan)
  {
    Game game = MakeGame(Temperament::Steady);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Project, true, game.RaidLaunches() + SimDuration::Hours(1));
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));
    const CommonLogic::GovernorPlan before = game.Colony().plan;
    CommonLogic::OrderRequest change;
    change.kind = CommonLogic::OrderKind::SetPlan;
    change.recipient = game.Colony().region;
    change.plan = before;
    change.plan.dial = before.dial == CommonLogic::Dial::Grow ? CommonLogic::Dial::Arm : CommonLogic::Dial::Grow;
    Assert::IsTrue(game.universe.Submit(game.seat, change).has_value());
    const std::optional<CommonLogic::OrderRequest> drafted = game.Drafted(asked);
    Assert::IsTrue(drafted.has_value());
    const CommonLogic::GovernorPlan plan = drafted.value_or(CommonLogic::OrderRequest{}).plan;
    Assert::IsTrue(plan.dial == change.plan.dial && plan.keepDays == change.plan.keepDays && plan.sendTo == change.plan.sendTo);
    Assert::IsTrue(plan.project == game.Request(asked).module && plan.projectLevel == game.Request(asked).level);
  }

  // SB.12, ADR-038: each answer to a request is a row of Choices.csv, naming the colony by its body:
  // the drafted order sent as it is, sent altered, or refused. The run is hosted from the fixture's save.
  TEST_METHOD(AnAnswerIsLoggedAsSentAlteredOrRefused)
  {
    Game game = MakeGame(Temperament::Steady);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Project, true, game.RaidLaunches() + SimDuration::Hours(1));
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));
    for (const std::string_view expected : {"sent", "altered", "refused"})
    {
      const CommonLogic::ChoiceRecord row = RowOfAnswer(
        game, asked,
        [&game, expected](GameLogic::HostedRun& _run, const CommonLogic::RequestReport& _report)
        {
          if (expected == "refused")
          {
            Assert::IsTrue(
              _run.Submit(CommonLogic::AnswerOrderFor(_report, RequestAnswer::Refused).value_or(CommonLogic::OrderRequest{})).has_value());
            return;
          }
          SendDrafted(_run, _report, game.universe.System(),
                      [expected](CommonLogic::OrderRequest& _order)
                      {
                        if (expected == "altered")
                        {
                          _order.plan.dial = _order.plan.dial == CommonLogic::Dial::Grow ? CommonLogic::Dial::Arm : CommonLogic::Dial::Grow;
                        }
                      });
        });
      Assert::AreEqual(std::string("request-project-") + std::string(expected), row.choice);
      Assert::AreEqual(std::string("Marrow"), row.region);
    }
  }

  // SB.12, ADR-038: a goods request sent as drafted, and leave to found granted, are logged by their own
  // kinds. The goods draft reads the clock, for the flight's propellant, and the draft is read at the
  // same moment the order is sent.
  TEST_METHOD(AGoodsRequestAndAFoundingAreLoggedByTheirKinds)
  {
    Game goods = MakeGame(Temperament::Steady, false, 3); // Shipyard 3 builds the freighter (D108)
    Assert::IsTrue(goods.universe.OrderShip(goods.outpost, ShipKind::Freighter).has_value());
    Assert::IsTrue(goods.universe.AdvanceTo(goods.universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Freighter)));
    BuildADepotAtTheColony(goods);
    const std::uint32_t needs = goods.AwaitRequest(RequestKind::Goods, false, goods.universe.Now() + SimDuration::Days(3));
    Assert::IsTrue(goods.universe.AdvanceTo(goods.Request(needs).heard));
    const CommonLogic::ChoiceRecord sent =
      RowOfAnswer(goods, needs, [&goods](GameLogic::HostedRun& _run, const CommonLogic::RequestReport& _report)
                  { SendDrafted(_run, _report, goods.universe.System(), [](CommonLogic::OrderRequest&) {}); });
    Assert::AreEqual(std::string("request-goods-sent"), sent.choice);
    Assert::AreEqual(std::string("Marrow"), sent.region);

    Game founding = MakeFoundingGame();
    const std::uint32_t leave = founding.AwaitRequest(RequestKind::Found, false, founding.RaidLaunches());
    Assert::IsTrue(founding.universe.AdvanceTo(founding.Request(leave).heard));
    const CommonLogic::ChoiceRecord granted = RowOfAnswer(
      founding, leave,
      [](GameLogic::HostedRun& _run, const CommonLogic::RequestReport& _report)
      {
        Assert::IsTrue(
          _run.Submit(CommonLogic::AnswerOrderFor(_report, RequestAnswer::Granted).value_or(CommonLogic::OrderRequest{})).has_value());
      });
    Assert::AreEqual(std::string("request-found-granted"), granted.choice);
    Assert::AreEqual(std::string("Marrow"), granted.region);
  }

  // D114: a governor that finishes its project asks for a new one, drafting the project's next level.
  TEST_METHOD(AGovernorAsksForANewProjectWhenItsProjectIsDone)
  {
    Game game = MakeGame(Temperament::Steady);
    const CommonLogic::GovernorPlan plan = game.Colony().plan;
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Project, false, game.RaidLaunches());
    const GovernorRequest& request = game.Request(asked);
    Assert::IsTrue(request.module == plan.project && request.level == plan.projectLevel + 1 && request.raidPoints == 0);
    Assert::AreEqual(plan.projectLevel, game.universe.Outposts()[game.Colony().outpost].Level(plan.project));
  }

  // D114, D244: a colony whose store falls below its reserve asks for goods, once until every store is
  // back at its reserve; the request is then cleared, and the governor may ask again.
  TEST_METHOD(AColonyBelowItsReserveAsksForGoodsOnceUntilItRecovers)
  {
    Game game = MakeGame(Temperament::Steady);
    BuildADepotAtTheColony(game);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Goods, false, game.universe.Now() + SimDuration::Days(3));
    Assert::AreEqual(1, game.universe.Outposts()[game.Colony().outpost].Level(ModuleKind::Depot));
    Assert::IsTrue(game.Request(asked).good == CommonLogic::Resource::Materials);
    Assert::IsFalse(game.Request(asked).cleared);

    const CommonLogic::PlaceId colony = game.Colony().region;
    const auto low = [&]
    {
      for (const CommonLogic::Resource resource : {CommonLogic::Resource::Materials, CommonLogic::Resource::Propellant})
      {
        const std::uint32_t store = game.universe.StoreOf(colony, resource).value_or(0);
        if (game.universe.PoolAmountTenths(store) < game.universe.PoolReserveTenths(store))
        {
          return true;
        }
      }
      return false;
    };
    // While a store is low it asks no more; at the first look after every store is back, it is cleared.
    while (low())
    {
      Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + SimDuration::Minutes(CommonLogic::GOVERNOR_LOOKS_EVERY_MINUTES)));
      std::size_t goods = 0;
      for (const GovernorRequest& request : game.universe.Requests())
      {
        goods += request.kind == RequestKind::Goods ? 1 : 0;
      }
      Assert::AreEqual(std::size_t{1}, goods);
    }
    Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + SimDuration::Minutes(CommonLogic::GOVERNOR_LOOKS_EVERY_MINUTES)));
    Assert::IsTrue(low() || game.Request(asked).cleared);
  }

  // SB.6: the drafted cargo is a freighter docked at home with up to half its hold of each good from
  // above home's reserves; sent, it carries them to the colony as a haul does, and comes home empty.
  TEST_METHOD(SendingTheDraftedCargoCarriesItToTheColony)
  {
    Game game = MakeGame(Temperament::Steady, false, 3); // Shipyard 3 builds the freighter (D108)
    Assert::IsTrue(game.universe.OrderShip(game.outpost, ShipKind::Freighter).has_value());
    Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Freighter)));
    BuildADepotAtTheColony(game);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Goods, false, game.universe.Now() + SimDuration::Days(3));
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));
    const std::optional<CommonLogic::OrderRequest> drafted = game.Drafted(asked);
    Assert::IsTrue(drafted.has_value());
    const CommonLogic::OrderRequest order = drafted.value_or(CommonLogic::OrderRequest{});
    const std::int64_t half = CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TENTHS_PER_UNIT / 2;
    Assert::IsTrue(order.kind == CommonLogic::OrderKind::SendCargo && order.recipient == game.region && order.site == game.marrow);
    Assert::IsTrue(game.universe.Ships()[order.ship].kind == ShipKind::Freighter);
    Assert::IsTrue(order.cargoMaterialsTenths > 0 && order.cargoMaterialsTenths <= half && order.cargoPropellantTenths <= half);

    const CommonLogic::PlaceId colony = game.Colony().region;
    const std::int64_t homeMaterials = StoreTenths(game.universe, game.region, CommonLogic::Resource::Materials);
    const std::int64_t colonyMaterials = StoreTenths(game.universe, colony, CommonLogic::Resource::Materials);
    // Home is where the seat is: the order reaches its governor as soon as it is sent.
    const std::optional<CommonLogic::OrderMoments> reaches = game.universe.Draft(game.seat, order);
    Assert::IsTrue(reaches.has_value());
    Assert::IsTrue(game.universe.Submit(game.seat, order).has_value());
    const std::optional<CommonLogic::OrderRequest> answer = game.Answer(asked, RequestAnswer::Sent);
    Assert::IsTrue(game.universe.Submit(game.seat, answer.value_or(CommonLogic::OrderRequest{})).has_value());
    Assert::IsTrue(game.universe.AdvanceTo(reaches.value_or(CommonLogic::OrderMoments{}).lands));
    Assert::IsTrue(game.universe.Ships()[order.ship].state == GameLogic::ShipState::Hauling);
    Assert::AreEqual(homeMaterials - order.cargoMaterialsTenths, StoreTenths(game.universe, game.region, CommonLogic::Resource::Materials));
    Assert::AreEqual(std::size_t{1}, game.universe.Hauls().size());

    // It lands at the colony's store, and the freighter, docked away from its base, comes home.
    const GameLogic::Haul haul = game.universe.Hauls()[0];
    SimTime lands = game.universe.Convoys()[haul.firstConvoy].arrival;
    for (std::uint32_t convoy = haul.firstConvoy; convoy < haul.firstConvoy + haul.convoyCount; ++convoy)
    {
      lands = std::max(lands, game.universe.Convoys()[convoy].arrival);
    }
    Assert::IsTrue(game.universe.AdvanceTo(lands - SimDuration::Seconds(1)));
    const std::int64_t before = StoreTenths(game.universe, colony, CommonLogic::Resource::Materials);
    Assert::IsTrue(before >= colonyMaterials);
    Assert::IsTrue(game.universe.AdvanceTo(lands + SimDuration::Seconds(1)));
    Assert::IsTrue(StoreTenths(game.universe, colony, CommonLogic::Resource::Materials) >= before + order.cargoMaterialsTenths - 1);
    const GameLogic::Ship& freighter = game.universe.Ships()[order.ship];
    Assert::IsTrue(freighter.state == GameLogic::ShipState::Flying);
    Assert::IsTrue(freighter.flight.has_value() && freighter.flight->to == game.cradle);
  }

  // SB.6: a cargo goes from a freighter at its base to a settlement of another region, is something and
  // no more than a hold, and is paid from above the reserves.
  TEST_METHOD(ACargoIsRefusedWhereTheRulesSay)
  {
    Game game = MakeGame(Temperament::Steady, false, 3); // Shipyard 3 builds the freighter (D108)
    Assert::IsTrue(game.universe.OrderShip(game.outpost, ShipKind::Freighter).has_value());
    Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + CommonLogic::ShipBuildDuration(ShipKind::Freighter)));
    std::uint32_t freighter = 0;
    while (freighter < game.universe.Ships().size() && game.universe.Ships()[freighter].kind != ShipKind::Freighter)
    {
      ++freighter;
    }
    Assert::IsTrue(freighter < game.universe.Ships().size());
    const std::int64_t hold = std::int64_t{CommonLogic::CONVOY_LOAD_UNITS} * CommonLogic::TENTHS_PER_UNIT;
    using CommonLogic::SendRefusal;
    const auto refusal = [&](std::uint32_t _ship, CommonLogic::BodyId _to, std::int64_t _materials, std::int64_t _propellant)
    { return game.universe.SendCargo(_ship, _to, _materials, _propellant).error_or(SendRefusal::NoSuchShip); };
    Assert::IsTrue(refusal(freighter, game.marrow, 0, 0) == SendRefusal::BadLoad);
    Assert::IsTrue(refusal(freighter, game.marrow, hold, 1) == SendRefusal::BadLoad);
    Assert::IsTrue(refusal(freighter, game.cradle, 10, 0) == SendRefusal::AlreadyThere);
    Assert::IsTrue(refusal(freighter, Body(game.universe, "Veil"), 10, 0) == SendRefusal::NoDestination);
    // All home holds above its reserve of propellant is short by the flight's charge.
    const std::uint32_t propellant = game.universe.StoreOf(game.region, CommonLogic::Resource::Propellant).value_or(0);
    const std::int64_t spare = game.universe.PoolAmountTenths(propellant) - game.universe.PoolReserveTenths(propellant);
    Assert::IsTrue(spare > 0 && spare <= hold);
    Assert::IsTrue(refusal(freighter, game.marrow, 0, spare) == SendRefusal::GoodsShort);
    Assert::IsTrue(refusal(0, game.marrow, 10, 0) == SendRefusal::NoSuchShip); // the settler that founded is gone
    Assert::IsTrue(game.universe.SendCargo(freighter, game.marrow, 10, 10).has_value());
    Assert::IsTrue(refusal(freighter, game.marrow, 10, 0) == SendRefusal::NotDocked);
  }

  // ADR-060: a cargo order keeps its load through a save, in the places of the pool and the convoy.
  TEST_METHOD(ACargoOrderIsSaved)
  {
    CommonLogic::Order order;
    order.kind = CommonLogic::OrderKind::SendCargo;
    order.ship = 3;
    order.site = CommonLogic::BodyId{2};
    order.cargoMaterialsTenths = 120;
    order.cargoPropellantTenths = 30;
    NeuronCore::SaveArchive written = NeuronCore::SaveArchive::ForWriting();
    order.Serialize(written);
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    CommonLogic::Order read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood());
    Assert::AreEqual(120U, read.cargoMaterialsTenths);
    Assert::AreEqual(30U, read.cargoPropellantTenths);
    Assert::AreEqual(0U, read.pool);
    Assert::AreEqual(0U, read.convoy);
    Assert::AreEqual(3U, read.ship);
  }

  // D160, D245: on stage B's Valen, a colony whose Command reaches 2 asks once for leave to found on
  // Splint, and the seat hears it after the light delay from Marrow.
  TEST_METHOD(AColonyAsksToFoundWhenItsCommandReachesTwo)
  {
    Game game = MakeFoundingGame();
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Found, false, game.RaidLaunches());
    const GovernorRequest& request = game.Request(asked);
    Assert::AreEqual(CommonLogic::FOUND_ASK_COMMAND_LEVEL, game.universe.Outposts()[game.Colony().outpost].Level(ModuleKind::Command));
    Assert::IsTrue(request.region == game.Colony().region && request.state == RequestState::OnItsWay);
    Assert::IsTrue(request.heard > request.drafted);
    Assert::IsTrue(game.universe.AdvanceTo(request.heard));
    Assert::IsTrue(game.Request(asked).state == RequestState::Open);
    Assert::IsTrue(game.universe.View(game.seat).FindRequest(asked) != nullptr);
    Assert::IsFalse(game.Drafted(asked).has_value()); // leave is granted or refused, not drafted (D243)
    Assert::IsFalse(game.Answer(asked, RequestAnswer::Sent).has_value());
    Assert::AreEqual(std::size_t{1}, FoundRequests(game.universe));
  }

  // D244, D245: refused, the governor builds no settler and does not ask again.
  TEST_METHOD(ARefusedFoundingIsNotAskedAgain)
  {
    Game game = MakeFoundingGame();
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Found, false, game.RaidLaunches());
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));
    const std::optional<CommonLogic::OrderRequest> refusal = game.Answer(asked, RequestAnswer::Refused);
    Assert::IsTrue(game.universe.Submit(game.seat, refusal.value_or(CommonLogic::OrderRequest{})).has_value());
    Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + SimDuration::Days(6)));
    Assert::IsTrue(game.Request(asked).state == RequestState::Closed);
    Assert::AreEqual(std::size_t{1}, FoundRequests(game.universe));
    Assert::IsFalse(HasSettler(game.universe, game.Colony().outpost));
    Assert::IsFalse(game.universe.Truth().SettlementAtBody(Body(game.universe, "Splint")).has_value());
  }

  // D245: granted, the governor builds a settler at its own Shipyard and founds on Splint, which joins
  // the colony's region: no charter, no second colony, and the governor still builds at Marrow.
  TEST_METHOD(AGrantedFoundingSettlesSplintInTheColonysRegion)
  {
    Game game = MakeFoundingGame();
    const std::uint32_t colonyOutpost = game.Colony().outpost;
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Found, false, game.RaidLaunches());
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));
    const std::optional<CommonLogic::OrderRequest> grant = game.Answer(asked, RequestAnswer::Granted);
    Assert::IsTrue(game.universe.Submit(game.seat, grant.value_or(CommonLogic::OrderRequest{})).has_value());

    const CommonLogic::BodyId splint = Body(game.universe, "Splint");
    Assert::IsTrue(game.universe.KeptSites().IsKept() ||
                   game.universe.KeepDiscoverySites(GameLogic::PLAYER_EMPIRE, game.cradle, Body(game.universe, "Veil")));
    Assert::IsTrue(game.universe.KeptSites().KeepsOldWar() || game.universe.KeepDiscoveryOldWar(splint));
    Assert::IsFalse(game.universe.KeptSites().IsObserved(CommonLogic::DiscoveryRecord::Shelter));
    std::optional<GameLogic::SettlementId> settled;
    for (SimTime at = game.universe.Now(); at <= game.RaidLaunches() && !settled.has_value(); at = at + SimDuration::Hours(1))
    {
      Assert::IsTrue(game.universe.AdvanceTo(at));
      settled = game.universe.Truth().SettlementAtBody(splint);
    }
    if (!settled.has_value())
    {
      Assert::Fail(L"Splint was not settled before the colony raid launched.");
      return;
    }
    Assert::IsTrue(game.Request(asked).state == RequestState::Closed);
    // The governor's settlement there sees the shelter, as a survey would (D436).
    Assert::IsTrue(game.universe.KeptSites().IsObserved(CommonLogic::DiscoveryRecord::Shelter));
    Assert::IsTrue(game.universe.Truth().SettlementAt(*settled).region == game.Colony().region);
    Assert::AreEqual(std::size_t{1}, game.universe.Colonies().size());
    Assert::IsTrue(game.universe.Charters().empty());
    Assert::AreEqual(colonyOutpost, game.Colony().outpost);
    Assert::IsTrue(game.universe.Outposts()[colonyOutpost].Level(ModuleKind::Shipyard) >= CommonLogic::ShipyardLevelFor(ShipKind::Settler));
    Assert::IsFalse(HasSettler(game.universe, colonyOutpost)); // the settler became the settlement
    // One settler was built for it, not one at each look.
    Assert::AreEqual(std::ptrdiff_t{1},
                     std::ranges::count_if(game.universe.Ships(), [&](const GameLogic::Ship& _ship)
                                           { return _ship.kind == ShipKind::Settler && _ship.outpost == colonyOutpost; }));
    Assert::AreEqual(std::size_t{1}, FoundRequests(game.universe));
  }

  // D447: the governor's settler, landed on Splint while raiders are there, is not forgotten: once they have
  // gone, the governor founds with it where it is docked, and builds no second one.
  TEST_METHOD(AGovernorsSettlerPreventedOnSplintFoundsOnceTheRaidersLeave)
  {
    Game game = MakeFoundingGame();
    const std::uint32_t colonyOutpost = game.Colony().outpost;
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Found, false, game.RaidLaunches());
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard));
    const std::optional<CommonLogic::OrderRequest> grant = game.Answer(asked, RequestAnswer::Granted);
    Assert::IsTrue(game.universe.Submit(game.seat, grant.value_or(CommonLogic::OrderRequest{})).has_value());
    const CommonLogic::BodyId splint = Body(game.universe, "Splint");
    const auto settler = [&]
    {
      return std::ranges::find_if(game.universe.Ships(), [&](const GameLogic::Ship& _ship)
                                  { return _ship.kind == ShipKind::Settler && _ship.outpost == colonyOutpost; });
    };
    const CommonLogic::ForceId raider = game.universe.AddForce(GameLogic::RAIDER_EMPIRE, 1, splint);
    const auto stuck = [&]
    {
      const auto ship = settler();
      return ship != game.universe.Ships().end() && ship->state == GameLogic::ShipState::Docked && ship->body == splint;
    };
    for (SimTime at = game.universe.Now(); at <= game.RaidLaunches() && !stuck(); at = at + SimDuration::Hours(1))
    {
      Assert::IsTrue(game.universe.AdvanceTo(at));
    }
    Assert::IsTrue(stuck(), L"The settler landed among raiders and stayed docked");
    game.universe.AdvanceTo(game.universe.Now() + SimDuration::Days(1));
    Assert::IsTrue(stuck(), L"And waits while they are there");

    Assert::IsTrue(game.universe.Dispatch(raider, game.raiders.base, {1'000, std::nullopt}));
    const SimTime left = game.universe.Now();
    std::optional<GameLogic::SettlementId> settled;
    for (SimTime at = left; at <= left + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS + 1) && !settled.has_value();
         at = at + SimDuration::Hours(1))
    {
      Assert::IsTrue(game.universe.AdvanceTo(at));
      settled = game.universe.Truth().SettlementAtBody(splint);
    }
    Assert::IsTrue(settled.has_value(), L"Splint is settled within a day of the founding's length");
    Assert::AreEqual(std::ptrdiff_t{1},
                     std::ranges::count_if(game.universe.Ships(), [&](const GameLogic::Ship& _ship)
                                           { return _ship.kind == ShipKind::Settler && _ship.outpost == colonyOutpost; }));
  }

  // D245, SB.2: a colony with no unsettled body in its group never asks: stage A's Valen, which has no
  // Splint, and stage B's with Splint settled already.
  TEST_METHOD(NoFoundingIsAskedWithoutAnUnsettledBody)
  {
    for (const bool stageA : {true, false})
    {
      Game game =
        MakeGame(Temperament::Steady, false, 2, stageA ? CommonLogic::SystemKind::Valen : CommonLogic::SystemKind::ValenWithSplint);
      if (!stageA)
      {
        Assert::IsTrue(game.universe
                         .AddSettlement(GameLogic::PLAYER_EMPIRE, Body(game.universe, "Splint"), game.Colony().region,
                                        CommonLogic::SettlementKind::Outpost, {})
                         .has_value());
      }
      BuildCommandTwoAtTheColony(game);
      const std::uint32_t outpost = game.Colony().outpost;
      for (SimTime at = game.universe.Now();
           at <= game.RaidLaunches() && game.universe.Outposts()[outpost].Level(ModuleKind::Command) < CommonLogic::FOUND_ASK_COMMAND_LEVEL;
           at = at + SimDuration::Hours(1))
      {
        Assert::IsTrue(game.universe.AdvanceTo(at));
      }
      Assert::AreEqual(CommonLogic::FOUND_ASK_COMMAND_LEVEL, game.universe.Outposts()[outpost].Level(ModuleKind::Command));
      Assert::IsTrue(game.universe.AdvanceTo(game.universe.Now() + SimDuration::Days(1)));
      Assert::AreEqual(std::size_t{0}, FoundRequests(game.universe));
    }
  }

  // ADR-059: a request on its way and one answered are saved, and a loaded run goes on to hear them.
  // C-43 (ADR-055): the colony is in the seat's brief from the first report the seat hears of its
  // outpost, and not before: named for its body, governed from it, its outpost there, and standing by
  // the preset of the temperament the seat chartered. Choices.csv names its region from then on, and a
  // run restored from its save learns it again.
  TEST_METHOD(TheColonyIsInTheSeatsBriefOnceItsOutpostIsHeard)
  {
    const Game game = MakeGame(Temperament::Bold, false, 2, CommonLogic::SystemKind::Valen, true);
    const CommonLogic::PlaceId colonyRegion = game.Colony().region;
    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Restore(game.universe.Save().Bytes(), game.universe.DelayScaleHundredths()));
    const bool heard = std::ranges::any_of(run.View().Outposts(), [&](const CommonLogic::OutpostReading& _reading)
                                           { return _reading.report.region == colonyRegion; });
    Assert::AreEqual(heard ? std::size_t{2} : std::size_t{1}, run.Brief().regions.size(), L"Only what the seat has heard");
    run.CatchUp(run.Now() + SimDuration::Hours(2));
    Assert::AreEqual(std::size_t{2}, run.Brief().regions.size(), L"Heard within the hour's light");
    const CommonLogic::BriefRegion& colony = run.Brief().regions.back();
    Assert::IsTrue(colony.region == colonyRegion);
    Assert::AreEqual(std::string("Marrow"), colony.name);
    Assert::IsTrue(colony.governor == game.marrow);
    Assert::AreEqual(std::size_t{1}, colony.settlements.size());
    Assert::IsTrue(colony.settlements.front().body == game.marrow &&
                   colony.settlements.front().kind == CommonLogic::SettlementKind::Outpost);
    Assert::IsTrue(colony.pools.empty(), L"No report names its stores");
    const CommonLogic::TemperamentPreset bold = CommonLogic::PresetOf(Temperament::Bold);
    Assert::IsTrue(colony.odds == bold.odds, L"The chartered temperament's odds");
    for (std::uint8_t kind = 0; kind < CommonLogic::SITUATION_KIND_COUNT; ++kind)
    {
      const auto situation = static_cast<CommonLogic::SituationKind>(kind);
      Assert::IsTrue(colony.doctrine.AnswerTo(situation) == bold.doctrine.AnswerTo(situation), L"And its standing answers");
    }
    Assert::AreEqual(std::string("Cradle"), run.Brief().regions.front().name, L"The home region as it was");

    // A standing answer set for the colony is a row of Choices.csv under its name.
    CommonLogic::OrderRequest standing;
    standing.kind = CommonLogic::OrderKind::SetStandingAnswer;
    standing.recipient = colonyRegion;
    standing.premise = {CommonLogic::SituationKind::UnknownContactInbound, 0};
    standing.response = CommonLogic::Response::StandTo;
    Assert::IsTrue(run.Submit(standing).has_value());
    Assert::AreEqual(std::string("Marrow"), run.Recorded().choices.back().region);

    GameLogic::HostedRun restored(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(restored.Restore(run.SaveBytes(), game.universe.DelayScaleHundredths()));
    Assert::AreEqual(std::size_t{2}, restored.Brief().regions.size(), L"Learned again from the restored view");
    Assert::AreEqual(std::string("Marrow"), restored.Brief().regions.back().name);
  }

  // C-43: with the colony in the brief, the raid on it is on the seat's Briefing, its cards timed by
  // the seat's link to the colony's governor at Marrow; read without it, none of the colony's are; and
  // the home region's cards are the same either way.
  TEST_METHOD(TheRaidOnTheColonyIsOnTheBriefingOnceTheColonyIsInTheBrief)
  {
    Game game = MakeGame(Temperament::Steady);
    const CommonLogic::PlaceId colonyRegion = game.Colony().region;
    const auto heardOfIt = [&]
    {
      return std::ranges::any_of(game.universe.View(game.seat).Situations(),
                                 [&](const CommonLogic::SituationReading& _reading) { return _reading.report.region == colonyRegion; });
    };
    for (SimTime at = game.universe.Now(); !heardOfIt() && at <= game.RaidLands(); at = at + SimDuration::Minutes(10))
    {
      static_cast<void>(game.universe.AdvanceTo(at));
    }
    Assert::IsTrue(heardOfIt(), L"The seat hears of the raid on the colony");
    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Restore(game.universe.Save().Bytes(), game.universe.DelayScaleHundredths()));
    Assert::AreEqual(std::size_t{2}, run.Brief().regions.size());

    const CommonLogic::StarSystem system = CommonLogic::MakeSystem(run.Brief().system);
    const std::vector<CommonLogic::InMotion> inMotion = CommonLogic::OperationsInMotion(run.View());
    const auto read = [&](std::span<const CommonLogic::BriefRegion> _regions)
    {
      std::vector<CommonLogic::DeskRegion> regions;
      for (const CommonLogic::BriefRegion& region : _regions)
      {
        regions.push_back({region.region, region.governor});
      }
      CommonLogic::DeskInputs inputs;
      inputs.now = run.Now();
      inputs.seat = run.SeatNow();
      inputs.delayScaleHundredths = run.DelayScaleHundredths();
      inputs.regions = regions;
      inputs.inMotion = inMotion;
      return CommonLogic::ReadBriefing(run.View(), system, inputs).cards;
    };
    const std::vector<CommonLogic::BriefingCard> with = read(run.Brief().regions);
    const std::vector<CommonLogic::BriefingCard> without = read(std::span(run.Brief().regions).first(1));
    const auto ofColony = [&](const CommonLogic::BriefingCard& _card) { return _card.region == colonyRegion; };
    Assert::IsTrue(std::ranges::any_of(with, ofColony), L"The colony's raid is on the Briefing");
    Assert::IsFalse(std::ranges::any_of(without, ofColony), L"It was not, without the colony in the brief");
    const CommonLogic::SeatLink link{run.SeatNow(), game.marrow, run.DelayScaleHundredths()};
    const auto raid = std::ranges::find_if(with, [&](const CommonLogic::BriefingCard& _card)
                                           { return ofColony(_card) && _card.group == CommonLogic::BriefingGroup::NeedsYou; });
    Assert::IsTrue(raid != with.end() && raid->actBy.has_value() && raid->decideBy.has_value(), L"It needs the player, by a time");
    Assert::IsTrue(raid->decideBy == link.LeaveBy(system, raid->actBy.value_or(SimTime::Start())), L"Decided by the link to Marrow");
    Assert::IsTrue(raid->decideBy < raid->actBy, L"Before the raid acts, by the light to Marrow");
    std::vector<CommonLogic::BriefingCard> home;
    std::ranges::copy_if(with, std::back_inserter(home), [&](const CommonLogic::BriefingCard& _card) { return !ofColony(_card); });
    Assert::AreEqual(without.size(), home.size(), L"The home region's cards are the same");
    for (std::size_t index = 0; index < home.size(); ++index)
    {
      Assert::IsTrue(home[index].group == without[index].group && home[index].kind == without[index].kind &&
                     home[index].region == without[index].region && home[index].situations == without[index].situations &&
                     home[index].actBy == without[index].actBy && home[index].decideBy == without[index].decideBy);
    }
  }

  // D433: ordered to, home sends a guard ship for each raider a colony counts as soon as its request is
  // heard there, tells the seat, and the colony holds with no visit made.
  TEST_METHOD(HomeRelievesAColonyByItself)
  {
    Game game = MakeGame(Temperament::Steady, true);
    OrderGuards(game, {0, 0});
    Assert::IsTrue(game.universe.GuardOrdersOf(game.region) == CommonLogic::GuardOrders{0, 0});
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
    Assert::IsTrue(game.Request(asked).answer == RequestAnswer::None && GuardsBoundFor(game.universe, game.marrow) == 0);
    game.universe = SaveAndLoad(game.universe); // before home has heard
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard + SimDuration::Minutes(1)));
    Assert::IsTrue(game.Request(asked).answer == RequestAnswer::Relieved && game.Request(asked).state == RequestState::Closed);
    Assert::AreEqual(std::size_t{1}, GuardsBoundFor(game.universe, game.marrow));

    // The seat hears it from home, and has nothing left to answer.
    const CommonLogic::RequestReading* told = game.universe.View(game.seat).FindRequest(asked);
    Assert::IsTrue(told != nullptr && told->report.about.answer == RequestAnswer::Relieved && told->report.relief == 1);
    Assert::IsFalse(game.Drafted(asked).has_value());
    const std::uint64_t saved = game.universe.StateHash();
    Assert::AreEqual(saved, SaveAndLoad(game.universe).StateHash());

    const SimTime lands = game.RaidLands();
    Assert::IsTrue(game.universe.AdvanceTo(lands + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS) + SimDuration::Minutes(1)));
    Assert::IsFalse(game.ColonySettlement().siegeSince.has_value());
    Assert::IsFalse(game.ColonySettlement().OutputStoppedAt(game.universe.Now()));
  }

  // D433: home sends nothing it is to keep, nothing for a request the seat has answered, and nothing
  // before Relief standing order is researched; the request is the seat's then, as it was.
  TEST_METHOD(ReliefStaysHomeWhereTheOrderSaysSo)
  {
    const auto relieved = [](const CommonLogic::GuardOrders& _guards, bool _researched)
    {
      Game game = MakeGame(Temperament::Steady, true);
      OrderGuards(game, _guards, _researched);
      const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
      Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard + SimDuration::Minutes(1)));
      return game.Request(asked).answer == RequestAnswer::Relieved;
    };
    Assert::IsTrue(relieved({0, 0}, true));
    Assert::IsFalse(relieved({1, 0}, true), L"the one guard is to stay");
    Assert::IsFalse(relieved({CommonLogic::RELIEF_OFF, 0}, true));
    Assert::IsFalse(relieved({0, 0}, false), L"not researched");
  }

  // D433: the order also hears a request that is open when it lands, and one the seat refused stays so.
  TEST_METHOD(AnOrderGivenLateStillRelieves)
  {
    Game game = MakeGame(Temperament::Steady, true);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
    Assert::IsTrue(game.universe.AdvanceTo(game.Request(asked).heard + SimDuration::Minutes(5)));
    Game refused = game;
    OrderGuards(game, {0, 0});
    Assert::IsTrue(game.Request(asked).answer == RequestAnswer::Relieved);

    const std::optional<CommonLogic::OrderRequest> no = refused.Answer(asked, RequestAnswer::Refused);
    Assert::IsTrue(refused.universe.Submit(refused.seat, no.value_or(CommonLogic::OrderRequest{})).has_value());
    OrderGuards(refused, {0, 0});
    Assert::IsTrue(refused.Request(asked).answer == RequestAnswer::Refused);
    Assert::AreEqual(std::size_t{0}, GuardsBoundFor(refused.universe, refused.marrow));
  }

  TEST_METHOD(RequestsAreSaved)
  {
    Game game = MakeGame(Temperament::Steady);
    const std::uint32_t asked = game.AwaitRequest(RequestKind::Reinforcements, true, game.RaidLaunches() + SimDuration::Hours(1));
    GameLogic::Universe loaded = SaveAndLoad(game.universe);
    Assert::IsTrue(loaded.Requests().size() == game.universe.Requests().size());
    Assert::IsTrue(loaded.Requests()[asked] == game.Request(asked));
    const SimTime heard = game.Request(asked).heard;
    Assert::IsTrue(loaded.AdvanceTo(heard));
    Assert::IsTrue(loaded.Requests()[asked].state == RequestState::Open);
    const std::optional<CommonLogic::OrderRequest> refusal = Game::AnswerFrom(loaded, game.seat, asked, RequestAnswer::Refused);
    Assert::IsTrue(loaded.Submit(game.seat, refusal.value_or(CommonLogic::OrderRequest{})).has_value());
    GameLogic::Universe again = SaveAndLoad(loaded);
    Assert::IsTrue(again.Requests()[asked].state == RequestState::Answered);
    // The seat's reading of it is saved with it (ADR-061).
    const CommonLogic::RequestReading* reading = again.View(game.seat).FindRequest(asked);
    Assert::IsTrue(reading != nullptr && reading->report == loaded.View(game.seat).FindRequest(asked)->report);
    Assert::IsTrue(again.Save().Bytes().size() == loaded.Save().Bytes().size());
  }
};

} // namespace GameLogicTests
