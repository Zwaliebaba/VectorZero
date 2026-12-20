#include "pch.h"

#include "Ground.h"
#include "Module.h"
#include "Outpost.h"
#include "Pool.h"
#include "ResponseBudget.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "StartingOutpost.h"
#include "Tending.h"
#include "Universe.h"
#include "World.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BuildRefusal;
using CommonLogic::ModuleKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261207;
constexpr std::uint64_t STREAM = 1;
constexpr CommonLogic::EmpireId EMPIRE{0};

// Where a universe's save keeps its format (ADR-006), and the count of research it ends with, after
// the outposts and SA.3's ships (ADR-031).
constexpr std::size_t FORMAT_OFFSET = 4;
constexpr std::size_t RESEARCH_COUNT_BYTES = 8;

// What a save with one outpost, no ships and no surveys writes after the outposts and before the
// count of research (ADR-032): the count of the Shipyards, the one Shipyard's empty queue, and the
// counts of the ships and surveys.
constexpr std::size_t SHIPS_TAIL_BYTES = std::size_t{4} * 8;
// From format 15 an outpost ends with the count of its works beyond the first of their kinds, and each
// queued build with its site (D392, ADR-084).
constexpr std::size_t EXTRA_WORKS_COUNT_BYTES = 8;
constexpr std::size_t BUILD_SITE_BYTES = 1;
// After its ground, an outpost ends with the parts it holds (C-66).
constexpr std::size_t PARTS_BYTES = 4;

/// What an outpost's ground writes after the count of its works beyond the first (C-58, ADR-086): its
/// presence byte, and at home the count of its fields and each field, the foot and its move, the count
/// of its works and each works with its move.
[[nodiscard]] std::size_t GroundBytes(const GameLogic::Outpost& _outpost)
{
  constexpr std::size_t COUNT = 8;
  constexpr std::size_t TIME = 8;
  constexpr std::size_t FIELD = 4 + 4 + GameLogic::GROUND_GOODS * (4 + 4 + 4 + 4);
  const GameLogic::Ground* const ground = _outpost.GroundOf();
  if (ground == nullptr)
  {
    return 1;
  }
  // The foot, its move, and the ground's last step (C-59).
  std::size_t bytes =
    1 + COUNT + ground->Fields().size() * FIELD + 1 + 1 + (ground->FootMovingUntil().has_value() ? TIME : 0) + TIME + COUNT;
  for (const GameLogic::WorksPlacement& placed : ground->Placements())
  {
    // Its kind, site and field, its move, and its run (C-59).
    bytes += 6 + (placed.movingUntil.has_value() ? TIME : 0) + (placed.runUntil.has_value() ? TIME : 0);
  }
  // The Array's looks, and each field's reading behind a presence byte (C-60).
  bytes += 1 + 8 + TIME;
  for (const std::optional<CommonLogic::FieldReading>& reading : ground->Readings())
  {
    bytes += 1 + (reading.has_value() ? TIME + 1 + 4 + 4 : 0);
  }
  return bytes;
}

/// What research orders add at the very end of a save, after the count of research: each place's
/// research reading, a presence byte and the reading (ADR-031, "research orders").
[[nodiscard]] std::size_t ResearchReadingsBytes(const GameLogic::Universe& _universe)
{
  GameLogic::World world = _universe.Truth();
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
  world.SerializeResearchReadings(archive);
  return archive.Bytes().size();
}

[[nodiscard]] CommonLogic::BodyId Halla(const GameLogic::Universe& _universe)
{
  const std::optional<CommonLogic::BodyId> body = _universe.System().FindBody("Halla");
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no Halla.");
  }
  return *body;
}

/// A universe with D94's outpost, on an Arden body: SA.4 places it on Cradle.
struct Game
{
  GameLogic::Universe universe{SEED, STREAM};
  GameLogic::StartingOutpost start;

  [[nodiscard]] const GameLogic::Outpost& Outpost() const
  {
    return universe.Outposts()[start.outpost];
  }
  [[nodiscard]] std::int64_t Materials() const
  {
    return universe.PoolAmountTenths(start.materials);
  }
  [[nodiscard]] std::int64_t Propellant() const
  {
    return universe.PoolAmountTenths(start.propellant);
  }
  /// Orders the next level of _kind: a new module on the first free site, as a tap would choose it.
  std::expected<std::int32_t, BuildRefusal> Order(ModuleKind _kind, bool _urgent = false)
  {
    std::optional<std::int32_t> site;
    for (std::int32_t index = 0; Outpost().QueuedLevel(_kind) == 0 && index < Outpost().Sites(); ++index)
    {
      if (!Outpost().ModuleAt(index).has_value())
      {
        site = index;
        break;
      }
    }
    return universe.OrderBuild(start.outpost, _kind, site, _urgent);
  }
  std::expected<std::int32_t, BuildRefusal> OrderAt(ModuleKind _kind, std::optional<std::int32_t> _site)
  {
    return universe.OrderBuild(start.outpost, _kind, _site);
  }
  void At(SimDuration _since)
  {
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + _since));
  }
  /// Advances to _since as a player who comes twice a day does, setting the runs (C-59, D378).
  void TendedTo(SimDuration _since)
  {
    TendTo(universe, start.outpost, SimTime::Start() + _since);
  }
};

[[nodiscard]] Game MakeStart()
{
  Game outpost;
  const std::optional<GameLogic::StartingOutpost> start = GameLogic::AddStartingOutpost(outpost.universe, EMPIRE, Halla(outpost.universe));
  if (!start.has_value())
  {
    throw std::logic_error("The starting outpost was refused.");
  }
  outpost.start = *start;
  return outpost;
}

/// An outpost at the levels given, its region's stores holding _materials and _propellant units.
[[nodiscard]] Game MakeOutpost(const GameLogic::ModuleLevels& _levels, std::int64_t _materials = 150, std::int64_t _propellant = 60,
                               std::int32_t _fewerSites = 0, std::int32_t _commandHighestLevel = 5,
                               CommonLogic::SettlementKind _settlementKind = CommonLogic::SettlementKind::Home, std::int32_t _parts = 0)
{
  Game outpost;
  GameLogic::Universe& universe = outpost.universe;
  const CommonLogic::BodyId body = Halla(universe);
  outpost.start.region = universe.AddRegion(EMPIRE, body);
  outpost.start.materials = universe.AddPool(_materials * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  outpost.start.propellant = universe.AddPool(_propellant * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(outpost.start.region, outpost.start.materials) &&
                        universe.AssignPool(outpost.start.region, outpost.start.propellant);
  const std::optional<GameLogic::SettlementId> settlement = universe.AddSettlement(EMPIRE, body, outpost.start.region, _settlementKind, {});
  if (!assigned || !settlement.has_value())
  {
    throw std::logic_error("The outpost's settlement was refused.");
  }
  outpost.start.settlement = *settlement;
  GameLogic::Outpost::Desc desc{*settlement, _fewerSites, _commandHighestLevel, _levels};
  desc.parts = _parts;
  const std::optional<std::uint32_t> added = universe.AddOutpost(desc);
  if (!added.has_value())
  {
    throw std::logic_error("The outpost was refused.");
  }
  outpost.start.outpost = *added;
  return outpost;
}

/// Levels for MakeOutpost, in the order of ModuleKind: Command, Mine, Ice works, Depot, Habitat, Lab,
/// Shipyard, Array, Defences, Dock.
[[nodiscard]] constexpr GameLogic::ModuleLevels Levels(std::int32_t _command, std::int32_t _mine, std::int32_t _iceWorks,
                                                       std::int32_t _depot = 0, std::int32_t _habitat = 0, std::int32_t _lab = 0,
                                                       std::int32_t _shipyard = 0)
{
  return {_command, _mine, _iceWorks, _depot, _habitat, _lab, _shipyard, 0, 0, 0};
}

[[nodiscard]] bool MoveRefused(const std::expected<SimTime, BuildRefusal>& _result, BuildRefusal _why)
{
  return !_result.has_value() && _result.error() == _why;
}

/// The first field of the home's ground, from field 2, that _allowed lets a works or the foot go to.
template <typename Allowed>
[[nodiscard]] std::optional<std::int32_t> FirstFieldWhere(const CommonLogic::OutpostState& _state, Allowed _allowed)
{
  for (std::int32_t field = 2; field < _state.ground.fieldCount; ++field)
  {
    if (_allowed(field))
    {
      return field;
    }
  }
  return std::nullopt;
}

/// A home at Command 2 with its first Mine and Ice works, and an Array at _array (C-60).
[[nodiscard]] GameLogic::ModuleLevels WithArray(std::int32_t _array)
{
  GameLogic::ModuleLevels levels = Levels(2, 1, 1);
  levels[static_cast<std::size_t>(ModuleKind::Array)] = _array;
  return levels;
}

/// What a works of _kind at _level on _site at home makes a day, in tenths (C-59): its level's rate,
/// times its field's richness at the ground's last step, times its run's rate, to the nearest tenth.
[[nodiscard]] std::int64_t MadeAt(const GameLogic::Outpost& _outpost, ModuleKind _kind, std::int32_t _level, std::int32_t _site)
{
  const GameLogic::Ground& ground = *_outpost.GroundOf();
  const std::int64_t plain =
    _kind == ModuleKind::Mine ? CommonLogic::MineMaterialsPerDayTenths(_level) : CommonLogic::IceWorksPropellantPerDayTenths(_level);
  const std::int64_t richness = ground.SteppedRichnessThousandths(ground.PlacementAt(_site)->field, GameLogic::GoodOf(_kind));
  return (plain * richness * ground.RunRateThousandths(_site) + 500'000) / 1'000'000;
}

[[nodiscard]] bool Refused(const std::expected<std::int32_t, BuildRefusal>& _result, BuildRefusal _why)
{
  return !_result.has_value() && _result.error() == _why;
}

[[nodiscard]] bool Refunded(const std::expected<CommonLogic::ModuleCost, CommonLogic::CancelRefusal>& _result,
                            CommonLogic::ModuleCost _refund)
{
  return _result.has_value() && *_result == _refund;
}

[[nodiscard]] bool Refused(const std::expected<CommonLogic::ModuleCost, CommonLogic::CancelRefusal>& _result,
                           CommonLogic::CancelRefusal _why)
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

[[nodiscard]] bool Loads(std::vector<std::byte> _bytes)
{
  auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  return GameLogic::Universe::Load(reader).has_value();
}

/// The orders of a first few days, each given at its time: what the catch-up test plays. An order
/// to cancel takes the build of its kind out of the queue (D126).
struct TimedOrder
{
  SimDuration at;
  ModuleKind kind;
  bool cancel = false;
  std::optional<std::int32_t> site = std::nullopt; // the site tapped for a new module; nothing for the first free one
};

const std::vector<TimedOrder>& FirstDaysOrders()
{
  static const std::vector<TimedOrder> ORDERS = {
    {SimDuration::Minutes(0), ModuleKind::Mine},
    {SimDuration::Minutes(0), ModuleKind::IceWorks},
    {SimDuration::Hours(1), ModuleKind::Command},
    {SimDuration::Hours(1), ModuleKind::Habitat, false, 5},
    {SimDuration::Days(1), ModuleKind::Mine},
    {SimDuration::Days(1), ModuleKind::IceWorks},
    {SimDuration::Days(1), ModuleKind::Lab, false, 3},
    {SimDuration::Days(2), ModuleKind::Depot},
    {SimDuration::Days(2), ModuleKind::Shipyard, false, 6},
  };
  return ORDERS;
}

/// The same days, with a build under way canceled and a waiting one canceled, and both given
/// again later.
const std::vector<TimedOrder>& FirstDaysOrdersWithCancels()
{
  static const std::vector<TimedOrder> ORDERS = {
    {SimDuration::Minutes(0), ModuleKind::Mine},        {SimDuration::Minutes(0), ModuleKind::IceWorks},
    {SimDuration::Hours(1), ModuleKind::Command},       {SimDuration::Hours(1), ModuleKind::Habitat, false, 4},
    {SimDuration::Hours(3), ModuleKind::Command, true}, // under way: the Habitat takes its crew
    {SimDuration::Hours(4), ModuleKind::Command},       {SimDuration::Hours(5), ModuleKind::Command, true}, // waiting behind the Habitat
    {SimDuration::Hours(6), ModuleKind::Command},       {SimDuration::Days(1), ModuleKind::Mine},
    {SimDuration::Days(2), ModuleKind::Depot},
  };
  return ORDERS;
}

/// Plays the first days' orders to _until, saving and loading the universe at each of _reloads on
/// the way: a game closed then, and opened again only at the next order or at _until.
[[nodiscard]] Game PlayFirstDays(SimDuration _until, const std::vector<SimDuration>& _reloads,
                                 const std::vector<TimedOrder>& _orders = FirstDaysOrders())
{
  Game outpost = MakeStart();
  std::size_t reload = 0;
  const auto runTo = [&](SimDuration _to)
  {
    for (; reload < _reloads.size() && _reloads[reload] <= _to; ++reload)
    {
      outpost.At(_reloads[reload]);
      outpost.universe = SaveAndLoad(outpost.universe);
    }
    outpost.At(_to);
  };
  for (const TimedOrder& order : _orders)
  {
    runTo(order.at);
    const bool done = order.cancel             ? outpost.universe.CancelBuild(outpost.start.outpost, order.kind).has_value()
                      : order.site.has_value() ? outpost.OrderAt(order.kind, order.site).has_value()
                                               : outpost.Order(order.kind).has_value();
    if (!done)
    {
      throw std::logic_error("An order of the first days was refused.");
    }
  }
  runTo(_until);
  return outpost;
}

} // namespace

TEST_CLASS(OutpostTests)
{
public:
  // D94: Command 1, Mine 1 and Ice works 1 on three of six sites, and the stores two-thirds full (D128).
  TEST_METHOD(TheStartIsCommandMineAndIceWorksOnSixSites)
  {
    const Game outpost = MakeStart();
    const GameLogic::Outpost& built = outpost.Outpost();
    Assert::AreEqual(1, built.Level(ModuleKind::Command));
    Assert::AreEqual(1, built.Level(ModuleKind::Mine));
    Assert::AreEqual(1, built.Level(ModuleKind::IceWorks));
    Assert::AreEqual(0, built.Level(ModuleKind::Lab));
    Assert::AreEqual(6, built.Sites());
    Assert::AreEqual(3, built.SitesUsed());
    Assert::AreEqual(2, built.StaffNeeded());
    Assert::AreEqual(6, built.StaffHoused());
    Assert::AreEqual(2, built.QueueSlots());
    Assert::AreEqual(1, built.Crews());
    Assert::IsTrue(built.Queue().empty());
    Assert::IsTrue(built.SiteOf(ModuleKind::Command) == 0);
    Assert::IsTrue(built.SiteOf(ModuleKind::Mine) == 1);
    Assert::IsTrue(built.SiteOf(ModuleKind::IceWorks) == 2);
    Assert::IsFalse(built.SiteOf(ModuleKind::Depot).has_value());
    Assert::IsTrue(built.ModuleAt(0) == ModuleKind::Command);
    Assert::IsFalse(built.ModuleAt(3).has_value());

    const GameLogic::Universe& universe = outpost.universe;
    // About two-thirds of Command's store, so neither store starts full (D128).
    Assert::AreEqual(std::int64_t{1'000}, outpost.Materials());
    Assert::AreEqual(std::int64_t{400}, outpost.Propellant());
    Assert::IsFalse(universe.StoreIsFull(outpost.start.region, CommonLogic::Resource::Materials));
    Assert::IsFalse(universe.StoreIsFull(outpost.start.region, CommonLogic::Resource::Propellant));
    Assert::AreEqual(std::int64_t{1'500}, universe.PoolLimitTenths(outpost.start.materials));
    Assert::AreEqual(std::int64_t{300}, universe.PoolReserveTenths(outpost.start.materials));
    Assert::AreEqual(std::int64_t{600}, universe.PoolLimitTenths(outpost.start.propellant));
    Assert::AreEqual(std::int64_t{150}, universe.PoolReserveTenths(outpost.start.propellant));
    // Mine 1 makes 6 a day; Ice works 1 makes 2, and the settlement's industry uses 1.
    Assert::AreEqual(std::int64_t{60}, universe.PoolRatePerDayTenths(outpost.start.materials));
    Assert::AreEqual(std::int64_t{10}, universe.PoolRatePerDayTenths(outpost.start.propellant));
    Assert::IsTrue(universe.Truth().SettlementAt(outpost.start.settlement).kind == CommonLogic::SettlementKind::Home);

    // A second outpost on the same body is refused.
    Game again = MakeStart();
    Assert::IsFalse(GameLogic::AddStartingOutpost(again.universe, EMPIRE, Halla(again.universe)).has_value());
  }

  // MvpPlan SA.1: a module builds in its time, and its cost is taken when it is ordered.
  TEST_METHOD(AModuleBuildsInItsTime)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1)); // D94's modules, with full stores
    const auto ordered = outpost.Order(ModuleKind::Mine);
    Assert::IsTrue(ordered.has_value());
    Assert::AreEqual(2, ordered.value_or(0));
    Assert::AreEqual(std::int64_t{1'480}, outpost.Materials());
    Assert::AreEqual(std::int64_t{600}, outpost.Propellant());
    Assert::AreEqual(2, outpost.Outpost().QueuedLevel(ModuleKind::Mine));
    Assert::IsTrue(outpost.Outpost().Queue()[0].done == SimTime::Start() + SimDuration::Minutes(21));

    outpost.At(SimDuration::Minutes(21) - SimDuration::Milliseconds(1));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Mine));
    outpost.At(SimDuration::Minutes(21));
    Assert::AreEqual(2, outpost.Outpost().Level(ModuleKind::Mine));
    Assert::IsTrue(outpost.Outpost().Queue().empty());

    // Command 2 takes 15 h 50 and costs a unit of propellant as well.
    Assert::IsTrue(outpost.Order(ModuleKind::Command).has_value());
    Assert::AreEqual(std::int64_t{590}, outpost.Propellant());
    outpost.At(SimDuration::Minutes(21) + SimDuration::Hours(15) + SimDuration::Minutes(50) - SimDuration::Milliseconds(1));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Command));
    outpost.At(SimDuration::Minutes(21) + SimDuration::Hours(15) + SimDuration::Minutes(50));
    Assert::AreEqual(2, outpost.Outpost().Level(ModuleKind::Command));
    Assert::AreEqual(7, outpost.Outpost().Sites());
  }

  // The queue holds Command's slots, one level of a module at a time, and its crews build one
  // after the other.
  TEST_METHOD(TheQueueHoldsItsSlotsAndOneLevelOfAModule)
  {
    Game outpost = MakeStart();
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Mine), BuildRefusal::AlreadyQueued));
    Assert::IsTrue(outpost.Order(ModuleKind::IceWorks).has_value());
    const std::int64_t materials = outpost.Materials();
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Depot), BuildRefusal::QueueFull));
    Assert::AreEqual(materials, outpost.Materials());
    Assert::AreEqual(std::size_t{2}, outpost.Outpost().Queue().size());

    // One crew at Command 1: the Ice works waits for the Mine, then takes its own 21 minutes.
    Assert::AreEqual(1, outpost.Outpost().BuildsUnderWay());
    Assert::IsFalse(outpost.Outpost().Queue()[1].done.has_value());
    outpost.At(SimDuration::Minutes(21));
    Assert::AreEqual(2, outpost.Outpost().Level(ModuleKind::Mine));
    Assert::IsTrue(outpost.Outpost().Queue()[0].done == SimTime::Start() + SimDuration::Minutes(42));
    Assert::IsTrue(outpost.Order(ModuleKind::Depot).has_value());
    outpost.At(SimDuration::Minutes(42));
    Assert::AreEqual(2, outpost.Outpost().Level(ModuleKind::IceWorks));
    outpost.At(SimDuration::Minutes(63));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Depot));
  }

  // Command 3 has two crews, which build at once; a third build waits for the first crew free. A
  // Command level finished takes its crews at once.
  TEST_METHOD(CrewsBuildAtOnceUpToCommandsCount)
  {
    Game three = MakeOutpost(Levels(3, 1, 1));
    Assert::IsTrue(three.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(three.Order(ModuleKind::IceWorks).has_value());
    Assert::IsTrue(three.Order(ModuleKind::Depot).has_value());
    Assert::AreEqual(2, three.Outpost().BuildsUnderWay());
    three.At(SimDuration::Minutes(21));
    Assert::AreEqual(2, three.Outpost().Level(ModuleKind::Mine));
    Assert::AreEqual(2, three.Outpost().Level(ModuleKind::IceWorks));
    Assert::IsTrue(three.Outpost().Queue()[0].done == SimTime::Start() + SimDuration::Minutes(42));

    Game two = MakeOutpost(Levels(2, 1, 1));
    Assert::IsTrue(two.Order(ModuleKind::Command).has_value());
    Assert::IsTrue(two.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(two.Order(ModuleKind::IceWorks).has_value());
    const SimDuration commandThree = CommonLogic::BuildDuration(ModuleKind::Command, 3);
    two.At(commandThree);
    Assert::AreEqual(3, two.Outpost().Level(ModuleKind::Command));
    Assert::AreEqual(2, two.Outpost().BuildsUnderWay());
    for (const GameLogic::QueuedBuild& build : two.Outpost().Queue())
    {
      Assert::IsTrue(build.done == SimTime::Start() + commandThree + SimDuration::Minutes(21));
    }
  }

  // An urgent build goes ahead of what waits, and never ahead of what is under way.
  TEST_METHOD(AnUrgentBuildGoesAheadOfWhatWaits)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(outpost.Order(ModuleKind::IceWorks).has_value());
    Assert::IsTrue(outpost.Order(ModuleKind::Depot, true).has_value());
    const auto queue = outpost.Outpost().Queue();
    Assert::IsTrue(queue[0].kind == ModuleKind::Mine && queue[1].kind == ModuleKind::Depot && queue[2].kind == ModuleKind::IceWorks);
    outpost.At(SimDuration::Minutes(42));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Depot));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::IceWorks));
  }

  // No module stands more than three levels above Command; Command's own highest is its body's.
  TEST_METHOD(AModuleStandsAtMostThreeLevelsAboveCommand)
  {
    // Mine 4 and Mine 5 need a part and two (C-66).
    Game outpost = MakeOutpost(Levels(1, 3, 4), 150, 60, 0, 5, CommonLogic::SettlementKind::Home, 3);
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::IceWorks), BuildRefusal::TooFarAboveCommand));
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    outpost.At(CommonLogic::BuildDuration(ModuleKind::Mine, 4));
    Assert::AreEqual(4, outpost.Outpost().Level(ModuleKind::Mine));
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Mine), BuildRefusal::TooFarAboveCommand));
    Assert::IsTrue(outpost.Order(ModuleKind::Command).has_value());
    outpost.At(CommonLogic::BuildDuration(ModuleKind::Mine, 4) + CommonLogic::BuildDuration(ModuleKind::Command, 2));
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());

    // An outpost's Command stops at 4, and every Command stops at 5.
    Game small = MakeOutpost(Levels(4, 1, 1), 150, 60, 2, 4);
    Assert::AreEqual(7, small.Outpost().Sites());
    Assert::IsTrue(Refused(small.Order(ModuleKind::Command), BuildRefusal::HighestLevel));
    Game top = MakeOutpost(Levels(5, 8, 1));
    Assert::IsTrue(Refused(top.Order(ModuleKind::Command), BuildRefusal::HighestLevel));
    Assert::IsTrue(Refused(top.Order(ModuleKind::Mine), BuildRefusal::HighestLevel));

    // An outpost whose levels break the rule is not added.
    Game refused = MakeStart();
    GameLogic::Universe& universe = refused.universe;
    const std::optional<GameLogic::SettlementId> other =
      universe.AddSettlement(EMPIRE, universe.System().FindBody("Brask").value_or(CommonLogic::BodyId{}), refused.start.region,
                             CommonLogic::SettlementKind::Outpost, {});
    Assert::IsTrue(other.has_value());
    Assert::IsFalse(universe.AddOutpost({other.value_or(GameLogic::SettlementId{}), 0, 5, Levels(1, 5, 1)}).has_value());
    Assert::IsFalse(universe.AddOutpost({refused.start.settlement, 0, 5, Levels(1, 1, 1)}).has_value());
  }

  // Command 1 allows every kind but the Dock, which needs Command 2.
  TEST_METHOD(TheDockWaitsForCommandTwo)
  {
    Game outpost = MakeStart();
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Dock), BuildRefusal::NotAllowedYet));
    Assert::IsFalse(outpost.universe.BuildRefusalAt(outpost.start.outpost, ModuleKind::Lab, 3).has_value());
    Assert::IsFalse(outpost.universe.BuildRefusalAt(outpost.start.outpost, ModuleKind::Array, 3).has_value());

    Game two = MakeOutpost(Levels(2, 1, 1));
    Assert::IsTrue(two.Order(ModuleKind::Dock).has_value());
  }

  // D133: every base can dig in from the start. Defences 1 needs only Command 1, and builds there.
  TEST_METHOD(DefensesOneBuildsAtCommandOne)
  {
    Game outpost = MakeStart();
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Command));
    Assert::IsFalse(outpost.universe.BuildRefusalAt(outpost.start.outpost, ModuleKind::Defenses).has_value());
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Defenses, std::nullopt) == 1);
    outpost.At(CommonLogic::BuildDuration(ModuleKind::Defenses, 1));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Defenses));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Command));
    Assert::AreEqual(3, outpost.Outpost().SitesUsed());
  }

  // MvpPlan SA.1: staffing refuses past the cap (D98), until a Habitat houses more.
  TEST_METHOD(StaffingRefusesPastTheHabitatCap)
  {
    // Mine 3 and Ice works 3 need two staff each, Depot 2 and the Lab one: all six of Command 1's.
    Game outpost = MakeOutpost(Levels(1, 3, 3, 2, 0, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Home, 1);
    Assert::AreEqual(6, outpost.Outpost().StaffNeeded());
    Assert::AreEqual(6, outpost.Outpost().StaffHoused());
    // Depot 3 needs a second staff.
    const std::int64_t materials = outpost.Materials();
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Depot), BuildRefusal::StaffShort));
    Assert::AreEqual(materials, outpost.Materials());
    Assert::IsTrue(outpost.Outpost().Queue().empty());

    // Mine 4 needs the same two staff as Mine 3; Habitat needs none.
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(outpost.Order(ModuleKind::Habitat).has_value());
    // A Habitat queued houses no one until it stands.
    outpost.At(CommonLogic::BuildDuration(ModuleKind::Mine, 4));
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Depot), BuildRefusal::StaffShort));
    outpost.At(CommonLogic::BuildDuration(ModuleKind::Mine, 4) + CommonLogic::BuildDuration(ModuleKind::Habitat, 1));
    Assert::AreEqual(10, outpost.Outpost().StaffHoused());
    Assert::IsTrue(outpost.Order(ModuleKind::Depot).has_value());
    // A queued level holds its staff as a built one does.
    Assert::AreEqual(7, outpost.Outpost().StaffNeeded());
  }

  TEST_METHOD(ANewModuleNeedsAFreeSite)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1, 1, 1, 1));
    Assert::AreEqual(6, outpost.Outpost().SitesUsed());
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Shipyard), BuildRefusal::NoFreeSite));
    // A level of a module that stands needs no new site.
    Assert::IsTrue(outpost.Order(ModuleKind::Lab).has_value());

    // A queued module holds its site: the sixth site, queued for, leaves none.
    Game start = MakeStart();
    Assert::IsTrue(start.Order(ModuleKind::Lab).has_value());
    Assert::IsTrue(start.Order(ModuleKind::Shipyard).has_value());
    start.At(SimDuration::Minutes(16));
    Assert::AreEqual(1, start.Outpost().Level(ModuleKind::Shipyard));
    Assert::IsTrue(start.Order(ModuleKind::Depot).has_value());
    Assert::AreEqual(6, start.Outpost().SitesUsed());
    Assert::IsTrue(Refused(start.Order(ModuleKind::Array), BuildRefusal::NoFreeSite));
  }

  // D131: Defences are the base's walls. They take no site and never count against Command's, so
  // an outpost with every site taken can still dig in, and level them up.
  TEST_METHOD(DefensesTakeNoSite)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1, 1, 1, 1, 1));
    Assert::AreEqual(7, outpost.Outpost().Sites());
    Assert::AreEqual(7, outpost.Outpost().SitesUsed());
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Dock), BuildRefusal::NoFreeSite));

    Assert::IsTrue(outpost.OrderAt(ModuleKind::Defenses, std::nullopt) == 1);
    Assert::IsFalse(outpost.Outpost().SiteOf(ModuleKind::Defenses).has_value());
    Assert::AreEqual(7, outpost.Outpost().SitesUsed());
    outpost.At(CommonLogic::BuildDuration(ModuleKind::Defenses, 1));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Defenses));
    Assert::IsFalse(outpost.Outpost().SiteOf(ModuleKind::Defenses).has_value());

    // An upgrade given a site is not refused as NotItsSite: Defences 2 waits only for Dug-in defences
    // (D133, ADR-031). OutpostStateTests shows the site ignored once it is researched.
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Defenses, 0), BuildRefusal::NotResearched));
    Assert::IsFalse(outpost.Outpost().SiteOf(ModuleKind::Defenses).has_value());
    Assert::IsTrue(outpost.Outpost().ModuleAt(0) == ModuleKind::Command);

    // The save keeps Defences on no site, in format 12 as it stands.
    outpost.universe = SaveAndLoad(outpost.universe);
    Assert::IsFalse(outpost.Outpost().SiteOf(ModuleKind::Defenses).has_value());
    Assert::AreEqual(7, outpost.Outpost().SitesUsed());
  }

  // D131: a site given with a new Defences is ignored, whether free, taken or not the outpost's,
  // and stays free for a module.
  TEST_METHOD(ASiteGivenWithDefensesIsIgnored)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    Assert::IsTrue(outpost.universe.BuildRefusalAt(outpost.start.outpost, ModuleKind::Defenses, 0) == std::nullopt);
    Assert::IsTrue(outpost.universe.BuildRefusalAt(outpost.start.outpost, ModuleKind::Defenses, 99) == std::nullopt);
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Defenses, 3) == 1);
    Assert::IsFalse(outpost.Outpost().SiteOf(ModuleKind::Defenses).has_value());
    Assert::IsFalse(outpost.Outpost().ModuleAt(3).has_value());
    Assert::AreEqual(3, outpost.Outpost().SitesUsed());
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Depot, 3) == 1);

    // Canceled, Defences free no site, for they held none.
    Assert::IsTrue(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Defenses).has_value());
    Assert::IsTrue(outpost.Outpost().ModuleAt(3) == ModuleKind::Depot);
    Assert::AreEqual(4, outpost.Outpost().SitesUsed());
  }

  // D131: an outpost made with Defences standing puts them on no site, and one that has them on a
  // site breaks its rules.
  TEST_METHOD(DefensesStandOnNoSite)
  {
    GameLogic::Outpost::Desc desc;
    desc.levels = {2, 1, 1, 0, 0, 0, 0, 0, 1, 1};
    const GameLogic::Outpost made(desc);
    Assert::IsFalse(made.SiteOf(ModuleKind::Defenses).has_value());
    Assert::IsTrue(made.SiteOf(ModuleKind::Dock) == 3);
    Assert::AreEqual(4, made.SitesUsed());
    Assert::IsTrue(made.IsConsistent(SimTime::Start()));

    GameLogic::ModuleSites sites{};
    sites.fill(GameLogic::NO_SITE);
    sites[0] = 0;
    sites[1] = 1;
    sites[2] = 2;
    sites[8] = 3;
    sites[9] = 4;
    desc.sites = sites;
    Assert::IsFalse(GameLogic::Outpost(desc).IsConsistent(SimTime::Start()));
  }

  // A build is paid only from what the stores hold above their reserves (D45), and is refused, with
  // nothing taken, when they do not hold its cost.
  TEST_METHOD(ABuildIsRefusedWhenGoodsAreShort)
  {
    // 31 materials against Command's reserve of 30: a Mine 2 at 2 is short by one.
    Game outpost = MakeOutpost(Levels(1, 1, 1), 31, 60);
    Assert::IsTrue(Refused(outpost.Order(ModuleKind::Mine), BuildRefusal::GoodsShort));
    Assert::AreEqual(std::int64_t{310}, outpost.Materials());
    Assert::IsTrue(outpost.Outpost().Queue().empty());
    // Mine 1 makes the missing unit in four hours.
    outpost.At(SimDuration::Hours(4) - SimDuration::Milliseconds(1));
    Assert::IsTrue(outpost.universe.BuildRefusalAt(outpost.start.outpost, ModuleKind::Mine) == BuildRefusal::GoodsShort);
    outpost.At(SimDuration::Hours(4));
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::AreEqual(std::int64_t{300}, outpost.Materials());

    // Command 2 costs a unit of propellant: refused at the propellant reserve of 15.
    Game dry = MakeOutpost(Levels(1, 1, 1), 150, 15);
    Assert::IsTrue(Refused(dry.Order(ModuleKind::Command), BuildRefusal::GoodsShort));
    Assert::AreEqual(std::int64_t{1'500}, dry.Materials());
    Assert::AreEqual(std::int64_t{150}, dry.Propellant());
  }

  // What a Mine and an Ice works make reaches the region's pool from the moment the level stands.
  TEST_METHOD(OutputReachesThePool)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1)); // D94's modules, with full stores
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(outpost.Order(ModuleKind::IceWorks).has_value());
    Assert::AreEqual(std::int64_t{1'460}, outpost.Materials());

    // The Mine stands at 21 minutes and makes 8 a day from then: 1 every 3 hours.
    outpost.At(SimDuration::Minutes(21));
    Assert::AreEqual(std::int64_t{80}, outpost.universe.PoolRatePerDayTenths(outpost.start.materials));
    Assert::AreEqual(std::int64_t{1'460}, outpost.Materials());

    // The Ice works stands at 42 minutes: 3 a day, less the 1 the settlement uses.
    Assert::AreEqual(std::int64_t{10}, outpost.universe.PoolRatePerDayTenths(outpost.start.propellant));
    outpost.At(SimDuration::Minutes(42));
    Assert::AreEqual(std::int64_t{20}, outpost.universe.PoolRatePerDayTenths(outpost.start.propellant));

    outpost.At(SimDuration::Minutes(21) + SimDuration::Hours(3));
    Assert::AreEqual(std::int64_t{1'470}, outpost.Materials());

    // A full store stays at its limit: what is made beyond it is lost.
    outpost.At(SimDuration::Days(3));
    Assert::AreEqual(std::int64_t{1'500}, outpost.Materials());
    Assert::AreEqual(std::int64_t{600}, outpost.Propellant());
  }

  // A Depot adds its level's limit and reserve to Command's own (D45).
  TEST_METHOD(ADepotRaisesTheLimitAndTheReserve)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1)); // D94's modules, with full stores
    Assert::IsTrue(outpost.Order(ModuleKind::Depot).has_value());
    outpost.At(SimDuration::Minutes(21));
    const GameLogic::Universe& universe = outpost.universe;
    Assert::AreEqual(std::int64_t{2'300}, universe.PoolLimitTenths(outpost.start.materials));
    Assert::AreEqual(std::int64_t{700}, universe.PoolReserveTenths(outpost.start.materials));
    Assert::AreEqual(std::int64_t{1'000}, universe.PoolLimitTenths(outpost.start.propellant));
    Assert::AreEqual(std::int64_t{350}, universe.PoolReserveTenths(outpost.start.propellant));

    // 148 materials at about 6 a day, kept on the half-day run, fill the new limit of 230 in under
    // twenty days, and stop there. The propellant, full at 60 until the Depot stood, gains from then.
    outpost.TendedTo(SimDuration::Days(20));
    Assert::AreEqual(std::int64_t{2'300}, outpost.Materials());
    Assert::AreEqual(std::int64_t{713}, outpost.Propellant());

    // The higher reserve is not spent: 30 materials above it, and not 70.
    Game low = MakeOutpost(Levels(1, 1, 1, 1), 100, 60);
    Assert::AreEqual(std::int64_t{700}, low.universe.PoolReserveTenths(low.start.materials));
    Assert::IsTrue(low.universe.CanPayAboveReserve(low.start.materials, 300));
    Assert::IsFalse(low.universe.CanPayAboveReserve(low.start.materials, 301));
  }

  // D85: a new module goes on the site the player tapped, and an upgrade stays on it.
  TEST_METHOD(ABuildLandsOnTheSiteTapped)
  {
    Game outpost = MakeStart();
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Depot, 4).has_value());
    Assert::IsTrue(outpost.Outpost().SiteOf(ModuleKind::Depot) == 4);
    Assert::IsTrue(outpost.Outpost().ModuleAt(4) == ModuleKind::Depot);
    Assert::IsFalse(outpost.Outpost().ModuleAt(3).has_value());
    Assert::AreEqual(4, outpost.Outpost().SitesUsed());

    // Saved and loaded, then built: it stands where it was tapped.
    outpost.universe = SaveAndLoad(outpost.universe);
    Assert::IsTrue(outpost.Outpost().SiteOf(ModuleKind::Depot) == 4);
    outpost.At(SimDuration::Minutes(21));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Depot));
    Assert::IsTrue(outpost.Outpost().SiteOf(ModuleKind::Depot) == 4);

    // An upgrade gives no site, or its own, and keeps it; another is refused.
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Depot, 3), BuildRefusal::NotItsSite));
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Depot, std::nullopt).has_value());
    outpost.At(SimDuration::Minutes(21 + 54));
    Assert::AreEqual(2, outpost.Outpost().Level(ModuleKind::Depot));
    Assert::IsTrue(outpost.Outpost().SiteOf(ModuleKind::Depot) == 4);
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Mine, 1).has_value());
    Assert::IsTrue(outpost.Outpost().SiteOf(ModuleKind::Mine) == 1);
  }

  // D85: a new module needs a site, one of the outpost's, and a free one; nothing is paid for a
  // refusal.
  TEST_METHOD(ASiteTakenOrNotTheOutpostsIsRefused)
  {
    Game outpost = MakeStart();
    const std::int64_t materials = outpost.Materials();
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Lab, std::nullopt), BuildRefusal::SiteNeeded));
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Lab, 0), BuildRefusal::SiteOccupied));
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Lab, 2), BuildRefusal::SiteOccupied));
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Lab, 6), BuildRefusal::SiteOutOfRange));
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Lab, -1), BuildRefusal::SiteOutOfRange));
    Assert::AreEqual(materials, outpost.Materials());
    Assert::IsTrue(outpost.universe.BuildRefusalAt(outpost.start.outpost, ModuleKind::Lab, 0) == BuildRefusal::SiteOccupied);

    // A site queued for is taken as one built on.
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Lab, 5).has_value());
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Depot, 5), BuildRefusal::SiteOccupied));

    // Veil's outpost has two sites fewer: site 4 of Command 4's is beyond it.
    Game small = MakeOutpost(Levels(1, 1, 1), 150, 60, 2, 4);
    Assert::IsTrue(Refused(small.OrderAt(ModuleKind::Depot, 4), BuildRefusal::SiteOutOfRange));
    Assert::IsTrue(small.OrderAt(ModuleKind::Depot, 3).has_value());
  }

  // D126 and D85: canceling a new module's build frees its site; canceling an upgrade keeps it.
  TEST_METHOD(CancelingANewModuleFreesItsSite)
  {
    Game outpost = MakeStart();
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Depot, 3).has_value());
    Assert::IsTrue(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Depot).has_value());
    Assert::IsFalse(outpost.Outpost().SiteOf(ModuleKind::Depot).has_value());
    Assert::IsFalse(outpost.Outpost().ModuleAt(3).has_value());
    Assert::IsTrue(outpost.OrderAt(ModuleKind::Lab, 3).has_value());

    Assert::IsTrue(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Mine).has_value());
    Assert::IsTrue(outpost.Outpost().SiteOf(ModuleKind::Mine) == 1);
    outpost.universe = SaveAndLoad(outpost.universe);
    Assert::IsTrue(outpost.Outpost().ModuleAt(3) == ModuleKind::Lab);
  }

  // D126: a build that waits is canceled for its whole cost, and frees its site, staff and slot.
  TEST_METHOD(CancelingAWaitingBuildGivesBackItsWholeCost)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1)); // D94's modules, with full stores
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(outpost.Order(ModuleKind::Depot).has_value());
    Assert::AreEqual(std::int64_t{1'460}, outpost.Materials());
    Assert::AreEqual(4, outpost.Outpost().SitesUsed());
    Assert::AreEqual(3, outpost.Outpost().StaffNeeded());
    const std::size_t pending = outpost.universe.PendingEventCount();

    Assert::IsTrue(Refunded(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Depot), {20, 0}));
    Assert::AreEqual(std::int64_t{1'480}, outpost.Materials());
    Assert::AreEqual(3, outpost.Outpost().SitesUsed());
    Assert::AreEqual(2, outpost.Outpost().StaffNeeded());
    Assert::AreEqual(std::size_t{1}, outpost.Outpost().Queue().size());
    Assert::AreEqual(0, outpost.Outpost().QueuedLevel(ModuleKind::Depot));
    Assert::AreEqual(pending, outpost.universe.PendingEventCount());

    // The slot it held takes another order; what is not queued, or not there, is refused.
    Assert::IsTrue(outpost.Order(ModuleKind::IceWorks).has_value());
    Assert::IsTrue(Refused(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Depot), CommonLogic::CancelRefusal::NotQueued));
    Assert::IsTrue(Refused(outpost.universe.CancelBuild(7, ModuleKind::Mine), CommonLogic::CancelRefusal::NoSuchOutpost));
  }

  // D126: a build under way is canceled for half its cost, rounded down to whole tenths; its
  // completion is gone, and the next build that waits takes its crew at once.
  TEST_METHOD(CancelingABuildUnderWayGivesBackHalfAndFreesItsCrew)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1));                    // D94's modules, with full stores
    Assert::IsTrue(outpost.Order(ModuleKind::Command).has_value()); // 6 materials, 1 propellant
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    outpost.At(SimDuration::Hours(1));
    const std::int64_t materials = outpost.Materials();
    const std::int64_t propellant = outpost.Propellant();
    const std::size_t pending = outpost.universe.PendingEventCount();

    Assert::IsTrue(Refunded(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Command), {30, 5}));
    Assert::AreEqual(materials + 30, outpost.Materials());
    Assert::AreEqual(propellant + 5, outpost.Propellant());
    Assert::AreEqual(std::size_t{1}, outpost.Outpost().Queue().size());
    Assert::IsTrue(outpost.Outpost().Queue()[0].done == SimTime::Start() + SimDuration::Hours(1) + SimDuration::Minutes(21));
    Assert::AreEqual(pending, outpost.universe.PendingEventCount()); // Command's completion out, the Mine's in

    // A save holds no completion for it: a loader refuses one that has no build under way.
    outpost.universe = SaveAndLoad(outpost.universe);
    outpost.At(SimDuration::Hours(1) + SimDuration::Minutes(21));
    Assert::AreEqual(2, outpost.Outpost().Level(ModuleKind::Mine));
    outpost.At(SimDuration::Hours(16));
    Assert::AreEqual(1, outpost.Outpost().Level(ModuleKind::Command));
    Assert::IsTrue(outpost.Outpost().Queue().empty());
    const std::size_t idle = outpost.universe.PendingEventCount();

    // With nothing waiting, canceling takes the one completion out and starts nothing.
    Assert::IsTrue(outpost.Order(ModuleKind::Depot).has_value());
    Assert::AreEqual(idle + 1, outpost.universe.PendingEventCount());
    Assert::IsTrue(Refunded(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Depot), {10, 0}));
    Assert::AreEqual(idle, outpost.universe.PendingEventCount());
    Assert::AreEqual(0, outpost.Outpost().BuildsUnderWay());
  }

  // D127: the model says when a store is full, for the rail's warning (SA.6), and a refund is put
  // back only as far as the store's limit: what lies above it is lost.
  TEST_METHOD(AFullStoreIsReadableAndARefundStopsAtItsLimit)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1)); // D94's modules, with full stores
    const CommonLogic::PlaceId region = outpost.start.region;
    Assert::IsTrue(outpost.universe.StoreIsFull(region, CommonLogic::Resource::Materials));
    Assert::IsTrue(outpost.universe.StoreIsFull(region, CommonLogic::Resource::Propellant));

    Assert::IsTrue(outpost.Order(ModuleKind::Command).has_value());
    Assert::IsFalse(outpost.universe.StoreIsFull(region, CommonLogic::Resource::Materials));
    Assert::IsFalse(outpost.universe.StoreIsFull(region, CommonLogic::Resource::Propellant));

    // 15 hours, the first 14 of them on the half-day run, make 3.5 materials and 0.5 propellant again:
    // half of Command 2's cost does not fit (C-59).
    outpost.At(SimDuration::Hours(15));
    Assert::AreEqual(std::int64_t{1'475}, outpost.Materials());
    Assert::AreEqual(std::int64_t{595}, outpost.Propellant());
    Assert::IsTrue(Refunded(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Command), {30, 5}));
    Assert::AreEqual(std::int64_t{1'500}, outpost.Materials());
    Assert::AreEqual(std::int64_t{600}, outpost.Propellant());
    Assert::IsTrue(outpost.universe.StoreIsFull(region, CommonLogic::Resource::Materials));
    Assert::IsTrue(outpost.universe.StoreIsFull(region, CommonLogic::Resource::Propellant));
  }

  // MvpPlan SA.1: the queue continues while the game is closed, and catches up. A run straight to
  // day 5 and one saved and reloaded on the way, with builds under way and waiting each time, end
  // in the same state, as S1.7's catch-up test does (ADR-005).
  TEST_METHOD(TheQueueCatchesUpWhileTheGameIsClosed)
  {
    const SimDuration dayFive = SimDuration::Days(5);
    const Game straight = PlayFirstDays(dayFive, {});
    const Game closed = PlayFirstDays(
      dayFive, {SimDuration::Minutes(30), SimDuration::Hours(17), SimDuration::Days(1) + SimDuration::Hours(1), SimDuration::Days(2)});
    Assert::AreEqual(straight.universe.StateHash(), closed.universe.StateHash());

    // And with builds canceled (D126), the game closed between each cancel and the next order.
    const Game canceled = PlayFirstDays(dayFive, {}, FirstDaysOrdersWithCancels());
    const Game canceledClosed =
      PlayFirstDays(dayFive,
                    {SimDuration::Hours(2), SimDuration::Hours(3) + SimDuration::Minutes(30),
                     SimDuration::Hours(5) + SimDuration::Minutes(30), SimDuration::Days(1) + SimDuration::Hours(1)},
                    FirstDaysOrdersWithCancels());
    Assert::AreEqual(canceled.universe.StateHash(), canceledClosed.universe.StateHash());
    Assert::AreEqual(2, canceledClosed.Outpost().Level(ModuleKind::Command));
    Assert::AreEqual(1, canceledClosed.Outpost().Level(ModuleKind::Habitat));

    // Builds finished while it was closed: Command 2, Habitat 1, Mine 3, Ice works 3, the Lab, the
    // Depot and the Shipyard, each by its own event.
    const GameLogic::Outpost& built = closed.Outpost();
    Assert::AreEqual(2, built.Level(ModuleKind::Command));
    Assert::AreEqual(1, built.Level(ModuleKind::Habitat));
    Assert::AreEqual(3, built.Level(ModuleKind::Mine));
    Assert::AreEqual(3, built.Level(ModuleKind::IceWorks));
    Assert::AreEqual(1, built.Level(ModuleKind::Lab));
    Assert::AreEqual(1, built.Level(ModuleKind::Depot));
    Assert::AreEqual(1, built.Level(ModuleKind::Shipyard));
    Assert::IsTrue(built.SiteOf(ModuleKind::Habitat) == 5);
    Assert::IsTrue(built.SiteOf(ModuleKind::Lab) == 3);
    Assert::IsTrue(built.SiteOf(ModuleKind::Depot) == 4);
    Assert::IsTrue(built.SiteOf(ModuleKind::Shipyard) == 6);
    Assert::IsTrue(built.Queue().empty());

    // And the hash is a hash of something: a run with no orders ends elsewhere.
    Game idle = MakeStart();
    idle.At(dayFive);
    Assert::AreNotEqual(straight.universe.StateHash(), idle.universe.StateHash());
  }

  // Visits catch up in many small steps rather than one: that must not change the state either.
  TEST_METHOD(SmallStepsGiveTheSameOutpostAsOneLeap)
  {
    // Command 4 needs a part (C-66).
    Game leap = MakeOutpost(Levels(3, 1, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Home, 1);
    Game steps = MakeOutpost(Levels(3, 1, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Home, 1);
    for (Game* outpost : {&leap, &steps})
    {
      for (const ModuleKind kind : {ModuleKind::Mine, ModuleKind::IceWorks, ModuleKind::Command, ModuleKind::Depot})
      {
        Assert::IsTrue(outpost->Order(kind).has_value());
      }
    }
    leap.At(SimDuration::Days(4));
    for (SimTime now = SimTime::Start(); now < SimTime::Start() + SimDuration::Days(4); now += SimDuration::Minutes(7))
    {
      static_cast<void>(steps.universe.AdvanceTo(now));
    }
    steps.At(SimDuration::Days(4));
    Assert::AreEqual(leap.universe.StateHash(), steps.universe.StateHash());
    Assert::AreEqual(4, leap.Outpost().Level(ModuleKind::Command));
  }

  // Universe format 12 (ADR-006, ADR-029): the outpost, its queue and the stores' limits round-trip;
  // the loader refuses format 11 and a queue that no longer matches its events.
  TEST_METHOD(TheOutpostSurvivesASave)
  {
    Game outpost = MakeStart();
    Assert::IsTrue(outpost.Order(ModuleKind::Mine).has_value());
    Assert::IsTrue(outpost.Order(ModuleKind::Depot).has_value());
    outpost.At(SimDuration::Minutes(30));

    const NeuronCore::SaveArchive written = outpost.universe.Save();
    const std::vector<std::byte>& bytes = written.Bytes();
    Assert::IsTrue(bytes[FORMAT_OFFSET] == std::byte{15});
    const GameLogic::Universe loaded = SaveAndLoad(outpost.universe);
    Assert::IsTrue(loaded.Save().Bytes() == bytes);
    Assert::IsTrue(loaded.Outposts()[outpost.start.outpost] == outpost.Outpost());
    Assert::IsTrue(loaded.Outposts()[outpost.start.outpost].SiteOf(ModuleKind::Depot) == 3);
    Assert::AreEqual(outpost.universe.PoolLimitTenths(outpost.start.materials), loaded.PoolLimitTenths(outpost.start.materials));

    // Loaded, it carries on as the original does.
    GameLogic::Universe original = outpost.universe;
    GameLogic::Universe resumed = loaded;
    static_cast<void>(original.AdvanceTo(SimTime::Start() + SimDuration::Hours(2)));
    static_cast<void>(resumed.AdvanceTo(SimTime::Start() + SimDuration::Hours(2)));
    Assert::AreEqual(original.StateHash(), resumed.StateHash());
    Assert::AreEqual(1, resumed.Outposts()[outpost.start.outpost].Level(ModuleKind::Depot));

    std::vector<std::byte> earlier = bytes;
    earlier[FORMAT_OFFSET] = std::byte{11};
    Assert::IsFalse(Loads(earlier));

    // The outposts end with the last build of the queue, the Depot under way, and its site, then the
    // count of works beyond the first, the ground and the parts: its time of being done, moved a millisecond, no
    // longer matches its pending event. After it comes the count of research, then the places' research
    // readings.
    const std::size_t readings = ResearchReadingsBytes(outpost.universe);
    const std::size_t outpostEnd = bytes.size() - readings - SHIPS_TAIL_BYTES - RESEARCH_COUNT_BYTES - EXTRA_WORKS_COUNT_BYTES -
                                   GroundBytes(outpost.Outpost()) - PARTS_BYTES;
    std::vector<std::byte> moved = bytes;
    const std::size_t done = outpostEnd - BUILD_SITE_BYTES - 8;
    moved[done] = static_cast<std::byte>(static_cast<std::uint8_t>(moved[done]) + 1);
    Assert::IsFalse(Loads(moved));

    // Before the queue's count and its one build, the sites: the Depot's, moved onto Command's site
    // 0, is refused.
    std::vector<std::byte> shared = bytes;
    const std::size_t depotSite = outpostEnd - 14 - BUILD_SITE_BYTES - 8 - std::size_t{CommonLogic::MODULE_KIND_COUNT} + 3;
    Assert::IsTrue(shared[depotSite] == std::byte{3});
    shared[depotSite] = std::byte{0};
    Assert::IsFalse(Loads(shared));

    // Cut short before the readings, the save is cut inside the research, and refused. Cut at the
    // readings themselves, it is a save from before research orders, which loads (ADR-031).
    std::vector<std::byte> truncated = bytes;
    truncated.resize(truncated.size() - readings - 1);
    Assert::IsFalse(Loads(truncated));
    std::vector<std::byte> before = bytes;
    before.resize(before.size() - readings);
    Assert::IsTrue(Loads(before));
  }

  // C-57's acceptance (D392, Station-Work 7.4): at home a second Mine goes on the free site the player
  // tapped, and is built, upgraded, canceled and finished by its site, saved and loaded on the way. The
  // Mines' output is summed, and the kind's level is the highest.
  TEST_METHOD(ASecondMineIsBuiltUpgradedCanceledAndFinishedByItsSite)
  {
    // Command on 0, Mine on 1, Ice works on 2; full stores. Command 2 gives the ground the power for a
    // third works (C-58), and still has one crew.
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    const auto mined = [&] { return outpost.universe.Truth().SettlementAt(outpost.start.settlement).shares[0].ratePerDayTenths; };
    // The first expedition's field is plain when the ground is given (C-59).
    Assert::AreEqual(CommonLogic::MineMaterialsPerDayTenths(1), mined());

    const std::int64_t materials = outpost.Materials();
    Assert::AreEqual(1, outpost.OrderAt(ModuleKind::Mine, 3).value_or(0));
    Assert::AreEqual(materials - CommonLogic::BuildCost(ModuleKind::Mine, 1).materialsTenths, outpost.Materials());
    Assert::AreEqual(std::size_t{1}, outpost.Outpost().Extras().size());
    Assert::IsTrue(outpost.Outpost().ModuleAt(3) == ModuleKind::Mine);
    Assert::AreEqual(3, outpost.Outpost().Queue()[0].site);
    Assert::IsTrue(outpost.Outpost().IsConsistent(outpost.universe.Now()));
    outpost.universe = SaveAndLoad(outpost.universe);

    static_cast<void>(outpost.universe.AdvanceTo(*outpost.Outpost().Queue()[0].done));
    Assert::IsTrue(outpost.Outpost().Queue().empty());
    Assert::IsTrue(outpost.Outpost().LevelsOf(ModuleKind::Mine) == std::vector<std::int32_t>{1, 1});
    Assert::AreEqual(MadeAt(outpost.Outpost(), ModuleKind::Mine, 1, 1) + MadeAt(outpost.Outpost(), ModuleKind::Mine, 1, 3), mined());
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Mine, std::nullopt), BuildRefusal::SiteNeeded), L"two Mines: name one");

    // The second's next level, under way, and the first's, waiting for the one crew.
    Assert::AreEqual(2, outpost.OrderAt(ModuleKind::Mine, 3).value_or(0));
    Assert::AreEqual(2, outpost.OrderAt(ModuleKind::Mine, 1).value_or(0));
    Assert::IsTrue(outpost.Outpost().Queue()[0].done.has_value() && outpost.Outpost().Queue()[0].site == 3);
    Assert::IsFalse(outpost.Outpost().Queue()[1].done.has_value());
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Mine, 3), BuildRefusal::AlreadyQueued));
    outpost.At(SimDuration::Minutes(5));
    GameLogic::Universe saved = SaveAndLoad(outpost.universe);
    Assert::IsTrue(saved.Outposts()[outpost.start.outpost] == outpost.Outpost());

    // Canceled under way by its site: half back, and the first's starts.
    Assert::IsTrue(Refunded(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Mine, 3),
                            CommonLogic::CancelRefund(ModuleKind::Mine, 2, true)));
    Assert::AreEqual(std::size_t{1}, outpost.Outpost().Queue().size());
    Assert::AreEqual(1, outpost.Outpost().Queue()[0].site);
    Assert::IsTrue(outpost.Outpost().Queue()[0].done.has_value());
    Assert::IsTrue(
      Refused(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Mine, 3), CommonLogic::CancelRefusal::NotQueued));
    static_cast<void>(outpost.universe.AdvanceTo(*outpost.Outpost().Queue()[0].done));
    Assert::IsTrue(outpost.Outpost().LevelsOf(ModuleKind::Mine) == std::vector<std::int32_t>{2, 1});
    Assert::AreEqual(2, outpost.Outpost().Level(ModuleKind::Mine));
    Assert::AreEqual(MadeAt(outpost.Outpost(), ModuleKind::Mine, 2, 1) + MadeAt(outpost.Outpost(), ModuleKind::Mine, 1, 3), mined());

    // The saved run, its second Mine's build under way, finishes it by its site as the original would have.
    static_cast<void>(saved.AdvanceTo(SimTime::Start() + SimDuration::Days(1)));
    Assert::IsTrue(saved.Outposts()[outpost.start.outpost].LevelsOf(ModuleKind::Mine) == std::vector<std::int32_t>{2, 2});
  }

  // D392: a second works stands at home only. Away from home a Mine on a free site is refused, and the
  // one that stands is raised as before.
  TEST_METHOD(ASecondWorksAwayFromHomeIsRefused)
  {
    Game outpost = MakeOutpost(Levels(1, 1, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Outpost);
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Mine, 3), BuildRefusal::NotAtHome));
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::IceWorks, 4), BuildRefusal::NotAtHome));
    Assert::AreEqual(2, outpost.OrderAt(ModuleKind::Mine, std::nullopt).value_or(0));
    Assert::IsTrue(outpost.Outpost().Extras().empty());
  }

  // D392: a works beyond the first is lowered by its site, and when the first goes, the one on the
  // lowest site takes its place.
  TEST_METHOD(AWorksIsLoweredByItsSiteAndTheNextTakesTheFirstsPlace)
  {
    GameLogic::Outpost::Desc desc{GameLogic::SettlementId{0}, 0, 5, Levels(2, 1, 1)};
    desc.extraWorks = {{ModuleKind::Mine, 2, 5}, {ModuleKind::Mine, 1, 4}};
    GameLogic::Outpost outpost(desc);
    Assert::IsTrue(outpost.IsConsistent(SimTime::Start()));
    Assert::AreEqual(4, outpost.Extras()[0].site, L"in the order of their sites");
    Assert::AreEqual(2, outpost.Level(ModuleKind::Mine));
    Assert::IsTrue(outpost.LevelsOf(ModuleKind::Mine) == std::vector<std::int32_t>{1, 1, 2});

    Assert::IsFalse(outpost.Lower(ModuleKind::Mine, 2, 5), L"not below its level");
    Assert::IsTrue(outpost.Lower(ModuleKind::Mine, 1, 5));
    Assert::IsTrue(outpost.LevelsOf(ModuleKind::Mine) == std::vector<std::int32_t>{1, 1, 1});
    Assert::IsTrue(outpost.Lower(ModuleKind::Mine, 0));
    Assert::IsTrue(outpost.SiteOf(ModuleKind::Mine) == 4);
    Assert::IsFalse(outpost.ModuleAt(1).has_value());
    Assert::AreEqual(std::size_t{1}, outpost.Extras().size());
    Assert::IsTrue(outpost.IsConsistent(SimTime::Start()));
    Assert::IsTrue(outpost.Lower(ModuleKind::Mine, 0, 5));
    Assert::IsTrue(outpost.Extras().empty());
    Assert::IsTrue(outpost.IsConsistent(SimTime::Start()));
  }

  // What a ModuleBuilt event carries (D392): the kind alone for the first module of its kind, as every
  // save before several works has it, and above it the site of a works beyond the first.
  TEST_METHOD(AModuleBuiltEventNamesAWorksBeyondTheFirstBySite)
  {
    Assert::AreEqual(std::int64_t{1}, GameLogic::ModuleBuiltValue{ModuleKind::Mine, std::nullopt}.Encode());
    const std::int64_t second = GameLogic::ModuleBuiltValue{ModuleKind::IceWorks, 6}.Encode();
    const std::optional<GameLogic::ModuleBuiltValue> decoded = GameLogic::ModuleBuiltValue::Decode(second);
    Assert::IsTrue(decoded.has_value() && decoded->kind == ModuleKind::IceWorks && decoded->site == 6);
    Assert::IsFalse(GameLogic::ModuleBuiltValue::Decode(1).value_or(GameLogic::ModuleBuiltValue{}).site.has_value());
    Assert::IsFalse(GameLogic::ModuleBuiltValue::Decode(GameLogic::ModuleBuiltValue{ModuleKind::Depot, 3}.Encode()).has_value());
    Assert::IsFalse(GameLogic::ModuleBuiltValue::Decode(CommonLogic::MODULE_KIND_COUNT).has_value());
    Assert::IsFalse(GameLogic::ModuleBuiltValue::Decode(-1).has_value());
  }

  // C-58's acceptance (Station-Work 7.4, ADR-086): one seed gives the same ground on every run, drawn
  // on a stream of its own. The foot stands on the field nearest the centre, the fields are numbered
  // from it, no two lie nearer than the spacing, and the first expedition's Mine and Ice works stand on
  // fields 0 and 1, plain in their goods.
  TEST_METHOD(OneSeedGivesTheSameGround)
  {
    const Game first = MakeStart();
    const Game second = MakeStart();
    const GameLogic::Ground* const ground = first.Outpost().GroundOf();
    Assert::IsTrue(ground != nullptr && second.Outpost().GroundOf() != nullptr);
    Assert::IsTrue(*ground == *second.Outpost().GroundOf());

    const std::span<const GameLogic::GroundField> fields = ground->Fields();
    Assert::AreEqual(static_cast<std::size_t>(CommonLogic::GROUND_FIELDS), fields.size());
    Assert::AreEqual(0, ground->Foot());
    const auto fromCenter = [](const GameLogic::GroundField& _field) { return CommonLogic::FieldDistance({}, _field.place); };
    const auto fromFoot = [&](const GameLogic::GroundField& _field) { return CommonLogic::FieldDistance(fields[0].place, _field.place); };
    for (std::size_t index = 0; index < fields.size(); ++index)
    {
      Assert::IsTrue(fromCenter(fields[index]) <= 1000 && fromCenter(fields[0]) <= fromCenter(fields[index]));
      Assert::IsTrue(index == 0 || fromFoot(fields[index - 1]) <= fromFoot(fields[index]));
      for (std::size_t other = 0; other < index; ++other)
      {
        Assert::IsTrue(CommonLogic::FieldDistance(fields[other].place, fields[index].place) >=
                       CommonLogic::GROUND_FIELD_SPACING_THOUSANDTHS);
      }
    }
    Assert::AreEqual(1000, fields[0].waves[GameLogic::GoodOf(ModuleKind::Mine)].meanThousandths);
    Assert::AreEqual(1000, fields[1].waves[GameLogic::GoodOf(ModuleKind::IceWorks)].meanThousandths);
    const CommonLogic::OutpostState state = first.Outpost().State();
    Assert::IsTrue(state.ground.FieldOf(1) == 0 && state.ground.FieldOf(2) == 1, L"Mine on site 1, field 0; Ice works on site 2, field 1");
  }

  // D385: a worked field thins by a quarter at most, a step of the ground every six hours, and its
  // richness drifts about its mean by the reach.
  TEST_METHOD(AWorkedFieldThinsAndARestedOneRecovers)
  {
    Game outpost = MakeStart();
    const auto thin = [&](std::size_t _field, std::size_t _good)
    { return outpost.Outpost().GroundOf()->Fields()[_field].thinThousandths[_good]; };
    const std::size_t ore = GameLogic::GoodOf(ModuleKind::Mine);
    const std::size_t ice = GameLogic::GoodOf(ModuleKind::IceWorks);
    outpost.At(SimDuration::Minutes(CommonLogic::GROUND_STEP_MINUTES) - SimDuration::Minutes(1));
    Assert::AreEqual(0, thin(0, ore));
    outpost.At(SimDuration::Minutes(CommonLogic::GROUND_STEP_MINUTES));
    Assert::AreEqual(10, thin(0, ore));
    Assert::AreEqual(10, thin(1, ice));
    Assert::AreEqual(0, thin(0, ice));
    Assert::AreEqual(0, thin(2, ore));
    outpost.TendedTo(SimDuration::Days(8));
    Assert::AreEqual(CommonLogic::GROUND_THIN_MOST_THOUSANDTHS, thin(0, ore));
    const std::int32_t richness = outpost.Outpost().GroundOf()->RichnessThousandths(0, ore, outpost.universe.Now());
    Assert::IsTrue(richness >= 800 * 3 / 4 && richness <= 1200 * 3 / 4);
  }

  // D384: Command gives the ground its power, and a works draws by its distance from the foot. A works
  // that would draw more than is given is refused, by the client's rules as by the server's.
  TEST_METHOD(AWorksThatWouldDrawTooMuchPowerIsRefused)
  {
    Game outpost = MakeStart();
    const CommonLogic::OutpostState state = outpost.universe.OutpostReportOf(outpost.start.outpost).state;
    Assert::AreEqual(CommonLogic::POWER_BY_COMMAND_TENTHS[0], state.PowerHeldTenths());
    const std::int32_t apart = CommonLogic::FieldDistance(state.ground.fields[0], state.ground.fields[1]);
    Assert::AreEqual(2 * CommonLogic::POWER_AT_THE_FOOT_TENTHS + CommonLogic::POWER_PER_RADIUS_TENTHS * apart / 1000,
                     state.PowerUsedTenths());
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, 3) == BuildRefusal::PowerShort);
    Assert::IsTrue(Refused(outpost.OrderAt(ModuleKind::Mine, 3), BuildRefusal::PowerShort));
    Assert::IsTrue(outpost.Outpost().Queue().empty());
    const Game two = MakeOutpost(Levels(2, 1, 1));
    Assert::AreEqual(CommonLogic::POWER_BY_COMMAND_TENTHS[1], two.Outpost().State().PowerHeldTenths());
  }

  // A new works takes the field its order names, or the free one nearest the foot; one taken, or one
  // the ground does not have, is refused.
  TEST_METHOD(ABuildTakesTheFieldItNames)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    const CommonLogic::OutpostState state = outpost.universe.OutpostReportOf(outpost.start.outpost).state;
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, 3, 0) == BuildRefusal::FieldTaken);
    Assert::IsTrue(CommonLogic::RefusalFor(state, ModuleKind::Mine, 3, 40) == BuildRefusal::NoSuchField);
    const std::optional<std::int32_t> field =
      FirstFieldWhere(state, [&](std::int32_t _field) { return !CommonLogic::RefusalFor(state, ModuleKind::Mine, 3, _field).has_value(); });
    Assert::IsTrue(field.has_value(), L"Command 2 powers a third works on some field");
    Assert::AreEqual(1, outpost.universe.OrderBuild(outpost.start.outpost, ModuleKind::Mine, 3, false, field).value_or(0));
    Assert::IsTrue(outpost.Outpost().State().ground.FieldOf(3) == field);
    Assert::IsTrue(outpost.Outpost().IsConsistent(outpost.universe.Now()));
    Assert::IsTrue(outpost.universe.CancelBuild(outpost.start.outpost, ModuleKind::Mine, 3).has_value());
    Assert::IsFalse(outpost.Outpost().State().ground.FieldOf(3).has_value(), L"a canceled works leaves its field");
  }

  // C-58's acceptance: a works on the move makes nothing until it is there, and costs nothing.
  TEST_METHOD(AWorksOnTheMoveMakesNothing)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    const auto mined = [&] { return outpost.universe.Truth().SettlementAt(outpost.start.settlement).shares[0].ratePerDayTenths; };
    const CommonLogic::OutpostState state = outpost.Outpost().State();
    const std::optional<std::int32_t> field =
      FirstFieldWhere(state, [&](std::int32_t _field) { return !CommonLogic::MoveRefusalFor(state, 1, _field).has_value(); });
    Assert::IsTrue(field.has_value());
    Assert::IsTrue(MoveRefused(outpost.universe.MoveWorks(outpost.start.outpost, 1, 1), BuildRefusal::FieldTaken));
    Assert::IsTrue(MoveRefused(outpost.universe.MoveWorks(outpost.start.outpost, 3, *field), BuildRefusal::NoWorksThere));
    Assert::IsTrue(MoveRefused(outpost.universe.MoveWorks(outpost.start.outpost, 0, *field), BuildRefusal::NoWorksThere));
    Assert::IsTrue(MoveRefused(outpost.universe.MoveWorks(outpost.start.outpost, 1, 40), BuildRefusal::NoSuchField));

    const std::int64_t materials = outpost.Materials();
    const std::expected<SimTime, BuildRefusal> there = outpost.universe.MoveWorks(outpost.start.outpost, 1, *field);
    Assert::IsTrue(there.has_value() && *there == SimTime::Start() + SimDuration::Minutes(CommonLogic::WORKS_MOVE_MINUTES));
    Assert::AreEqual(materials, outpost.Materials());
    Assert::AreEqual(std::int64_t{0}, mined());
    Assert::IsTrue(MoveRefused(outpost.universe.MoveWorks(outpost.start.outpost, 1, 0), BuildRefusal::Moving));
    outpost.universe = SaveAndLoad(outpost.universe);

    outpost.At(SimDuration::Minutes(CommonLogic::WORKS_MOVE_MINUTES));
    Assert::AreEqual(MadeAt(outpost.Outpost(), ModuleKind::Mine, 1, 1), mined());
    Assert::IsTrue(outpost.Outpost().State().ground.FieldOf(1) == field);
    Assert::IsFalse(outpost.Outpost().State().ground.works[0].moving);
  }

  // D384: the foot moves as a build, for its materials and its hours, and every works makes nothing
  // meanwhile.
  TEST_METHOD(TheFootMovesAsABuild)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    const auto rates = [&]
    {
      const std::vector<GameLogic::Share>& shares = outpost.universe.Truth().SettlementAt(outpost.start.settlement).shares;
      return std::pair{shares[0].ratePerDayTenths, shares[1].ratePerDayTenths};
    };
    const CommonLogic::OutpostState state = outpost.Outpost().State();
    Assert::IsTrue(MoveRefused(outpost.universe.MoveFoot(outpost.start.outpost, 0), BuildRefusal::FieldTaken));
    const std::optional<std::int32_t> field =
      FirstFieldWhere(state, [&](std::int32_t _field) { return !CommonLogic::FootRefusalFor(state, _field).has_value(); });
    Assert::IsTrue(field.has_value());

    const std::int64_t materials = outpost.Materials();
    Assert::IsTrue(outpost.universe.MoveFoot(outpost.start.outpost, *field).has_value());
    Assert::AreEqual(materials - CommonLogic::FOOT_MOVE_MATERIALS * CommonLogic::TENTHS_PER_UNIT, outpost.Materials());
    Assert::IsTrue(rates() == std::pair{std::int64_t{0}, std::int64_t{0}});
    Assert::IsTrue(MoveRefused(outpost.universe.MoveFoot(outpost.start.outpost, 0), BuildRefusal::Moving));
    outpost.At(SimDuration::Minutes(CommonLogic::FOOT_MOVE_MINUTES) - SimDuration::Minutes(1));
    Assert::IsTrue(rates() == std::pair{std::int64_t{0}, std::int64_t{0}});
    outpost.At(SimDuration::Minutes(CommonLogic::FOOT_MOVE_MINUTES));
    Assert::IsTrue(rates() ==
                   std::pair{MadeAt(outpost.Outpost(), ModuleKind::Mine, 1, 1), MadeAt(outpost.Outpost(), ModuleKind::IceWorks, 1, 2)});
    Assert::AreEqual(*field, outpost.Outpost().GroundOf()->Foot());
  }

  // C-59's acceptance: a works makes its level's rate, times its field's richness at the ground's last
  // step, times its run's rate, at every length (D378); and nothing once the run has ended, when the
  // home's own use of propellant stops with it (D387).
  TEST_METHOD(ARunMakesItsShareAndNothingOnceItEnds)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    const auto shares = [&] { return outpost.universe.Truth().SettlementAt(outpost.start.settlement).shares; };
    // A step in, so that the fields are no longer plain.
    outpost.At(SimDuration::Minutes(CommonLogic::GROUND_STEP_MINUTES));
    for (std::size_t run = 0; run < CommonLogic::RUN_LENGTHS; ++run)
    {
      const std::expected<SimTime, BuildRefusal> until = outpost.universe.SetRun(outpost.start.outpost, 1, static_cast<std::int32_t>(run));
      Assert::IsTrue(until == outpost.universe.Now() + SimDuration::Minutes(CommonLogic::RUN_MINUTES[run]));
      const GameLogic::Ground& ground = *outpost.Outpost().GroundOf();
      const std::int64_t richness = ground.SteppedRichnessThousandths(0, GameLogic::GoodOf(ModuleKind::Mine));
      Assert::AreNotEqual(std::int64_t{1000}, richness);
      Assert::AreEqual((CommonLogic::MineMaterialsPerDayTenths(1) * richness * CommonLogic::RUN_RATE_THOUSANDTHS[run] + 500'000) /
                         1'000'000,
                       shares()[0].ratePerDayTenths);
    }
    // The Ice works' half-day run ends first: the Mine's week goes on, and so does the home's own use.
    const SimTime iceEnds = *outpost.Outpost().GroundOf()->PlacementAt(2)->runUntil;
    outpost.At(iceEnds - SimTime::Start() - SimDuration::Milliseconds(1));
    Assert::IsTrue(shares()[1].ratePerDayTenths > 0);
    outpost.At(iceEnds - SimTime::Start());
    Assert::AreEqual(std::int64_t{0}, shares()[1].ratePerDayTenths);
    Assert::AreEqual(std::int64_t{-CommonLogic::OUTPOST_PROPELLANT_USE_PER_DAY * CommonLogic::TENTHS_PER_UNIT},
                     shares()[2].ratePerDayTenths);
    Assert::IsTrue(shares()[0].ratePerDayTenths > 0);

    // Once the week has ended too, nothing is made and nothing used, and the stores hold (D375).
    const SimTime mineEnds = *outpost.Outpost().GroundOf()->PlacementAt(1)->runUntil;
    outpost.At(mineEnds - SimTime::Start());
    Assert::IsTrue(shares()[0].ratePerDayTenths == 0 && shares()[1].ratePerDayTenths == 0 && shares()[2].ratePerDayTenths == 0);
    const std::int64_t materials = outpost.Materials();
    const std::int64_t propellant = outpost.Propellant();
    outpost.At(mineEnds - SimTime::Start() + SimDuration::Days(4));
    Assert::AreEqual(materials, outpost.Materials());
    Assert::AreEqual(propellant, outpost.Propellant());
    Assert::IsTrue(outpost.Outpost().IsConsistent(outpost.universe.Now()));
  }

  // D378: a run set again before it ends starts again from then; the first's end ends nothing. A works
  // just built starts on the half-day run, as the first expedition's did.
  TEST_METHOD(ARunSetAgainStartsAgainAndANewWorksStartsOnTheHalfDayRun)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    const GameLogic::WorksPlacement* first = outpost.Outpost().GroundOf()->PlacementAt(1);
    Assert::AreEqual(CommonLogic::FIRST_RUN, first->run);
    Assert::IsTrue(first->runUntil == SimTime::Start() + SimDuration::Minutes(CommonLogic::RUN_MINUTES[CommonLogic::FIRST_RUN]));
    outpost.At(SimDuration::Hours(10));
    Assert::IsTrue(outpost.universe.SetRun(outpost.start.outpost, 1, CommonLogic::FIRST_RUN).has_value());
    outpost.universe = SaveAndLoad(outpost.universe);
    outpost.At(SimDuration::Hours(20));
    Assert::IsTrue(outpost.Outpost().GroundOf()->PlacementAt(1)->runUntil == SimTime::Start() + SimDuration::Hours(24));
    Assert::IsFalse(outpost.Outpost().GroundOf()->MakesNothing(1));
    Assert::IsTrue(outpost.Outpost().GroundOf()->MakesNothing(2), L"the Ice works' run ended at 14 hours");

    Assert::AreEqual(1, outpost.OrderAt(ModuleKind::Mine, 3).value_or(0));
    Assert::AreEqual(CommonLogic::NO_RUN, outpost.Outpost().GroundOf()->PlacementAt(3)->run, L"a works queued has no run");
    const SimTime built = *outpost.Outpost().Queue()[0].done;
    static_cast<void>(outpost.universe.AdvanceTo(built));
    const GameLogic::WorksPlacement* second = outpost.Outpost().GroundOf()->PlacementAt(3);
    Assert::AreEqual(CommonLogic::FIRST_RUN, second->run);
    Assert::IsTrue(second->runUntil == built + SimDuration::Minutes(CommonLogic::RUN_MINUTES[CommonLogic::FIRST_RUN]));
    Assert::IsTrue(outpost.Outpost().IsConsistent(outpost.universe.Now()));
  }

  // C-59: a field thins by its works' run's rate, so a week's run thins it at half the half-day's pace.
  TEST_METHOD(AFieldThinsByItsRunsRate)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    Assert::IsTrue(outpost.universe.SetRun(outpost.start.outpost, 1, static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS - 1)).has_value());
    outpost.At(SimDuration::Minutes(std::int64_t{4} * CommonLogic::GROUND_STEP_MINUTES));
    const GameLogic::Ground& ground = *outpost.Outpost().GroundOf();
    const std::int32_t full = 4 * CommonLogic::GROUND_THIN_PER_DAY_THOUSANDTHS * CommonLogic::GROUND_STEP_MINUTES / (24 * 60);
    Assert::AreEqual(full / 2, ground.Fields()[0].thinThousandths[GameLogic::GoodOf(ModuleKind::Mine)]);
    // The Ice works' half-day run thinned its field at the full pace for two steps, and it has recovered since.
    Assert::AreEqual(0, ground.Fields()[1].thinThousandths[GameLogic::GoodOf(ModuleKind::IceWorks)]);
  }

  // D378: a run is set only on a Mine or an Ice works that stands, and only for a length there is.
  TEST_METHOD(ARunIsRefusedWithItsReason)
  {
    Game outpost = MakeOutpost(Levels(2, 1, 1));
    const auto refused = [](const std::expected<SimTime, BuildRefusal>& _result, BuildRefusal _why)
    { return !_result.has_value() && _result.error() == _why; };
    Assert::IsTrue(refused(outpost.universe.SetRun(outpost.start.outpost, 0, 0), BuildRefusal::NoWorksThere));
    Assert::IsTrue(refused(outpost.universe.SetRun(outpost.start.outpost, 3, 0), BuildRefusal::NoWorksThere));
    Assert::IsTrue(refused(outpost.universe.SetRun(outpost.start.outpost, 1, -1), BuildRefusal::NoSuchRun));
    Assert::IsTrue(refused(outpost.universe.SetRun(outpost.start.outpost, 1, static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS)),
                           BuildRefusal::NoSuchRun));
    Assert::IsTrue(refused(outpost.universe.SetRun(outpost.start.outpost + 1, 1, 0), BuildRefusal::NoSuchOutpost));
    Assert::AreEqual(1, outpost.OrderAt(ModuleKind::Mine, 3).value_or(0));
    Assert::IsTrue(refused(outpost.universe.SetRun(outpost.start.outpost, 3, 0), BuildRefusal::NoWorksThere), L"queued, not built");
    Assert::IsTrue(CommonLogic::RunRefusalFor(outpost.Outpost().State(), 3, 0) == BuildRefusal::NoWorksThere);

    // A colony's works have no run: they make the plain rate (D375).
    Game colony = MakeOutpost(Levels(1, 1, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Outpost);
    Assert::IsTrue(refused(colony.universe.SetRun(colony.start.outpost, 1, 0), BuildRefusal::NoWorksThere));
    colony.At(SimDuration::Days(3));
    Assert::AreEqual(CommonLogic::MineMaterialsPerDayTenths(1),
                     colony.universe.Truth().SettlementAt(colony.start.settlement).shares[0].ratePerDayTenths);
  }

  // D379, C-60: an Array earns its level's looks a day and holds a day's worth; a new one starts with
  // half a day's, and one spent from a full Array is earned again in its time.
  TEST_METHOD(AnArrayEarnsItsLooksAndHoldsADaysWorth)
  {
    const auto held = [](const Game& _game)
    {
      return CommonLogic::LooksAt(_game.Outpost().GroundOf()->LooksHeld(), _game.Outpost().Level(ModuleKind::Array), _game.universe.Now())
        .held;
    };
    Game none = MakeOutpost(Levels(2, 1, 1));
    none.At(SimDuration::Days(2));
    Assert::AreEqual(0, held(none), L"no Array, no looks");

    Game outpost = MakeOutpost(WithArray(1));
    Assert::AreEqual(4, held(outpost), L"half a day's at Array 1");
    outpost.At(SimDuration::Hours(3) - SimDuration::Milliseconds(1));
    Assert::AreEqual(4, held(outpost));
    outpost.At(SimDuration::Hours(3));
    Assert::AreEqual(5, held(outpost), L"eight a day: one every three hours");
    outpost.At(SimDuration::Days(2));
    Assert::AreEqual(8, held(outpost), L"a day's worth at most");
    Assert::IsTrue(outpost.universe.Prospect(outpost.start.outpost, 4).has_value());
    Assert::AreEqual(7, held(outpost));
    outpost.universe = SaveAndLoad(outpost.universe);
    outpost.At(SimDuration::Days(2) + SimDuration::Hours(3) - SimDuration::Milliseconds(1));
    Assert::AreEqual(7, held(outpost), L"nothing was earned while it was full");
    outpost.At(SimDuration::Days(2) + SimDuration::Hours(3));
    Assert::AreEqual(8, held(outpost));

    // Built at the station, a new Array starts with half a day's; raised, it earns at its new level.
    Game built = MakeOutpost(Levels(2, 1, 1));
    Assert::AreEqual(1, built.OrderAt(ModuleKind::Array, 3).value_or(0));
    const SimTime first = *built.Outpost().Queue()[0].done;
    static_cast<void>(built.universe.AdvanceTo(first));
    Assert::AreEqual(4, held(built));
    Assert::AreEqual(2, built.OrderAt(ModuleKind::Array, std::nullopt).value_or(0));
    const SimTime second = *built.Outpost().Queue()[0].done;
    static_cast<void>(built.universe.AdvanceTo(second));
    const std::int32_t atSecond = held(built);
    static_cast<void>(built.universe.AdvanceTo(second + SimDuration::Minutes(24 * 60 / 10)));
    Assert::AreEqual(std::min(atSecond + 1, 10), held(built), L"ten a day at Array 2");
    Assert::IsTrue(built.Outpost().IsConsistent(built.universe.Now()));
  }

  // D379, C-60: a look reads a field as the Array's level tells it, a word at Array 1 and a figure
  // from Array 2, from what the field held at the ground's last step; the reading is kept and saved.
  TEST_METHOD(AProspectReadsAFieldAsTheArrayTellsIt)
  {
    for (const std::int32_t level : {1, 2})
    {
      Game outpost = MakeOutpost(WithArray(level));
      outpost.At(SimDuration::Minutes(std::int64_t{3} * CommonLogic::GROUND_STEP_MINUTES));
      const std::expected<SimTime, BuildRefusal> read = outpost.universe.Prospect(outpost.start.outpost, 6);
      Assert::IsTrue(read == outpost.universe.Now());
      const GameLogic::Ground& ground = *outpost.Outpost().GroundOf();
      // A copy: the ground goes with the universe, which the save below replaces.
      const std::optional<CommonLogic::FieldReading> reading = ground.Readings()[6];
      Assert::IsTrue(reading.has_value());
      const CommonLogic::FieldReading told = reading.value_or(CommonLogic::FieldReading{});
      const std::int32_t ore = ground.SteppedRichnessThousandths(6, GameLogic::GoodOf(ModuleKind::Mine));
      const std::int32_t ice = ground.SteppedRichnessThousandths(6, GameLogic::GoodOf(ModuleKind::IceWorks));
      Assert::IsTrue(told.taken == outpost.universe.Now());
      Assert::AreEqual(level >= 2, told.figure);
      Assert::AreEqual(
        level >= 2 ? ore : CommonLogic::READING_WORD_TAKEN_FOR_THOUSANDTHS[static_cast<std::size_t>(CommonLogic::ReadingWordOf(ore))],
        told.oreThousandths);
      Assert::AreEqual(CommonLogic::ReadingOf(ice, level), told.iceThousandths);

      // It is kept as it was read, while the field moves on, and survives a save.
      outpost.At(SimDuration::Days(5));
      outpost.universe = SaveAndLoad(outpost.universe);
      Assert::IsTrue(outpost.Outpost().GroundOf()->Readings()[6] == reading);
      Assert::IsTrue(outpost.Outpost().State().ground.readings[6] == reading);
      Assert::IsFalse(outpost.Outpost().GroundOf()->Readings()[5].has_value());
    }
  }

  // D379, C-60: a look is spent only on a field of a ground, and only when the Array holds one; and at
  // the home a look on the sky spends one too, while a region with no ground spends none.
  TEST_METHOD(AProspectIsRefusedWithItsReason)
  {
    const auto refused = [](const std::expected<SimTime, BuildRefusal>& _result, BuildRefusal _why)
    { return !_result.has_value() && _result.error() == _why; };
    Game none = MakeOutpost(Levels(2, 1, 1));
    Assert::IsTrue(refused(none.universe.Prospect(none.start.outpost, 4), BuildRefusal::NoLooks));
    Assert::IsTrue(CommonLogic::ProspectRefusalFor(none.Outpost().State(), 4, none.universe.Now()) == BuildRefusal::NoLooks);
    Assert::IsFalse(none.universe.SpendSkyLook(none.start.region), L"no look for the sky either");

    Game outpost = MakeOutpost(WithArray(1));
    Assert::IsTrue(refused(outpost.universe.Prospect(outpost.start.outpost, -1), BuildRefusal::NoSuchField));
    Assert::IsTrue(refused(outpost.universe.Prospect(outpost.start.outpost, CommonLogic::GROUND_FIELDS), BuildRefusal::NoSuchField));
    Assert::IsTrue(refused(outpost.universe.Prospect(outpost.start.outpost + 1, 0), BuildRefusal::NoSuchOutpost));
    for (std::int32_t look = 0; look < 3; ++look)
    {
      Assert::IsTrue(outpost.universe.Prospect(outpost.start.outpost, look).has_value());
    }
    Assert::IsTrue(outpost.universe.SpendSkyLook(outpost.start.region), L"the fourth look goes to the sky");
    Assert::IsTrue(refused(outpost.universe.Prospect(outpost.start.outpost, 3), BuildRefusal::NoLooks));
    Assert::IsFalse(outpost.universe.SpendSkyLook(outpost.start.region));

    // A colony has no ground to read, and its array is pointed as before the looks.
    GameLogic::ModuleLevels levels = WithArray(1);
    Game colony = MakeOutpost(levels, 150, 60, 0, 5, CommonLogic::SettlementKind::Outpost);
    Assert::IsTrue(refused(colony.universe.Prospect(colony.start.outpost, 0), BuildRefusal::NoSuchField));
    Assert::IsTrue(colony.universe.SpendSkyLook(colony.start.region));
  }

  // A colony stands on no ground: its works keep today's plain rate (D392).
  TEST_METHOD(AColonyHasNoGround)
  {
    const Game colony = MakeOutpost(Levels(1, 1, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Outpost);
    Assert::IsTrue(colony.Outpost().GroundOf() == nullptr);
    Assert::AreEqual(0, colony.Outpost().State().PowerHeldTenths());
    Assert::IsFalse(CommonLogic::RefusalFor(colony.Outpost().State(), ModuleKind::Depot, 3).has_value());
  }

  // Parts (C-66, D389, D393): at home a module's level from the fourth up needs parts, one and one
  // more a level after it, and Defences none. The Shipyard makes them in batches, each an entry of its
  // queue beside the ships, which takes a slot and no berth.
  TEST_METHOD(AFourthLevelAtHomeNeedsPartsTheShipyardMakes)
  {
    Assert::AreEqual(0, CommonLogic::PartsFor(ModuleKind::Mine, 3, true));
    Assert::AreEqual(1, CommonLogic::PartsFor(ModuleKind::Mine, 4, true));
    Assert::AreEqual(2, CommonLogic::PartsFor(ModuleKind::Command, 5, true));
    Assert::AreEqual(0, CommonLogic::PartsFor(ModuleKind::Defenses, 5, true));
    Assert::AreEqual(0, CommonLogic::PartsFor(ModuleKind::Mine, 4, false));

    Game home = MakeOutpost(Levels(2, 3, 1, 0, 0, 0, 1));
    const std::int64_t materials = home.Materials();
    Assert::IsTrue(Refused(home.Order(ModuleKind::Mine), BuildRefusal::PartsShort));
    Assert::AreEqual(materials, home.Materials());
    Assert::IsTrue(home.Outpost().Queue().empty());

    // A batch of one part costs 2 materials and takes 3 hours.
    const std::int32_t berths = home.universe.BerthsUsed(home.start.outpost);
    Assert::IsTrue(home.universe.OrderParts(home.start.outpost).value_or(9) == 0);
    Assert::AreEqual(materials - 20, home.Materials());
    Assert::AreEqual(std::size_t{1}, home.universe.ShipQueue(home.start.outpost).size());
    Assert::AreEqual(berths, home.universe.BerthsUsed(home.start.outpost));
    home.At(SimDuration::Hours(3) - SimDuration::Milliseconds(1));
    Assert::AreEqual(0, home.Outpost().Parts());
    home.At(SimDuration::Hours(3));
    Assert::AreEqual(1, home.Outpost().Parts());
    Assert::IsTrue(home.universe.ShipQueue(home.start.outpost).empty());
    Assert::IsTrue(home.universe.Ships().empty());

    // Mine 4 spends it.
    Assert::IsTrue(home.Order(ModuleKind::Mine).value_or(0) == 4);
    Assert::AreEqual(0, home.Outpost().Parts());
  }

  // A batch is made at home alone, by a Shipyard with a free slot, from the stores above their
  // reserves; a colony's levels need none (D389).
  TEST_METHOD(ABatchOfPartsIsRefusedWithItsReason)
  {
    using CommonLogic::ShipRefusal;
    const auto refused = [](const std::expected<std::size_t, ShipRefusal>& _result, ShipRefusal _why)
    { return !_result.has_value() && _result.error() == _why; };
    Game home = MakeOutpost(Levels(2, 1, 1, 0, 0, 0, 1));
    Assert::IsTrue(refused(home.universe.OrderParts(7), ShipRefusal::NoSuchOutpost));
    Assert::IsTrue(home.universe.OrderParts(home.start.outpost).has_value());
    Assert::IsTrue(home.universe.OrderParts(home.start.outpost).has_value());
    Assert::IsTrue(refused(home.universe.OrderParts(home.start.outpost), ShipRefusal::QueueFull));

    Game noYard = MakeOutpost(Levels(2, 1, 1));
    Assert::IsTrue(refused(noYard.universe.OrderParts(noYard.start.outpost), ShipRefusal::ShipyardTooLow));
    Game poor = MakeOutpost(Levels(2, 1, 1, 0, 0, 0, 1), 1);
    Assert::IsTrue(refused(poor.universe.OrderParts(poor.start.outpost), ShipRefusal::GoodsShort));

    Game colony = MakeOutpost(Levels(2, 3, 1, 0, 0, 0, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Outpost);
    Assert::IsTrue(refused(colony.universe.OrderParts(colony.start.outpost), ShipRefusal::NotAtHome));
    Assert::IsTrue(colony.Order(ModuleKind::Mine).value_or(0) == 4);
  }

  // A canceled batch, or a canceled build that needed parts, gives them back as D126 gives back
  // goods: all of them while it waits, and half, rounded down, once it is under way (D389).
  TEST_METHOD(PartsComeBackAsGoodsDo)
  {
    // Command 2 has one crew: the Ice works is under way, and Mine 5, for two parts, waits.
    Game home = MakeOutpost(Levels(2, 4, 1, 0, 0, 0, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Home, 4);
    Assert::IsTrue(home.Order(ModuleKind::IceWorks).has_value());
    Assert::IsTrue(home.Order(ModuleKind::Mine).value_or(0) == 5);
    Assert::AreEqual(2, home.Outpost().Parts());
    Assert::IsTrue(home.universe.CancelBuild(home.start.outpost, ModuleKind::Mine, std::nullopt).has_value());
    Assert::AreEqual(4, home.Outpost().Parts());
    // Under way, it gives back one of its two.
    Assert::IsTrue(home.universe.CancelBuild(home.start.outpost, ModuleKind::IceWorks, std::nullopt).has_value());
    Assert::IsTrue(home.Order(ModuleKind::Mine).value_or(0) == 5);
    Assert::AreEqual(1, home.Outpost().BuildsUnderWay());
    Assert::IsTrue(home.universe.CancelBuild(home.start.outpost, ModuleKind::Mine, std::nullopt).has_value());
    Assert::AreEqual(3, home.Outpost().Parts());

    // A batch gives back its cost: all of it while it waits, and half under way.
    const std::int64_t materials = home.Materials();
    Assert::IsTrue(home.universe.OrderParts(home.start.outpost).has_value());
    Assert::IsTrue(home.universe.OrderParts(home.start.outpost).has_value());
    Assert::IsTrue(home.universe.CancelShip(home.start.outpost, 1).value_or(CommonLogic::ModuleCost{}).materialsTenths == 20);
    Assert::IsTrue(home.universe.CancelShip(home.start.outpost, 0).value_or(CommonLogic::ModuleCost{}).materialsTenths == 10);
    Assert::AreEqual(materials - 10, home.Materials());
    Assert::AreEqual(3, home.Outpost().Parts());
  }

  // The parts held, and a batch in the Shipyard's queue, survive a save, and the loaded game goes on
  // as the original does (C-66).
  TEST_METHOD(PartsAndABatchSurviveASave)
  {
    Game home = MakeOutpost(Levels(2, 1, 1, 0, 0, 0, 1), 150, 60, 0, 5, CommonLogic::SettlementKind::Home, 2);
    Assert::IsTrue(home.universe.OrderParts(home.start.outpost).has_value());
    Assert::IsTrue(home.universe.OrderParts(home.start.outpost).has_value());
    const GameLogic::Universe loaded = SaveAndLoad(home.universe);
    Assert::IsTrue(loaded.Save().Bytes() == home.universe.Save().Bytes());
    Assert::AreEqual(2, loaded.Outposts()[home.start.outpost].Parts());
    Assert::IsTrue(loaded.ShipQueue(home.start.outpost)[1].parts == 1);

    GameLogic::Universe resumed = loaded;
    home.At(SimDuration::Hours(6));
    static_cast<void>(resumed.AdvanceTo(SimTime::Start() + SimDuration::Hours(6)));
    Assert::AreEqual(home.universe.StateHash(), resumed.StateHash());
    Assert::AreEqual(4, resumed.Outposts()[home.start.outpost].Parts());
  }
};

} // namespace GameLogicTests
