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

// ── Sensors (MvpPlan 3.4, section 12) ─────────────────────────────────────────────────────────

/// Every sensor sweeps this often, and reports only what has changed since its last sweep.
inline constexpr std::int32_t SENSOR_SWEEP_SECONDS = 10;

/// The farthest each sensor of section 12 sees a contact at each level of brightness. Zero is
/// "none": such a sensor still sees a burning contact as far as it sees a dark one.
inline constexpr double HOME_ARRAY_HARD_BURN_REACH_AU = 10.0;
inline constexpr double HOME_ARRAY_LOW_BURN_REACH_AU = 1.0;
inline constexpr double HOME_ARRAY_COASTING_REACH_KILOMETERS = 200'000.0;
inline constexpr double VESPER_WORKS_HARD_BURN_REACH_AU = 3.0;
inline constexpr double VESPER_WORKS_LOW_BURN_REACH_AU = 0.3;
inline constexpr double VESPER_WORKS_COASTING_REACH_KILOMETERS = 100'000.0;
inline constexpr double PALE_HARBOR_HARD_BURN_REACH_AU = 1.0;
inline constexpr double PALE_HARBOR_LOW_BURN_REACH_AU = 0.1;
inline constexpr double PALE_HARBOR_COASTING_REACH_KILOMETERS = 50'000.0;
inline constexpr double FARPOINT_HARD_BURN_REACH_AU = 0.0;
inline constexpr double FARPOINT_LOW_BURN_REACH_AU = 0.0;
inline constexpr double FARPOINT_COASTING_REACH_KILOMETERS = 20'000.0;

/// The most a warship burns. The earliest a contact can arrive is worked out at this thrust.
inline constexpr std::int32_t WARSHIP_THRUST_CEILING_MILLI_G = 1'000;

// ── Supply (MvpPlan 3.6, section 12) ────────────────────────────────────────────────────────────

/// A pool that is falling raises the supply alarm when what is left would last fewer days than
/// this at the current rate.
inline constexpr std::int64_t SUPPLY_ALARM_DAYS = 10;

/// A sacked settlement makes nothing for this long; what it uses goes on (section 13).
inline constexpr std::int64_t SACK_OUTPUT_STOP_DAYS = 7;

// ── Fighting (section 13) ───────────────────────────────────────────────────────────────────────

/// A guard at its own settlement counts this much more in every comparison of a fight, and in
/// none of the losses it deals.
inline constexpr std::int32_t DUG_IN_POINTS = 1;

/// What becomes of a guard that refuses battle at its own settlement (D54). The values are saved.
enum class GuardRule : std::uint8_t
{
  InsideTheWalls = 0, // taken inside: lost with the settlement, or when a home is plundered
  Withdraw = 1        // leaves whole for the region's nearest other settlement
};

/// Decided as inside the walls (D54), and kept as a value so that S4.11 can run the alternative.
inline constexpr GuardRule GUARD_RULE = GuardRule::InsideTheWalls;

// ── Sieges (section 13) ─────────────────────────────────────────────────────────────────────────

inline constexpr std::int64_t OUTPOST_SIEGE_CLOCK_HOURS = 24;
inline constexpr std::int64_t DEVELOPED_SIEGE_CLOCK_HOURS = 72;

/// A home cannot fall: after this long under siege it is plundered, and the clock restarts.
inline constexpr std::int64_t HOME_PLUNDER_CLOCK_DAYS = 7;

} // namespace CommonLogic
