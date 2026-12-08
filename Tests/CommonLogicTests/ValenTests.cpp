#include "pch.h"

#include "Arden.h"
#include "LightDelay.h"
#include "OpportunityOffer.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Units.h"
#include "Valen.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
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

// SA.4 (D107, Overhaul.md 3.1): Valen's layout, with the distances 3.1 proposes.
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
  // light-minutes; Tessaly 34.8 AU, 4.8 light-hours, at the start.
  TEST_METHOD(TheDistancesAreThoseOf31)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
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
