#include "pch.h"

#include "Flight.h"
#include "LightDelay.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::PlaceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::PLAYER_EMPIRE;
using GameLogic::RAIDER_EMPIRE;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261204;
constexpr std::uint64_t STREAM = 3;

constexpr double AU = CommonLogic::METERS_PER_AU;
constexpr double KM = CommonLogic::METERS_PER_KILOMETER;
constexpr double LIGHT = CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};
constexpr BodyId PALE_HARBOR{6};
constexpr BodyId FARPOINT{7};

constexpr std::int32_t RAIDER_POINTS = 3;

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

[[nodiscard]] ForceId Raider(GameLogic::Universe& _universe, BodyId _from, BodyId _to, SimTime _departure,
                             const CommonLogic::FlightProfile& _profile)
{
  const std::optional<ForceId> raider = _universe.AddForceInFlight(RAIDER_EMPIRE, RAIDER_POINTS, _from, _to, _departure, _profile);
  if (!raider.has_value())
  {
    throw std::logic_error("A raider's flight could not be planned.");
  }
  return *raider;
}

[[nodiscard]] const CommonLogic::Flight& FlightOf(const GameLogic::World& _world, ForceId _force)
{
  const std::optional<CommonLogic::Flight>& flight = _world.ForceAt(_force).flight;
  if (!flight.has_value())
  {
    throw std::logic_error("The force is not in flight.");
  }
  return *flight;
}

[[nodiscard]] const CommonLogic::PlaceView& ViewOf(const GameLogic::Universe& _universe, PlaceId _place)
{
  return _universe.Truth().PlaceAt(_place).view;
}

[[nodiscard]] double DistanceFrom(const GameLogic::Universe& _universe, ForceId _force, BodyId _body, double _timeSeconds)
{
  return CommonLogic::Distance(_universe.Truth().ForceStateAt(_force, _timeSeconds).positionMeters,
                               _universe.System().BodyPositionAt(_body, _timeSeconds));
}

/// The moment between _from and _to at which _force, closing on _body, is _meters from it.
[[nodiscard]] SimTime WhenAt(const GameLogic::Universe& _universe, ForceId _force, BodyId _body, double _meters, SimTime _from, SimTime _to)
{
  std::int64_t low = _from.InMilliseconds();
  std::int64_t high = _to.InMilliseconds();
  while (high - low > 1)
  {
    const std::int64_t middle = low + (high - low) / 2;
    if (DistanceFrom(_universe, _force, _body, static_cast<double>(middle) / 1'000.0) > _meters)
    {
      low = middle;
    }
    else
    {
      high = middle;
    }
  }
  return SimTime::Milliseconds(high);
}

/// Advances _universe an hour at a time until _view holds _contact, and returns its first reading.
[[nodiscard]] CommonLogic::TrackReading FirstSighting(GameLogic::Universe& _universe, PlaceId _place, ForceId _contact, SimDuration _limit)
{
  const SimTime end = _universe.Now() + _limit;
  while (_universe.Now() < end)
  {
    static_cast<void>(_universe.AdvanceTo(_universe.Now() + SimDuration::Hours(1)));
    if (const CommonLogic::Track* track = ViewOf(_universe, _place).Find(_contact))
    {
      return track->Current();
    }
  }
  throw std::logic_error("The contact was never seen.");
}

[[nodiscard]] GameLogic::Universe SaveAndLoad(const GameLogic::Universe& _universe)
{
  NeuronCore::SaveArchive written = _universe.Save();
  auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
  std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
  if (!loaded.has_value())
  {
    throw std::logic_error("A save this build wrote was refused.");
  }
  return *loaded;
}

} // namespace

// MvpPlan S3.1 to S3.3: sensors, messages, and what each place knows.
TEST_CLASS(WorldTests)
{
public:
  // A raider coming in from the Pale at 1 g is braking hard when it crosses 10 AU from Home.
  TEST_METHOD(AHardBurnIsFirstSeenAtTenAstronomicalUnitsByTheHomeArray)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId home = universe.AddRegion(PLAYER_EMPIRE, HALLA);
    Assert::IsTrue(universe.AddSensor(PLAYER_EMPIRE, HALLA, home, GameLogic::HomeArrayReach()).has_value());
    const ForceId raider = Raider(universe, FARPOINT, HALLA, SimTime::Start() - SimDuration::Days(10), ONE_G);

    const CommonLogic::TrackReading first = FirstSighting(universe, home, raider, SimDuration::Days(3));
    const double seenAt =
      CommonLogic::Distance(first.report.positionMeters, universe.System().BodyPositionAt(HALLA, first.received.InSeconds()));
    Assert::IsTrue(seenAt <= 10.0 * AU);
    Assert::IsTrue(seenAt > 9.999 * AU); // within the sweep in which it crossed
    Assert::IsTrue(first.report.brightness == CommonLogic::Brightness::HardBurn);
    Assert::IsTrue(first.report.braking);

    // Its light left it as long before the sweep as light takes to cover the distance.
    Assert::AreEqual(seenAt / LIGHT, (first.received - first.report.lightLeft).InSeconds(), 0.002);
  }

  // The Home array sees a dark ship at 200,000 km: not at 300,000, and at 150,000.
  TEST_METHOD(ACoastingShipIsUnseenAtThreeHundredThousandKilometersAndSeenAtOneHundredFifty)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId home = universe.AddRegion(PLAYER_EMPIRE, HALLA);
    Assert::IsTrue(universe.AddSensor(PLAYER_EMPIRE, HALLA, home, GameLogic::HomeArrayReach()).has_value());
    const CommonLogic::FlightProfile darkRun = {CommonLogic::MILLI_G_PER_G, SimDuration::Minutes(10)};
    const ForceId raider = Raider(universe, BRASK, HALLA, SimTime::Start(), darkRun);

    const CommonLogic::Flight& flight = FlightOf(universe.Truth(), raider);
    const SimTime coastFrom = flight.departure + SimDuration::Minutes(11);
    const SimTime coastTo = flight.arrival - SimDuration::Minutes(11);
    const SimTime at300 = WhenAt(universe, raider, HALLA, 300'000.0 * KM, coastFrom, coastTo);
    const SimTime at150 = WhenAt(universe, raider, HALLA, 150'000.0 * KM, coastFrom, coastTo);

    // It was seen burning as it left Brask, and lost when its drive cut.
    static_cast<void>(universe.AdvanceTo(at300));
    const CommonLogic::Track* track = ViewOf(universe, home).Find(raider);
    Assert::IsTrue(track != nullptr);
    Assert::IsFalse(track->Current().report.inView);

    static_cast<void>(universe.AdvanceTo(at150));
    const CommonLogic::TrackReport& seen = ViewOf(universe, home).Find(raider)->Current().report;
    Assert::IsTrue(seen.inView);
    Assert::IsTrue(seen.brightness == CommonLogic::Brightness::Coasting);
    Assert::AreEqual(0, seen.strengthLowPoints); // a dark contact shows no strength
  }

  // Half a second after a raider docks at Farpoint, the light reaching Pale Harbor, a light-second
  // away, left it still braking: it is seen burning, not passed over as docked (ADR-009).
  TEST_METHOD(AShipJustArrivedIsSeenAsItWasWhileItsLightIsOnTheWay)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const ForceId raider = Raider(universe, PALE_HARBOR, FARPOINT, SimTime::Start(), ONE_G);
    const SimTime arrival = FlightOf(universe.Truth(), raider).arrival;

    // A sensor sweeps every ten seconds from when it is added: so one sweep falls half a second
    // after the arrival.
    const SimTime sweep = arrival + SimDuration::Milliseconds(500);
    Assert::IsTrue(universe.AdvanceTo(sweep - SimDuration::Seconds(10)));
    const PlaceId pale = universe.AddRegion(PLAYER_EMPIRE, PALE_HARBOR);
    const std::optional<CommonLogic::SensorId> sensor = universe.AddSensor(PLAYER_EMPIRE, PALE_HARBOR, pale, GameLogic::PaleHarborReach());
    Assert::IsTrue(sensor.has_value());
    Assert::IsTrue(universe.AdvanceTo(sweep));

    const std::vector<GameLogic::Sighting>& inView = universe.Truth().SensorAt(sensor.value_or(CommonLogic::SensorId{})).inView;
    Assert::AreEqual(std::size_t{1}, inView.size());
    const CommonLogic::TrackReport& seen = inView.front().lastSeen;
    Assert::IsTrue(seen.lightLeft < arrival);
    Assert::IsTrue(seen.brightness == CommonLogic::Brightness::HardBurn);
    Assert::IsTrue(seen.braking);
  }

  // A sweep reports only what changes: a day of steady burn is one message, not 8,640.
  TEST_METHOD(AContactThatBurnsSteadilyForADayIsOneMessage)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId home = universe.AddRegion(PLAYER_EMPIRE, HALLA);
    Assert::IsTrue(universe.AddSensor(PLAYER_EMPIRE, HALLA, home, GameLogic::HomeArrayReach()).has_value());
    const ForceId raider = Raider(universe, VESPER_WORKS, HALLA, SimTime::Start(), ONE_G);

    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(1)));
    Assert::AreEqual(std::uint64_t{1}, universe.Truth().MessagesSent());

    const CommonLogic::TrackReport& report = ViewOf(universe, home).Find(raider)->Current().report;
    Assert::IsTrue(report.inView && report.brightness == CommonLogic::Brightness::HardBurn && !report.braking);
    Assert::IsTrue(report.strengthLowPoints <= RAIDER_POINTS && RAIDER_POINTS <= report.strengthHighPoints);
    Assert::AreEqual(2, report.strengthHighPoints - report.strengthLowPoints);
  }

  // MvpPlan S3.2, S3.3 and S4.10: a sighting at Vesper Works is in Vesper's view at once, in the view
  // of a seat at Halla 20 minutes later, and in a far seat's view only by way of the daily summary.
  TEST_METHOD(ARaiderSightedByVesperWorksReachesEachViewInItsTurn)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId vesper = universe.AddRegion(PLAYER_EMPIRE, VESPER_WORKS);
    Assert::IsTrue(universe.AddSensor(PLAYER_EMPIRE, VESPER_WORKS, vesper, GameLogic::VesperWorksReach()).has_value());
    const std::optional<CommonLogic::SeatId> atHalla = universe.AddSeat(PLAYER_EMPIRE, HALLA);
    const std::optional<CommonLogic::SeatId> atPaleHarbor = universe.AddSeat(PLAYER_EMPIRE, PALE_HARBOR);
    Assert::IsTrue(atHalla.has_value() && atPaleHarbor.has_value());
    const CommonLogic::SeatId hallaSeat = atHalla.value_or(CommonLogic::SeatId{});
    const CommonLogic::SeatId paleSeat = atPaleHarbor.value_or(CommonLogic::SeatId{});
    const ForceId raider = Raider(universe, ASHFALL, VESPER_WORKS, SimTime::Start(), ONE_G);

    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(1)));
    const CommonLogic::Track* atVesper = ViewOf(universe, vesper).Find(raider);
    Assert::IsTrue(atVesper != nullptr);
    const SimTime sighted = atVesper->Current().received;
    Assert::IsTrue(sighted <= SimTime::Start() + SimDuration::Seconds(20));
    Assert::IsTrue(universe.View(hallaSeat).Find(raider) == nullptr); // Vesper knows what the seat does not yet

    static_cast<void>(universe.AdvanceTo(sighted + SimDuration::Minutes(25)));
    const CommonLogic::Track* atSeat = universe.View(hallaSeat).Find(raider);
    Assert::IsTrue(atSeat != nullptr);
    Assert::AreEqual(20.0, (atSeat->Current().received - sighted).InSeconds() / 60.0, 2.0);
    Assert::IsTrue(universe.View(paleSeat).Find(raider) == nullptr);

    // The Pale is five light-hours from Vesper, more than one: a track change reaches it only in
    // Vesper's daily summary, sent at 07:00 on Tuesday (S4.10).
    static_cast<void>(universe.AdvanceTo(sighted + SimDuration::Hours(6)));
    Assert::IsTrue(universe.View(paleSeat).Find(raider) == nullptr);
    const SimTime summary = SimTime::Start() + SimDuration::Days(1);
    static_cast<void>(universe.AdvanceTo(summary + SimDuration::Hours(6)));
    const CommonLogic::Track* atSecondSeat = universe.View(paleSeat).Find(raider);
    Assert::IsTrue(atSecondSeat != nullptr);
    Assert::AreEqual(5.0, (atSecondSeat->Current().received - summary).InHours(), 0.5);
  }

  // A sensor does not track its own empire's forces: they report, and that comes with orders.
  TEST_METHOD(ASensorDoesNotTrackItsOwnEmpire)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId home = universe.AddRegion(PLAYER_EMPIRE, HALLA);
    Assert::IsTrue(universe.AddSensor(PLAYER_EMPIRE, HALLA, home, GameLogic::HomeArrayReach()).has_value());
    Assert::IsTrue(universe.AddForceInFlight(PLAYER_EMPIRE, 2, BRASK, HALLA, SimTime::Start(), ONE_G).has_value());

    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(2)));
    Assert::AreEqual(std::uint64_t{0}, universe.Truth().MessagesSent());
  }

  // MvpPlan section 12: the seat is aboard the court ship, 2 light-minutes from Vesper and about
  // 18 from Halla, and the court ship arrives on Tuesday at 07:00.
  TEST_METHOD(TheRulersDeskIsTheWorldOfSectionTwelve)
  {
    const GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    const GameLogic::World& world = desk.universe.Truth();
    Assert::AreEqual(std::size_t{6}, world.ForceCount());
    Assert::AreEqual(std::size_t{4}, world.SensorCount());
    Assert::AreEqual(std::size_t{10}, world.PlaceCount()); // three regions, six commanders and the seat
    Assert::AreEqual(std::size_t{6}, desk.universe.PoolCount());

    const SimTime tuesday = SimTime::Start() + SimDuration::Days(1);
    Assert::AreEqual(0.0, (FlightOf(world, desk.courtShip).arrival - tuesday).InSeconds(), 0.002);
    Assert::AreEqual(0.0, (FlightOf(world, desk.relief).arrival - (tuesday + SimDuration::Days(2))).InSeconds(), 0.002);

    const CommonLogic::Vec2 seat = world.PlacePositionAt(world.SeatPlace(desk.seat), 0.0);
    const CommonLogic::StarSystem& arden = desk.universe.System();
    Assert::AreEqual(2.0, CommonLogic::Distance(seat, arden.BodyPositionAt(VESPER_WORKS, 0.0)) / LIGHT / 60.0, 0.1);
    Assert::AreEqual(18.0, CommonLogic::Distance(seat, arden.BodyPositionAt(HALLA, 0.0)) / LIGHT / 60.0, 1.0);
    Assert::AreEqual(std::size_t{4}, desk.universe.View(desk.seat).Cover().size());
  }

  // ADR-009's check: every reading in every view arrived no sooner than light could have carried it
  // from the contact to the place, by way of the sensor that saw it. Light from the contact at its
  // retarded position reaches the sensor, and the report reaches the place, so the straight line is
  // never longer than the path.
  TEST_METHOD(NothingIsKnownSoonerThanLightCouldCarryIt)
  {
    for (const std::int32_t scale : {100, 500})
    {
      GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM, scale);
      GameLogic::Universe& universe = desk.universe;
      static_cast<void>(Raider(universe, ASHFALL, VESPER_WORKS, SimTime::Start() + SimDuration::Hours(1), ONE_G));
      static_cast<void>(Raider(universe, FARPOINT, HALLA, SimTime::Start() - SimDuration::Days(10), ONE_G));
      const CommonLogic::FlightProfile darkRun = {CommonLogic::MILLI_G_PER_G, SimDuration::Minutes(20)};
      static_cast<void>(Raider(universe, PALE_HARBOR, FARPOINT, SimTime::Start() + SimDuration::Hours(2), darkRun));

      std::size_t readings = 0;
      for (int hour = 1; hour <= 24; ++hour)
      {
        static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(hour)));
        const GameLogic::World& world = universe.Truth();
        for (std::size_t index = 0; index < world.PlaceCount(); ++index)
        {
          const PlaceId place{static_cast<std::uint16_t>(index)};
          for (const CommonLogic::Track& track : world.PlaceAt(place).view.Tracks())
          {
            for (const CommonLogic::TrackReading& reading : track.readings)
            {
              const double straightLine =
                CommonLogic::Distance(reading.report.positionMeters, world.PlacePositionAt(place, reading.received.InSeconds()));
              const double light = CommonLogic::ScaledLightSeconds(straightLine, scale);
              Assert::IsTrue((reading.received - reading.report.lightLeft).InSeconds() >= light);
              ++readings;
            }
          }
        }
      }
      Assert::IsTrue(readings > 100); // every region and the seat heard of the raiders, many times over
    }
  }

  // ADR-005 and ADR-006 for the world: saving, loading and catching up gives the same state as
  // running straight through, with sightings, messages in flight and a strength band drawn.
  TEST_METHOD(AWorldSavedAndLoadedCatchesUpToTheSameState)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& straight = desk.universe;
    const ForceId raider = Raider(straight, ASHFALL, VESPER_WORKS, SimTime::Start() + SimDuration::Hours(1), ONE_G);
    static_cast<void>(raider);

    // The Home array, 20 light-minutes away, sees the burn at about 01:20, and its region's relay to
    // the seat aboard the court ship, 18 light-minutes from Halla, is still on its way at 01:25.
    static_cast<void>(straight.AdvanceTo(SimTime::Start() + SimDuration::Hours(1) + SimDuration::Minutes(25)));
    Assert::IsTrue(straight.Truth().MessagesInFlight() > 0);
    GameLogic::Universe loaded = SaveAndLoad(straight);
    Assert::IsTrue(loaded.Save().Bytes() == straight.Save().Bytes());

    const SimTime end = SimTime::Start() + SimDuration::Hours(8);
    static_cast<void>(straight.AdvanceTo(end));
    static_cast<void>(loaded.AdvanceTo(end));
    Assert::AreEqual(straight.StateHash(), loaded.StateHash());
    Assert::IsTrue(straight.View(desk.seat).Find(raider) != nullptr);
  }
};

} // namespace GameLogicTests
