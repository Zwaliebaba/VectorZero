#include "pch.h"

#include "Arden.h"
#include "LightDelay.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Units.h"

#include <cmath>
#include <stdexcept>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

constexpr double KILOMETER = CommonLogic::METERS_PER_KILOMETER;

[[nodiscard]] CommonLogic::BodyId Find(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("No body of that name in Arden.");
  }
  return *body;
}

/// The one-way delay between two bodies at _time, at the real speed of light.
[[nodiscard]] SimDuration DelayBetween(const CommonLogic::StarSystem& _system, std::string_view _a, std::string_view _b, SimTime _time)
{
  const double seconds = _time.InSeconds();
  const double distance =
    CommonLogic::Distance(_system.BodyPositionAt(Find(_system, _a), seconds), _system.BodyPositionAt(Find(_system, _b), seconds));
  return CommonLogic::LightDelay(distance, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
}

[[nodiscard]] long long Rounded(double _value)
{
  return std::llround(_value);
}

} // namespace

// MvpPlan S1.2: the layout of section 12, and every light delay it lists, derived from the orbits
// and the listed separations on the first day of the run and on day 14.
TEST_CLASS(ArdenTests)
{
public:
  TEST_METHOD(HoldsTheGroupsAndBodiesOfTheScenario)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    Assert::AreEqual(std::size_t{3}, arden.GroupCount());
    Assert::AreEqual(std::size_t{8}, arden.BodyCount());
    for (const std::string_view name : {"Halla", "Brask", "Tuve", "Vesper Works", "Vesper Cut", "Ashfall", "Pale Harbor", "Farpoint"})
    {
      static_cast<void>(Find(arden, name));
    }
    Assert::IsTrue(arden.SameGroup(Find(arden, "Halla"), Find(arden, "Tuve")));
    Assert::IsFalse(arden.SameGroup(Find(arden, "Halla"), Find(arden, "Vesper Works")));
  }

  TEST_METHOD(InsideAGroupTheListedSeparationsHold)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const auto separation = [&](std::string_view _a, std::string_view _b)
    { return *arden.SeparationMeters(Find(arden, _a), Find(arden, _b)); };

    Assert::AreEqual(400'000 * KILOMETER, separation("Halla", "Brask"), 1.0);
    Assert::AreEqual(650'000 * KILOMETER, separation("Halla", "Tuve"), 1.0);
    Assert::AreEqual(900'000 * KILOMETER, separation("Brask", "Tuve"), 1.0);
    Assert::AreEqual(300'000 * KILOMETER, separation("Vesper Works", "Vesper Cut"), 1.0);
    Assert::AreEqual(300'000 * KILOMETER, separation("Vesper Works", "Ashfall"), 1.0);
    Assert::AreEqual(300'000 * KILOMETER, separation("Pale Harbor", "Farpoint"), 1.0);
    Assert::IsFalse(arden.SeparationMeters(Find(arden, "Halla"), Find(arden, "Farpoint")).has_value());
  }

  TEST_METHOD(GroupCentersStartWhereTheScenarioPutsThem)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const auto center = [&](std::string_view _name) { return arden.GroupCenterAt(*arden.FindGroup(_name), 0.0); };

    Assert::AreEqual(2.4, CommonLogic::Distance(center("Home"), center("Vesper")) / CommonLogic::METERS_PER_AU, 1e-9);
    const double fiveLightHours = 5.0 * 3'600.0 * CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
    Assert::AreEqual(fiveLightHours, CommonLogic::Distance(center("Home"), center("The Pale")), 1.0);
    Assert::AreEqual(fiveLightHours, CommonLogic::Distance(center("Vesper"), center("The Pale")), 1.0);
  }

  // Section 12, "Delay from Halla, one way" and "Delay from Vesper Works", to the precision the
  // table gives them, at the start of the run and on day 14.
  TEST_METHOD(EveryListedDelayHoldsOnDayZeroAndDayFourteen)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    for (const SimTime day : {SimTime::Start(), SimTime::Start() + SimDuration::Days(14)})
    {
      // Home, from Halla: 1-3 seconds.
      for (const std::string_view moon : {"Brask", "Tuve"})
      {
        const double seconds = DelayBetween(arden, "Halla", moon, day).InSeconds();
        Assert::IsTrue(seconds >= 1.0 && seconds <= 3.0);
      }
      // Vesper, from Halla, and Home, from Vesper Works: 20 minutes.
      Assert::AreEqual(20LL, Rounded(DelayBetween(arden, "Halla", "Vesper Works", day).InSeconds() / 60.0));
      // The Pale, from Halla: 5 hours; from Vesper Works: about 5 hours.
      Assert::AreEqual(5LL, Rounded(DelayBetween(arden, "Halla", "Pale Harbor", day).InHours()));
      Assert::AreEqual(5LL, Rounded(DelayBetween(arden, "Vesper Works", "Pale Harbor", day).InHours()));
      Assert::AreEqual(5LL, Rounded(DelayBetween(arden, "Vesper Works", "Farpoint", day).InHours()));
      // Vesper, from Vesper Works: 1 second.
      Assert::AreEqual(1LL, Rounded(DelayBetween(arden, "Vesper Works", "Vesper Cut", day).InSeconds()));
      Assert::AreEqual(1LL, Rounded(DelayBetween(arden, "Vesper Works", "Ashfall", day).InSeconds()));
    }
  }

  // A group is rigid (D37): a delay inside it is the same on any date, to the millisecond.
  TEST_METHOD(DelaysInsideAGroupDoNotChangeWithTheDate)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime start = SimTime::Start();
    const SimTime later = start + SimDuration::Days(14);
    Assert::IsTrue(DelayBetween(arden, "Halla", "Tuve", start) == DelayBetween(arden, "Halla", "Tuve", later));
    Assert::IsTrue(DelayBetween(arden, "Vesper Works", "Ashfall", start) == DelayBetween(arden, "Vesper Works", "Ashfall", later));
    Assert::IsTrue(DelayBetween(arden, "Pale Harbor", "Farpoint", start) == DelayBetween(arden, "Pale Harbor", "Farpoint", later));
  }
};

} // namespace CommonLogicTests
