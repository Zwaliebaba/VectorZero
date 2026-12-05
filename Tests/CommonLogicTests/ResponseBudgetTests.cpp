#include "pch.h"

#include "Arden.h"
#include "ResponseBudget.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Units.h"

#include <array>
#include <cmath>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ResponseLine;
using CommonLogic::SettlementKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

constexpr double KM = CommonLogic::METERS_PER_KILOMETER;
constexpr double G = CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED;

constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId TUVE{2};
constexpr BodyId PALE_HARBOR{6};
constexpr BodyId FARPOINT{7};

[[nodiscard]] CommonLogic::SensorReach Coasting(double _kilometers)
{
  return {0.0, 0.0, _kilometers * KM};
}

} // namespace

// MvpPlan S4.3 and D42: the response budget, worked out from what a reader knows.
TEST_CLASS(ResponseBudgetTests)
{
public:
  // A sensor at the settlement gives the square root of 2r over g; one 300,000 km off that sees
  // 50,000 km gives nothing; the longest of several is the warning.
  TEST_METHOD(TheShortestWarningIsTheLongestAnySensorGives)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime now = SimTime::Start();
    const std::array<CommonLogic::SensorCover, 1> harbor = {{{PALE_HARBOR, Coasting(50'000.0)}}};
    Assert::IsTrue(CommonLogic::ShortestWarning(arden, FARPOINT, harbor, now) == SimDuration{});

    const std::array<CommonLogic::SensorCover, 2> both = {{{PALE_HARBOR, Coasting(50'000.0)}, {FARPOINT, Coasting(20'000.0)}}};
    Assert::IsTrue(CommonLogic::ShortestWarning(arden, FARPOINT, both, now) ==
                   SimDuration::SecondsRoundedUp(std::sqrt(2.0 * 20'000.0 * KM / G)));

    // The Home array's 200,000 km reaches past Brask, 400,000 km off, not at all.
    const std::array<CommonLogic::SensorCover, 1> array = {{{HALLA, Coasting(200'000.0)}}};
    Assert::IsTrue(CommonLogic::ShortestWarning(arden, BRASK, array, now) == SimDuration{});
  }

  // Brask's helper at Tuve, 5.3 hours away, holds it within its 24 hours on the governor's word;
  // with no helper of its group it is in reach of a seat beside a helper in the group, when the
  // governor is too far away to send one in time.
  TEST_METHOD(TheLineFollowsTheGovernorTheSeatAndTheClock)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime now = SimTime::Start();
    const std::array<BodyId, 1> atTuve = {TUVE};

    CommonLogic::ResponseInputs inputs;
    inputs.settlement = BRASK;
    inputs.kind = SettlementKind::Outpost;
    inputs.governor = HALLA;
    inputs.helpers = atTuve;
    inputs.seatMeters = arden.BodyPositionAt(PALE_HARBOR, now.InSeconds());
    const CommonLogic::ResponseBudget held = CommonLogic::AssessResponse(arden, inputs, now, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    Assert::IsTrue(held.line == ResponseLine::HoldsWithoutYou);

    // A governor at the Pale, at five times the delay: 25 hours each way before Tuve hears.
    inputs.governor = PALE_HARBOR;
    inputs.seatMeters = arden.BodyPositionAt(HALLA, now.InSeconds());
    const CommonLogic::ResponseBudget reached = CommonLogic::AssessResponse(arden, inputs, now, 500);
    Assert::IsTrue(reached.line == ResponseLine::InReach);
    Assert::IsTrue(reached.help.has_value() && reached.help.value_or(SimDuration{}) < SimDuration::Hours(6));

    // No helper at all: nothing can be sent.
    inputs.helpers = {};
    const CommonLogic::ResponseBudget alone = CommonLogic::AssessResponse(arden, inputs, now, 500);
    Assert::IsTrue(alone.line == ResponseLine::CannotBeRelieved);
    Assert::IsFalse(alone.help.has_value());
  }
};

} // namespace CommonLogicTests
