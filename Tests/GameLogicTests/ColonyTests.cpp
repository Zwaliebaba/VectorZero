#include "pch.h"

#include "Colony.h"
#include "Ids.h"
#include "Module.h"
#include "Order.h"
#include "Outpost.h"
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
    Assert::AreEqual(CommonLogic::SMALL_BODY_COMMAND_HIGHEST_LEVEL, outpost.CommandHighestLevel());

    const std::optional<std::uint32_t> store = game.universe.StoreOf(colony.region, CommonLogic::Resource::Materials);
    const std::optional<std::uint32_t> fuel = game.universe.StoreOf(colony.region, CommonLogic::Resource::Propellant);
    Assert::IsTrue(store.has_value() && *store != game.materials && fuel.has_value() && *fuel != game.propellant);
    Assert::AreEqual(CARGO_MATERIALS_TENTHS, game.universe.PoolAmountTenths(store.value_or(0)));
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
    Assert::AreEqual(0, game.universe.Outposts()[colony.outpost].QueuedLevel(ModuleKind::Mine));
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
