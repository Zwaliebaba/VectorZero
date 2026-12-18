#include "pch.h"

#include "Arden.h"
#include "LightDelay.h"
#include "OpportunityOffer.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Units.h"
#include "Valen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

constexpr double KILOMETER = CommonLogic::METERS_PER_KILOMETER;
constexpr double AU = CommonLogic::METERS_PER_AU;
constexpr double SECONDS_PER_DAY = 86'400.0;

[[nodiscard]] CommonLogic::BodyId FindBody(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("No body of that name in Valen.");
  }
  return *body;
}

[[nodiscard]] CommonLogic::GroupId FindGroup(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<CommonLogic::GroupId> group = _system.FindGroup(_name);
  if (!group.has_value())
  {
    throw std::logic_error("No group of that name in Valen.");
  }
  return *group;
}

[[nodiscard]] double GroupDistanceMeters(const CommonLogic::StarSystem& _system, std::string_view _a, std::string_view _b, double _seconds)
{
  return CommonLogic::Distance(_system.GroupCenterAt(FindGroup(_system, _a), _seconds),
                               _system.GroupCenterAt(FindGroup(_system, _b), _seconds));
}

} // namespace

// SA.4 (D107, Game/Outpost-Modules.md 3.1): Valen's layout, with the distances 3.1 proposes.
TEST_CLASS(ValenTests)
{
public:
  TEST_METHOD(HoldsTheGroupsAndBodiesOfD107)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    Assert::AreEqual(std::size_t{3}, valen.GroupCount());
    Assert::AreEqual(std::size_t{4}, valen.BodyCount());
    const CommonLogic::GroupId hollin = FindGroup(valen, "Hollin");
    Assert::IsTrue(valen.BodyAt(FindBody(valen, "Cradle")).group == hollin);
    Assert::IsTrue(valen.BodyAt(FindBody(valen, "Veil")).group == hollin);
    Assert::IsTrue(valen.BodyAt(FindBody(valen, "Marrow")).group == FindGroup(valen, "Marrow"));
    Assert::IsTrue(valen.BodyAt(FindBody(valen, "Tessaly Reach")).group == FindGroup(valen, "Tessaly"));
  }

  // 3.1's table: Cradle–Veil 400,000 km, 3 h 33 at 1 g and 1.3 s of light; Hollin–Marrow 0.6 AU, five
  // light-minutes; Tessaly 34.8 AU, 4.8 light-hours, at the start. Before D195, as a run saved then
  // holds it, Cradle and Veil are fixed offsets and their separation is listed.
  TEST_METHOD(TheDistancesAreThoseOf31)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValenWithFixedMoons();
    const CommonLogic::BodyId cradle = FindBody(valen, "Cradle");
    const CommonLogic::BodyId veil = FindBody(valen, "Veil");

    const std::optional<double> separation = valen.SeparationMeters(cradle, veil);
    Assert::IsTrue(separation.has_value());
    Assert::AreEqual(400'000.0 * KILOMETER, separation.value_or(0.0), 1.0);
    const SimDuration light = CommonLogic::LightDelay(separation.value_or(0.0), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    Assert::AreEqual(1'335.0, static_cast<double>(light.InMilliseconds()), 1.0);
    const double flightMinutes =
      2.0 * std::sqrt(separation.value_or(0.0) / CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED) / 60.0;
    Assert::AreEqual(3.0 * 60.0 + 33.0, flightMinutes, 1.0);

    // Marrow is a distant moon of Hollin, retrograde, 0.6 AU round its centre and straight out from
    // Valen at the start (D193), so the two are 0.6 AU apart at every moment.
    const CommonLogic::BoundGroup& marrow = valen.GroupAt(FindGroup(valen, "Marrow"));
    Assert::IsTrue(marrow.parent == std::optional<CommonLogic::GroupId>{FindGroup(valen, "Hollin")});
    Assert::IsTrue(marrow.orbit.periodSeconds < 0.0, L"retrograde");
    Assert::AreEqual(9.2 * AU, valen.GroupCenterAt(FindGroup(valen, "Marrow"), 0.0).Length(), 1.0);
    for (const double day : {0.0, 7.0, 14.0, 21.0})
    {
      Assert::AreEqual(0.6 * AU, GroupDistanceMeters(valen, "Hollin", "Marrow", day * SECONDS_PER_DAY), 1.0);
    }
    const SimDuration marrowLight = CommonLogic::LightDelay(0.6 * AU, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);
    Assert::AreEqual(5.0, marrowLight.InSeconds() / 60.0, 0.05);

    const double tessaly = GroupDistanceMeters(valen, "Hollin", "Tessaly", 0.0);
    Assert::AreEqual(34.8 * AU, tessaly, 1.0);
    Assert::AreEqual(4.8, tessaly / CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND / 3'600.0, 0.05);

    // Hollin itself, at Tables.py's 8.6 AU from Valen.
    Assert::AreEqual(8.6 * AU, valen.GroupCenterAt(FindGroup(valen, "Hollin"), 0.0).Length(), 1.0);
  }

  // D195: Cradle and Veil are real moons of Hollin, prograde, at 2.0 and 2.4 million km. They start in
  // conjunction 400,000 km apart, as 3.1's pair, are never closer, and are 4.4 million km apart at
  // opposition; Hollin's pull there is far under a ship's 1 g, and both lie far outside its Roche
  // limit (about 303,000 km for an icy moon) and deep in its Hill sphere (1.17 AU).
  TEST_METHOD(CradleAndVeilAreRealMoonsOfHollin)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const CommonLogic::BodyId cradle = FindBody(valen, "Cradle");
    const CommonLogic::BodyId veil = FindBody(valen, "Veil");
    const CommonLogic::Body& cradleBody = valen.BodyAt(cradle);
    const CommonLogic::Body& veilBody = valen.BodyAt(veil);
    Assert::IsTrue(cradleBody.orbit.has_value() && veilBody.orbit.has_value());
    Assert::IsTrue(cradleBody.group == FindGroup(valen, "Hollin") && veilBody.group == FindGroup(valen, "Hollin"));
    Assert::IsFalse(valen.SeparationMeters(cradle, veil).has_value());

    const CommonLogic::Orbit cradleOrbit = cradleBody.orbit.value_or(CommonLogic::Orbit{});
    const CommonLogic::Orbit veilOrbit = veilBody.orbit.value_or(CommonLogic::Orbit{});
    Assert::AreEqual(2'000'000.0 * KILOMETER, cradleOrbit.radiusMeters, 1.0);
    Assert::AreEqual(2'400'000.0 * KILOMETER, veilOrbit.radiusMeters, 1.0);
    Assert::AreEqual(6.46, cradleOrbit.periodSeconds / SECONDS_PER_DAY, 0.01, L"prograde, 6.46 days");
    Assert::AreEqual(8.49, veilOrbit.periodSeconds / SECONDS_PER_DAY, 0.01, L"prograde, 8.49 days");

    constexpr double MU = CommonLogic::HOLLIN_GRAVITATIONAL_PARAMETER_CUBIC_METERS_PER_SECOND_SQUARED;
    for (const CommonLogic::Orbit& orbit : {cradleOrbit, veilOrbit})
    {
      Assert::IsTrue(MU / (orbit.radiusMeters * orbit.radiusMeters) < 0.03 * CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED);
      Assert::IsTrue(orbit.radiusMeters > 303'000.0 * KILOMETER, L"outside the fluid Roche limit");
      Assert::IsTrue(orbit.radiusMeters < 0.02 * 1.174 * AU, L"deep inside Hollin's Hill sphere");
    }

    const auto apart = [&](double _seconds)
    { return CommonLogic::Distance(valen.BodyPositionAt(cradle, _seconds), valen.BodyPositionAt(veil, _seconds)); };
    Assert::AreEqual(400'000.0 * KILOMETER, apart(0.0), 1.0);
    double nearest = apart(0.0);
    double farthest = 0.0;
    for (int hour = 0; hour <= 28 * 24; ++hour)
    {
      nearest = std::min(nearest, apart(hour * 3'600.0));
      farthest = std::max(farthest, apart(hour * 3'600.0));
    }
    Assert::IsTrue(nearest >= 400'000.0 * KILOMETER - 1.0, L"never closer than at the start");
    Assert::AreEqual(4'400'000.0 * KILOMETER, farthest, 20'000.0 * KILOMETER);
  }

  // A run names its system (ADR-033): each kind builds the system its maker does.
  TEST_METHOD(MakeSystemBuildsEachKind)
  {
    const CommonLogic::StarSystem arden = CommonLogic::MakeSystem(CommonLogic::SystemKind::Arden);
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    Assert::AreEqual(CommonLogic::MakeArden().BodyCount(), arden.BodyCount());
    Assert::IsTrue(arden.FindBody("Halla").has_value());
    Assert::AreEqual(CommonLogic::MakeValen().BodyCount(), valen.BodyCount());
    Assert::IsTrue(valen.FindBody("Cradle").has_value());
    Assert::IsFalse(valen.FindBody("Halla").has_value());
    // A run saved before D195 keeps Cradle and Veil fixed, with its bodies numbered alike (ADR-044).
    const CommonLogic::StarSystem fixed = CommonLogic::MakeSystem(CommonLogic::SystemKind::ValenFixedMoons);
    Assert::IsTrue(fixed.FindBody("Cradle") == valen.FindBody("Cradle") && fixed.FindBody("Marrow") == valen.FindBody("Marrow"));
    Assert::IsFalse(fixed.BodyAt(fixed.FindBody("Cradle").value_or(CommonLogic::BodyId{})).orbit.has_value());
    Assert::IsTrue(CommonLogic::IsValen(CommonLogic::SystemKind::ValenFixedMoons) && CommonLogic::IsValen(CommonLogic::SystemKind::Valen));
    Assert::IsFalse(CommonLogic::IsValen(CommonLogic::SystemKind::Arden));
  }

  // Stage B's Valen (D160, ADR-063): stage A's four bodies numbered as before, and Marrow's second
  // body, Splint, after them, on a prograde circle of 40,000 km round Marrow. Its period is what the
  // orbit gives, from Marrow's mass at a Triton-like density: between 18 and 19 days.
  TEST_METHOD(StageBsValenAddsSplintRoundMarrow)
  {
    const CommonLogic::StarSystem a = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const CommonLogic::StarSystem b = CommonLogic::MakeSystem(CommonLogic::SystemKind::ValenWithSplint);
    Assert::AreEqual(a.BodyCount() + 1, b.BodyCount());
    for (std::size_t index = 0; index < a.BodyCount(); ++index)
    {
      const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
      Assert::IsTrue(a.BodyAt(body).name == b.BodyAt(body).name);
    }
    const std::optional<CommonLogic::BodyId> splint = b.FindBody("Splint");
    const std::optional<CommonLogic::BodyId> marrow = b.FindBody("Marrow");
    if (!splint.has_value() || !marrow.has_value())
    {
      Assert::Fail(L"Splint or Marrow is missing.");
      return;
    }
    Assert::AreEqual(a.BodyCount(), static_cast<std::size_t>(splint->index));
    Assert::IsFalse(a.FindBody("Splint").has_value());
    Assert::IsTrue(b.SameGroup(*splint, *marrow));
    const CommonLogic::Body& body = b.BodyAt(*splint);
    if (!body.orbit.has_value())
    {
      Assert::Fail(L"Splint has no orbit.");
      return;
    }
    const double periodDays = body.orbit->periodSeconds / 86'400.0;
    Assert::IsTrue(periodDays > 18.0 && periodDays < 19.0, std::to_wstring(periodDays).c_str());
    for (const double seconds : {0.0, 86'400.0 * 5.0, 86'400.0 * 21.0})
    {
      Assert::AreEqual(40'000.0 * KILOMETER, CommonLogic::Distance(b.BodyPositionAt(*marrow, seconds), b.BodyPositionAt(*splint, seconds)),
                       1.0);
    }
    Assert::IsTrue(CommonLogic::IsValen(CommonLogic::SystemKind::ValenWithSplint));
  }

  // D120's mix (3.1): of every ten draws, three survey finds, two trader's offers of propellant, one
  // of materials, two derelicts and two bodies worth claiming.
  TEST_METHOD(TheTenthsOfAStreamAreTheMixOf31)
  {
    std::array<int, CommonLogic::OPPORTUNITY_KIND_COUNT> counts{};
    for (std::uint32_t tenth = 0; tenth < 10; ++tenth)
    {
      ++counts[static_cast<std::size_t>(CommonLogic::KindOfShare(tenth))];
    }
    Assert::AreEqual(3, counts[static_cast<std::size_t>(CommonLogic::OpportunityKind::SurveyFind)]);
    Assert::AreEqual(2, counts[static_cast<std::size_t>(CommonLogic::OpportunityKind::TraderOffersPropellant)]);
    Assert::AreEqual(1, counts[static_cast<std::size_t>(CommonLogic::OpportunityKind::TraderOffersMaterials)]);
    Assert::AreEqual(2, counts[static_cast<std::size_t>(CommonLogic::OpportunityKind::Derelict)]);
    Assert::AreEqual(2, counts[static_cast<std::size_t>(CommonLogic::OpportunityKind::BodyWorthClaiming)]);

    // And the expiries: 24, 14, 14, 16 and 24 hours.
    Assert::AreEqual(std::int64_t{24}, CommonLogic::TuningOf(CommonLogic::OpportunityKind::SurveyFind).expiryHours);
    Assert::AreEqual(std::int64_t{14}, CommonLogic::TuningOf(CommonLogic::OpportunityKind::TraderOffersPropellant).expiryHours);
    Assert::AreEqual(std::int64_t{14}, CommonLogic::TuningOf(CommonLogic::OpportunityKind::TraderOffersMaterials).expiryHours);
    Assert::AreEqual(std::int64_t{16}, CommonLogic::TuningOf(CommonLogic::OpportunityKind::Derelict).expiryHours);
    Assert::AreEqual(std::int64_t{24}, CommonLogic::TuningOf(CommonLogic::OpportunityKind::BodyWorthClaiming).expiryHours);
  }
};

} // namespace CommonLogicTests
