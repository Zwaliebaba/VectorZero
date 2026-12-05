#include "pch.h"

#include "Flight.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <cstdint>
#include <optional>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::RAIDER_EMPIRE;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 14;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId ASHFALL{5};
constexpr BodyId PALE_HARBOR{6};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

/// The last reading the seat has heard of _pool, or none.
[[nodiscard]] const CommonLogic::PoolReading* PoolHeard(const GameLogic::RulersDesk& _desk, std::uint32_t _pool)
{
  for (const CommonLogic::PoolReading& reading : _desk.universe.View(_desk.seat).Pools())
  {
    if (reading.report.pool == _pool)
    {
      return &reading;
    }
  }
  return nullptr;
}

} // namespace

// MvpPlan S4.10: a region more than one light-hour from the seat reports once a day, at 07:00, and
// anything with a clock breaks through at once (D51).
TEST_CLASS(SummaryTests)
{
public:
  // A raider of 12 that docks at Pale Harbor sends the Pale Guard inside the walls and starts the
  // clock. The seat hears of it when the light of it arrives, five hours on, and not in a summary:
  // a summary carries tracks and stores, never a settlement's news.
  TEST_METHOD(AnAssaultAtThePaleIsReportedAtOnce)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const std::optional<ForceId> raider = universe.AddForceInFlight(RAIDER_EMPIRE, 12, ASHFALL, PALE_HARBOR, SimTime::Start(), ONE_G);
    Assert::IsTrue(raider.has_value() && universe.SetHome(*raider, ASHFALL));
    const std::optional<CommonLogic::Flight>& flight = universe.Truth().ForceAt(raider.value_or(ForceId{})).flight;
    Assert::IsTrue(flight.has_value());
    const SimTime docks = flight.value_or(CommonLogic::Flight{}).arrival;

    static_cast<void>(universe.AdvanceTo(docks + SimDuration::Hours(8)));
    const std::optional<SimTime> since = universe.Truth().SettlementAt(desk.paleHarbor).siegeSince;
    Assert::IsTrue(since.has_value());
    const CommonLogic::SettlementReading* heard = universe.View(desk.seat).FindSettlement(PALE_HARBOR);
    Assert::IsTrue(heard != nullptr && heard->report.siegeSince == since);
    const double hoursAfter = (heard->received - since.value_or(SimTime::Start())).InHours();
    Assert::IsTrue(hoursAfter > 4.0 && hoursAfter < 6.0);
  }

  // The Pale's stores reach the seat in the Pale's summary, sent at 07:00 and heard five hours on.
  // Home, a few light-minutes from the seat, sends none.
  TEST_METHOD(AFarRegionsSummaryCarriesItsStores)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SimTime summary = SimTime::Start() + SimDuration::Days(1);

    static_cast<void>(universe.AdvanceTo(summary + SimDuration::Hours(4)));
    const CommonLogic::PoolReading* early = PoolHeard(desk, desk.palePropellant);
    Assert::IsTrue(early == nullptr || early->asOf < summary);

    static_cast<void>(universe.AdvanceTo(summary + SimDuration::Hours(6)));
    for (const std::uint32_t pool : {desk.paleMaterials, desk.palePropellant})
    {
      const CommonLogic::PoolReading* heard = PoolHeard(desk, pool);
      Assert::IsTrue(heard != nullptr && heard->asOf == summary);
      Assert::AreEqual(5.0, (heard->received - summary).InHours(), 0.5);
    }
    for (const std::uint32_t pool : {desk.homeMaterials, desk.homePropellant})
    {
      const CommonLogic::PoolReading* heard = PoolHeard(desk, pool);
      Assert::IsTrue(heard == nullptr || heard->asOf != summary);
    }
  }
};

} // namespace GameLogicTests
