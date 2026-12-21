#include "pch.h"

#include "Arden.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Trip.h"
#include "Tuning.h"
#include "Units.h"
#include "Vec2.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Trip;
using CommonLogic::TripKind;
using CommonLogic::Vec2;

namespace GameLogicTests
{

namespace
{

constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};
constexpr std::size_t TRIP_BYTES = 1 + 2 + 2 + 8 + 8 + 8 + 8 + 8 + 8 + 4;

} // namespace

// A shadow's or a scout's trip out past a point and home (D415, ADR-088), as CommonLogic plans it.
TEST_CLASS(TripTests)
{
public:
  // A point further than its thrust takes it by the pass is passed as far towards it as it gets: it
  // burns at its full thrust all the way out, and so the flight home takes as long as the flight out.
  TEST_METHOD(APointBeyondItsThrustIsPassedAsFarAsItGets)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    const SimTime departure = SimTime::Start() + SimDuration::Hours(3);
    const SimTime passes = departure + SimDuration::Hours(1);
    const Vec2 beyond = arden.BodyPositionAt(VESPER_WORKS, passes.InSeconds()) + Vec2{1e12, 0.0};
    const std::optional<Trip> trip =
      CommonLogic::PlanTrip(arden, TripKind::Shadow, 0, VESPER_WORKS, departure, passes, beyond, CommonLogic::MILLI_G_PER_G);
    Assert::IsTrue(trip.has_value());
    if (!trip.has_value())
    {
      return;
    }
    const double g = CommonLogic::AccelerationMetersPerSecondSquared(CommonLogic::MILLI_G_PER_G);
    Assert::AreEqual(0.5 * g * 3600.0 * 3600.0, trip->passMeters, 1e-3);
    Assert::AreEqual(g, trip->OutboundAccelerationMetersPerSecondSquared(), 1e-9);
    Assert::AreEqual(1.0, trip->direction.x, 1e-6);
    Assert::IsTrue(trip->lands == departure + SimDuration::Hours(4));
  }

  // A scout at each of the three thrusts passes Ashfall where Ashfall is at the moment it passes, and
  // lands at or just before four times its time out: never after it.
  TEST_METHOD(AScoutPassesItsTargetAndLandsByFourTimesItsTimeOut)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    for (const std::int32_t thrust : CommonLogic::OPERATION_THRUSTS_MILLI_G)
    {
      const SimTime departure = SimTime::Start() + SimDuration::Hours(7);
      const std::optional<Trip> trip = CommonLogic::PlanScoutTrip(arden, VESPER_WORKS, ASHFALL, departure, thrust);
      Assert::IsTrue(trip.has_value());
      if (!trip.has_value())
      {
        continue;
      }
      const double passes = trip->passes.InSeconds();
      Assert::AreEqual(0.0, Distance(trip->PositionAt(arden, passes), arden.BodyPositionAt(ASHFALL, passes)), 1.0);
      Assert::IsTrue(trip->OutboundAccelerationMetersPerSecondSquared() <= CommonLogic::AccelerationMetersPerSecondSquared(thrust));
      Assert::IsTrue(trip->lands <= departure + (trip->passes - departure) * std::int64_t{4});
      Assert::IsTrue(trip->lands > trip->TurnsForHome());
    }
    Assert::IsFalse(CommonLogic::PlanScoutTrip(arden, ASHFALL, ASHFALL, SimTime::Start(), CommonLogic::MILLI_G_PER_G).has_value());
  }

  // A trip is 57 bytes in a save, and reads back the same; bytes that are no trip are refused.
  TEST_METHOD(ATripSavesInFiftySevenBytes)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeArden();
    std::optional<Trip> trip = CommonLogic::PlanScoutTrip(arden, VESPER_WORKS, ASHFALL, SimTime::Start(), 300);
    Assert::IsTrue(trip.has_value());
    if (!trip.has_value())
    {
      return;
    }
    NeuronCore::SaveArchive writer = NeuronCore::SaveArchive::ForWriting();
    trip->Serialize(writer);
    Assert::AreEqual(TRIP_BYTES, writer.Bytes().size());

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    Trip read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(read == *trip);

    std::vector<std::byte> bytes = writer.Bytes();
    bytes[0] = std::byte{CommonLogic::TRIP_KIND_COUNT};
    auto badKind = NeuronCore::SaveArchive::ForReading(bytes);
    Trip refused;
    refused.Serialize(badKind);
    Assert::IsFalse(badKind.IsGood());
  }
};

} // namespace GameLogicTests
