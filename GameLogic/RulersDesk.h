#pragma once

#include "Ids.h"
#include "Tuning.h"
#include "Universe.h"

#include <cstdint>

namespace GameLogic
{

inline constexpr CommonLogic::EmpireId PLAYER_EMPIRE{0};
inline constexpr CommonLogic::EmpireId RAIDER_EMPIRE{1};

/// The world of MvpPlan section 12 at sim time 0, Monday 07:00, and the names of what is in it.
struct RulersDesk
{
  Universe universe;

  // Pools, in the order of section 12's table.
  std::uint32_t homeMaterials = 0;
  std::uint32_t homePropellant = 0;
  std::uint32_t vesperMaterials = 0;
  std::uint32_t vesperPropellant = 0;
  std::uint32_t paleMaterials = 0;
  std::uint32_t palePropellant = 0;

  // The settlements of section 12, whose shares make up the pools' rates.
  SettlementId halla{};
  SettlementId brask{};
  SettlementId tuve{};
  SettlementId vesperWorks{};
  SettlementId vesperCut{};
  SettlementId paleHarbor{};
  SettlementId farpoint{};

  // The three regions, each at its governor's settlement, and the seat aboard the court ship.
  CommonLogic::PlaceId home{};
  CommonLogic::PlaceId vesper{};
  CommonLogic::PlaceId pale{};
  CommonLogic::SeatId seat{};

  CommonLogic::SensorId homeArray{};
  CommonLogic::SensorId vesperWorksSensor{};
  CommonLogic::SensorId paleHarborSensor{};
  CommonLogic::SensorId farpointSensor{};

  CommonLogic::ForceId homeSquadron{};
  CommonLogic::ForceId escort{};
  CommonLogic::ForceId courtShip{}; // a day short of Vesper Works, due Tuesday 07:00
  CommonLogic::ForceId vesperGuard{};
  CommonLogic::ForceId paleGuard{};
  CommonLogic::ForceId relief{}; // R-1, from Vesper Works to Pale Harbor, due Thursday 07:00

  // The commander of each force, who can be sent orders.
  CommonLogic::PlaceId homeSquadronCommand{};
  CommonLogic::PlaceId escortCommand{};
  CommonLogic::PlaceId courtShipCommand{};
  CommonLogic::PlaceId vesperGuardCommand{};
  CommonLogic::PlaceId paleGuardCommand{};
  CommonLogic::PlaceId reliefCommand{};

  // Section 12's convoys, once AddConvoys has sailed them: V-7 and P-2 in flight, and Vesper's
  // weekly route.
  std::uint32_t v7 = 0;
  std::uint32_t p2 = 0;
};

/// Builds the world of section 12, with the raiders hostile to the player. The raiders' base and
/// their raids (section 14) are a raid plan's, which ApplyRaidPlan puts into it (S4.9).
[[nodiscard]] RulersDesk MakeRulersDesk(std::uint64_t _seed, std::uint64_t _stream,
                                        std::int32_t _delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);

/// Sails section 12's convoys in _desk: V-7 from Vesper, due at Halla on Wednesday at 12:00; P-2
/// from Pale Harbor with the Farpoint consignment, due on Saturday at 18:00; and Vesper's convoy
/// that leaves every Tuesday at 07:00. MakeRulersDesk leaves them out, so that the figures of S4.1
/// can be read without them.
void AddConvoys(RulersDesk& _desk);

/// The sensors of section 12, by the reach Tuning.h gives each.
[[nodiscard]] CommonLogic::SensorReach HomeArrayReach() noexcept;
[[nodiscard]] CommonLogic::SensorReach VesperWorksReach() noexcept;
[[nodiscard]] CommonLogic::SensorReach PaleHarborReach() noexcept;
[[nodiscard]] CommonLogic::SensorReach FarpointReach() noexcept;

} // namespace GameLogic
