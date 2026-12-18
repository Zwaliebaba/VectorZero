#include "pch.h"

#include "Module.h"
#include "Pool.h"
#include "SimTime.h"

#include <cstdint>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
using CommonLogic::SimDuration;

namespace CommonLogicTests
{

// The rules of the outpost's modules (SA.1, ADR-029), against the provisional tables of
// Game/Outpost-Modules.md 3.1. When a value there is retuned, the line here that names it changes with it.
TEST_CLASS(ModuleTests)
{
public:
  // D95's curve: 8 minutes at step 1, four and a half days at step 8.
  TEST_METHOD(BuildTimesRunFromMinutesToDays)
  {
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Mine, 1) == SimDuration::Minutes(8));
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Mine, 2) == SimDuration::Minutes(21));
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Command, 1) == SimDuration::Hours(2) + SimDuration::Minutes(20));
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Command, 2) == SimDuration::Hours(15) + SimDuration::Minutes(50));
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Command, 5) == SimDuration::Days(4) + SimDuration::Hours(11));
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Mine, 8) == SimDuration::Days(4) + SimDuration::Hours(11));
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Habitat, 6) == SimDuration::Days(1) + SimDuration::Hours(17));
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Mine, 0) == SimDuration{});
    Assert::IsTrue(CommonLogic::BuildDuration(ModuleKind::Mine, 9) == SimDuration{});
  }

  // Costs as Game/Outpost-Modules.md 3.1 gives them, in tenths. Only Command, the Lab and the Shipyard cost
  // propellant.
  TEST_METHOD(CostsAreTheTablesInTenths)
  {
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Command, 1) == CommonLogic::ModuleCost{30, 0});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Command, 2) == CommonLogic::ModuleCost{60, 10});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Command, 5) == CommonLogic::ModuleCost{150, 20});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Mine, 5) == CommonLogic::ModuleCost{20, 0});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::IceWorks, 8) == CommonLogic::ModuleCost{80, 0});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Depot, 6) == CommonLogic::ModuleCost{60, 0});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Lab, 3) == CommonLogic::ModuleCost{40, 10});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Shipyard, 3) == CommonLogic::ModuleCost{60, 20});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Dock, 4) == CommonLogic::ModuleCost{30, 0});
    Assert::IsTrue(CommonLogic::BuildCost(ModuleKind::Dock, 6) == CommonLogic::ModuleCost{});
  }

  // D126: a canceled build gives back its whole cost while it waits, and half once under way,
  // rounded down to whole tenths of each good.
  TEST_METHOD(ACanceledBuildGivesBackAllOrHalf)
  {
    Assert::IsTrue(CommonLogic::CancelRefund(ModuleKind::Command, 2, false) == CommonLogic::ModuleCost{60, 10});
    Assert::IsTrue(CommonLogic::CancelRefund(ModuleKind::Command, 2, true) == CommonLogic::ModuleCost{30, 5});
    Assert::IsTrue(CommonLogic::CancelRefund(ModuleKind::Command, 5, true) == CommonLogic::ModuleCost{75, 10});
    Assert::IsTrue(CommonLogic::CancelRefund(ModuleKind::Lab, 3, true) == CommonLogic::ModuleCost{20, 5});
    Assert::IsTrue(CommonLogic::CancelRefund(ModuleKind::Dock, 6, false) == CommonLogic::ModuleCost{});
    Assert::AreEqual(std::int64_t{50}, CommonLogic::UNDER_WAY_REFUND_PERCENT);
  }

  // The ten kinds of D97 and their highest levels.
  TEST_METHOD(EachKindHasItsHighestLevel)
  {
    const std::int32_t highest[] = {5, 8, 8, 6, 6, 3, 3, 4, 5, 5};
    for (std::uint8_t kind = 0; kind < CommonLogic::MODULE_KIND_COUNT; ++kind)
    {
      Assert::AreEqual(highest[kind], CommonLogic::HighestLevel(static_cast<ModuleKind>(kind)));
    }
    Assert::AreEqual(std::string("Ice works"), std::string(CommonLogic::ModuleName(ModuleKind::IceWorks)));
    Assert::AreEqual(std::string("Shield"), std::string(CommonLogic::ModuleName(ModuleKind::Defenses)));
  }

  // D131: every kind stands on a build site but Defences, the base's walls.
  TEST_METHOD(OnlyDefensesTakeNoSite)
  {
    for (std::uint8_t index = 0; index < CommonLogic::MODULE_KIND_COUNT; ++index)
    {
      const auto kind = static_cast<ModuleKind>(index);
      Assert::AreEqual(kind != ModuleKind::Defenses, CommonLogic::TakesSite(kind));
    }
  }

  // D98: one staff at levels 1 and 2, two at 3 and 4, and so on; Command and Habitat need none.
  TEST_METHOD(StaffGrowsEveryTwoLevels)
  {
    const std::int32_t staff[] = {0, 1, 1, 2, 2, 3, 3, 4, 4};
    for (std::int32_t level = 0; level <= 8; ++level)
    {
      Assert::AreEqual(staff[level], CommonLogic::StaffFor(ModuleKind::Mine, level));
    }
    Assert::AreEqual(0, CommonLogic::StaffFor(ModuleKind::Command, 5));
    Assert::AreEqual(0, CommonLogic::StaffFor(ModuleKind::Habitat, 6));
    Assert::IsFalse(CommonLogic::IsStaffed(ModuleKind::Habitat));
    Assert::IsTrue(CommonLogic::IsStaffed(ModuleKind::Dock));
  }

  // Command's table: sites, staff, queue slots and crews at each level, and the three-above rule.
  TEST_METHOD(CommandGivesSitesStaffSlotsAndCrews)
  {
    const std::int32_t sites[] = {6, 7, 8, 9, 10};
    const std::int32_t staff[] = {6, 7, 8, 9, 10};
    const std::int32_t slots[] = {2, 3, 4, 4, 5};
    const std::int32_t crews[] = {1, 1, 2, 2, 2};
    for (std::int32_t level = 1; level <= 5; ++level)
    {
      Assert::AreEqual(sites[level - 1], CommonLogic::CommandSites(level));
      Assert::AreEqual(staff[level - 1], CommonLogic::CommandStaff(level));
      Assert::AreEqual(slots[level - 1], CommonLogic::CommandQueueSlots(level));
      Assert::AreEqual(crews[level - 1], CommonLogic::CommandCrews(level));
      Assert::AreEqual(level + 3, CommonLogic::HighestLevelBesideCommand(level));
    }
    Assert::AreEqual(0, CommonLogic::CommandSites(0));
    Assert::AreEqual(0, CommonLogic::CommandCrews(6));
  }

  // Command 1 allows every kind but the Dock, which needs Command 2; Defences 1 needs only Command 1
  // (D133).
  TEST_METHOD(OnlyTheDockNeedsCommandTwo)
  {
    for (std::uint8_t kind = 0; kind < CommonLogic::MODULE_KIND_COUNT; ++kind)
    {
      const auto module = static_cast<ModuleKind>(kind);
      Assert::AreEqual(module == ModuleKind::Dock ? 2 : 1, CommonLogic::CommandLevelFor(module));
    }
  }

  TEST_METHOD(MinesIceWorksHabitatsAndDepotsGiveTheirTables)
  {
    Assert::AreEqual(std::int64_t{60}, CommonLogic::MineMaterialsPerDayTenths(1));
    Assert::AreEqual(std::int64_t{110}, CommonLogic::MineMaterialsPerDayTenths(5)); // D214
    Assert::AreEqual(std::int64_t{140}, CommonLogic::MineMaterialsPerDayTenths(8));
    Assert::AreEqual(std::int64_t{20}, CommonLogic::IceWorksPropellantPerDayTenths(1));
    Assert::AreEqual(std::int64_t{70}, CommonLogic::IceWorksPropellantPerDayTenths(8));
    Assert::AreEqual(std::int64_t{0}, CommonLogic::MineMaterialsPerDayTenths(0));
    Assert::AreEqual(4, CommonLogic::HabitatStaff(1));
    Assert::AreEqual(34, CommonLogic::HabitatStaff(6));
    Assert::AreEqual(0, CommonLogic::HabitatStaff(0));

    using CommonLogic::Resource;
    using CommonLogic::StoreLimits;
    Assert::IsTrue(CommonLogic::CommandStore(Resource::Materials) == StoreLimits{1'500, 300});
    Assert::IsTrue(CommonLogic::CommandStore(Resource::Propellant) == StoreLimits{600, 150});
    Assert::IsTrue(CommonLogic::DepotStore(Resource::Materials, 1) == StoreLimits{800, 400});
    Assert::IsTrue(CommonLogic::DepotStore(Resource::Materials, 6) == StoreLimits{3'800, 1'900});
    Assert::IsTrue(CommonLogic::DepotStore(Resource::Propellant, 3) == StoreLimits{850, 400});
    Assert::IsTrue(CommonLogic::DepotStore(Resource::Propellant, 0) == StoreLimits{});
  }
};

} // namespace CommonLogicTests
