#include "pch.h"

#include "Module.h"
#include "Outpost.h"
#include "Pool.h"
#include "Research.h"
#include "ResearchTree.h"
#include "ResponseBudget.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "StartingOutpost.h"
#include "Tending.h"
#include "Tuning.h"
#include "Universe.h"
#include "World.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <functional>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BuildRefusal;
using CommonLogic::ModuleKind;
using CommonLogic::ResearchCancelRefusal;
using CommonLogic::ResearchItem;
using CommonLogic::ResearchRefusal;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261207;
constexpr std::uint64_t STREAM = 1;
constexpr CommonLogic::EmpireId EMPIRE{0};

// Where a universe's save keeps its format (ADR-006), and the size of the count of research at its
// end (ADR-031).
constexpr std::size_t FORMAT_OFFSET = 4;
constexpr std::size_t RESEARCH_COUNT_BYTES = 8;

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

/// A universe with an outpost and its research, on an Arden body: SA.4 places it on Cradle.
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
  std::expected<std::int32_t, BuildRefusal> Build(ModuleKind _kind)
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
    return universe.OrderBuild(start.outpost, _kind, site);
  }
  std::expected<void, ResearchRefusal> Research(ResearchItem _item)
  {
    return universe.OrderResearch(EMPIRE, _item);
  }
  [[nodiscard]] bool Researched(ResearchItem _item) const
  {
    return universe.IsUnlocked(EMPIRE, _item);
  }
  [[nodiscard]] std::span<const GameLogic::QueuedResearch> Queue() const
  {
    const GameLogic::Research* const research = universe.ResearchOf(EMPIRE);
    return research != nullptr ? research->Queue() : std::span<const GameLogic::QueuedResearch>{};
  }
  void At(SimDuration _since)
  {
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + _since));
  }
};

[[nodiscard]] Game MakeStart()
{
  Game game;
  const std::optional<GameLogic::StartingOutpost> start = GameLogic::AddStartingOutpost(game.universe, EMPIRE, Halla(game.universe));
  if (!start.has_value())
  {
    throw std::logic_error("The starting outpost was refused.");
  }
  game.start = *start;
  return game;
}

/// A home outpost with its modules at _levels, its stores holding _materials and _propellant units.
[[nodiscard]] Game MakeOutpost(const GameLogic::ModuleLevels& _levels, std::int64_t _materials, std::int64_t _propellant)
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  const CommonLogic::BodyId body = Halla(universe);
  game.start.region = universe.AddRegion(EMPIRE, body);
  game.start.materials = universe.AddPool(_materials * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  game.start.propellant = universe.AddPool(_propellant * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned =
    universe.AssignPool(game.start.region, game.start.materials) && universe.AssignPool(game.start.region, game.start.propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    universe.AddSettlement(EMPIRE, body, game.start.region, CommonLogic::SettlementKind::Home, {});
  if (!assigned || !settlement.has_value())
  {
    throw std::logic_error("The outpost's settlement was refused.");
  }
  game.start.settlement = *settlement;
  const std::optional<std::uint32_t> added = universe.AddOutpost({*settlement, 0, 5, _levels});
  if (!added.has_value())
  {
    throw std::logic_error("The outpost was refused.");
  }
  game.start.outpost = *added;
  return game;
}

/// A home outpost at Command _command with a Lab at _lab, beside D94's Mine and Ice works, its stores
/// holding _materials and _propellant units.
[[nodiscard]] Game MakeLab(std::int32_t _command, std::int32_t _lab, std::int64_t _materials = 150, std::int64_t _propellant = 60)
{
  return MakeOutpost({_command, 1, 1, 0, 0, _lab, 0, 0, 0, 0}, _materials, _propellant);
}

[[nodiscard]] bool Refused(const std::expected<void, ResearchRefusal>& _result, ResearchRefusal _why)
{
  return !_result.has_value() && _result.error() == _why;
}

[[nodiscard]] bool Refused(const std::expected<std::int32_t, BuildRefusal>& _result, BuildRefusal _why)
{
  return !_result.has_value() && _result.error() == _why;
}

[[nodiscard]] bool Refused(const std::expected<CommonLogic::ModuleCost, ResearchCancelRefusal>& _result, ResearchCancelRefusal _why)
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

[[nodiscard]] constexpr ResearchItem ItemAt(std::size_t _index) noexcept
{
  return static_cast<ResearchItem>(_index);
}

/// The first days of research from D94's start, each order given at its time: what the catch-up
/// test plays. A Lab at once, then items, a cancel and Lab 2 as they come.
struct TimedAction
{
  SimDuration at;
  std::function<bool(Game&)> act;
};

const std::vector<TimedAction>& FirstDaysOfResearch()
{
  static const std::vector<TimedAction> ACTIONS = {
    {SimDuration::Minutes(0), [](Game& _game) { return _game.Build(ModuleKind::Lab).has_value(); }},
    {SimDuration::Minutes(10), [](Game& _game) { return _game.Research(ResearchItem::SettlerShip).has_value(); }},
    {SimDuration::Minutes(10), [](Game& _game) { return _game.Research(ResearchItem::DeepArray).has_value(); }},
    {SimDuration::Minutes(10), [](Game& _game) { return _game.Build(ModuleKind::Lab).has_value(); }},
    {SimDuration::Hours(13), [](Game& _game) { return _game.Research(ResearchItem::GuardShip).has_value(); }},
    {SimDuration::Hours(14), [](Game& _game) { return _game.universe.CancelResearch(EMPIRE, ResearchItem::GuardShip).has_value(); }},
    {SimDuration::Hours(14), [](Game& _game) { return _game.Research(ResearchItem::Freighter).has_value(); }},
    {SimDuration::Days(1) + SimDuration::Hours(2), [](Game& _game) { return _game.Research(ResearchItem::GuardShip).has_value(); }},
  };
  return ACTIONS;
}

/// Plays the first days of research to _until, saving and loading the universe at each of _reloads
/// on the way: a game closed then, and opened again only at the next order or at _until.
[[nodiscard]] Game PlayFirstDaysOfResearch(SimDuration _until, const std::vector<SimDuration>& _reloads)
{
  Game game = MakeStart();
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
  for (const TimedAction& action : FirstDaysOfResearch())
  {
    runTo(action.at);
    if (!action.act(game))
    {
      throw std::logic_error("An order of the first days of research was refused.");
    }
  }
  runTo(_until);
  return game;
}

/// The rushed order of Tools/OverhaulTuning/Model.py's ORDERS: straight for the governor's charter.
constexpr std::array<ResearchItem, 13> RUSHED = {
  ResearchItem::SettlerShip,         ResearchItem::Freighter,      ResearchItem::GovernorsCharter, ResearchItem::GuardShip,
  ResearchItem::DeepArray,           ResearchItem::LowThrustDrive, ResearchItem::DugInDefenses,    ResearchItem::PicketBuoy,
  ResearchItem::HardBurnDrive,       ResearchItem::SurveyDrone,    ResearchItem::RunningDark,      ResearchItem::ConvoyEscort,
  ResearchItem::ReliefStandingOrder,
};

} // namespace

// Research (SA.2, ADR-031): the Lab, its queue and the tree of D108, against the provisional
// tables of Game/Outpost-Modules.md 3.1.
TEST_CLASS(ResearchTests)
{
public:
  // D106: there is no research until a Lab stands, and a Lab stands only at home (D89).
  TEST_METHOD(ThereIsNoResearchUntilALabStands)
  {
    Game game = MakeStart();
    const std::int64_t materials = game.Materials();
    Assert::IsTrue(Refused(game.Research(ResearchItem::SettlerShip), ResearchRefusal::NoLab));
    Assert::AreEqual(0, game.universe.LabLevelOf(EMPIRE));
    Assert::IsTrue(game.universe.ResearchOf(EMPIRE) == nullptr);

    Assert::IsTrue(game.Build(ModuleKind::Lab).has_value());
    Assert::IsTrue(Refused(game.Research(ResearchItem::SettlerShip), ResearchRefusal::NoLab));
    game.At(CommonLogic::BuildDuration(ModuleKind::Lab, 1));
    Assert::AreEqual(1, game.universe.LabLevelOf(EMPIRE));
    Assert::AreEqual(materials - CommonLogic::BuildCost(ModuleKind::Lab, 1).materialsTenths, game.Materials());
    Assert::IsTrue(game.Research(ResearchItem::SettlerShip).has_value());

    // An empire with no home has no Lab; and a Lab is refused away from home.
    Assert::IsTrue(Refused(game.universe.OrderResearch(CommonLogic::EmpireId{1}, ResearchItem::SettlerShip), ResearchRefusal::NoLab));
    GameLogic::Universe& universe = game.universe;
    const std::optional<CommonLogic::BodyId> brask = universe.System().FindBody("Brask");
    Assert::IsTrue(brask.has_value());
    const std::optional<GameLogic::SettlementId> veil =
      universe.AddSettlement(EMPIRE, brask.value_or(CommonLogic::BodyId{}), game.start.region, CommonLogic::SettlementKind::Outpost, {});
    Assert::IsTrue(veil.has_value());
    const std::optional<std::uint32_t> away =
      universe.AddOutpost({veil.value_or(GameLogic::SettlementId{}), 2, 4, GameLogic::ModuleLevels{1, 0, 0, 0, 0, 0, 0, 0, 0, 0}});
    Assert::IsTrue(away.has_value());
    Assert::IsTrue(universe.BuildRefusalAt(away.value_or(0), ModuleKind::Lab) == BuildRefusal::NotAtHome);
    Assert::IsTrue(universe.BuildRefusalAt(away.value_or(0), ModuleKind::Lab, 1) == BuildRefusal::NotAtHome);
    Assert::IsFalse(universe.BuildRefusalAt(away.value_or(0), ModuleKind::Mine, 1).has_value());
    Assert::IsTrue(universe.HomeOutpostOf(EMPIRE) == game.start.outpost);
  }

  // D108, 3.1: Lab 1 opens tier 1, Lab 2 tier 2, and Lab 3 tiers 3 and 4; and an item comes after
  // the one before it in its branch, which is researched or queued first.
  TEST_METHOD(TheLabsLevelsOpenTheLaterTiers)
  {
    Game one = MakeLab(1, 1);
    Assert::IsTrue(Refused(one.Research(ResearchItem::Freighter), ResearchRefusal::EarlierNeeded));
    Assert::IsTrue(one.Research(ResearchItem::SettlerShip).has_value());
    Assert::IsTrue(Refused(one.Research(ResearchItem::Freighter), ResearchRefusal::LabTooLow));
    Assert::IsTrue(Refused(one.Research(ResearchItem::GovernorsCharter), ResearchRefusal::EarlierNeeded));

    Game two = MakeLab(1, 2);
    Assert::IsTrue(two.Research(ResearchItem::SettlerShip).has_value());
    Assert::IsTrue(two.Research(ResearchItem::Freighter).has_value());
    two.At(SimDuration::Hours(36));
    Assert::IsTrue(two.Researched(ResearchItem::Freighter));
    Assert::IsTrue(Refused(two.Research(ResearchItem::GovernorsCharter), ResearchRefusal::LabTooLow));

    // Lab 3 opens tier 3 and tier 4; tier 4 still comes after tier 3.
    Game three = MakeLab(1, 3, 150, 60);
    for (const ResearchItem item : {ResearchItem::GuardShip, ResearchItem::DugInDefenses})
    {
      Assert::IsTrue(three.Research(item).has_value());
    }
    Assert::IsTrue(Refused(three.Research(ResearchItem::ReliefStandingOrder), ResearchRefusal::EarlierNeeded));
    three.At(SimDuration::Hours(36));
    Assert::IsTrue(three.Research(ResearchItem::ConvoyEscort).has_value());
    Assert::IsTrue(three.Research(ResearchItem::ReliefStandingOrder).has_value());
  }

  // D88: an item unlocks what it names and nothing else, and once the tree is done research has
  // ended (D109). The whole tree is played, item by item, and after each the empire's unlocks are
  // what they were plus that item: no other item, and only the module levels it gates.
  TEST_METHOD(AnItemUnlocksWhatItNamesAndNothingElse)
  {
    Game game = MakeLab(3, 3);
    const auto unlockedLevels = [&]
    {
      std::vector<bool> levels;
      for (std::size_t kind = 0; kind < CommonLogic::MODULE_KIND_COUNT; ++kind)
      {
        for (std::int32_t level = 1; level <= CommonLogic::HighestLevel(static_cast<ModuleKind>(kind)); ++level)
        {
          levels.push_back(game.universe.IsModuleLevelUnlocked(EMPIRE, static_cast<ModuleKind>(kind), level));
        }
      }
      return levels;
    };
    const auto gatedBy = [](ResearchItem _item)
    {
      std::vector<bool> levels;
      for (std::size_t kind = 0; kind < CommonLogic::MODULE_KIND_COUNT; ++kind)
      {
        for (std::int32_t level = 1; level <= CommonLogic::HighestLevel(static_cast<ModuleKind>(kind)); ++level)
        {
          levels.push_back(CommonLogic::ResearchNeededFor(static_cast<ModuleKind>(kind), level) == _item);
        }
      }
      return levels;
    };

    SimDuration at{};
    for (const ResearchItem item : RUSHED)
    {
      std::array<bool, CommonLogic::RESEARCH_ITEM_COUNT> before{};
      for (std::size_t index = 0; index < before.size(); ++index)
      {
        before[index] = game.Researched(ItemAt(index));
      }
      const std::vector<bool> levelsBefore = unlockedLevels();

      // The stores refill between items, the works kept on their runs: the tree's cost is more than they
      // hold at once.
      at += SimDuration::Days(10);
      TendTo(game.universe, game.start.outpost, SimTime::Start() + at);
      Assert::IsTrue(game.Research(item).has_value());
      at += CommonLogic::ResearchDuration(item);
      game.At(at);

      for (std::size_t index = 0; index < before.size(); ++index)
      {
        Assert::AreEqual(before[index] || ItemAt(index) == item, game.Researched(ItemAt(index)));
      }
      const std::vector<bool> levelsAfter = unlockedLevels();
      const std::vector<bool> gated = gatedBy(item);
      for (std::size_t index = 0; index < levelsAfter.size(); ++index)
      {
        Assert::AreEqual(levelsBefore[index] || gated[index], static_cast<bool>(levelsAfter[index]));
      }
    }

    Assert::IsTrue(game.universe.IsResearchDone(EMPIRE));
    Assert::AreEqual(std::int32_t{CommonLogic::RESEARCH_ITEM_COUNT}, game.universe.ResearchOf(EMPIRE)->ResearchedCount());
    Assert::IsTrue(Refused(game.Research(ResearchItem::SettlerShip), ResearchRefusal::TreeDone));
    Assert::IsTrue(Refused(game.Research(ResearchItem::ReliefStandingOrder), ResearchRefusal::TreeDone));
  }

  // 3.1: the Lab researches one item at a time and queues two, each started when the one before is
  // done; and each is paid when it is ordered, from the home stores.
  TEST_METHOD(TheLabResearchesOneAtATimeAndQueuesTwo)
  {
    Game game = MakeLab(1, 1);
    const std::int64_t materials = game.Materials();
    const std::int64_t propellant = game.Propellant();
    Assert::IsTrue(game.Research(ResearchItem::SettlerShip).has_value());
    Assert::IsTrue(game.Research(ResearchItem::GuardShip).has_value());
    Assert::IsTrue(Refused(game.Research(ResearchItem::DeepArray), ResearchRefusal::QueueFull));
    Assert::IsTrue(Refused(game.Research(ResearchItem::SettlerShip), ResearchRefusal::AlreadyQueued));
    Assert::AreEqual(materials - std::int64_t{2} * 30, game.Materials());
    Assert::AreEqual(propellant - std::int64_t{2} * 20, game.Propellant());

    Assert::AreEqual(std::size_t{2}, game.Queue().size());
    Assert::IsTrue(game.Queue()[0].done == SimTime::Start() + SimDuration::Hours(12));
    Assert::IsFalse(game.Queue()[1].done.has_value());

    game.At(SimDuration::Hours(12) - SimDuration::Milliseconds(1));
    Assert::IsFalse(game.Researched(ResearchItem::SettlerShip));
    game.At(SimDuration::Hours(12));
    Assert::IsTrue(game.Researched(ResearchItem::SettlerShip));
    Assert::IsTrue(Refused(game.Research(ResearchItem::SettlerShip), ResearchRefusal::Researched));
    Assert::AreEqual(std::size_t{1}, game.Queue().size());
    Assert::IsTrue(game.Queue()[0].done == SimTime::Start() + SimDuration::Hours(24));

    // Low-thrust drive waits behind the guard ship, and starts the moment it is done.
    Assert::IsTrue(game.Research(ResearchItem::LowThrustDrive).has_value());
    Assert::IsTrue(Refused(game.Research(ResearchItem::DeepArray), ResearchRefusal::QueueFull));
    game.At(SimDuration::Hours(24));
    Assert::IsTrue(game.Researched(ResearchItem::GuardShip));
    Assert::IsTrue(game.Queue()[0].item == ResearchItem::LowThrustDrive);
    Assert::IsTrue(game.Queue()[0].done == SimTime::Start() + SimDuration::Hours(36));
    Assert::IsTrue(game.Research(ResearchItem::DeepArray).has_value());
    Assert::IsTrue(game.Queue()[1].item == ResearchItem::DeepArray);
  }

  // Cost is paid at order from the home stores above their reserves (D45), and refused when short,
  // with nothing paid or queued.
  TEST_METHOD(ResearchIsRefusedWhenGoodsAreShort)
  {
    // The reserves are Command's 30 and 15: 32 materials and 16 propellant leave 2 and 1 above them.
    Game game = MakeLab(1, 1, 32, 16);
    const std::int64_t materials = game.Materials();
    Assert::IsTrue(Refused(game.Research(ResearchItem::SettlerShip), ResearchRefusal::GoodsShort));
    Assert::AreEqual(materials, game.Materials());
    Assert::IsTrue(game.Queue().empty());
    Assert::IsTrue(game.universe.ResearchRefusalFor(EMPIRE, ResearchItem::SettlerShip) == ResearchRefusal::GoodsShort);

    Game enough = MakeLab(1, 1, 33, 17);
    Assert::IsFalse(enough.universe.ResearchRefusalFor(EMPIRE, ResearchItem::SettlerShip).has_value());
    Assert::IsTrue(enough.Research(ResearchItem::SettlerShip).has_value());
  }

  // D126, as research takes it: cancelled while it waits, an item gives back its whole cost; while
  // under way, half, and the next item starts at once. An item a later one waits on is not
  // cancelled.
  TEST_METHOD(ACanceledItemIsRefundedWholeWhileWaitingAndHalfUnderWay)
  {
    Game game = MakeLab(1, 1);
    const std::int64_t materials = game.Materials();
    const std::int64_t propellant = game.Propellant();
    Assert::IsTrue(game.Research(ResearchItem::SettlerShip).has_value());
    Assert::IsTrue(game.Research(ResearchItem::GuardShip).has_value());
    const std::size_t pending = game.universe.PendingEventCount();

    Assert::IsTrue(Refused(game.universe.CancelResearch(EMPIRE, ResearchItem::DeepArray), ResearchCancelRefusal::NotQueued));
    const std::expected<CommonLogic::ModuleCost, ResearchCancelRefusal> waiting =
      game.universe.CancelResearch(EMPIRE, ResearchItem::GuardShip);
    Assert::IsTrue(waiting.has_value() && *waiting == CommonLogic::ModuleCost{30, 20});
    Assert::AreEqual(materials - 30, game.Materials());
    Assert::AreEqual(propellant - 20, game.Propellant());
    Assert::AreEqual(pending, game.universe.PendingEventCount());

    // Under way for 3 hours, the settler ship is cancelled for half; the Deep array that waits
    // starts then, and the settler ship's completion is gone.
    Assert::IsTrue(game.Research(ResearchItem::DeepArray).has_value());
    game.At(SimDuration::Hours(3));
    const std::int64_t before = game.Materials();
    const std::expected<CommonLogic::ModuleCost, ResearchCancelRefusal> underWay =
      game.universe.CancelResearch(EMPIRE, ResearchItem::SettlerShip);
    Assert::IsTrue(underWay.has_value() && *underWay == CommonLogic::ModuleCost{15, 10});
    Assert::AreEqual(before + 15, game.Materials());
    Assert::AreEqual(std::size_t{1}, game.Queue().size());
    Assert::IsTrue(game.Queue()[0].item == ResearchItem::DeepArray);
    Assert::IsTrue(game.Queue()[0].done == SimTime::Start() + SimDuration::Hours(15));
    const GameLogic::Universe loaded = SaveAndLoad(game.universe);
    Assert::AreEqual(game.universe.StateHash(), loaded.StateHash());
    game.At(SimDuration::Hours(15));
    Assert::IsFalse(game.Researched(ResearchItem::SettlerShip));
    Assert::IsTrue(game.Researched(ResearchItem::DeepArray));

    // Low-thrust then Hard-burn: the first is needed by the second while both are queued.
    Game branch = MakeLab(1, 2);
    Assert::IsTrue(branch.Research(ResearchItem::LowThrustDrive).has_value());
    Assert::IsTrue(branch.Research(ResearchItem::HardBurnDrive).has_value());
    Assert::IsTrue(Refused(branch.universe.CancelResearch(EMPIRE, ResearchItem::LowThrustDrive), ResearchCancelRefusal::NeededByQueued));
    Assert::IsTrue(branch.universe.CancelResearch(EMPIRE, ResearchItem::HardBurnDrive).has_value());
    Assert::IsTrue(branch.universe.CancelResearch(EMPIRE, ResearchItem::LowThrustDrive).has_value());
    Assert::IsTrue(branch.Queue().empty());
  }

  // SA.1 left these as notes, and SA.2 enforces them: Defences wait for Dug-in defences, Array 3 for
  // Deep array, and Shipyard 3 for Freighter (3.1).
  TEST_METHOD(AGatedModuleIsRefusedUntilResearched)
  {
    // Command 3 and Habitat 1, with the Shipyard and the Array at 2 and Defences at 1 beside a Lab 3:
    // sites and staff for every build the test makes.
    Game game = MakeOutpost({3, 1, 1, 0, 1, 3, 2, 2, 1, 0}, 150, 60);

    // Refused for research, ahead of the queue, the sites and the staff.
    Assert::IsTrue(Refused(game.Build(ModuleKind::Defenses), BuildRefusal::NotResearched));
    Assert::IsTrue(Refused(game.Build(ModuleKind::Array), BuildRefusal::NotResearched));
    Assert::IsTrue(Refused(game.Build(ModuleKind::Shipyard), BuildRefusal::NotResearched));
    Assert::IsTrue(game.universe.BuildRefusalAt(game.start.outpost, ModuleKind::Defenses) == BuildRefusal::NotResearched);
    // At D94's start, Command 1 opens Defences 1, which needs no research (D133), and the Dock waits
    // on Command's own gate.
    Game early = MakeStart();
    Assert::IsTrue(Refused(early.Build(ModuleKind::Dock), BuildRefusal::NotAllowedYet));
    Assert::IsTrue(early.Build(ModuleKind::Defenses).has_value());

    // Each opens with its item, and only its own.
    Assert::IsTrue(game.Research(ResearchItem::DeepArray).has_value());
    Assert::IsTrue(game.Research(ResearchItem::GuardShip).has_value());
    game.At(SimDuration::Hours(12));
    Assert::IsTrue(game.Build(ModuleKind::Array).has_value());
    Assert::IsTrue(Refused(game.Build(ModuleKind::Defenses), BuildRefusal::NotResearched));
    Assert::IsTrue(Refused(game.Build(ModuleKind::Shipyard), BuildRefusal::NotResearched));
    Assert::IsTrue(game.Research(ResearchItem::DugInDefenses).has_value());
    game.At(SimDuration::Hours(48));
    Assert::IsTrue(game.Researched(ResearchItem::DugInDefenses));
    Assert::IsTrue(game.Build(ModuleKind::Defenses).has_value());
    Assert::IsTrue(game.Outpost().QueuedLevel(ModuleKind::Defenses) == CommonLogic::DEFENSES_LEVEL_NEEDING_DUG_IN_DEFENSES);
    Assert::IsTrue(Refused(game.Build(ModuleKind::Shipyard), BuildRefusal::NotResearched));
    Assert::IsTrue(game.Research(ResearchItem::SettlerShip).has_value());
    Assert::IsTrue(game.Research(ResearchItem::Freighter).has_value());
    game.At(SimDuration::Hours(48 + 36));
    Assert::IsTrue(game.Researched(ResearchItem::Freighter));
    Assert::IsTrue(game.Build(ModuleKind::Shipyard).has_value());
  }

  TEST_METHOD(DefensesOneIsNeverRefusedForResearch)
  {
    // D133: Defences 1 needs no research, at any base, with or without a Lab.
    Game start = MakeStart();
    Assert::IsTrue(start.universe.IsModuleLevelUnlocked(EMPIRE, ModuleKind::Defenses, 1));
    Assert::IsFalse(
      start.universe.IsModuleLevelUnlocked(EMPIRE, ModuleKind::Defenses, CommonLogic::DEFENSES_LEVEL_NEEDING_DUG_IN_DEFENSES));
    Assert::IsFalse(start.universe.BuildRefusalAt(start.start.outpost, ModuleKind::Defenses) == BuildRefusal::NotResearched);

    // At Command 2 with no Lab and nothing researched, Defences 1 builds; Defences 2 then waits.
    Game game = MakeOutpost({2, 1, 1, 0, 0, 0, 0, 0, 0, 0}, 150, 60);
    Assert::IsTrue(game.universe.ResearchOf(EMPIRE) == nullptr || game.universe.ResearchOf(EMPIRE)->ResearchedCount() == 0);
    Assert::IsTrue(game.Build(ModuleKind::Defenses).has_value());
    Assert::IsTrue(Refused(game.Build(ModuleKind::Defenses), BuildRefusal::NotResearched));
  }

  TEST_METHOD(TheQueueCatchesUpAcrossASave)
  {
    const SimDuration until = SimDuration::Days(2) + SimDuration::Hours(6);
    const Game straight = PlayFirstDaysOfResearch(until, {});
    const Game reloaded = PlayFirstDaysOfResearch(
      until, {SimDuration::Minutes(5), SimDuration::Hours(6), SimDuration::Hours(12), SimDuration::Hours(13) + SimDuration::Minutes(30),
              SimDuration::Days(1), SimDuration::Days(2) + SimDuration::Hours(1), SimDuration::Days(2) + SimDuration::Hours(5)});
    Assert::AreEqual(straight.universe.StateHash(), reloaded.universe.StateHash());

    // While closed: the settler ship and Deep array, then the Freighter on Lab 2, each by its own
    // event; the guard ship, cancelled and queued again, is under way.
    for (const ResearchItem item : {ResearchItem::SettlerShip, ResearchItem::DeepArray, ResearchItem::Freighter})
    {
      Assert::IsTrue(reloaded.Researched(item));
    }
    Assert::IsFalse(reloaded.Researched(ResearchItem::GuardShip));
    Assert::AreEqual(std::size_t{1}, reloaded.Queue().size());
    Assert::IsTrue(reloaded.Queue()[0].item == ResearchItem::GuardShip);
    Assert::AreEqual(2, reloaded.Outpost().Level(ModuleKind::Lab));
  }

  // Universe format 12, as SA.2 extends it (ADR-006, ADR-031): the research and its queue round-trip;
  // the loader refuses an item that is not one, and a queue that no longer matches its event.
  TEST_METHOD(TheResearchSurvivesASave)
  {
    Game game = MakeLab(1, 1);
    Assert::IsTrue(game.Research(ResearchItem::SettlerShip).has_value());
    game.At(SimDuration::Hours(12));
    Assert::IsTrue(game.Research(ResearchItem::GuardShip).has_value());
    Assert::IsTrue(game.Research(ResearchItem::DeepArray).has_value());
    game.At(SimDuration::Hours(13));

    const NeuronCore::SaveArchive written = game.universe.Save();
    const auto& bytes = written.Bytes();
    Assert::IsTrue(bytes[FORMAT_OFFSET] == std::byte{15});
    const GameLogic::Universe loaded = SaveAndLoad(game.universe);
    Assert::IsTrue(loaded.Save().Bytes() == bytes);
    Assert::IsTrue(*loaded.ResearchOf(EMPIRE) == *game.universe.ResearchOf(EMPIRE));

    GameLogic::Universe original = game.universe;
    GameLogic::Universe resumed = loaded;
    static_cast<void>(original.AdvanceTo(SimTime::Start() + SimDuration::Days(2)));
    static_cast<void>(resumed.AdvanceTo(SimTime::Start() + SimDuration::Days(2)));
    Assert::AreEqual(original.StateHash(), resumed.StateHash());
    Assert::IsTrue(resumed.IsUnlocked(EMPIRE, ResearchItem::GuardShip));
    Assert::IsTrue(resumed.IsUnlocked(EMPIRE, ResearchItem::DeepArray));

    // The research comes before the places' research readings, which end the save: the empire, a
    // flag for each item, the queue's count, then the guard ship under way (item, presence, done) and
    // Deep array waiting (item, presence).
    const std::size_t readings = ResearchReadingsBytes(game.universe);
    constexpr std::size_t WAITING_BYTES = 1 + 1;
    constexpr std::size_t UNDER_WAY_BYTES = 1 + 1 + 8;
    std::vector<std::byte> notAnItem = bytes;
    notAnItem[notAnItem.size() - readings - WAITING_BYTES] = std::byte{CommonLogic::RESEARCH_ITEM_COUNT};
    Assert::IsFalse(Loads(notAnItem));

    std::vector<std::byte> moved = bytes;
    const std::size_t done = moved.size() - readings - WAITING_BYTES - 8;
    moved[done] = static_cast<std::byte>(static_cast<std::uint8_t>(moved[done]) + 1);
    Assert::IsFalse(Loads(moved));

    // The guard ship marked researched while it is still queued.
    std::vector<std::byte> twice = bytes;
    const std::size_t flags =
      twice.size() - readings - WAITING_BYTES - UNDER_WAY_BYTES - RESEARCH_COUNT_BYTES - CommonLogic::RESEARCH_ITEM_COUNT;
    twice[flags + static_cast<std::size_t>(ResearchItem::GuardShip)] = std::byte{1};
    Assert::IsFalse(Loads(twice));

    // Cut short before the readings, the save is cut inside the research, and refused. Cut at the
    // readings themselves, it is a save from before research orders, which loads (ADR-031).
    std::vector<std::byte> truncated = bytes;
    truncated.resize(truncated.size() - readings - 1);
    Assert::IsFalse(Loads(truncated));
    std::vector<std::byte> before = bytes;
    before.resize(before.size() - readings);
    Assert::IsTrue(Loads(before));
  }

  // D96 and 3.1: rushed, the charter is ready by the end of CHARTER_RUSHED_BY_DAY. A headless run mirrors Model.py's rushed
  // order on its busy pattern: the first session at 19:00 on day 1, then visits at 08:00 and 20:00.
  // At each, the player orders the Lab level the next item of its order needs, and queues the first
  // items of the order it may, as Model.py's NextResearch picks them. Only the Lab is built here,
  // so this is research's own pace; the model, which builds the whole base and takes survey finds,
  // has the charter between 19:16 on day 6 and 07:01 on day 7.
  TEST_METHOD(TheCharterRushedIsReadyByDaySeven)
  {
    Game game;
    static_cast<void>(game.universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(19)));
    const std::optional<GameLogic::StartingOutpost> start = GameLogic::AddStartingOutpost(game.universe, EMPIRE, Halla(game.universe));
    Assert::IsTrue(start.has_value());
    game.start = start.value_or(GameLogic::StartingOutpost{});

    const auto nextResearch = [&]() -> std::optional<ResearchItem>
    {
      const GameLogic::Research* const research = game.universe.ResearchOf(EMPIRE);
      const auto taken = [&](ResearchItem _item)
      { return research != nullptr && (research->IsResearched(_item) || research->IsQueued(_item)); };
      for (const ResearchItem item : RUSHED)
      {
        const std::optional<ResearchItem> earlier = CommonLogic::EarlierItem(item);
        if (taken(item) || (earlier.has_value() && !taken(*earlier)) || game.universe.LabLevelOf(EMPIRE) < CommonLogic::LabLevelFor(item))
        {
          continue;
        }
        return item;
      }
      return std::nullopt;
    };
    const auto wantedLab = [&]
    {
      const GameLogic::Research* const research = game.universe.ResearchOf(EMPIRE);
      for (const ResearchItem item : RUSHED)
      {
        if (research == nullptr || (!research->IsResearched(item) && !research->IsQueued(item)))
        {
          return CommonLogic::LabLevelFor(item);
        }
      }
      return 0;
    };
    const auto visit = [&]
    {
      if (game.Outpost().QueuedLevel(ModuleKind::Lab) < wantedLab())
      {
        Assert::IsTrue(game.Build(ModuleKind::Lab).has_value());
      }
      while (const std::optional<ResearchItem> item = nextResearch())
      {
        if (!game.Research(*item).has_value())
        {
          break;
        }
      }
    };

    std::vector<SimDuration> visits;
    for (std::int64_t minute = 0; minute <= 45; ++minute)
    {
      visits.push_back(SimDuration::Hours(19) + SimDuration::Minutes(minute));
    }
    for (std::int64_t day = 1; day < 8; ++day)
    {
      visits.push_back(SimDuration::Days(day) + SimDuration::Hours(8));
      visits.push_back(SimDuration::Days(day) + SimDuration::Hours(20));
    }
    // The charter's time is its completion's: the one the Lab fixes when it starts it.
    std::optional<SimTime> charter;
    for (const SimDuration at : visits)
    {
      game.At(at);
      visit();
      if (!game.Queue().empty() && game.Queue()[0].item == ResearchItem::GovernorsCharter)
      {
        charter = game.Queue()[0].done;
      }
    }
    Assert::IsTrue(charter.has_value());
    Assert::IsTrue(game.Researched(ResearchItem::GovernorsCharter));
    const SimTime ready = charter.value_or(SimTime{});
    Logger::WriteMessage(
      std::format("The charter, rushed: ready {} ms after the start of day 1.", (ready - SimTime::Start()).InMilliseconds()).c_str());

    // By the end of the day Tuning.h names (D96, under review by D132). Measured with 3.1's tables:
    // queued at 20:00 on day 3, behind Deep array, it starts at 07:08 on day 4 and is ready at 07:08
    // on day 7; the time is logged above, and not pinned.
    Assert::IsTrue(ready <= SimTime::Start() + SimDuration::Days(CommonLogic::CHARTER_RUSHED_BY_DAY));
  }
};

} // namespace GameLogicTests
