#include "pch.h"

#include "Arden.h"
#include "Message.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Track.h"
#include "Tuning.h"
#include "Units.h"

#include <array>
#include <cmath>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::Brightness;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::TrackState;
using CommonLogic::Vec2;

namespace CommonLogicTests
{

namespace
{

constexpr double AU = CommonLogic::METERS_PER_AU;
constexpr double KM = CommonLogic::METERS_PER_KILOMETER;
constexpr double G = CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED;

constexpr CommonLogic::BodyId HALLA{0};
constexpr CommonLogic::BodyId FARPOINT{7};

/// The Home array of section 12, at Halla, and nothing else.
[[nodiscard]] std::array<CommonLogic::SensorCover, 1> HomeArray()
{
  return {{{HALLA,
            {CommonLogic::HOME_ARRAY_HARD_BURN_REACH_AU * AU, CommonLogic::HOME_ARRAY_LOW_BURN_REACH_AU * AU,
             CommonLogic::HOME_ARRAY_COASTING_REACH_KILOMETERS * KM}}}};
}

[[nodiscard]] Vec2 BodyVelocityAt(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, double _timeSeconds)
{
  return _system.BodyPositionAt(_body, _timeSeconds + 0.5) - _system.BodyPositionAt(_body, _timeSeconds - 0.5);
}

/// A report from the Home array of a contact seen at _offsetMeters from Halla at _seen.
[[nodiscard]] CommonLogic::TrackReport ReportFromHalla(const CommonLogic::StarSystem& _arden, SimTime _seen, Vec2 _offsetMeters)
{
  CommonLogic::TrackReport report;
  report.inView = true;
  report.lightLeft = _seen;
  report.positionMeters = _arden.BodyPositionAt(HALLA, _seen.InSeconds()) + _offsetMeters;
  return report;
}

void AreClose(Vec2 _expected, Vec2 _actual, double _toleranceMeters)
{
  Assert::AreEqual(_expected.x, _actual.x, _toleranceMeters);
  Assert::AreEqual(_expected.y, _actual.y, _toleranceMeters);
}

} // namespace

// MvpPlan 3.4: three levels of brightness, and how far each is seen.
TEST_CLASS(SensingTests)
{
public:
  TEST_METHOD(BrightnessFollowsTheThrust)
  {
    Assert::IsTrue(CommonLogic::BrightnessOf(0) == Brightness::Coasting);
    Assert::IsTrue(CommonLogic::BrightnessOf(CommonLogic::LOW_BURN_CEILING_MILLI_G) == Brightness::LowBurn);
    Assert::IsTrue(CommonLogic::BrightnessOf(CommonLogic::LOW_BURN_CEILING_MILLI_G + 1) == Brightness::HardBurn);
  }

  // Farpoint lists no reach for a burn: a burning contact is still seen as far as a dark one.
  TEST_METHOD(ABrighterContactIsSeenAtLeastAsFar)
  {
    const CommonLogic::SensorReach farpoint = {0.0, 0.0, CommonLogic::FARPOINT_COASTING_REACH_KILOMETERS * KM};
    Assert::AreEqual(20'000.0 * KM, CommonLogic::ReachMeters(farpoint, Brightness::HardBurn));
    Assert::AreEqual(20'000.0 * KM, CommonLogic::ReachMeters(farpoint, Brightness::LowBurn));

    const CommonLogic::SensorReach home = HomeArray()[0].reach;
    Assert::AreEqual(10.0 * AU, CommonLogic::ReachMeters(home, Brightness::HardBurn));
    Assert::AreEqual(1.0 * AU, CommonLogic::ReachMeters(home, Brightness::LowBurn));
    Assert::AreEqual(200'000.0 * KM, CommonLogic::ReachMeters(home, Brightness::Coasting));
  }
};

// MvpPlan S3.4: the four states, the corridor, the bound and the earliest arrival, by one rule.
TEST_CLASS(TrackTests)
{
public:
  TEST_METHOD(ABurningContactInViewIsHeldOnItsCourse)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {0.5 * AU, 0.0});
    report.velocityMetersPerSecond = {100'000.0, 0.0};
    report.accelerationMetersPerSecondSquared = {G, 0.0};
    report.brightness = Brightness::HardBurn;

    const CommonLogic::TrackAssessment held = CommonLogic::AssessTrack(report, seen + SimDuration::Seconds(100), arden, HomeArray());
    Assert::IsTrue(held.state == TrackState::Held);
    AreClose(report.positionMeters + Vec2{100'000.0 * 100.0 + 0.5 * G * 100.0 * 100.0, 0.0}, held.positionMeters, 1e-3);
    Assert::IsFalse(held.stopTime.has_value());
  }

  // Once it has turned round, its braking says where and when it comes to rest.
  TEST_METHOD(AContactThatHasTurnedRoundShowsWhereItStops)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {0.5 * AU, 0.0});
    report.velocityMetersPerSecond = {-200'000.0, 0.0};
    report.accelerationMetersPerSecondSquared = {G, 0.0};
    report.brightness = Brightness::HardBurn;
    report.braking = true;

    const double toRest = 200'000.0 / G;
    const CommonLogic::TrackAssessment held = CommonLogic::AssessTrack(report, seen, arden, HomeArray());
    Assert::IsTrue(held.stopTime.has_value() && held.stopMeters.has_value());
    const SimTime stopTime = held.stopTime.value_or(SimTime{});
    const Vec2 stopMeters = held.stopMeters.value_or(Vec2{});
    Assert::IsTrue(stopTime == seen + SimDuration::SecondsRoundedUp(toRest));
    AreClose(report.positionMeters - Vec2{200'000.0 * toRest * 0.5, 0.0}, stopMeters, 1e-3);

    const CommonLogic::TrackAssessment later = CommonLogic::AssessTrack(report, seen + SimDuration::Days(1), arden, HomeArray());
    AreClose(stopMeters, later.positionMeters, 1e-3);
  }

  // Seen burning 0.5 AU out, then dark: on rails while its line is inside the low-burn reach of
  // 1 AU, bounded while it is inside only the hard-burn reach of 10 AU, and lost beyond that.
  TEST_METHOD(ADarkContactIsOnRailsThenBoundedThenLost)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {0.5 * AU, 0.0});
    report.velocityMetersPerSecond = {1'000'000.0, 0.0};
    report.accelerationMetersPerSecondSquared = {G, 0.0};
    report.brightness = Brightness::HardBurn;
    report.inView = false;

    const SimDuration tenHours = SimDuration::Hours(10);
    const CommonLogic::TrackAssessment onRails = CommonLogic::AssessTrack(report, seen + tenHours, arden, HomeArray());
    Assert::IsTrue(onRails.state == TrackState::OnRails);
    AreClose(report.positionMeters + Vec2{1'000'000.0 * tenHours.InSeconds(), 0.0}, onRails.positionMeters, 1e-3);
    // The drive may have burned for up to one sweep more than was seen.
    Assert::AreEqual(G * CommonLogic::SENSOR_SWEEP_SECONDS * tenHours.InSeconds(), onRails.uncertaintyMeters, 1e-6);

    const SimDuration twoDays = SimDuration::Days(2);
    const CommonLogic::TrackAssessment bounded = CommonLogic::AssessTrack(report, seen + twoDays, arden, HomeArray());
    Assert::IsTrue(bounded.state == TrackState::Bounded);
    const double lowBurnCeiling = CommonLogic::AccelerationMetersPerSecondSquared(CommonLogic::LOW_BURN_CEILING_MILLI_G);
    Assert::AreEqual(0.5 * lowBurnCeiling * twoDays.InSeconds() * twoDays.InSeconds(), bounded.uncertaintyMeters, 1.0);

    const CommonLogic::TrackAssessment lost = CommonLogic::AssessTrack(report, seen + SimDuration::Days(20), arden, HomeArray());
    Assert::IsTrue(lost.state == TrackState::Lost);
    Assert::IsTrue(lost.lastSeen == seen);
    AreClose(report.positionMeters, lost.positionMeters, 0.0);
  }

  // A dark contact that leaves the reach at which it is seen dark, but stays inside the low-burn
  // reach, would be seen if it burned: it is on rails, with no corridor, for it was not burning.
  TEST_METHOD(ACoastingContactThatSlipsOutOfViewIsOnAnExactLine)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start();
    CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {190'000.0 * KM, 0.0});
    report.velocityMetersPerSecond = {5'000.0, 0.0};
    report.inView = false;

    const CommonLogic::TrackAssessment onRails = CommonLogic::AssessTrack(report, seen + SimDuration::Hours(1), arden, HomeArray());
    Assert::IsTrue(onRails.state == TrackState::OnRails);
    Assert::AreEqual(0.0, onRails.uncertaintyMeters);
  }

  // MvpPlan S3.4 and the Farpoint example of 3.5: contacts first seen dark at 20,000 km can have
  // arrived 33.7 minutes after the light left them.
  TEST_METHOD(TheEarliestArrivalOfADarkContactAtTwentyThousandKilometers)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(19);
    const double at = seen.InSeconds();

    CommonLogic::TrackReport moving;
    moving.inView = true;
    moving.lightLeft = seen;
    moving.positionMeters = arden.BodyPositionAt(FARPOINT, at) + Vec2{20'000.0 * KM, 0.0};
    moving.velocityMetersPerSecond = BodyVelocityAt(arden, FARPOINT, at) + Vec2{-500.0, 0.0};

    const SimDuration unknownSpeed = CommonLogic::EarliestArrival(moving, arden, FARPOINT) - seen;
    Assert::AreEqual(33.7, unknownSpeed.InSeconds() / 60.0, 0.05);
    Assert::IsTrue(unknownSpeed == SimDuration::SecondsRoundedUp(std::sqrt(2.0 * 20'000.0 * KM / G)));

    // Seen at rest there, it must accelerate and brake: twice the square root of d over g.
    CommonLogic::TrackReport atRest = moving;
    atRest.velocityMetersPerSecond = BodyVelocityAt(arden, FARPOINT, at);
    const SimDuration fromRest = CommonLogic::EarliestArrival(atRest, arden, FARPOINT) - seen;
    Assert::IsTrue(fromRest == SimDuration::SecondsRoundedUp(2.0 * std::sqrt(20'000.0 * KM / G)));
  }
};

// The owner's answer of 5 December 2026 on situation 1, and what the engine measures it from.
TEST_CLASS(InboundTests)
{
public:
  // A held track is carried on to now: its burn goes on, and the report reads as seen now.
  TEST_METHOD(AHeldBurnIsCarriedOnToNow)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {0.5 * AU, 0.0});
    report.velocityMetersPerSecond = {100'000.0, 0.0};
    report.accelerationMetersPerSecondSquared = {G, 0.0};
    report.brightness = Brightness::HardBurn;

    const SimTime now = seen + SimDuration::Seconds(100);
    const CommonLogic::TrackReport projected = CommonLogic::ReportAt(report, now, arden, HALLA, HomeArray());
    Assert::IsTrue(projected.lightLeft == now);
    AreClose(CommonLogic::AssessTrack(report, now, arden, HomeArray()).positionMeters, projected.positionMeters, 1e-6);
    AreClose({100'000.0 + G * 100.0, 0.0}, projected.velocityMetersPerSecond, 1e-6);
    AreClose({G, 0.0}, projected.accelerationMetersPerSecondSquared, 0.0);

    // Nothing is projected backwards.
    const CommonLogic::TrackReport same = CommonLogic::ReportAt(report, seen, arden, HALLA, HomeArray());
    Assert::IsTrue(same.lightLeft == seen);
    AreClose(report.positionMeters, same.positionMeters, 0.0);
  }

  // A braking contact, carried past the end of its braking, is at rest where it stopped.
  TEST_METHOD(ABrakingContactCarriedOnIsAtRestWhereItStopped)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {0.5 * AU, 0.0});
    report.velocityMetersPerSecond = {-200'000.0, 0.0};
    report.accelerationMetersPerSecondSquared = {G, 0.0};
    report.brightness = Brightness::HardBurn;
    report.braking = true;

    const CommonLogic::TrackAssessment held = CommonLogic::AssessTrack(report, seen, arden, HomeArray());
    Assert::IsTrue(held.stopMeters.has_value());
    const CommonLogic::TrackReport projected = CommonLogic::ReportAt(report, seen + SimDuration::Days(1), arden, HALLA, HomeArray());
    AreClose(held.stopMeters.value_or(Vec2{}), projected.positionMeters, 1e-3);
    AreClose({}, projected.accelerationMetersPerSecondSquared, 0.0);
  }

  // At a settlement means within a kilometer of it when the light left.
  TEST_METHOD(AContactWithinAKilometerIsAtTheSettlement)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    Assert::IsTrue(CommonLogic::IsAt(ReportFromHalla(arden, seen, {0.9 * KM, 0.0}), arden, HALLA));
    Assert::IsFalse(CommonLogic::IsAt(ReportFromHalla(arden, seen, {1.1 * KM, 0.0}), arden, HALLA));
  }

  // A contact seen at rest can arrive and stop in 2·√(d/g): inside a day's reach it is inbound, and
  // a quarter further out it is not. At the settlement, moving away or coasting out of reach, it is
  // not inbound.
  TEST_METHOD(AContactIsInboundOnlyWithinADaysReach)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    const double halfDaySeconds = CommonLogic::INBOUND_REACH_HOURS * 3'600.0 / 2.0;
    const double reachMeters = G * halfDaySeconds * halfDaySeconds;
    const Vec2 hallaVelocity = BodyVelocityAt(arden, HALLA, seen.InSeconds());
    const auto inbound = [&](Vec2 _offsetMeters, Vec2 _relativeVelocity)
    {
      CommonLogic::Track track;
      CommonLogic::TrackReport report = ReportFromHalla(arden, seen, _offsetMeters);
      report.velocityMetersPerSecond = hallaVelocity + _relativeVelocity;
      track.readings.push_back({report, seen});
      return CommonLogic::IsInbound(track, seen, arden, HALLA, HomeArray());
    };

    Assert::IsTrue(inbound({0.8 * reachMeters, 0.0}, {}));
    Assert::IsFalse(inbound({1.25 * reachMeters, 0.0}, {}));
    Assert::IsFalse(inbound({}, {}));
    Assert::IsFalse(inbound({0.8 * reachMeters, 0.0}, {10'000.0, 0.0}));
    Assert::IsTrue(inbound({0.8 * reachMeters, 0.0}, {-10'000.0, 0.0}));
  }

  // A contact last seen burning straight for Halla threatens it while it is held, and while dark
  // inside the hard-burn reach of 10 AU, where it is bounded. Seen dark beyond that reach it is lost,
  // and a lost contact is inbound to nothing: the line it was last seen on says nothing of where it
  // is (MvpPlan 3.5).
  TEST_METHOD(ALostContactIsNotInbound)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    const auto report = [&](double _distanceAu, bool _inView)
    {
      CommonLogic::TrackReport burning = ReportFromHalla(arden, seen, {_distanceAu * AU, 0.0});
      burning.velocityMetersPerSecond = {-1'000'000.0, 0.0};
      burning.accelerationMetersPerSecondSquared = {-G, 0.0};
      burning.brightness = Brightness::HardBurn;
      burning.inView = _inView;
      return burning;
    };
    const auto inbound = [&](const CommonLogic::TrackReport& _report, SimTime _at)
    {
      CommonLogic::Track track;
      track.readings.push_back({_report, seen});
      return CommonLogic::IsInbound(track, _at, arden, HALLA, HomeArray());
    };
    const SimTime anHourOn = seen + SimDuration::Hours(1);

    Assert::IsTrue(inbound(report(12.0, true), anHourOn));
    Assert::IsTrue(CommonLogic::AssessTrack(report(9.0, false), anHourOn, arden, HomeArray()).state == TrackState::Bounded);
    Assert::IsTrue(inbound(report(9.0, false), anHourOn));
    Assert::IsTrue(CommonLogic::AssessTrack(report(12.0, false), anHourOn, arden, HomeArray()).state == TrackState::Lost);
    Assert::IsFalse(inbound(report(12.0, false), anHourOn));
  }

  // C-08: a bounded contact is judged where its last seen line has carried it, not at the nearest
  // point of its circle. Eight days after the Home array last saw it, dark at rest a tenth of an AU
  // beyond the reach of its circle, the circle's nearest point would arrive at Halla within the day,
  // yet the contact is not inbound. One that went dark an hour ago 3 AU out, burning on a course for
  // Halla, is bounded too, and its line keeps it inbound.
  TEST_METHOD(ABoundedContactIsJudgedOnItsLineAndNotItsCircle)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    const SimTime later = seen + SimDuration::Days(8);
    const auto dark = [&](double _distanceMeters)
    {
      CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {_distanceMeters, 0.0});
      report.velocityMetersPerSecond = BodyVelocityAt(arden, HALLA, later.InSeconds()); // at rest with Halla when it is read
      report.brightness = Brightness::Coasting;
      report.inView = false;
      return report;
    };
    const auto inbound = [&](const CommonLogic::TrackReport& _report)
    {
      CommonLogic::Track track;
      track.readings.push_back({_report, seen});
      return CommonLogic::IsInbound(track, later, arden, HALLA, HomeArray());
    };

    // The circle's radius after eight days, whatever its centre.
    const double radius = CommonLogic::AssessTrack(dark(5.0 * AU), later, arden, HomeArray()).uncertaintyMeters;
    const double distance = radius + 0.1 * AU;
    Assert::IsTrue(distance > CommonLogic::HOME_ARRAY_LOW_BURN_REACH_AU * AU && distance < CommonLogic::HOME_ARRAY_HARD_BURN_REACH_AU * AU,
                   L"The contact is not where only a hard burn would be seen.");

    const CommonLogic::TrackReport atRest = dark(distance);
    Assert::IsTrue(CommonLogic::AssessTrack(atRest, later, arden, HomeArray()).state == TrackState::Bounded,
                   L"The contact at rest is not bounded.");
    const CommonLogic::TrackReport nearest = CommonLogic::ReportAt(atRest, later, arden, HALLA, HomeArray());
    Assert::IsTrue(CommonLogic::EarliestArrival(nearest, arden, HALLA) - later < SimDuration::Hours(CommonLogic::INBOUND_REACH_HOURS),
                   L"The circle's nearest point could not arrive within the day.");
    Assert::IsFalse(CommonLogic::IsAt(nearest, arden, HALLA) || CommonLogic::MovingAway(nearest, arden, HALLA),
                    L"The circle's nearest point is at Halla or moving away.");
    Assert::IsFalse(inbound(atRest), L"A contact at rest was read as inbound on its circle.");

    CommonLogic::TrackReport closing = ReportFromHalla(arden, seen, {3.0 * AU, 0.0});
    closing.velocityMetersPerSecond = {-1'000'000.0, 0.0};
    closing.accelerationMetersPerSecondSquared = {-G, 0.0};
    closing.brightness = Brightness::HardBurn;
    closing.inView = false;
    const SimTime anHourOn = seen + SimDuration::Hours(1);
    Assert::IsTrue(CommonLogic::AssessTrack(closing, anHourOn, arden, HomeArray()).state == TrackState::Bounded,
                   L"The closing contact is not bounded.");
    CommonLogic::Track track;
    track.readings.push_back({closing, seen});
    Assert::IsTrue(CommonLogic::IsInbound(track, anHourOn, arden, HALLA, HomeArray()),
                   L"A contact closing on its line was not read as inbound.");
  }

  // D444: a contact dark on a line that keeps it within a day's reach of Halla threatens it for as long as
  // the longest dark flight a raid makes, and no longer. One held in view threatens it however long its
  // steady course goes unreported.
  TEST_METHOD(AContactUnseenLongerThanAnyFlightThreatensNothing)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    const auto because = [&](SimDuration _unseen, bool _inView)
    {
      const SimTime at = seen + _unseen;
      // At a twentieth of an AU from Halla when it is judged, closing slowly on the line it was last seen on.
      const Vec2 velocity = BodyVelocityAt(arden, HALLA, at.InSeconds()) + Vec2{-100.0, 0.0};
      CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {});
      report.positionMeters = arden.BodyPositionAt(HALLA, at.InSeconds()) + Vec2{0.05 * AU, 0.0} - velocity * _unseen.InSeconds();
      report.velocityMetersPerSecond = velocity;
      report.brightness = Brightness::Coasting;
      report.inView = _inView;
      CommonLogic::Track track;
      track.readings.push_back({report, seen});
      return CommonLogic::NotInboundBecause(track, at, arden, HALLA, HomeArray());
    };
    const SimDuration longest = SimDuration::Days(CommonLogic::INBOUND_UNSEEN_DAYS);
    Assert::IsFalse(because(SimDuration::Days(2), false).has_value());
    Assert::IsFalse(because(longest, false).has_value());
    Assert::IsTrue(because(longest + SimDuration::Hours(1), false) == CommonLogic::SituationEnd::Lost);
    Assert::IsFalse(because(longest + SimDuration::Hours(1), true).has_value());
  }

  // A-15: why a contact no longer threatens, by the same rule. Inbound, it has no reason. At Halla it
  // arrived; seen moving away, or at rest beyond a day's reach, it turned away; out of all cover it is
  // lost, and so is a dark one whose last seen line no longer threatens, which says nothing of where
  // it went.
  TEST_METHOD(WhyAContactNoLongerThreatens)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime seen = SimTime::Start() + SimDuration::Hours(1);
    const double halfDaySeconds = CommonLogic::INBOUND_REACH_HOURS * 3'600.0 / 2.0;
    const double reachMeters = G * halfDaySeconds * halfDaySeconds;
    const Vec2 hallaVelocity = BodyVelocityAt(arden, HALLA, seen.InSeconds());
    const auto because = [&](const CommonLogic::TrackReport& _report, SimTime _at)
    {
      CommonLogic::Track track;
      track.readings.push_back({_report, seen});
      const std::optional<CommonLogic::SituationEnd> why = CommonLogic::NotInboundBecause(track, _at, arden, HALLA, HomeArray());
      Assert::AreEqual(!why.has_value(), CommonLogic::IsInbound(track, _at, arden, HALLA, HomeArray()));
      return why;
    };
    const auto held = [&](Vec2 _offsetMeters, Vec2 _relativeVelocity)
    {
      CommonLogic::TrackReport report = ReportFromHalla(arden, seen, _offsetMeters);
      report.velocityMetersPerSecond = hallaVelocity + _relativeVelocity;
      return because(report, seen);
    };
    using CommonLogic::SituationEnd;

    Assert::IsFalse(held({0.8 * reachMeters, 0.0}, {}).has_value());
    Assert::IsTrue(held({}, {}) == SituationEnd::Arrived);
    Assert::IsTrue(held({0.8 * reachMeters, 0.0}, {10'000.0, 0.0}) == SituationEnd::TurnedAway);
    Assert::IsTrue(held({1.25 * reachMeters, 0.0}, {}) == SituationEnd::TurnedAway);

    const auto dark = [&](double _distanceAu, double _speedAway)
    {
      CommonLogic::TrackReport report = ReportFromHalla(arden, seen, {_distanceAu * AU, 0.0});
      report.velocityMetersPerSecond = {_speedAway, 0.0};
      report.accelerationMetersPerSecondSquared = {_speedAway > 0.0 ? G : -G, 0.0};
      report.brightness = Brightness::HardBurn;
      report.inView = false;
      return report;
    };
    const SimTime anHourOn = seen + SimDuration::Hours(1);
    Assert::IsTrue(because(dark(12.0, -1'000'000.0), anHourOn) == SituationEnd::Lost);
    Assert::IsTrue(CommonLogic::AssessTrack(dark(9.0, 1'000'000.0), anHourOn, arden, HomeArray()).state == TrackState::Bounded);
    Assert::IsTrue(because(dark(9.0, 1'000'000.0), anHourOn) == SituationEnd::Lost);
    Assert::IsFalse(because(dark(9.0, -1'000'000.0), anHourOn).has_value());
  }
};

} // namespace CommonLogicTests
