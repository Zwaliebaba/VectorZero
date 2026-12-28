#include "pch.h"

#include "Colony.h"
#include "GovernorPlan.h"
#include "Ids.h"
#include "Module.h"
#include "Order.h"
#include "Outpost.h"
#include "OutpostState.h"
#include "PlaceView.h"
#include "ResearchTree.h"
#include "RunLog.h"
#include "RunRecorder.h"
#include "SaveArchive.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Temperament.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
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

constexpr std::uint64_t SEED = 20261210;
constexpr std::uint64_t STREAM = 3;
constexpr CommonLogic::EmpireId EMPIRE{0};
constexpr CommonLogic::EmpireId RAIDERS{1};

constexpr std::int64_t CARGO_MATERIALS_TENTHS = CommonLogic::COLONY_CARGO_MATERIALS * CommonLogic::TENTHS_PER_UNIT;
constexpr std::int64_t CARGO_PROPELLANT_TENTHS = CommonLogic::COLONY_CARGO_PROPELLANT * CommonLogic::TENTHS_PER_UNIT;

[[nodiscard]] CommonLogic::BodyId Body(const GameLogic::Universe& _universe, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _universe.System().FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body.");
  }
  return *body;
}

/// ShipTests' test layout: an outpost on Halla, standing for Cradle, at Command 2, Shipyard 2 and
/// Dock 1, its stores holding _materials and 60 units of propellant, a seat at Halla, and the
/// settler researched. Vesper Works is a far body of another bound group (D90).
struct Game
{
  GameLogic::Universe universe{SEED, STREAM};
  CommonLogic::PlaceId region;
  std::uint32_t materials = 0;
  std::uint32_t propellant = 0;
  std::uint32_t outpost = 0;
  CommonLogic::SeatId seat;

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
  void Charter()
  {
    // The charter is Reach 3, after the freighter (D108).
    if (!universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::Freighter) ||
        !universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::GovernorsCharter))
    {
      throw std::logic_error("The charter was refused.");
    }
  }
  /// Orders a settler and waits for it to dock.
  void Settler()
  {
    if (!universe.OrderShip(outpost, ShipKind::Settler).has_value() || !universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(7)))
    {
      throw std::logic_error("The settler was refused.");
    }
  }
  /// Sends the settler to found on Vesper Works, under a governor of _temperament, and waits until
  /// the colony is founded: two days after it lands (D21).
  SimTime FoundFar(Temperament _temperament)
  {
    const auto lands = universe.SendShip(0, Far(), ShipErrand::Found, _temperament);
    if (!lands.has_value())
    {
      throw std::logic_error("The settler was not sent.");
    }
    const SimTime founded = *lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
    static_cast<void>(universe.AdvanceTo(founded));
    return founded;
  }
};

[[nodiscard]] Game MakeGame(std::int64_t _materials = 150)
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  const CommonLogic::BodyId cradle = Body(universe, "Halla");
  game.region = universe.AddRegion(EMPIRE, cradle);
  game.materials = universe.AddPool(_materials * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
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
    universe.AddOutpost({*settlement, 0, 5, GameLogic::ModuleLevels{2, 1, 1, 0, 0, 0, 2, 0, 0, 1}});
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

/// A plan order to the colony of _region.
[[nodiscard]] CommonLogic::OrderRequest PlanOrder(CommonLogic::PlaceId _region, const CommonLogic::GovernorPlan& _plan)
{
  CommonLogic::OrderRequest request;
  request.kind = CommonLogic::OrderKind::SetPlan;
  request.recipient = _region;
  request.plan = _plan;
  return request;
}

/// The guard ships based at _outpost that its Shipyard has built.
[[nodiscard]] std::ptrdiff_t GuardShipsOf(const GameLogic::Universe& _universe, std::uint32_t _outpost)
{
  return std::ranges::count_if(_universe.Ships(),
                               [&](const GameLogic::Ship& _ship) { return _ship.kind == ShipKind::Guard && _ship.outpost == _outpost; });
}

} // namespace

TEST_CLASS(ColonyTests)
{
public:
  // D90: the Governor's charter, researched, lets a settler found outside the home bound group; the
  // colony is a region of its own, with its own stores holding the settler's cargo (D37, D21, D146),
  // a governor of the temperament chosen when it was sent (D156), and an outpost at Command 1.
  TEST_METHOD(TheCharterLetsASettlerFoundAColony)
  {
    Game game = MakeGame();
    game.Settler();
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Found) == SendRefusal::OutsideHomeGroup);
    game.Charter();
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Found) == std::nullopt);

    // The cargo leaves home with the settler, beside its flight's propellant.
    const std::int64_t materials = game.Materials();
    const std::int64_t propellant = game.Propellant();
    const auto lands = game.universe.SendShip(0, game.Far(), ShipErrand::Found, Temperament::Bold);
    Assert::IsTrue(lands.has_value());
    Assert::AreEqual(materials - CARGO_MATERIALS_TENTHS, game.Materials());
    Assert::IsTrue(game.Propellant() < propellant - CARGO_PROPELLANT_TENTHS);
    Assert::AreEqual(std::size_t{1}, game.universe.Charters().size());
    Assert::IsTrue(game.universe.Charters()[0] == GameLogic::Charter{0, Temperament::Bold});

    const SimTime founded = *lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
    game.universe.AdvanceTo(founded - SimDuration::Milliseconds(1));
    Assert::IsTrue(game.universe.Colonies().empty());
    Assert::IsTrue(game.universe.AdvanceTo(founded));
    Assert::IsTrue(game.universe.Charters().empty());
    Assert::AreEqual(std::size_t{1}, game.universe.Colonies().size());
    const GameLogic::Colony colony = game.universe.Colonies()[0];
    Assert::IsTrue(colony.temperament == Temperament::Bold && colony.founded == founded);
    Assert::IsTrue(colony.region != game.region);
    Assert::IsTrue(game.universe.ColonyOf(colony.region) == &game.universe.Colonies()[0]);
    Assert::IsTrue(game.universe.ColonyOf(game.region) == nullptr);
    Assert::IsTrue(game.universe.GovernorOf(colony.region) != nullptr);
    Assert::IsTrue(game.universe.Ships()[0].state == GameLogic::ShipState::Gone);

    const GameLogic::Outpost& outpost = game.universe.Outposts()[colony.outpost];
    const GameLogic::Settlement& settlement = game.universe.Truth().SettlementAt(outpost.SettlementOf());
    Assert::IsTrue(settlement.body == game.Far() && settlement.region == colony.region && settlement.empire == EMPIRE);
    Assert::AreEqual(1, outpost.Level(ModuleKind::Command));
    Assert::AreEqual(CommonLogic::OUTPOST_COMMAND_HIGHEST_LEVEL, outpost.CommandHighestLevel());

    const std::optional<std::uint32_t> store = game.universe.StoreOf(colony.region, CommonLogic::Resource::Materials);
    const std::optional<std::uint32_t> fuel = game.universe.StoreOf(colony.region, CommonLogic::Resource::Propellant);
    Assert::IsTrue(store.has_value() && *store != game.materials && fuel.has_value() && *fuel != game.propellant);
    // The cargo, less what its governor queued at once by its plan (SB.5).
    Assert::AreEqual(CARGO_MATERIALS_TENTHS - CommonLogic::BuildCost(ModuleKind::Mine, 1).materialsTenths -
                       CommonLogic::BuildCost(ModuleKind::IceWorks, 1).materialsTenths,
                     game.universe.PoolAmountTenths(store.value_or(0)));
    Assert::AreEqual(CARGO_PROPELLANT_TENTHS, game.universe.PoolAmountTenths(fuel.value_or(0)));

    // A governed region reports as a far one, however near it is (D145).
    const GameLogic::World& world = game.universe.Truth();
    Assert::IsTrue(world.IsFar(colony.region, world.SeatPlace(game.seat), founded, game.universe.DelayScaleHundredths()));
    Assert::IsFalse(world.IsFar(game.region, world.SeatPlace(game.seat), founded, game.universe.DelayScaleHundredths()));
  }

  // D146: the cargo is paid from home, above its reserves, when the settler is sent; a home short of
  // it keeps the settler docked. A founding within the home group carries no cargo.
  TEST_METHOD(TheCargoIsPaidWhenTheSettlerIsSent)
  {
    Game game = MakeGame(75);
    game.Settler();
    game.Charter();
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Found) == SendRefusal::GoodsShort);
    Assert::IsFalse(game.universe.SendShip(0, game.Far(), ShipErrand::Found).has_value());
    Assert::IsTrue(game.universe.Charters().empty());
    // Moving there carries no cargo, and is not short.
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Move) == std::nullopt);
    // Founding on Tuve, in the home group, needs neither the charter nor the cargo.
    const std::int64_t materials = game.Materials();
    Assert::IsTrue(game.universe.SendShip(0, Body(game.universe, "Tuve"), ShipErrand::Found).has_value());
    Assert::AreEqual(materials, game.Materials());
    Assert::IsTrue(game.universe.Charters().empty());
  }

  // D447: a settler whose founding an enemy prevented stays docked with its cargo. It is refused while the
  // enemy is there, and once it has gone it founds where it is, flying nowhere and paying nothing more.
  TEST_METHOD(ASettlerWhoseFoundingWasPreventedFoundsWhereItIsDocked)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    game.universe.SetHostile(EMPIRE, RAIDERS);
    const CommonLogic::ForceId raider = game.universe.AddForce(RAIDERS, 1, game.Far());
    const auto lands = game.universe.SendShip(0, game.Far(), ShipErrand::Found, Temperament::Bold);
    Assert::IsTrue(lands.has_value());
    game.universe.AdvanceTo(lands.value_or(SimTime::Start()) + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
    Assert::IsTrue(game.universe.Ships()[0].state == GameLogic::ShipState::Docked && game.universe.Colonies().empty());
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Found) == SendRefusal::HostilesThere);
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Move) == SendRefusal::AlreadyThere);

    Assert::IsTrue(game.universe.Dispatch(raider, Body(game.universe, "Tuve"), {1'000, std::nullopt}));
    game.universe.AdvanceTo(game.universe.Now() + SimDuration::Hours(12));
    const std::int64_t materials = game.Materials();
    const std::int64_t propellant = game.Propellant();
    const auto done = game.universe.SendShip(0, game.Far(), ShipErrand::Found, Temperament::Cautious);
    Assert::IsTrue(done.has_value() && *done == game.universe.Now() + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
    Assert::AreEqual(materials, game.Materials());
    Assert::AreEqual(propellant, game.Propellant());

    // Founding there is saved as any founding is.
    GameLogic::Universe loaded = SaveAndLoad(game.universe);
    for (GameLogic::Universe* universe : {&game.universe, &loaded})
    {
      Assert::IsTrue(universe->AdvanceTo(done.value_or(SimTime::Start())));
      Assert::AreEqual(std::size_t{1}, universe->Colonies().size());
      Assert::IsTrue(universe->Colonies()[0].temperament == Temperament::Cautious, L"The governor last chosen");
      Assert::IsTrue(universe->Charters().empty() && universe->Ships()[0].state == GameLogic::ShipState::Gone);
    }
  }

  // D447: only a settler with the cargo aboard founds a colony where it is docked, and never on a settled body.
  TEST_METHOD(ASettlerWithoutTheCargoDoesNotFoundWhereItIsDocked)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    Assert::IsTrue(game.universe.SendRefusalAt(0, Body(game.universe, "Halla"), ShipErrand::Found) == SendRefusal::AlreadyThere);
    const auto lands = game.universe.SendShip(0, game.Far(), ShipErrand::Move);
    Assert::IsTrue(lands.has_value());
    game.universe.AdvanceTo(lands.value_or(SimTime::Start()));
    Assert::IsTrue(game.universe.SendRefusalAt(0, game.Far(), ShipErrand::Found) == SendRefusal::AlreadyThere);
  }

  // The colony's outpost reports to the seat at its light delay, as every outpost does (ADR-034).
  TEST_METHOD(TheColonysOutpostReportsAtItsLightDelay)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    const SimTime founded = game.FoundFar(Temperament::Cautious);
    const std::uint32_t outpost = game.universe.Colonies()[0].outpost;
    Assert::IsTrue(game.universe.View(game.seat).FindOutpost(outpost) == nullptr);
    Assert::IsTrue(game.universe.AdvanceTo(founded + SimDuration::Hours(1)));
    const CommonLogic::OutpostReading* reading = game.universe.View(game.seat).FindOutpost(outpost);
    Assert::IsTrue(reading != nullptr);
    Assert::IsTrue(reading->received - reading->report.asOf > SimDuration::Minutes(10));
    Assert::AreEqual(1, reading->report.state.Level(ModuleKind::Command));
  }

  // D101: the colony's outpost is its governor's. The seat's build order to it is refused, and a
  // cancel lapses; its home outpost still builds.
  TEST_METHOD(TheSeatDoesNotBuildAtAColony)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    const SimTime founded = game.FoundFar(Temperament::Steady);
    const GameLogic::Colony colony = game.universe.Colonies()[0];

    CommonLogic::OrderRequest build;
    build.kind = CommonLogic::OrderKind::Build;
    build.recipient = colony.region;
    build.outpost = colony.outpost;
    build.module = ModuleKind::Mine;
    CommonLogic::OrderRequest cancel = build;
    cancel.kind = CommonLogic::OrderKind::CancelBuild;
    const std::optional<std::uint64_t> built = game.universe.Submit(game.seat, build);
    const std::optional<std::uint64_t> canceled = game.universe.Submit(game.seat, cancel);
    Assert::IsTrue(built.has_value() && canceled.has_value());
    Assert::IsTrue(game.universe.AdvanceTo(founded + SimDuration::Hours(2)));
    const CommonLogic::OrderRecord* builtRecord = game.universe.View(game.seat).FindOrder(built.value_or(0));
    const CommonLogic::OrderRecord* canceledRecord = game.universe.View(game.seat).FindOrder(canceled.value_or(0));
    Assert::IsTrue(builtRecord != nullptr && builtRecord->refusal == CommonLogic::BuildRefusal::Governed);
    Assert::IsTrue(canceledRecord != nullptr && canceledRecord->lapsed);
  }

  // ADR-006, ADR-054: a colony, and a settler on its way under the charter, survive a save; a save
  // with neither ends where it did before SB.3.
  TEST_METHOD(AColonyAndACharterSurviveASave)
  {
    Game game = MakeGame();
    const std::size_t before = game.universe.Save().Bytes().size();
    game.Settler();
    game.Charter();
    const auto lands = game.universe.SendShip(0, game.Far(), ShipErrand::Found, Temperament::Cautious);
    Assert::IsTrue(lands.has_value());

    GameLogic::Universe flying = SaveAndLoad(game.universe);
    Assert::IsTrue(flying.Charters().size() == 1 && flying.Charters()[0] == game.universe.Charters()[0]);
    Assert::IsTrue(flying.Save().Bytes() == game.universe.Save().Bytes());

    const SimTime founded = *lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
    Assert::IsTrue(flying.AdvanceTo(founded));
    Assert::IsTrue(game.universe.AdvanceTo(founded));
    Assert::IsTrue(flying.Save().Bytes() == game.universe.Save().Bytes());
    GameLogic::Universe loaded = SaveAndLoad(game.universe);
    Assert::IsTrue(loaded.Colonies().size() == 1 && loaded.Colonies()[0] == game.universe.Colonies()[0]);
    const CommonLogic::PlaceId region = loaded.Colonies()[0].region;
    Assert::IsTrue(loaded.Truth().IsFar(region, loaded.Truth().SeatPlace(game.seat), founded, loaded.DelayScaleHundredths()));
    Assert::IsTrue(loaded.Save().Bytes() == game.universe.Save().Bytes());

    // Without a colony or a charter, nothing is written after the research readings.
    Game plain = MakeGame();
    Assert::AreEqual(before, plain.universe.Save().Bytes().size());
    Assert::IsTrue(SaveAndLoad(plain.universe).Colonies().empty());
  }

  // The order to send a settler carries its governor's temperament in the opportunity's place, so its
  // bytes are as long as they were, and a temperament that is not one is refused.
  TEST_METHOD(TheSendOrderCarriesItsTemperament)
  {
    CommonLogic::Order sent;
    sent.kind = CommonLogic::OrderKind::SendShip;
    sent.errand = ShipErrand::Found;
    CommonLogic::Order bold = sent;
    bold.temperament = Temperament::Bold;
    auto steadyWriter = NeuronCore::SaveArchive::ForWriting();
    sent.Serialize(steadyWriter);
    auto boldWriter = NeuronCore::SaveArchive::ForWriting();
    bold.Serialize(boldWriter);
    Assert::AreEqual(steadyWriter.Bytes().size(), boldWriter.Bytes().size());
    auto reader = NeuronCore::SaveArchive::ForReading(boldWriter.Bytes());
    CommonLogic::Order restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored.temperament == Temperament::Bold);
    Assert::AreEqual(std::uint32_t{0}, restored.opportunity);

    std::vector<std::byte> notOne = boldWriter.Bytes();
    notOne[notOne.size() - 4] = std::byte{CommonLogic::TEMPERAMENT_COUNT};
    auto refused = NeuronCore::SaveArchive::ForReading(notOne);
    CommonLogic::Order bad;
    bad.Serialize(refused);
    Assert::IsFalse(refused.IsGood());
  }

  // D240, D147: a colony starts on the default plan, sending its surplus home, and its governor builds
  // by it at once: the project's next level first, Mine 1, then the dial's cheapest, Ice works 1, paid
  // from above the keep, here the reserve, which two days of no output do not pass (D216).
  TEST_METHOD(AColonyBuildsByTheDefaultPlanFromItsFounding)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    game.FoundFar(Temperament::Steady);
    const GameLogic::Colony colony = game.universe.Colonies()[0];
    CommonLogic::GovernorPlan expected;
    expected.sendTo = game.region;
    Assert::IsTrue(colony.plan == expected);
    Assert::IsTrue(colony.plan.dial == CommonLogic::Dial::Grow && colony.plan.project == ModuleKind::Mine && colony.plan.projectLevel == 3);

    const GameLogic::Outpost& outpost = game.universe.Outposts()[colony.outpost];
    Assert::AreEqual(1, outpost.QueuedLevel(ModuleKind::Mine));
    Assert::AreEqual(1, outpost.QueuedLevel(ModuleKind::IceWorks));
    const std::uint32_t store = game.universe.StoreOf(colony.region, CommonLogic::Resource::Materials).value_or(0);
    Assert::AreEqual(CARGO_MATERIALS_TENTHS - CommonLogic::BuildCost(ModuleKind::Mine, 1).materialsTenths -
                       CommonLogic::BuildCost(ModuleKind::IceWorks, 1).materialsTenths,
                     game.universe.PoolAmountTenths(store));
    Assert::IsTrue(SaveAndLoad(game.universe).Save().Bytes() == game.universe.Save().Bytes()); // a load checks it is consistent

    // It looks again every hour, and builds as the stores pay above the keep: the project to its
    // level, and the economy on from there by the dial, never spending the reserve.
    Assert::IsTrue(game.universe.AdvanceTo(colony.founded + SimDuration::Days(3)));
    Assert::IsTrue(game.universe.Outposts()[colony.outpost].Level(ModuleKind::Mine) >= colony.plan.projectLevel);
    Assert::IsTrue(game.universe.PoolAmountTenths(store) >= game.universe.PoolReserveTenths(store));
    Assert::IsTrue(SaveAndLoad(game.universe).Save().Bytes() == game.universe.Save().Bytes()); // a load checks it is consistent
  }

  // SB.5, D101: a plan order lands after the light delay and not before; the governor takes it then,
  // and the seat reads the plan as sent until the report that it was taken reaches it, and as
  // confirmed from then.
  TEST_METHOD(APlanLandsAfterTheLightDelay)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    const SimTime founded = game.FoundFar(Temperament::Steady);
    const CommonLogic::PlaceId region = game.universe.Colonies()[0].region;
    CommonLogic::GovernorPlan plan;
    plan.dial = CommonLogic::Dial::Arm;
    plan.project = ModuleKind::Habitat;
    plan.projectLevel = 2;
    plan.keepDays = 4;
    plan.sendTo = game.region;
    const std::optional<std::uint64_t> sent = game.universe.Submit(game.seat, PlanOrder(region, plan));
    Assert::IsTrue(sent.has_value());
    const CommonLogic::OrderRecord* record = game.universe.View(game.seat).FindOrder(sent.value_or(0));
    Assert::IsTrue(record != nullptr);
    const CommonLogic::OrderMoments moments = record->drafted;
    Assert::IsTrue(moments.lands - founded > SimDuration::Minutes(10));
    Assert::IsTrue(game.universe.View(game.seat).PlanOf(region).sent == plan);
    Assert::IsTrue(!game.universe.View(game.seat).PlanOf(region).confirmed.has_value());

    Assert::IsTrue(game.universe.AdvanceTo(moments.lands - SimDuration::Milliseconds(1)));
    Assert::IsTrue(game.universe.Colonies()[0].plan.dial == CommonLogic::Dial::Grow);
    Assert::IsTrue(game.universe.AdvanceTo(moments.lands));
    Assert::IsTrue(game.universe.Colonies()[0].plan == plan);
    Assert::IsTrue(!game.universe.View(game.seat).PlanOf(region).confirmed.has_value());

    Assert::IsTrue(game.universe.AdvanceTo(moments.resultKnown));
    const CommonLogic::PlaceView::PlanKnown known = game.universe.View(game.seat).PlanOf(region);
    Assert::IsTrue(known.confirmed == plan && !known.sent.has_value());
    Assert::IsTrue(SaveAndLoad(game.universe).Save().Bytes() == game.universe.Save().Bytes()); // a load checks it is consistent
  }

  // A plan sent to a region that is not a colony's, or one sending its surplus to the colony itself,
  // lapses and leaves the plan in force; one a governor cannot take is not sent at all.
  TEST_METHOD(APlanTheGovernorCannotTakeLapses)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    const SimTime founded = game.FoundFar(Temperament::Steady);
    const GameLogic::Colony colony = game.universe.Colonies()[0];
    CommonLogic::GovernorPlan toItself = colony.plan;
    toItself.dial = CommonLogic::Dial::Arm;
    toItself.sendTo = colony.region;
    CommonLogic::GovernorPlan atHome = colony.plan;
    const std::optional<std::uint64_t> itself = game.universe.Submit(game.seat, PlanOrder(colony.region, toItself));
    const std::optional<std::uint64_t> home = game.universe.Submit(game.seat, PlanOrder(game.region, atHome));
    Assert::IsTrue(itself.has_value() && home.has_value());
    CommonLogic::GovernorPlan notOne = colony.plan;
    notOne.keepDays = 3;
    Assert::IsFalse(game.universe.Submit(game.seat, PlanOrder(colony.region, notOne)).has_value());
    notOne = colony.plan;
    notOne.projectLevel = CommonLogic::HighestLevel(ModuleKind::Mine) + 1;
    Assert::IsFalse(game.universe.Submit(game.seat, PlanOrder(colony.region, notOne)).has_value());

    Assert::IsTrue(game.universe.AdvanceTo(founded + SimDuration::Hours(3)));
    for (const std::uint64_t order : {itself.value_or(0), home.value_or(0)})
    {
      const CommonLogic::OrderRecord* record = game.universe.View(game.seat).FindOrder(order);
      Assert::IsTrue(record != nullptr && record->resultKnown.has_value() && record->lapsed);
    }
    Assert::IsTrue(game.universe.Colonies()[0].plan == colony.plan);
    Assert::IsTrue(!game.universe.View(game.seat).PlanOf(colony.region).confirmed.has_value());
  }

  // D147: on arm, with the Shipyard as its project, the governor builds the project, then every level
  // of Defences the rules allow, and only then guard ships, until the berths are full (D97), though
  // its stores could pay for more.
  TEST_METHOD(OnArmTheGovernorBuildsDefencesThenGuardShips)
  {
    Game game = MakeGame();
    game.Settler();
    game.Charter();
    const SimTime founded = game.FoundFar(Temperament::Steady);
    const GameLogic::Colony colony = game.universe.Colonies()[0];
    const std::uint32_t store = game.universe.StoreOf(colony.region, CommonLogic::Resource::Materials).value_or(0);
    Assert::IsTrue(game.universe.ScheduleDelivery(store, founded, game.universe.PoolLimitTenths(store)));
    Assert::IsTrue(game.universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::GuardShip));
    CommonLogic::GovernorPlan plan = colony.plan;
    plan.dial = CommonLogic::Dial::Arm;
    plan.project = ModuleKind::Shipyard;
    plan.projectLevel = CommonLogic::GUARD_SHIP.shipyardLevel;
    Assert::IsTrue(game.universe.Submit(game.seat, PlanOrder(colony.region, plan)).has_value());

    std::int32_t defencesLevel = 0;
    for (std::int64_t hour = 1; hour <= 96; ++hour)
    {
      Assert::IsTrue(game.universe.AdvanceTo(founded + SimDuration::Hours(hour)));
      const GameLogic::Outpost& outpost = game.universe.Outposts()[colony.outpost];
      Assert::IsTrue(outpost.QueuedLevel(ModuleKind::Defenses) >= defencesLevel);
      defencesLevel = outpost.QueuedLevel(ModuleKind::Defenses);
      if (GuardShipsOf(game.universe, colony.outpost) > 0)
      {
        // Every level of Defences the rules allow is queued before a guard ship is ordered.
        const std::optional<CommonLogic::BuildRefusal> next =
          CommonLogic::RefusalFor(game.universe.Outposts()[colony.outpost].State(), ModuleKind::Defenses, std::nullopt);
        Assert::IsTrue(next.has_value() && *next != CommonLogic::BuildRefusal::AlreadyQueued &&
                       *next != CommonLogic::BuildRefusal::QueueFull);
      }
    }
    const GameLogic::Outpost& outpost = game.universe.Outposts()[colony.outpost];
    Assert::AreEqual(CommonLogic::GUARD_SHIP.shipyardLevel, outpost.Level(ModuleKind::Shipyard));
    Assert::IsTrue(outpost.Level(ModuleKind::Defenses) >= 1);
    Assert::AreEqual(std::ptrdiff_t{CommonLogic::COMMAND_BERTHS}, GuardShipsOf(game.universe, colony.outpost));
    Assert::IsTrue(game.universe.PoolAmountTenths(store) - game.universe.PoolReserveTenths(store) >=
                   CommonLogic::ShipCost(ShipKind::Guard).materialsTenths);
    Assert::IsTrue(SaveAndLoad(game.universe).Save().Bytes() == game.universe.Save().Bytes()); // a load checks it is consistent
  }

  // The plan's order carries the plan in the places it does not use, so its bytes are as long as any
  // order's, and it reads back the same; a plan that is not one is refused.
  TEST_METHOD(ThePlanOrderCarriesItsPlan)
  {
    CommonLogic::Order sent;
    sent.kind = CommonLogic::OrderKind::SetPlan;
    sent.plan.dial = CommonLogic::Dial::Arm;
    sent.plan.project = ModuleKind::Depot;
    sent.plan.projectLevel = 2;
    sent.plan.keepDays = 7;
    sent.plan.sendTo = CommonLogic::PlaceId{3};
    CommonLogic::Order plain;
    auto planWriter = NeuronCore::SaveArchive::ForWriting();
    sent.Serialize(planWriter);
    auto plainWriter = NeuronCore::SaveArchive::ForWriting();
    plain.Serialize(plainWriter);
    Assert::AreEqual(plainWriter.Bytes().size(), planWriter.Bytes().size());
    auto reader = NeuronCore::SaveArchive::ForReading(planWriter.Bytes());
    CommonLogic::Order restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored.plan == sent.plan);
    Assert::AreEqual(std::uint32_t{0}, restored.opportunity);
    Assert::IsTrue(restored.toward == CommonLogic::PlaceId{} && restored.outpostSite == CommonLogic::NO_SITE);

    CommonLogic::Order bad = sent;
    bad.plan.keepDays = 5;
    auto badWriter = NeuronCore::SaveArchive::ForWriting();
    bad.Serialize(badWriter);
    Assert::IsFalse(badWriter.IsGood());
  }

  // SB.12, ADR-038: the colony's founding is a milestone, with where it is and its governor's
  // temperament, and the event that founded it says so.
  TEST_METHOD(TheColonysFoundingIsAMilestone)
  {
    Game game = MakeGame();
    GameLogic::RunRecorder recorder(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, SimDuration{}, game.universe.Truth().MessagesSent(), {}, {});
    recorder.WatchMilestones(game.seat, EMPIRE);
    game.universe.SetRecorder(&recorder);
    game.Settler();
    game.Charter();
    const SimTime founded = game.FoundFar(Temperament::Cautious);
    game.universe.SetRecorder(nullptr);

    const std::vector<CommonLogic::MilestoneRecord>& milestones = recorder.Released().milestones;
    const auto colony = std::ranges::find(milestones, std::string_view{"colony-founded"}, &CommonLogic::MilestoneRecord::milestone);
    Assert::IsTrue(colony != milestones.end());
    Assert::IsTrue(colony->at == founded);
    Assert::AreEqual(std::string{"Vesper Works, under a cautious governor"}, colony->detail);
    Assert::AreEqual(std::ptrdiff_t{1},
                     std::ranges::count(milestones, std::string_view{"colony-founded"}, &CommonLogic::MilestoneRecord::milestone));
  }
};

} // namespace GameLogicTests
