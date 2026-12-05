#include "pch.h"

#include "SavePolicy.h"
#include "SimTime.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::SavePolicy;
using GameApp::SaveReason;

namespace GameAppTests
{

namespace
{

constexpr std::int64_t OPENED_WALL_MILLISECONDS = 1'800'000'000'000;
constexpr std::int64_t INTERVAL_MILLISECONDS = CommonLogic::SAVE_INTERVAL_MINUTES * CommonLogic::MILLISECONDS_PER_MINUTE;

[[nodiscard]] bool DueFor(const SavePolicy& _policy, std::int64_t _sinceOpenedMilliseconds, SaveReason _reason)
{
  const std::optional<SaveReason> due = _policy.Due(OPENED_WALL_MILLISECONDS + _sinceOpenedMilliseconds);
  return due.has_value() && *due == _reason;
}

} // namespace

// MvpPlan 3.7: saved at the end of every visit, every 10 minutes while the game is open, and on exit.
TEST_CLASS(SavePolicyTests)
{
public:
  TEST_METHOD(NothingIsDueUntilTheIntervalHasPassed)
  {
    const SavePolicy policy(OPENED_WALL_MILLISECONDS);
    Assert::IsFalse(policy.Due(OPENED_WALL_MILLISECONDS).has_value());
    Assert::IsFalse(policy.Due(OPENED_WALL_MILLISECONDS + INTERVAL_MILLISECONDS - 1).has_value());
    Assert::IsTrue(DueFor(policy, INTERVAL_MILLISECONDS, SaveReason::Interval));
    Assert::AreEqual(OPENED_WALL_MILLISECONDS + INTERVAL_MILLISECONDS, policy.NextIntervalWallMilliseconds());
  }

  TEST_METHOD(ASaveRestartsTheInterval)
  {
    SavePolicy policy(OPENED_WALL_MILLISECONDS);
    policy.Saved(OPENED_WALL_MILLISECONDS + 3 * CommonLogic::MILLISECONDS_PER_MINUTE);
    Assert::IsFalse(policy.Due(OPENED_WALL_MILLISECONDS + INTERVAL_MILLISECONDS).has_value());
    Assert::IsTrue(DueFor(policy, 3 * CommonLogic::MILLISECONDS_PER_MINUTE + INTERVAL_MILLISECONDS, SaveReason::Interval));
  }

  TEST_METHOD(TheEndOfAVisitIsDueAtOnceUntilSaved)
  {
    SavePolicy policy(OPENED_WALL_MILLISECONDS);
    policy.VisitEnded();
    Assert::IsTrue(DueFor(policy, 1, SaveReason::VisitEnded));
    // A save that failed is not reported, and the save stays due.
    Assert::IsTrue(DueFor(policy, 2, SaveReason::VisitEnded));
    policy.Saved(OPENED_WALL_MILLISECONDS + 2);
    Assert::IsFalse(policy.Due(OPENED_WALL_MILLISECONDS + 3).has_value());
  }

  TEST_METHOD(ExitComesFirst)
  {
    SavePolicy policy(OPENED_WALL_MILLISECONDS);
    policy.VisitEnded();
    policy.Exiting();
    Assert::IsTrue(DueFor(policy, INTERVAL_MILLISECONDS, SaveReason::Exit));
    policy.Saved(OPENED_WALL_MILLISECONDS + INTERVAL_MILLISECONDS);
    Assert::IsFalse(policy.Due(OPENED_WALL_MILLISECONDS + INTERVAL_MILLISECONDS).has_value());
  }

  TEST_METHOD(TheEndOfAVisitComesBeforeTheInterval)
  {
    SavePolicy policy(OPENED_WALL_MILLISECONDS);
    policy.VisitEnded();
    Assert::IsTrue(DueFor(policy, INTERVAL_MILLISECONDS * 2, SaveReason::VisitEnded));
  }
};

} // namespace GameAppTests
