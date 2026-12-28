#include "pch.h"

#include "Catalogue.h"
#include "Fight.h"
#include "RaidOutlook.h"
#include "Temperament.h"
#include "TemperamentPreset.h"

#include <array>
#include <cstdint>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::AcceptedOdds;
using CommonLogic::RaidOutlook;
using CommonLogic::Temperament;

namespace CommonLogicTests
{

// The temperament's preset and how readily it asks (D111, D114, SB.6), and the governor's outlook of
// a raid, against the stage-B model's Foresee (Tools/OverhaulTuning/StageB.py), which fights at three
// to two on both sides.
TEST_CLASS(TemperamentPresetTests)
{
public:
  TEST_METHOD(TheOutlookIsTheModels)
  {
    struct Case
    {
      std::int32_t guard;
      std::int32_t walls;
      std::int32_t raid;
      RaidOutlook outlook;
    };
    // As the model prints them for each case.
    constexpr std::array CASES{
      Case{0, 0, 1, RaidOutlook::NoDefender},   Case{0, 1, 1, RaidOutlook::HoldsAtACost}, Case{0, 2, 1, RaidOutlook::HoldsWhole},
      Case{1, 0, 1, RaidOutlook::HoldsAtACost}, Case{1, 1, 1, RaidOutlook::HoldsWhole},   Case{1, 1, 3, RaidOutlook::Siege},
      Case{0, 1, 2, RaidOutlook::Siege},        Case{1, 0, 2, RaidOutlook::Siege},        Case{2, 0, 1, RaidOutlook::HoldsWhole},
      Case{1, 2, 4, RaidOutlook::Siege},        Case{0, 3, 5, RaidOutlook::Siege},        Case{1, 0, 3, RaidOutlook::Siege},
    };
    for (const Case& test : CASES)
    {
      Assert::IsTrue(CommonLogic::Foresee(test.guard, test.walls, test.raid, AcceptedOdds::ThreeToTwo) == test.outlook);
    }
  }

  // By the model's reading, a guard that would not fight at its colony's odds would lose the fight
  // anyway: the colony's odds never change the outlook, so a temperament's odds tell in the fight
  // itself, not in how readily it asks (ADR-059).
  TEST_METHOD(TheColonysOddsNeverChangeTheOutlook)
  {
    constexpr std::array ODDS{AcceptedOdds::Evens, AcceptedOdds::ThreeToTwo, AcceptedOdds::TwoToOne, AcceptedOdds::Any};
    for (std::int32_t guard = 0; guard <= 8; ++guard)
    {
      for (std::int32_t walls = 0; walls <= 5; ++walls)
      {
        for (std::int32_t raid = 1; raid <= 12; ++raid)
        {
          const RaidOutlook outlook = CommonLogic::Foresee(guard, walls, raid, AcceptedOdds::ThreeToTwo);
          for (const AcceptedOdds odds : ODDS)
          {
            Assert::IsTrue(CommonLogic::Foresee(guard, walls, raid, odds) == outlook);
          }
        }
      }
    }
  }

  // D443: at a base, whatever its odds, one guard more never makes a raid likelier to besiege it, and the
  // outlook is the fight's: a raid it says is held is held on some throw, and a siege is not held on all.
  TEST_METHOD(AGuardNeverWeakensTheWallsAndTheOutlookIsTheFights)
  {
    // On how many throws of the die the base is not besieged.
    const auto throwsHeld = [](std::int32_t _guard, std::int32_t _walls, std::int32_t _raid, AcceptedOdds _odds)
    {
      const std::int32_t counted = _guard + _walls;
      if (counted == 0 || (_guard > 0 && !CommonLogic::Accepts(_odds, counted, _raid)))
      {
        return 0;
      }
      if (!CommonLogic::Accepts(CommonLogic::DEFAULT_ACCEPTED_ODDS, _raid, counted))
      {
        return 6;
      }
      const CommonLogic::FightSide own =
        _guard > 0 ? CommonLogic::FightSide{.points = _guard, .dugIn = true, .thereFirst = true, .dugInPoints = _walls, .walled = true}
                   : CommonLogic::FightSide{.points = _walls, .thereFirst = true};
      std::int32_t held = 0;
      for (std::int32_t die = 1; die <= 6; ++die)
      {
        held += CommonLogic::Fight(own, {.points = _raid}, die).firstHolds ? 1 : 0;
      }
      return held;
    };
    for (const AcceptedOdds odds : {AcceptedOdds::Evens, AcceptedOdds::ThreeToTwo, AcceptedOdds::TwoToOne, AcceptedOdds::Any})
    {
      for (std::int32_t walls = 0; walls <= 5; ++walls)
      {
        for (std::int32_t raid = 1; raid <= 12; ++raid)
        {
          for (std::int32_t guard = 0; guard <= 8; ++guard)
          {
            const std::int32_t held = throwsHeld(guard, walls, raid, odds);
            Assert::IsTrue(guard == 0 || held >= throwsHeld(guard - 1, walls, raid, odds), L"A guard more made it worse");
            const RaidOutlook outlook = CommonLogic::Foresee(guard, walls, raid, odds);
            const bool holds = outlook == RaidOutlook::HoldsWhole || outlook == RaidOutlook::HoldsAtACost;
            Assert::IsTrue(holds ? held > 0 : held < 6, L"The outlook is not the fight's");
          }
        }
      }
    }
  }

  TEST_METHOD(EachTemperamentAsksAsTheModelDoes)
  {
    constexpr std::array OUTLOOKS{RaidOutlook::HoldsWhole, RaidOutlook::HoldsAtACost, RaidOutlook::Siege, RaidOutlook::NoDefender};
    constexpr std::array<std::array<bool, 4>, 3> ASKS{{
      {false, true, true, true},   // cautious: unless it holds whole
      {false, false, true, true},  // steady: on a siege or no defender
      {false, false, false, true}, // bold: only with no defender
    }};
    constexpr std::array ORDER{Temperament::Cautious, Temperament::Steady, Temperament::Bold};
    for (std::size_t temperament = 0; temperament < ORDER.size(); ++temperament)
    {
      for (std::size_t outlook = 0; outlook < OUTLOOKS.size(); ++outlook)
      {
        Assert::AreEqual(ASKS[temperament][outlook], CommonLogic::AsksForReinforcements(ORDER[temperament], OUTLOOKS[outlook]));
      }
    }
  }

  // D247, D445: steady is the governor's default; cautious fights only when not outnumbered and turns a
  // threatened convoy back; bold fights when outnumbered by up to two to one and relieves a threatened
  // settlement at once.
  TEST_METHOD(EachTemperamentHasItsPreset)
  {
    const CommonLogic::TemperamentPreset steady = CommonLogic::PresetOf(Temperament::Steady);
    Assert::IsTrue(steady.odds == CommonLogic::DEFAULT_ACCEPTED_ODDS);
    for (std::uint8_t situation = 0; situation < CommonLogic::SITUATION_KIND_COUNT; ++situation)
    {
      Assert::IsFalse(steady.doctrine.standing[situation].has_value());
    }

    const CommonLogic::TemperamentPreset cautious = CommonLogic::PresetOf(Temperament::Cautious);
    Assert::IsTrue(cautious.odds == AcceptedOdds::Evens);
    Assert::IsTrue(cautious.doctrine.AnswerTo(CommonLogic::SituationKind::ConvoyThreatened) == CommonLogic::Response::TurnBack);
    Assert::IsTrue(cautious.doctrine.AnswerTo(CommonLogic::SituationKind::SettlementThreatened) ==
                   CommonLogic::DefaultResponse(CommonLogic::SituationKind::SettlementThreatened));

    const CommonLogic::TemperamentPreset bold = CommonLogic::PresetOf(Temperament::Bold);
    Assert::IsTrue(bold.odds == AcceptedOdds::TwoToOne);
    Assert::IsTrue(bold.doctrine.AnswerTo(CommonLogic::SituationKind::SettlementThreatened) == CommonLogic::Response::RelieveAtOnce);
    Assert::IsTrue(bold.doctrine.AnswerTo(CommonLogic::SituationKind::ConvoyThreatened) ==
                   CommonLogic::DefaultResponse(CommonLogic::SituationKind::ConvoyThreatened));
  }
};

} // namespace CommonLogicTests
