#include "pch.h"

#include "Module.h"
#include "ResearchTree.h"
#include "SimTime.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleKind;
using CommonLogic::ResearchBranch;
using CommonLogic::ResearchItem;
using CommonLogic::SimDuration;

namespace CommonLogicTests
{

namespace
{

[[nodiscard]] constexpr ResearchItem ItemAt(std::uint8_t _index) noexcept
{
  return static_cast<ResearchItem>(_index);
}

} // namespace

// The research tree (SA.2, ADR-031), against the provisional tables of Game/Outpost-Modules.md 3.1. When a value
// there is retuned, the line here that names it changes with it.
TEST_CLASS(ResearchTreeTests)
{
public:
  // D108: four branches, thirteen items, each after the one before it in its branch.
  TEST_METHOD(FourBranchesOfThirteenItems)
  {
    std::array<std::int32_t, CommonLogic::RESEARCH_BRANCH_COUNT> items{};
    for (std::uint8_t index = 0; index < CommonLogic::RESEARCH_ITEM_COUNT; ++index)
    {
      const ResearchItem item = ItemAt(index);
      const std::size_t branch = static_cast<std::size_t>(CommonLogic::BranchOf(item));
      ++items[branch];
      Assert::AreEqual(items[branch], CommonLogic::TierOf(item));
      const std::optional<ResearchItem> earlier = CommonLogic::EarlierItem(item);
      Assert::AreEqual(CommonLogic::TierOf(item) > 1, earlier.has_value());
      if (earlier.has_value())
      {
        Assert::IsTrue(CommonLogic::BranchOf(*earlier) == CommonLogic::BranchOf(item));
        Assert::AreEqual(CommonLogic::TierOf(item) - 1, CommonLogic::TierOf(*earlier));
      }
    }
    Assert::IsTrue(items == std::array<std::int32_t, 4>{3, 3, 3, 4});

    Assert::IsTrue(CommonLogic::BranchOf(ResearchItem::GovernorsCharter) == ResearchBranch::Reach);
    Assert::AreEqual(3, CommonLogic::TierOf(ResearchItem::GovernorsCharter));
    Assert::IsTrue(CommonLogic::EarlierItem(ResearchItem::GovernorsCharter) == ResearchItem::Freighter);
    Assert::IsTrue(CommonLogic::EarlierItem(ResearchItem::DugInDefenses) == ResearchItem::GuardShip);
    Assert::IsTrue(CommonLogic::EarlierItem(ResearchItem::ReliefStandingOrder) == ResearchItem::ConvoyEscort);
    Assert::IsFalse(CommonLogic::EarlierItem(ResearchItem::DeepArray).has_value());
    Assert::AreEqual(std::string("Hardened shield"), std::string(CommonLogic::ResearchName(ResearchItem::DugInDefenses)));
    Assert::AreEqual(std::string("Governor's charter"), std::string(CommonLogic::ResearchName(ResearchItem::GovernorsCharter)));
  }

  // 3.1: Lab 1 opens tier 1, Lab 2 tier 2, and Lab 3 tiers 3 and 4.
  TEST_METHOD(TheLabsLevelsOpenTheTiers)
  {
    Assert::AreEqual(1, CommonLogic::LabLevelFor(ResearchItem::SettlerShip));
    Assert::AreEqual(1, CommonLogic::LabLevelFor(ResearchItem::GuardShip));
    Assert::AreEqual(2, CommonLogic::LabLevelFor(ResearchItem::Freighter));
    Assert::AreEqual(2, CommonLogic::LabLevelFor(ResearchItem::DugInDefenses));
    Assert::AreEqual(3, CommonLogic::LabLevelFor(ResearchItem::GovernorsCharter));
    Assert::AreEqual(3, CommonLogic::LabLevelFor(ResearchItem::RunningDark));
    Assert::AreEqual(3, CommonLogic::LabLevelFor(ResearchItem::ReliefStandingOrder));
    Assert::AreEqual(CommonLogic::HighestLevel(ModuleKind::Lab), CommonLogic::LabLevelFor(ResearchItem::ReliefStandingOrder));
  }

  // 3.1: tier 1 3/2 in 12 hours, tier 2 6/3 in a day, tiers 3 and 4 10/5 in 60 hours, and the
  // charter 16/8 in 72 hours. Costs in tenths.
  TEST_METHOD(CostsAndTimesAreTheTablesOfTheTiers)
  {
    Assert::IsTrue(CommonLogic::ResearchCost(ResearchItem::SettlerShip) == CommonLogic::ModuleCost{30, 20});
    Assert::IsTrue(CommonLogic::ResearchDuration(ResearchItem::SettlerShip) == SimDuration::Hours(12));
    Assert::IsTrue(CommonLogic::ResearchCost(ResearchItem::HardBurnDrive) == CommonLogic::ModuleCost{60, 30});
    Assert::IsTrue(CommonLogic::ResearchDuration(ResearchItem::HardBurnDrive) == SimDuration::Days(1));
    Assert::IsTrue(CommonLogic::ResearchCost(ResearchItem::SurveyDrone) == CommonLogic::ModuleCost{100, 50});
    Assert::IsTrue(CommonLogic::ResearchDuration(ResearchItem::SurveyDrone) == SimDuration::Hours(60));
    Assert::IsTrue(CommonLogic::ResearchCost(ResearchItem::ReliefStandingOrder) == CommonLogic::ModuleCost{100, 50});
    Assert::IsTrue(CommonLogic::ResearchDuration(ResearchItem::ReliefStandingOrder) == SimDuration::Hours(60));
    Assert::IsTrue(CommonLogic::ResearchCost(ResearchItem::GovernorsCharter) == CommonLogic::ModuleCost{160, 80});
    Assert::IsTrue(CommonLogic::ResearchDuration(ResearchItem::GovernorsCharter) == SimDuration::Hours(72));

    // Rushing the charter takes 12 + 24 + 72 hours of Lab time: 4.5 days (3.1, D96).
    const SimDuration rushed = CommonLogic::ResearchDuration(ResearchItem::SettlerShip) +
                               CommonLogic::ResearchDuration(ResearchItem::Freighter) +
                               CommonLogic::ResearchDuration(ResearchItem::GovernorsCharter);
    Assert::IsTrue(rushed == SimDuration::Days(4) + SimDuration::Hours(12));
  }

  // D126, as research takes it: all of the cost back while an item waits, half once it is under way.
  TEST_METHOD(ARefundIsWholeWhileWaitingAndHalfUnderWay)
  {
    Assert::IsTrue(CommonLogic::ResearchRefund(ResearchItem::SettlerShip, false) == CommonLogic::ModuleCost{30, 20});
    Assert::IsTrue(CommonLogic::ResearchRefund(ResearchItem::SettlerShip, true) == CommonLogic::ModuleCost{15, 10});
    Assert::IsTrue(CommonLogic::ResearchRefund(ResearchItem::GovernorsCharter, true) == CommonLogic::ModuleCost{80, 40});
  }

  // 3.1 and D133: Defences 2 and up need Dug-in defences, Array 3 and 4 Deep array, and Shipyard 3 Freighter. Nothing
  // else of any module waits on research.
  TEST_METHOD(ThreeItemsGateModuleLevels)
  {
    for (std::uint8_t index = 0; index < CommonLogic::MODULE_KIND_COUNT; ++index)
    {
      const auto kind = static_cast<ModuleKind>(index);
      for (std::int32_t level = 1; level <= CommonLogic::HighestLevel(kind); ++level)
      {
        std::optional<ResearchItem> expected;
        if (kind == ModuleKind::Defenses && level >= 2)
        {
          expected = ResearchItem::DugInDefenses;
        }
        else if (kind == ModuleKind::Array && level >= 3)
        {
          expected = ResearchItem::DeepArray;
        }
        else if (kind == ModuleKind::Shipyard && level >= 3)
        {
          expected = ResearchItem::Freighter;
        }
        Assert::IsTrue(CommonLogic::ResearchNeededFor(kind, level) == expected);
      }
      Assert::IsFalse(CommonLogic::ResearchNeededFor(kind, 0).has_value());
    }
  }
};

} // namespace CommonLogicTests
