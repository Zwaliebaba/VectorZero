#include "pch.h"

#include "Arden.h"
#include "Flight.h"
#include "LightDelay.h"
#include "SimTime.h"
#include "Units.h"

#include <cmath>
#include <cstdlib>
#include <optional>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Vec2;

namespace CommonLogicTests
{

namespace
{

constexpr double EARTH_MOON_METERS = 384'400'000.0;
constexpr double C = CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
constexpr double G = CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED;
constexpr std::int32_t REAL_SPEED = 100;

/// A receiver _startMeters out along the x axis at _emittedSeconds, which has already burned at
/// 1 g for _burnedSeconds and is still burning, away from the origin.
struct Accelerating
{
  double startMeters = 0.0;
  double burnedSeconds = 0.0;
  double emittedSeconds = 0.0;

  [[nodiscard]] Vec2 operator()(double _timeSeconds) const
  {
    const double since = _timeSeconds - emittedSeconds;
    return {startMeters + G * burnedSeconds * since + 0.5 * G * since * since, 0.0};
  }
};

} // namespace

// MvpPlan S1.5: arrival at a moving receiver, the retarded position, and the delay scale.
TEST_CLASS(LightDelayTests)
{
public:
  TEST_METHOD(EarthToMoonIsOnePointTwoEightSeconds)
  {
    const SimDuration delay = CommonLogic::LightDelay(EARTH_MOON_METERS, REAL_SPEED);
    Assert::AreEqual(std::int64_t{1'283}, delay.InMilliseconds());
    Assert::AreEqual("1.28 s", CommonLogic::FormatDuration(delay).c_str());
  }

  TEST_METHOD(AFixedReceiverTakesOneStep)
  {
    const CommonLogic::LightArrival arrival =
      CommonLogic::ArrivalAtReceiver(Vec2{}, SimTime::Start(), [](double) { return Vec2{EARTH_MOON_METERS, 0.0}; }, REAL_SPEED);
    Assert::AreEqual(std::int64_t{1'283}, arrival.arrival.InMilliseconds());
    Assert::AreEqual(2, arrival.iterations);
  }

  // A receiver at 1 g settles within five iterations from rest, and after a day of burning
  // (MvpPlan S1.5). The fastest receiver in the game, half way through the longest 1 g flight
  // (8.6 days of burn, 36 AU out), needs seven; the bound is there to say so.
  TEST_METHOD(AReceiverAtOneGConverges)
  {
    const SimTime emitted = SimTime::Start() + SimDuration::Days(3);
    for (const double burnedDays : {0.0, 1.0})
    {
      const Accelerating receiver{CommonLogic::METERS_PER_AU, burnedDays * 86'400.0, emitted.InSeconds()};
      const CommonLogic::LightArrival arrival = CommonLogic::ArrivalAtReceiver(Vec2{}, emitted, receiver, REAL_SPEED);
      Assert::IsTrue(arrival.iterations <= 5);

      // The light covers the distance to where the receiver is when it lands, to the millisecond.
      const double taken = (arrival.arrival - emitted).InSeconds();
      const double distance = receiver(arrival.arrival.InSeconds()).Length();
      Assert::IsTrue(std::abs(taken - distance / C) < 0.001 + 1e-6);
    }

    const Accelerating fastest{36.0 * CommonLogic::METERS_PER_AU, 8.6 * 86'400.0, emitted.InSeconds()};
    Assert::IsTrue(CommonLogic::ArrivalAtReceiver(Vec2{}, emitted, fastest, REAL_SPEED).iterations <= 7);
  }

  // A ship in flight, seen from Halla: it is seen where it was when its light left, and that
  // light, sent from there and then, reaches Halla at the moment of looking.
  TEST_METHOD(TheRetardedPositionOfAShipInFlight)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const std::optional<CommonLogic::BodyId> from = arden.FindBody("Halla");
    const std::optional<CommonLogic::BodyId> to = arden.FindBody("Vesper Works");
    if (!from.has_value() || !to.has_value())
    {
      throw std::logic_error("Halla and Vesper Works are in Arden.");
    }
    const CommonLogic::BodyId halla = *from;
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(arden, halla, *to, SimTime::Start(), {1'000, std::nullopt});
    if (!flight.has_value())
    {
      throw std::logic_error("The flight was refused.");
    }

    const SimTime looked = SimTime::Start() + SimDuration::Days(2);
    const Vec2 eye = arden.BodyPositionAt(halla, looked.InSeconds());
    const auto ship = [&](double _timeSeconds) { return CommonLogic::FlightPositionAt(arden, *flight, _timeSeconds); };
    const CommonLogic::LightDeparture seen = CommonLogic::RetardedPosition(eye, looked, ship, REAL_SPEED);

    Assert::IsTrue(seen.emitted < looked);
    Assert::IsTrue(seen.iterations <= 5);
    const double age = (looked - seen.emitted).InSeconds();
    Assert::IsTrue(std::abs(age - CommonLogic::Distance(eye, seen.sourceMeters) / C) < 0.001 + 1e-6);

    // Where it was is on its line, short of where it is now.
    Assert::IsTrue(CommonLogic::Distance(seen.sourceMeters, flight->startMeters) <
                   CommonLogic::Distance(ship(looked.InSeconds()), flight->startMeters));

    // Light sent from there and then reaches Halla when it was looked at.
    const CommonLogic::LightArrival back = CommonLogic::ArrivalAtReceiver(
      seen.sourceMeters, seen.emitted, [&](double _timeSeconds) { return arden.BodyPositionAt(halla, _timeSeconds); }, REAL_SPEED);
    Assert::IsTrue(std::abs((back.arrival - looked).InMilliseconds()) <= 2);
  }

  TEST_METHOD(AtScaleZeroThereIsNoDelay)
  {
    Assert::AreEqual(std::int64_t{0}, CommonLogic::LightDelay(EARTH_MOON_METERS, 0).InMilliseconds());

    const SimTime now = SimTime::Start() + SimDuration::Hours(5);
    const Accelerating receiver{CommonLogic::METERS_PER_AU, 0.0, now.InSeconds()};
    Assert::IsTrue(CommonLogic::ArrivalAtReceiver(Vec2{}, now, receiver, 0).arrival == now);

    const CommonLogic::LightDeparture seen = CommonLogic::RetardedPosition(Vec2{}, now, receiver, 0);
    Assert::IsTrue(seen.emitted == now);
    Assert::AreEqual(CommonLogic::METERS_PER_AU, seen.sourceMeters.x, 1e-6);
  }

  TEST_METHOD(AtScaleFiveHundredEveryDelayIsFiveTimesAsLong)
  {
    for (const double meters : {EARTH_MOON_METERS, CommonLogic::METERS_PER_AU, 36.0 * CommonLogic::METERS_PER_AU})
    {
      const double real = CommonLogic::ScaledLightSeconds(meters, REAL_SPEED);
      Assert::AreEqual(5.0 * real, CommonLogic::ScaledLightSeconds(meters, 500), 1e-9 * real);
    }
    // 1.2822 s five times over is 6.411 s, rounded up to the millisecond.
    Assert::AreEqual(std::int64_t{6'412}, CommonLogic::LightDelay(EARTH_MOON_METERS, 500).InMilliseconds());

    const auto fixed = [](double) { return Vec2{EARTH_MOON_METERS, 0.0}; };
    Assert::AreEqual(std::int64_t{6'412}, CommonLogic::ArrivalAtReceiver(Vec2{}, SimTime::Start(), fixed, 500).arrival.InMilliseconds());
  }
};

} // namespace CommonLogicTests
