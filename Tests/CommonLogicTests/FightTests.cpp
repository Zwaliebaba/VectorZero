#include "pch.h"

#include "Fight.h"
#include "Random.h"

#include <cstdint>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::AcceptedOdds;
using CommonLogic::Fight;
using CommonLogic::FightResult;
using CommonLogic::FightSide;

namespace CommonLogicTests
{

namespace
{

/// A die that neither side minds: neither a 1 nor a 6.
constexpr std::int32_t PLAIN_DIE = 3;

} // namespace

// MvpPlan S4.2: the fight of section 13, case by case.
TEST_CLASS(FightTests)
{
public:
  // Double strength wins outright: the winner loses half the loser's strength, rounded down, and
  // the loser is destroyed.
  TEST_METHOD(DoubleStrengthDestroysTheOtherSide)
  {
    const FightResult result = Fight(FightSide{6}, FightSide{3}, PLAIN_DIE);
    Assert::IsTrue(result.decisive && result.firstHolds);
    Assert::AreEqual(5, result.firstLeft);
    Assert::AreEqual(0, result.secondLeft);

    const FightResult reversed = Fight(FightSide{2}, FightSide{5}, PLAIN_DIE);
    Assert::IsTrue(reversed.decisive && !reversed.firstHolds);
    Assert::AreEqual(0, reversed.firstLeft);
    Assert::AreEqual(4, reversed.secondLeft);
  }

  // Otherwise each side loses half the other's strength, rounded down and at least one point. The
  // side with more left holds the field; a tie goes to the side that was there first.
  TEST_METHOD(EvenStrengthCostsBothAndTheFirstThereHoldsOnATie)
  {
    const FightResult result = Fight(FightSide{4, false, false}, FightSide{4, false, true}, PLAIN_DIE);
    Assert::IsFalse(result.decisive);
    Assert::AreEqual(2, result.firstLeft);
    Assert::AreEqual(2, result.secondLeft);
    Assert::IsFalse(result.firstHolds); // the second was there first

    const FightResult small = Fight(FightSide{1}, FightSide{1, false, true}, PLAIN_DIE);
    Assert::AreEqual(0, small.firstLeft); // at least one point
    Assert::AreEqual(0, small.secondLeft);

    const FightResult uneven = Fight(FightSide{5}, FightSide{3, false, true}, PLAIN_DIE);
    Assert::AreEqual(4, uneven.firstLeft);
    Assert::AreEqual(1, uneven.secondLeft);
    Assert::IsTrue(uneven.firstHolds);
  }

  // The dug-in point counts in every comparison and in none of the losses dealt. A guard of 3
  // against 6 is not at half strength once dug in, so it is not wiped out; it deals 1 (half of 3),
  // not 2.
  TEST_METHOD(TheDugInPointCountsInComparisonsOnly)
  {
    const FightResult inTheOpen = Fight(FightSide{3}, FightSide{6}, PLAIN_DIE);
    Assert::IsTrue(inTheOpen.decisive);
    Assert::AreEqual(0, inTheOpen.firstLeft);

    const FightResult dugIn = Fight(FightSide{3, true, true}, FightSide{6}, PLAIN_DIE);
    Assert::IsFalse(dugIn.decisive);
    Assert::AreEqual(0, dugIn.firstLeft); // loses half of 6
    Assert::AreEqual(5, dugIn.secondLeft);
    Assert::IsFalse(dugIn.firstHolds);

    // 3 dug in counts 4 against 4: the guard keeps 1 and counts 2, the raiders keep 3.
    const FightResult close = Fight(FightSide{3, true, true}, FightSide{4}, PLAIN_DIE);
    Assert::AreEqual(1, close.firstLeft);
    Assert::AreEqual(3, close.secondLeft);
    Assert::IsFalse(close.firstHolds);

    // 5 dug in counts 6 against 3: double, so the guard wins outright.
    const FightResult held = Fight(FightSide{5, true, true}, FightSide{3}, PLAIN_DIE);
    Assert::IsTrue(held.decisive && held.firstHolds);
    Assert::AreEqual(4, held.firstLeft);
  }

  // On a 1 the stronger side loses one more point; on a 6 the weaker side does. With neither side
  // stronger, the die changes nothing.
  // D434: a side that catches the other cold counts a point more while it has any strength, and deals no more.
  TEST_METHOD(ASurpriseCountsInComparisonsOnly)
  {
    for (std::int32_t die = 1; die <= 6; ++die)
    {
      Assert::IsTrue(CommonLogic::Fight({3, false, true}, {3, false, false}, die).firstHolds);
      const CommonLogic::FightResult caught = CommonLogic::Fight({3, false, true}, {3, false, false, 0, 1}, die);
      Assert::IsFalse(caught.decisive);
      Assert::AreEqual(die == 1, caught.firstHolds, L"The stronger side unlucky: a tie, and the first there holds");
      Assert::AreEqual(die == 6 ? 1 : 2, caught.firstLeft);
      Assert::AreEqual(die == 1 ? 1 : 2, caught.secondLeft);
    }
    // Five that catch three cold count six: twice as many, and it is over at once.
    Assert::IsTrue(CommonLogic::Fight({3, false, true}, {5, false, false, 0, 1}, 1).decisive);
    // The same edge to nobody is nothing.
    Assert::IsTrue(CommonLogic::Fight({1, false, true}, {0, false, false, 0, 1}, 1).firstHolds);
  }

  TEST_METHOD(ADieOfOneHurtsTheStrongerAndOfSixTheWeaker)
  {
    const FightResult one = Fight(FightSide{5}, FightSide{3}, 1);
    Assert::AreEqual(3, one.firstLeft); // 5 − 1 − 1
    Assert::AreEqual(1, one.secondLeft);
    const FightResult six = Fight(FightSide{5}, FightSide{3}, 6);
    Assert::AreEqual(4, six.firstLeft);
    Assert::AreEqual(0, six.secondLeft); // 3 − 2 − 1

    // Stronger is counted with the dug-in point: 4 dug in (5) is stronger than 4.
    const FightResult dugIn = Fight(FightSide{4, true, true}, FightSide{4}, 1);
    Assert::AreEqual(1, dugIn.firstLeft);
    Assert::AreEqual(2, dugIn.secondLeft);

    const FightResult even = Fight(FightSide{4}, FightSide{4}, 6);
    Assert::AreEqual(2, even.firstLeft);
    Assert::AreEqual(2, even.secondLeft);
  }

  TEST_METHOD(AcceptedOddsAreTheMostAnEnemyMayOutnumber)
  {
    Assert::IsTrue(CommonLogic::Accepts(AcceptedOdds::Evens, 4, 4));
    Assert::IsFalse(CommonLogic::Accepts(AcceptedOdds::Evens, 4, 5));
    Assert::IsTrue(CommonLogic::Accepts(AcceptedOdds::ThreeToTwo, 4, 6));
    Assert::IsFalse(CommonLogic::Accepts(AcceptedOdds::ThreeToTwo, 4, 7));
    Assert::IsTrue(CommonLogic::Accepts(AcceptedOdds::TwoToOne, 3, 6));
    Assert::IsFalse(CommonLogic::Accepts(AcceptedOdds::TwoToOne, 3, 7));
    Assert::IsTrue(CommonLogic::Accepts(AcceptedOdds::Any, 1, 12));
    Assert::IsTrue(CommonLogic::DEFAULT_ACCEPTED_ODDS == AcceptedOdds::ThreeToTwo);
  }

  TEST_METHOD(EveryFaceOfTheDieComesUp)
  {
    NeuronCore::Random random(1, 2);
    bool seen[7] = {};
    for (int roll = 0; roll < 600; ++roll)
    {
      const std::int32_t face = CommonLogic::ThrowDie(random);
      Assert::IsTrue(face >= 1 && face <= 6);
      seen[face] = true;
    }
    for (int face = 1; face <= 6; ++face)
    {
      Assert::IsTrue(seen[face]);
    }
  }
};

} // namespace CommonLogicTests
