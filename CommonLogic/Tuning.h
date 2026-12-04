#pragma once

#include <cstdint>

namespace CommonLogic
{

// Every value a playtest may change, with its unit in its name (MvpPlan 3.12, R3, R6). Changing
// one is a one-line change that names the finding behind it. Physical constants are not here;
// they are in Units.h.

// ── Light (MvpPlan 3.2) ─────────────────────────────────────────────────────────────────────────

/// The delay scale a new run starts with: 100 is the real speed of light, 0 switches the delay
/// off, 500 makes every delay five times as long. A run carries its own scale and saves it; any
/// scale but 100 marks the run as a comparison arm (D38).
inline constexpr std::int32_t LIGHT_DELAY_SCALE_HUNDREDTHS = 100;

// ── Flight (MvpPlan 3.3) ────────────────────────────────────────────────────────────────────────

/// A force flying between groups is in the approaches for this long after it leaves and before it
/// arrives. Inside a group it is in the approaches throughout.
inline constexpr std::int32_t APPROACH_DURATION_HOURS = 24;

/// Low burn is this thrust or less; hard burn is more (MvpPlan 3.4).
inline constexpr std::int32_t LOW_BURN_CEILING_MILLI_G = 300;

/// One unit of propellant per point of strength buys this much delta-v between groups.
inline constexpr double PROPELLANT_UNIT_DELTA_V_METERS_PER_SECOND = 910'000.0;

/// The least a journey between groups costs a force, in tenths of a unit.
inline constexpr std::int64_t MINIMUM_PROPELLANT_CHARGE_TENTHS = 1;

/// The listed cost per point of a journey inside a group, in tenths of a unit: one rate above the
/// low-burn ceiling and one at or below it (section 12).
inline constexpr std::int64_t IN_GROUP_HARD_BURN_PROPELLANT_TENTHS_PER_POINT = 2;
inline constexpr std::int64_t IN_GROUP_LOW_BURN_PROPELLANT_TENTHS_PER_POINT = 1;

// ── Supply (MvpPlan 3.6, section 12) ────────────────────────────────────────────────────────────

/// A pool that is falling raises the supply alarm when what is left would last fewer days than
/// this at the current rate.
inline constexpr std::int64_t SUPPLY_ALARM_DAYS = 10;

} // namespace CommonLogic
