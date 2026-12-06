#include "pch.h"

#include "Catalogue.h"
#include "FortnightCheck.h"
#include "Ids.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "Situation.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::Response;
using CommonLogic::SimDuration;
using CommonLogic::SituationKind;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint32_t VESPER_WORKS = 3;
constexpr std::uint32_t VESPER_CUT = 4;

/// The first eight hours of the generated fortnight of SEED, each occurrence read twelve hours after
/// it opened: the full check, cut to what CI can afford (Design/Playtests/Rules1-Checks.md).
[[nodiscard]] FortnightCheck ShortCheck(std::int32_t _delayScaleHundredths, bool _counterfactuals)
{
  FortnightCheck check;
  check.seed = SEED;
  check.delayScaleHundredths = _delayScaleHundredths;
  check.fortnight = SimDuration::Hours(8);
  check.horizon = SimDuration::Hours(12);
  check.counterfactuals = _counterfactuals;
  check.branchApplied = _counterfactuals;
  return check;
}

[[nodiscard]] const Occurrence& Find(const std::vector<Occurrence>& _occurrences, SituationKind _kind, std::uint32_t _subject)
{
  const auto found = std::ranges::find_if(_occurrences, [&](const Occurrence& _occurrence)
                                          { return _occurrence.about.kind == _kind && _occurrence.about.subject == _subject; });
  Assert::IsTrue(found != _occurrences.end(), L"The occurrence was not raised.");
  return *found;
}

} // namespace

// S4.11's first two checks on a few hours of one generated fortnight. The thousand fortnights are run
// outside CI, by a driver over FortnightCheck.h, and recorded in Rules1-Checks.md.
TEST_CLASS(FortnightCheckTests)
{
public:
  TEST_METHOD(EachResponseIsTriedFromWhereItsSituationOpened)
  {
    const std::vector<Occurrence> occurrences = RunFortnightCheck(ShortCheck(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, true));
    Assert::AreEqual(std::size_t{11}, occurrences.size());

    std::size_t applied = 0;
    std::size_t reproduced = 0;
    for (const Occurrence& occurrence : occurrences)
    {
      Assert::IsFalse(std::ranges::contains(occurrence.trials, Trial::Diverged), L"A branch did not raise its situation again.");
      if (!occurrence.applied.has_value())
      {
        continue;
      }
      // Standing the answer the policy applied gives the policy's run unless it spills onto another
      // situation, so that response needs no branch.
      ++applied;
      const std::size_t slot = SlotOf(*occurrence.applied);
      Assert::IsTrue(occurrence.trials[slot] == Trial::Measured);
      Assert::IsTrue(occurrence.appliedBranchHeldTenths.has_value());
      if (occurrence.appliedBranchSpills == 0)
      {
        Assert::IsTrue(occurrence.appliedBranchHeldTenths == occurrence.heldTenths[slot]);
        ++reproduced;
      }
    }
    Assert::AreEqual(std::size_t{3}, applied);
    Assert::AreEqual(std::size_t{2}, reproduced);

    // Raiders besiege Vesper Works six hours in. Holding and scuttling lose the same before the clock
    // runs out; buying them off pays 54 materials' worth in kind, half of what they could sack, and
    // loses more than a material over both. Its habit meets no second raid before the horizon.
    const Occurrence& assault = Find(occurrences, SituationKind::SettlementUnderAssault, VESPER_WORKS);
    Assert::IsTrue(assault.applied == Response::Hold);
    Assert::IsTrue(std::ranges::all_of(assault.trials, [](Trial _trial) { return _trial == Trial::Measured; }));
    Assert::IsTrue(BestAnswers(assault) == std::array<bool, 3>{true, true, false});
    Assert::AreEqual(std::size_t{1}, assault.habitPricesTenths.size());
    Assert::AreEqual(std::int64_t{540}, assault.habitPricesTenths.front());

    // The contact inbound to Vesper Works outnumbers its guard, which doctrine therefore sends out to
    // shadow it and not to cover the approach. Shadowing holds more than a material over standing to,
    // which docks the freighters and costs a quarter of the Works' output.
    const Occurrence& inbound = Find(occurrences, SituationKind::UnknownContactInbound, VESPER_WORKS);
    Assert::IsTrue(inbound.applied == Response::Shadow);
    Assert::IsTrue(inbound.trials[SlotOf(Response::CoverTheApproach)] == Trial::NotOnOffer);
    Assert::IsTrue(BestAnswers(inbound) == std::array<bool, 3>{false, true, false});

    // Vesper Cut's guard cannot shadow, so doctrine stands to there. Standing that answer for the
    // region stands to at Vesper Works as well: the branch spills, and is not the policy's run.
    const Occurrence& cut = Find(occurrences, SituationKind::UnknownContactInbound, VESPER_CUT);
    Assert::IsTrue(cut.applied == Response::StandTo);
    Assert::AreEqual(std::uint32_t{1}, cut.appliedBranchSpills);
    Assert::IsTrue(cut.appliedBranchHeldTenths == inbound.heldTenths[SlotOf(Response::StandTo)]);
  }

  TEST_METHOD(TheSameFortnightRaisesTheSameSituationsAtEveryDelayScale)
  {
    const std::vector<Occurrence> real = RunFortnightCheck(ShortCheck(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, false));
    for (const std::int32_t scale : {0, 500})
    {
      const std::vector<Occurrence> other = RunFortnightCheck(ShortCheck(scale, false));
      Assert::AreEqual(real.size(), other.size());
      for (std::size_t index = 0; index < real.size(); ++index)
      {
        // Matched by region, subject, contact and ordinal, as the driver matches them; doctrine answers
        // each the same, and no response's counterfactual is run.
        Assert::IsTrue(real[index].region == other[index].region && real[index].about == other[index].about &&
                       real[index].contact == other[index].contact && real[index].ordinal == other[index].ordinal);
        Assert::IsTrue(real[index].applied == other[index].applied);
        Assert::IsTrue(
          std::ranges::count_if(other[index].heldTenths, [](const std::optional<std::int64_t>& _held) { return _held.has_value(); }) <= 1);
      }
      // The siege at Vesper Works has an hour before doctrine applies: an order from the seat, a light-
      // minute away, could land in time at any scale, but the desk never offers so short a window.
      const Occurrence& assault = Find(other, SituationKind::SettlementUnderAssault, VESPER_WORKS);
      Assert::IsTrue(assault.reachable);
      Assert::IsFalse(assault.offered);
    }
  }
};

} // namespace GameLogicTests
