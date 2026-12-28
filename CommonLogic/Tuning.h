#pragma once

#include <array>
#include <cstddef>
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

// ── Situations (MvpPlan 3.11, section 13) ───────────────────────────────────────────────────────

/// Unknown contact inbound: any contact that could arrive within this long (the owner's answer of
/// 5 December 2026).
inline constexpr std::int64_t INBOUND_REACH_HOURS = 24;

/// A contact no sensor has seen for this long threatens nothing (D444): whatever it was flying to, it has
/// landed there by now. The longest flight a raid makes dark, COAST_LONGEST_FLIGHT_DAYS below, is no longer.
inline constexpr std::int64_t INBOUND_UNSEEN_DAYS = 42;

/// How often a governor looks again while a contact threatens its region. A steady burn is reported
/// once (S3.2), so nothing else tells it that the contact has come within reach of an act-by or gone
/// out of reach. It is a tolerance of the engine, not a value a playtest would change.
inline constexpr std::int64_t REASSESS_INTERVAL_MINUTES = 30;

/// A burning contact's line of flight leads into a group when it passes this close to where the
/// group will be, at some moment within COURSE_LOOKAHEAD_DAYS, sampled every COURSE_STEP_HOURS.
/// Between two samples a group moves under 700,000 km.
inline constexpr double COURSE_TOLERANCE_KILOMETERS = 1'000'000.0;
inline constexpr std::int64_t COURSE_LOOKAHEAD_DAYS = 60;
inline constexpr std::int64_t COURSE_STEP_HOURS = 6;

/// The act-by margins of 3.11's table.
inline constexpr std::int64_t INBOUND_ACT_BY_HOURS = 2;
inline constexpr std::int64_t ASSAULT_ACT_BY_HOURS = 1;
inline constexpr std::int64_t CONVOY_ACT_BY_HOURS = 2;
inline constexpr std::int64_t SUPPLY_ACT_BY_MARGIN_DAYS = 1;

/// A standing Turn back is given so that it lands this long before the convoy's midpoint, where
/// turning back stops being offered (the owner's answer of 5 December 2026).
inline constexpr std::int64_t TURN_BACK_MARGIN_SECONDS = 1;

// ── Responses (section 13) ──────────────────────────────────────────────────────────────────────

/// Stand to: what the settlement makes, in percent, until the situation ends.
inline constexpr std::int64_t STAND_TO_OUTPUT_PERCENT = 75;

/// Shadow: the strength that splits off the guard, and how long it looks for the contact before it
/// turns back. It is back when its trip lands (D415).
inline constexpr std::int32_t SHADOW_POINTS = 1;
inline constexpr std::int64_t SHADOW_SEARCH_HOURS = 24;

/// Evacuate and scuttle is carried out this long before the clock runs out.
inline constexpr std::int64_t SCUTTLE_WINDOW_HOURS = 6;

/// Buy them off: the least first price paid to a raider base, in materials, whichever region pays
/// (D61, D75). It is paid in kind, materials first and then propellant, from what the stores hold
/// above their reserves, and where they hold less the raiders take all of it (D76).
inline constexpr std::int64_t BUY_OFF_FIRST_PRICE_MATERIALS = 20;

/// The share of what the raiders could sack that a first buy-off asks, in percent, where that is
/// more than the least price above (D63, D75). The loot is what a sack would take at that moment,
/// half of each store of the region above its reserve, with propellant valued at
/// TRADER_MATERIALS_PER_PROPELLANT. Half is the middle of paying part to save the rest: it commits
/// to neither end, a price near nothing or the whole loot, at which paying saves nothing.
/// Chosen before the rerun of 6 December 2026, not fitted to it. Confirmed by the owner,
/// 6 December 2026 (D77).
inline constexpr std::int64_t BUY_OFF_LOOT_SHARE_PERCENT = 50;

/// How much each earlier payment to the same raider base raises the price, in percent of the price
/// before it: 100 doubles it, so 20, 40, 80. Confirmed by the owner, 5 December 2026 (D61).
inline constexpr std::int64_t BUY_OFF_PRICE_RISE_PERCENT = 100;

/// Ration: every share of the region, made or used, in percent.
inline constexpr std::int64_t RATION_PERCENT = 50;

/// What a freighter carries, at what thrust a convoy and an emergency run fly, and how much of an
/// emergency run's cargo is burned on the way, in thirds.
inline constexpr std::int64_t CONVOY_LOAD_UNITS = 30;
inline constexpr std::int32_t FREIGHTER_THRUST_MILLI_G = 300;
inline constexpr std::int32_t EMERGENCY_RUN_THRUST_MILLI_G = 500;
inline constexpr std::int64_t EMERGENCY_RUN_BURNED_THIRDS = 1;

/// Stand off: how much later a convoy arrives.
inline constexpr std::int64_t STAND_OFF_DAYS = 1;

/// The trader calls at Halla and Vesper Works this often, from the start of the run, and sells
/// propellant at this many materials a unit: one above what D57 counts a unit at, so that buying
/// loses something for good (MvpPlan section 13).
inline constexpr std::int64_t TRADER_CALL_INTERVAL_DAYS = 3;
inline constexpr std::int64_t TRADER_MATERIALS_PER_PROPELLANT = 4;

// ── The desk (MvpPlan 3.5, 3.11) ────────────────────────────────────────────────────────────────

/// A waking gap: a situation whose window, from when it opened to its act-by, is shorter than this
/// is doctrine's from the start, and the desk does not offer it as a decision (D41).
inline constexpr std::int64_t SHORT_WINDOW_HOURS = 6;

// ── Summaries (S4.10) ───────────────────────────────────────────────────────────────────────────

/// A region whose news takes longer than this to reach a seat sends that seat a summary once a
/// day, at the hour the run started (07:00), instead of each change as it comes (D51).
inline constexpr std::int64_t SUMMARY_DELAY_SECONDS = 3'600;
inline constexpr std::int64_t SUMMARY_INTERVAL_HOURS = 24;

// ── Operations (D40, section 12, S4.6) ──────────────────────────────────────────────────────────

/// The three thrusts an operation may fly at: the columns of section 12's tables, and the three
/// buttons of the order composer (MvpPlan 3.10).
inline constexpr std::array<std::int32_t, 3> OPERATION_THRUSTS_MILLI_G = {1'000, 300, 100};

/// The most guard ships of one base that one strike flies together.
inline constexpr std::size_t STRIKE_MOST_SHIPS = 12;

/// A strike that runs dark (D434) burns this long at each end, at a guard ship's own thrust, and coasts
/// unseen between. Raiders it catches at their base have not manned their ships: it counts this many
/// points more against them.
inline constexpr std::int64_t DARK_BURN_EACH_END_HOURS = 6;
inline constexpr std::int32_t CAUGHT_COLD_POINTS = 1;

/// How long a region waits past the moment word of a strike was due before it counts the ships lost.
inline constexpr std::int64_t STRIKE_SILENCE_MINUTES = 10;

/// Found: what an outpost costs from its region's materials, how long it takes to build once the
/// founding ship is there, and what it adds to its region's propellant each day (section 12).
inline constexpr std::int64_t FOUND_COST_MATERIALS = 40;
inline constexpr std::int64_t FOUND_BUILD_DAYS = 2;
inline constexpr std::int64_t FOUNDED_OUTPOST_PROPELLANT_PER_DAY = 2;
/// A settler sent to found in another bound group, under the Governor's charter, carries this cargo
/// from home, paid when it is sent, and the colony's stores start with it (D146; SB.1's model,
/// `Tools/OverhaulTuning/Tables.py`'s COLONY_CARGO). It clears the colony's reserve by ten materials
/// and one propellant, so its governor can start.
inline constexpr std::int64_t COLONY_CARGO_MATERIALS = 40;
inline constexpr std::int64_t COLONY_CARGO_PROPELLANT = 16;

// ── The governor's plan (D110, D112, D147, D148, D240; SB.5) ────────────────────────────────────

/// A colony's governor looks at its plan this often, and queues what the plan and its stores allow.
/// SB.1's model's GOVERNOR_LOOKS_EVERY_MINUTES, a guess (D240).
inline constexpr std::int64_t GOVERNOR_LOOKS_EVERY_MINUTES = 60;

/// The days of its own output a region's supply rule may keep (D148, D216): D148's short list, a
/// guess (SB.1's SUPPLY_KEEP_DAYS_CHOICES, D240).
inline constexpr std::array<std::int32_t, 3> SUPPLY_KEEP_DAYS_CHOICES{2, 4, 7};

/// The plan every colony starts on (D240, SB.1's COLONY_PLAN): grow, with Mine 3 as its project,
/// keeping two days of its own output and sending the rest home (GovernorPlan).
inline constexpr std::int32_t COLONY_PLAN_PROJECT_LEVEL = 3;
inline constexpr std::int32_t COLONY_PLAN_KEEP_DAYS = 2;

/// A colony's governor asks to found on its group's second body when its Command reaches this level
/// (D160, D245): the stage-B model's moment (`Tools/OverhaulTuning/StageB.py`, which drafts 'found'
/// when Command 2 is done).
inline constexpr std::int32_t FOUND_ASK_COMMAND_LEVEL = 2;

/// A request for Defences against a sighted raid that the seat has had this long, unanswered, is taken by
/// the governor that sent it (D267, D431), the same for every temperament.
inline constexpr std::int64_t GOVERNOR_TAKES_AFTER_HOURS = 12;

// ── Plain orders (section 12, S4.6) ─────────────────────────────────────────────────────────────

/// A yard builds one point of strength at a time, at this price and in this time.
inline constexpr std::int32_t BUILD_STRENGTH_POINTS = 1;
inline constexpr std::int64_t BUILD_STRENGTH_COST_MATERIALS = 20;
inline constexpr std::int64_t BUILD_STRENGTH_DAYS = 3;

/// A sensor built at a settlement, at this price and in this time; it has Pale Harbor's reach.
inline constexpr std::int64_t BUILD_SENSOR_COST_MATERIALS = 30;
inline constexpr std::int64_t BUILD_SENSOR_DAYS = 2;

/// The Home array pointed at a region sees this many times as far, for contacts within this angle
/// of the line from the array to the region's group, for this long.
inline constexpr std::int64_t POINTED_ARRAY_REACH_FACTOR = 2;
inline constexpr double POINTED_ARRAY_HALF_ANGLE_DEGREES = 30.0;
inline constexpr std::int64_t POINTED_ARRAY_HOURS = 24;

// ── Visits (MvpPlan 3.8, section 15) ──────────────────────────────────────────────────────────

/// A visit begins when the window gains focus after at least this long away, and one that loses
/// focus comes back as the same visit if it gains it again sooner.
inline constexpr std::int64_t VISIT_AWAY_MINUTES = 5;

/// A visit ends when the window has had no input for this long.
inline constexpr std::int64_t VISIT_IDLE_MINUTES = 5;

// ── Raids (section 14, S4.9) ────────────────────────────────────────────────────────────────────

/// The raiders' base lies this far from Vesper Works, in thousandths of an AU, for the whole of a
/// generated plan: outside the Works' low-burn reach and within 1 AU (the owner's answer of 4
/// December 2026). Its guard is drawn from these strengths.
inline constexpr std::int32_t RAIDER_BASE_NEAREST_MILLI_AU = 300;
inline constexpr std::int32_t RAIDER_BASE_FARTHEST_MILLI_AU = 1'000;
inline constexpr std::int32_t RAIDER_BASE_GUARD_FEWEST_POINTS = 2;
inline constexpr std::int32_t RAIDER_BASE_GUARD_MOST_POINTS = 4;

/// A generated plan covers this many days from the start of the run, and one raid arrives in each
/// slot of this many days, at a moment drawn evenly through it.
inline constexpr std::int64_t RAID_PLAN_DAYS = 14;
inline constexpr std::int64_t RAID_SLOT_DAYS = 2;

/// The share of generated fortnights, in percent, in which none of section 12's convoys is due, so
/// that a supply alarm can meet a region with no delivery coming (the owner's decision of 5 December
/// 2026, ADR-011).
inline constexpr std::int64_t NO_CONVOY_FORTNIGHT_PERCENT = 25;

/// A generated raid's strength is drawn evenly from these: the strengths section 13's sweep runs.
inline constexpr std::int32_t RAID_FEWEST_POINTS = 1;
inline constexpr std::int32_t RAID_MOST_POINTS = 12;

/// The thrust of a raid that burns low is drawn from this floor up to LOW_BURN_CEILING_MILLI_G; a
/// hard burn, from above the ceiling up to WARSHIP_THRUST_CEILING_MILLI_G.
inline constexpr std::int32_t RAID_LOW_BURN_FLOOR_MILLI_G = 100;

/// A raid that coasts burns this long at each end: the hour's warning of D27.
inline constexpr std::int64_t COAST_BURN_EACH_END_MINUTES = 60;

/// A generated raid coasts only to a target it reaches within this long; a longer dark approach
/// starts so long before the run that a fortnight would not be about it.
inline constexpr std::int64_t COAST_LONGEST_FLIGHT_DAYS = 42;
static_assert(COAST_LONGEST_FLIGHT_DAYS <= INBOUND_UNSEEN_DAYS, "A raid could coast in after its contact stopped counting as inbound.");

/// A raid on a convoy arrives at the end of the convoy's flight this long before the convoy leaves
/// or arrives there, drawn evenly in whole minutes.
inline constexpr std::int64_t CONVOY_RAID_LEAD_FEWEST_HOURS = 1;
inline constexpr std::int64_t CONVOY_RAID_LEAD_MOST_HOURS = 24;

// ── Saving (MvpPlan 3.7) ────────────────────────────────────────────────────────────────────────

/// While the game is open, the run is saved at least this often, beside the end of every visit and
/// on exit.
inline constexpr std::int64_t SAVE_INTERVAL_MINUTES = 10;

// ── The map (MvpPlan S5.1, S5.2) ───────────────────────────────────────────────────────────────

/// Free zoom runs from a view this narrow to one this wide, measured across the map.
inline constexpr double MAP_NARROWEST_VIEW_METERS = 1.0e5;
inline constexpr double MAP_WIDEST_VIEW_METERS = 1.0e14; // holds the outer orbit at wide desktop aspects too

/// One notch of the wheel away from the player narrows the view to this share of a hundred, as a
/// divisor: 150 shows two thirds of the width. A notch towards the player widens it as much.
inline constexpr std::int64_t MAP_WHEEL_NOTCH_ZOOM_PERCENT = 150;

/// A view narrower than this moves with the bound group whose centre is nearest its own, so that a
/// body zoomed in on stays where it was put instead of crossing the screen at its orbital speed;
/// a wider view holds still in Arden's frame (ADR-017). About a tenth of an AU.
inline constexpr double MAP_FOLLOW_GROUP_BELOW_VIEW_METERS = 1.5e10;

/// The map opens tilted, looking at the plane of the system from this far above it, and a Flat
/// toggle looks straight down (D59, ADR-021).
inline constexpr double MAP_TILT_ELEVATION_DEGREES = 35.0;

/// Tilted, what lies beyond the middle of the view is drawn dimmer with its depth, down to this
/// share of a hundred less at the far edge of the view (D59).
inline constexpr std::int64_t MAP_FAR_SIDE_DIM_PERCENT = 30;

// ── The outpost (Game/Outpost-Modules.md 3.1, D94 to D98; SA.1) ────────────────────────────────────────────
//
// Every value in this section is provisional (Game/Outpost-Modules.md 3.1, tuned on G0): chosen by hand to fit
// the constraint named beside it, and copied from Tools/OverhaulTuning/Tables.py, which plays them.
// Goods are in whole units here, as the tables give them; a pool holds tenths (Pool.h).

/// One level of a kind of module: the step of D95's curve it is built on, and what it costs in
/// materials and propellant. Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
struct ModuleLevelTuning
{
  std::int32_t step;
  std::int64_t costMaterials;
  std::int64_t costPropellant;
};

/// D95's curve: how long a build on each step takes, step 1 first. Each step is about 2.6 times the
/// one before it, from 8 minutes to four and a half days. Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::array<std::int64_t, 8> BUILD_STEP_MINUTES = {8, 21, 54, 140, 365, 950, 2'460, 6'420};

/// Each kind's levels, level 1 first; a kind's highest level is the size of its table (D97).
/// Provisional (Game/Outpost-Modules.md 3.1, tuned on G0). Only Command, the Lab and the Shipyard cost propellant.
inline constexpr std::array<ModuleLevelTuning, 5> COMMAND_LEVELS = {{{4, 3, 0}, {6, 6, 1}, {7, 9, 2}, {7, 9, 2}, {8, 15, 2}}};
inline constexpr std::array<ModuleLevelTuning, 8> MINE_LEVELS = {
  {{1, 2, 0}, {2, 2, 0}, {3, 2, 0}, {4, 2, 0}, {5, 2, 0}, {6, 3, 0}, {7, 4, 0}, {8, 8, 0}}};
inline constexpr std::array<ModuleLevelTuning, 8> ICE_WORKS_LEVELS = MINE_LEVELS;
inline constexpr std::array<ModuleLevelTuning, 6> DEPOT_LEVELS = {{{2, 2, 0}, {3, 2, 0}, {4, 2, 0}, {5, 2, 0}, {6, 4, 0}, {7, 6, 0}}};
inline constexpr std::array<ModuleLevelTuning, 6> HABITAT_LEVELS = {{{2, 2, 0}, {3, 2, 0}, {4, 2, 0}, {5, 2, 0}, {6, 3, 0}, {7, 4, 0}}};
inline constexpr std::array<ModuleLevelTuning, 3> LAB_LEVELS = {{{1, 2, 0}, {3, 2, 0}, {6, 4, 1}}};
inline constexpr std::array<ModuleLevelTuning, 3> SHIPYARD_LEVELS = {{{1, 2, 0}, {4, 2, 0}, {7, 6, 2}}};
inline constexpr std::array<ModuleLevelTuning, 4> ARRAY_LEVELS = {{{1, 2, 0}, {3, 2, 0}, {5, 2, 0}, {7, 4, 0}}};
inline constexpr std::array<ModuleLevelTuning, 5> DEFENSES_LEVELS = {{{3, 2, 0}, {4, 2, 0}, {5, 2, 0}, {6, 4, 0}, {7, 6, 0}}};
inline constexpr std::array<ModuleLevelTuning, 5> DOCK_LEVELS = {{{3, 2, 0}, {4, 2, 0}, {5, 2, 0}, {6, 3, 0}, {7, 4, 0}}};

/// Command (D85): at each of its levels, level 1 first, the build sites of a body the size of
/// Cradle, the staff it houses, the builds its queue holds, and how many of them its crews build at
/// once. Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::array<std::int32_t, 5> COMMAND_SITES = {6, 7, 8, 9, 10};
inline constexpr std::array<std::int32_t, 5> COMMAND_STAFF = {6, 7, 8, 9, 10};
inline constexpr std::array<std::int32_t, 5> COMMAND_QUEUE_SLOTS = {2, 3, 4, 4, 5};
inline constexpr std::array<std::int32_t, 5> COMMAND_CREWS = {1, 1, 2, 2, 2};

/// An outpost a settler founds has this many fewer sites than Cradle at every Command level, and its
/// Command stops at this level: it is a younger base fed from home, not the seat, whatever the size of
/// its body (D314). Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::int32_t OUTPOST_FEWER_SITES = 2;
inline constexpr std::int32_t OUTPOST_COMMAND_HIGHEST_LEVEL = 4;

/// The ground below the home station (D379, D384, D385, D391; C-58, ADR-086). Its fields lie on the
/// body's disc, no two nearer than the spacing, in thousandths of its radius. A field's mean richness
/// in each good is drawn evenly between the two figures, then scaled by the rim's gain, so that it
/// grows toward the rim and the disc as a whole is plain where a field lies at the plain distance; the
/// first expedition's two fields are plain. Richness drifts about its mean by the reach, over a period
/// drawn between the two figures. A worked field thins, and a rested one recovers, by the day's figure,
/// a step of the ground at a time, and thins by the most at most. Provisional, as C-65 played them
/// (Game/Station-Work.md, section 6; tuned on G0).
inline constexpr std::int32_t GROUND_FIELDS = 12;
inline constexpr std::int32_t GROUND_FIELD_SPACING_THOUSANDTHS = 400;
inline constexpr std::array<std::int32_t, 2> GROUND_RICHNESS_MEAN_THOUSANDTHS = {700, 1300};
inline constexpr std::int32_t GROUND_RIM_GAIN_THOUSANDTHS = 1200;
inline constexpr std::int32_t GROUND_PLAIN_DISTANCE_THOUSANDTHS = 667;
inline constexpr std::int32_t GROUND_DRIFT_REACH_THOUSANDTHS = 200;
inline constexpr std::array<std::int32_t, 2> GROUND_DRIFT_PERIOD_DAYS = {14, 28};
inline constexpr std::int32_t GROUND_THIN_PER_DAY_THOUSANDTHS = 40;
inline constexpr std::int32_t GROUND_RECOVER_PER_DAY_THOUSANDTHS = 40;
inline constexpr std::int32_t GROUND_THIN_MOST_THOUSANDTHS = 250;
inline constexpr std::int32_t GROUND_STEP_MINUTES = 6 * 60;

/// Power (D384): what the station gives the ground at each Command level, level 1 first, and what a
/// Mine or an Ice works draws, at the foot and for each radius of the disc it stands from the foot, in
/// tenths. A works moved to another field makes nothing for its move's minutes; the foot's move is a
/// build of its own, paid in materials and propellant, and every works makes nothing meanwhile.
/// Provisional, as C-65 played them (Game/Station-Work.md, section 6; tuned on G0).
inline constexpr std::array<std::int32_t, 5> POWER_BY_COMMAND_TENTHS = {100, 150, 210, 270, 340};
inline constexpr std::int32_t POWER_AT_THE_FOOT_TENTHS = 30;
inline constexpr std::int32_t POWER_PER_RADIUS_TENTHS = 60;
inline constexpr std::int32_t WORKS_MOVE_MINUTES = 6 * 60;
inline constexpr std::int32_t FOOT_MOVE_MATERIALS = 20;
inline constexpr std::int32_t FOOT_MOVE_PROPELLANT = 0;
inline constexpr std::int32_t FOOT_MOVE_MINUTES = 12 * 60;

/// The runs (D378, D386): a Mine or an Ice works makes what its run gives it, a share of its level's
/// rate, and nothing once the run has ended. The shortest is half a day and lasts 14 hours, so that two
/// visits a day get the best rate. Their lengths are the owner's of 20 December 2026, and their rates
/// where the model starts (Game/Station-Work.md, sections 3 and 6). A works just built starts on the
/// half-day run, as the first expedition's do; a lifted save's start on a day's (C-59, ADR-086).
inline constexpr std::array<std::int32_t, 5> RUN_MINUTES = {14 * 60, 24 * 60, 2 * 24 * 60, 4 * 24 * 60, 7 * 24 * 60};
inline constexpr std::array<std::int32_t, 5> RUN_RATE_THOUSANDTHS = {1000, 900, 800, 650, 500};
inline constexpr std::size_t RUN_LENGTHS = RUN_MINUTES.size();
inline constexpr std::int32_t FIRST_RUN = 0;
inline constexpr std::int32_t LIFTED_RUN = 1;

/// The looks (D379; C-60, ADR-086): the Array earns looks a day by its level, and holds a day of them;
/// more are not earned. A new Array starts with half a day of them, for the first sitting. A look
/// prospects a field, or points the home's array at the sky. Where the model starts (Game/Station-Work.md,
/// section 6).
inline constexpr std::array<std::int32_t, 4> LOOKS_PER_DAY = {8, 10, 12, 14};
inline constexpr std::int32_t LOOKS_HELD_DAY_THOUSANDTHS = 1000;
inline constexpr std::int32_t LOOKS_AT_FIRST_DAY_THOUSANDTHS = 500;
/// A reading at Array 1 is a word, and a figure from Array 2: poor below the first bound, fair below
/// the second, rich from it; and each word is taken for the richness given, in thousandths of the plain
/// rate.
inline constexpr std::array<std::int32_t, 2> READING_WORD_BELOW_THOUSANDTHS = {850, 1150};
inline constexpr std::array<std::int32_t, 3> READING_WORD_TAKEN_FOR_THOUSANDTHS = {700, 1000, 1300};
inline constexpr std::int32_t READING_FIGURE_ARRAY_LEVEL = 2;

/// Every other module of a base stands at most this many levels above its Command. Provisional
/// (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::int32_t MODULE_LEVELS_ABOVE_COMMAND = 3;

/// Command 1 allows every kind of module but the Dock, which needs this Command level; Defences 1
/// needs only Command 1 (D133). Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::int32_t DOCK_COMMAND_LEVEL = 2;

/// Staffing (D98): a staffed module needs one staff for every this many of its levels, rounded up,
/// so one at levels 1 and 2 and two at levels 3 and 4. Command and Habitat need none. Each level of
/// Habitat houses this many staff beyond Command's own, level 1 first. Provisional (Game/Outpost-Modules.md 3.1,
/// tuned on G0).
inline constexpr std::int32_t MODULE_LEVELS_PER_STAFF = 2;
inline constexpr std::array<std::int32_t, 6> HABITAT_STAFF = {4, 8, 13, 19, 26, 34};

/// What a Mine and an Ice works add to their region's pool each day, in whole units, level 1 first.
/// Provisional (Game/Outpost-Modules.md 3.1, tuned on G0). The Mine's is D214's flatter curve, set on SB.1's run
/// for B's build and the whole game (D153, D242): A's was 12, 14, 16 and 18 from level 5.
inline constexpr std::array<std::int64_t, 8> MINE_MATERIALS_PER_DAY = {6, 8, 9, 10, 11, 12, 13, 14};
inline constexpr std::array<std::int64_t, 8> ICE_WORKS_PROPELLANT_PER_DAY = {2, 3, 3, 4, 4, 5, 6, 7};

/// What each settlement with a base uses of its region's propellant each day, for its industry, in
/// whole units. Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::int64_t OUTPOST_PROPELLANT_USE_PER_DAY = 1;

/// A store's limit and reserve, in whole units (D45). A region with a base has Command's store once,
/// and each Depot of the region adds its level's to it. Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
struct StoreTuning
{
  std::int64_t limit;
  std::int64_t reserve;
};
inline constexpr StoreTuning COMMAND_MATERIALS_STORE = {150, 30};
inline constexpr StoreTuning COMMAND_PROPELLANT_STORE = {60, 15};
inline constexpr std::array<StoreTuning, 6> DEPOT_MATERIALS_STORE = {{{80, 40}, {120, 60}, {170, 85}, {230, 115}, {300, 150}, {380, 190}}};
inline constexpr std::array<StoreTuning, 6> DEPOT_PROPELLANT_STORE = {{{40, 20}, {60, 30}, {85, 40}, {115, 55}, {150, 75}, {190, 95}}};

/// The start (D94): the base on Cradle stands at these levels, and the stores hold about two-thirds
/// of Command's store, so nothing is lost to a full store in the first hour (D128). Provisional
/// (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::int32_t START_COMMAND_LEVEL = 1;
inline constexpr std::int32_t START_MINE_LEVEL = 1;
inline constexpr std::int32_t START_ICE_WORKS_LEVEL = 1;
inline constexpr std::int64_t START_MATERIALS = 100;
inline constexpr std::int64_t START_PROPELLANT = 40;

// ── Ships and founding (Game/Outpost-Modules.md 3.1, D97, D125; SA.3) ───────────────────────────────────────
//
// Every value in this section is provisional (Game/Outpost-Modules.md 3.1, tuned on G0), copied from
// Tools/OverhaulTuning/Tables.py, except where a comment says it is SA.3's own guess.

/// A kind of ship the Shipyard builds: the Shipyard level it needs, what it costs in materials and
/// propellant, how long it takes, its strength on section 13's scale and its thrust. Provisional
/// (Game/Outpost-Modules.md 3.1, tuned on G0).
struct ShipTuning
{
  std::int32_t shipyardLevel;
  std::int64_t costMaterials;
  std::int64_t costPropellant;
  std::int64_t buildMinutes;
  std::int32_t strengthPoints;
  std::int32_t thrustMilliG;
};
inline constexpr ShipTuning SURVEY_SHIP = {1, 4, 1, 20, 0, 1'000};
/// An inspection (ShipErrand::Inspect): how long a survey ship works at a site of the body it is docked at,
/// and what it costs of its base's region's propellant, in tenths, taken once when it begins.
inline constexpr std::int64_t INSPECTION_MINUTES = 30;
inline constexpr std::int64_t INSPECTION_PROPELLANT_TENTHS = 2;
inline constexpr ShipTuning SETTLER_SHIP = {2, 40, 10, std::int64_t{6} * 60, 0, 300};
// The guard ship costs materials only (D130): 30 and no propellant, provisional until the model is rerun.
inline constexpr ShipTuning GUARD_SHIP = {2, 30, 0, std::int64_t{12} * 60, 1, 1'000};
// The freighter (SB.4): Shipyard 3, once Freighter is researched (D108). Its cost and build time are
// the stage-B model's guesses, cheaper than a guard ship since it fights nothing; its thrust is the
// convoy's (Tables.py SHIPS['Freighter'], D240).
inline constexpr ShipTuning FREIGHTER_SHIP = {3, 20, 5, std::int64_t{8} * 60, 0, FREIGHTER_THRUST_MILLI_G};
// The Sight branch's two (D432), provisional. The buoy is slow, and watches where it lands for
// BUOY_WATCH_DAYS, looking once every BUOY_LOOK_MINUTES; the drone is quick, looks once and is spent.
inline constexpr ShipTuning PICKET_BUOY = {2, 12, 2, std::int64_t{4} * 60, 0, 300};
inline constexpr ShipTuning SURVEY_DRONE = {1, 6, 1, 60, 0, 1'000};
inline constexpr std::int64_t BUOY_WATCH_DAYS = 14;
inline constexpr std::int64_t BUOY_LOOK_MINUTES = 60;

// The Guard branch's two standing orders (D433), provisional: the most guards the relief order may keep
// at the base, and the most that fly with a freighter. RELIEF_OFF sends none.
inline constexpr std::int32_t RELIEF_OFF = -1;
inline constexpr std::int32_t RELIEF_MOST_KEPT = 3;
inline constexpr std::int32_t ESCORT_MOST_GUARDS = 2;

/// The ships a Shipyard's queue holds; it builds one at a time. Provisional (Game/Outpost-Modules.md 3.1,
/// Tables.py SHIPYARD_QUEUE_SLOTS, tuned on G0).
inline constexpr std::int32_t SHIPYARD_QUEUE_SLOTS = 2;

/// Parts (D389, D393; C-66): at the home, a module's level from PARTS_FROM_LEVEL up needs one part, and
/// one more for each level after it; Defences need none, nor does any ship, nor a colony. The Shipyard
/// makes them in batches, an entry of its queue each beside the ships: a batch's size by the Shipyard's
/// level, what each part costs (materials, propellant), and a batch's minutes. Provisional, tuned at G0 (Tables.py
/// W_PARTS_*).
inline constexpr std::int32_t PARTS_FROM_LEVEL = 4;
inline constexpr std::array<std::int32_t, 3> PARTS_BATCH = {1, 1, 1};
inline constexpr std::int64_t PARTS_MATERIALS_PER_PART = 2;
inline constexpr std::int64_t PARTS_PROPELLANT_PER_PART = 0;
inline constexpr std::int64_t PARTS_BATCH_MINUTES = std::int64_t{3} * 60;

/// Berths (D97): a base with Command has this many, and a Dock adds its level's to them, level 1
/// first. Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::int32_t COMMAND_BERTHS = 2;
inline constexpr std::array<std::int32_t, 5> DOCK_BERTHS = {2, 4, 6, 8, 10};

/// What Defences give a base's guard in a fight at it, in dug-in points, level 1 first (D97).
/// Level 1 is section 13's one dug-in point (DUG_IN_POINTS). Provisional (Game/Outpost-Modules.md 3.1, tuned
/// on G0).
inline constexpr std::array<std::int32_t, 5> DEFENSES_DUG_IN_POINTS = {1, 2, 3, 4, 5};

/// A trader's ship (D125) flies at this thrust. SA.3's guess: 3.1 gives none, and 1 g is the
/// survey ship's and the raiders'.
inline constexpr std::int32_t TRADER_SHIP_THRUST_MILLI_G = 1'000;

/// A trader's ship is seen as a contact of this strength (D140, ADR-037): a force of 0 points is a
/// destroyed one, so it needs one. It fights no one, being of no one's enemies. A guess.
inline constexpr std::int32_t TRADER_SHIP_STRENGTH_POINTS = 1;

// ── Research (Game/Outpost-Modules.md 3.1, D88, D89, D106, D108, D109; SA.2) ─────────────────────────────────
//
// Every value in this section is provisional (Game/Outpost-Modules.md 3.1, tuned on G0): chosen by hand, and
// copied from Tools/OverhaulTuning/Tables.py, which plays them. Goods are in whole units.

/// One tier of a branch of the research tree: the Lab level that opens it, what an item of it costs
/// in materials and propellant, and how long the Lab takes over it. Provisional (Game/Outpost-Modules.md 3.1,
/// tuned on G0).
struct ResearchTierTuning
{
  std::int32_t labLevel;
  std::int64_t costMaterials;
  std::int64_t costPropellant;
  std::int64_t hours;
};

/// The four tiers, tier 1 first: Lab 1 opens tier 1, Lab 2 tier 2, and Lab 3 tiers 3 and 4 (D108).
/// Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::array<ResearchTierTuning, 4> RESEARCH_TIERS = {{{1, 3, 2, 12}, {2, 6, 3, 24}, {3, 10, 5, 60}, {3, 10, 5, 60}}};

/// The governor's charter, third in Reach, has a cost and a time of its own, so that a player who
/// rushes it has it on day 7 (D96). Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr ResearchTierTuning CHARTER_RESEARCH = {3, 16, 8, 72};

/// The Lab researches one item at a time, and its queue holds this many: the one under way and those
/// that wait. Provisional (Game/Outpost-Modules.md 3.1, tuned on G0).
inline constexpr std::int32_t RESEARCH_QUEUE_SLOTS = 2;

/// The day, counted from 1, by whose end a player who rushes the governor's charter has it: the end
/// of week 1 (D96). A target the tables are checked against, not a figure the game plays. Under
/// review: D132 decides the charter's timing once the model is rerun with D128's start, D130 and D131.
inline constexpr std::int32_t CHARTER_RUSHED_BY_DAY = 7;

/// The levels from which research is needed: Defences from level 2 on Dug-in defences, as Defences 1
/// needs none (D133); the Array from level 3 on Deep array; and the Shipyard from level 3 on Freighter.
/// Provisional (Game/Outpost-Modules.md 3.1, tuned on G0), but for D133's Defences 1.
inline constexpr std::int32_t DEFENSES_LEVEL_NEEDING_DUG_IN_DEFENSES = 2;
inline constexpr std::int32_t ARRAY_LEVEL_NEEDING_DEEP_ARRAY = 3;
inline constexpr std::int32_t SHIPYARD_LEVEL_NEEDING_FREIGHTER = 3;
// The freighter is built by the Shipyard level that Freighter opens (D108).
static_assert(FREIGHTER_SHIP.shipyardLevel == SHIPYARD_LEVEL_NEEDING_FREIGHTER);

// ── The first week's scenario (Game/Outpost-Modules.md 3.1, D94, D107, D120, D122; SA.4, ADR-033) ──────────
//
// Every value in this section is provisional (Game/Outpost-Modules.md 3.1, tuned on G0), chosen by hand and
// copied from Tools/OverhaulTuning/Tables.py, which plays them. Where 3.1 fixes none, the choice is
// ADR-033's and is a guess.

/// The layout of Valen (D107), as 3.1 proposes it: Cradle to Veil, Hollin to Marrow, the raiders'
/// base to Hollin, and Tessaly from Hollin at the start of the run. Marrow and the raiders' base are
/// distant moons of Hollin at these radii (D193); Tessaly is that far outside Hollin's orbit, on an
/// orbit of its own round Valen, in line with Hollin at the start. Hollin's own distance from Valen
/// is not in 3.1; this is Tables.py's, 1.2 light-hours, as the system-map mockup draws it.
inline constexpr double CRADLE_VEIL_KILOMETERS = 400'000.0;
/// Cradle's and Veil's orbits round Hollin, and where on them both start (D195): their difference
/// is CRADLE_VEIL_KILOMETERS, so at the start, in conjunction, they are as close as 3.1's pair. The
/// fixed offsets of runs saved before D195 keep CRADLE_VEIL_KILOMETERS.
inline constexpr double CRADLE_ORBIT_KILOMETERS = 2'000'000.0;
inline constexpr double VEIL_ORBIT_KILOMETERS = 2'400'000.0;
inline constexpr double MOONS_START_PHASE_DEGREES = 180.0;
inline constexpr double MARROW_FROM_HOLLIN_AU = 0.6;
inline constexpr double RAIDER_BASE_FROM_HOLLIN_AU = 0.5;
inline constexpr double TESSALY_FROM_HOLLIN_AU = 34.8;
inline constexpr double HOLLIN_ORBIT_RADIUS_AU = 8.6;

/// True radii in Valen (D199), which order the map's discs. Valen is the Sun's, 1 R_sun. Hollin is
/// 1.1 Jupiter radii, typical of 8 Jupiter masses (D193, as D195's audit took it). The moons are
/// sized from what each is: Cradle a Europa-class ice shell over an ocean (D194; Europa is 1,561 km);
/// Veil Titan-class, large enough to hold the thin cold air that gives its haze (Titan is 2,575 km);
/// Marrow an airless captured moon on a distant retrograde orbit (D193; Triton, the largest such moon,
/// is 1,353 km); Tessaly Reach a dwarf world at 42 K with a thin haze, Pluto-like (Pluto is 1,188 km).
inline constexpr double VALEN_RADIUS_KILOMETERS = 696'000.0;
inline constexpr double HOLLIN_RADIUS_KILOMETERS = 78'600.0;
inline constexpr double CRADLE_RADIUS_KILOMETERS = 1'700.0;
inline constexpr double VEIL_RADIUS_KILOMETERS = 2'500.0;
inline constexpr double MARROW_RADIUS_KILOMETERS = 1'200.0;
inline constexpr double TESSALY_REACH_RADIUS_KILOMETERS = 1'250.0;

/// Splint, the second small body of Marrow's group (D160, D245), the leader's figures, taken by the owner: an
/// airless, irregular rock of 150 km, on a prograde circle of 40,000 km round Marrow. Marrow's mass
/// is taken from its radius at a Triton-like density (Triton is 2,061 kg/m3), about 1.5e22 kg; its
/// Hill radius about Hollin is then about 619,000 km, and Splint sits at a fifteenth of it.
inline constexpr double SPLINT_RADIUS_KILOMETERS = 150.0;
inline constexpr double SPLINT_ORBIT_KILOMETERS = 40'000.0;
inline constexpr double MARROW_DENSITY_KILOGRAMS_PER_CUBIC_METER = 2'060.0;
inline constexpr double GRAVITATIONAL_CONSTANT_CUBIC_METERS_PER_KILOGRAM_SECOND_SQUARED = 6.6743e-11;

/// The run starts at this hour of its first day, the start of D50's first session as Model.py
/// plays it. The scenario's days are counted from that day: day 3 at 10:00 is 39 hours in.
inline constexpr std::int64_t FIRST_WEEK_START_HOUR = 19;

/// Where stage B starts in a run, in days from its start: nothing else in a run marks it. The
/// chamberlain's charter and first-request hints (SB.11, ADR-070) wait for it, so that stage A's week
/// keeps D184's hints alone, and Splint is told only from it (D248). A week is the model's figure, the owner's choice for the hints (D252).
inline constexpr std::int64_t STAGE_B_FROM_DAYS = 7;

/// The first far report's hint leaves this many daily summaries (SUMMARY_INTERVAL_HOURS) after the
/// colony's founding, if the seat has not set its plan by then. The model's guess.
inline constexpr std::int64_t FIRST_FAR_REPORT_HINT_SUMMARIES = 2;

/// The scripted raids (D122): each leaves the raiders' base at its day and hour, at 1 g. The scout
/// is 3.1's half a point held as one, the least a force holds (ADR-033); the week-2 raid is 3.1's two.
inline constexpr std::int64_t SCOUT_LAUNCH_DAY = 3;
inline constexpr std::int64_t SCOUT_LAUNCH_HOUR = 10;
inline constexpr std::int32_t SCOUT_STRENGTH_POINTS = 1;
inline constexpr std::int64_t WEEK_TWO_RAID_LAUNCH_DAY = 9;
inline constexpr std::int64_t WEEK_TWO_RAID_LAUNCH_HOUR = 10;
inline constexpr std::int32_t WEEK_TWO_RAID_STRENGTH_POINTS = 2;
/// B's raid on the colony (D150, D213): strength 1, leaving the base at 10:00 on day 24 for Marrow,
/// where SB.1's model founds the colony, at 1 g. Against nothing it besieges and sacks; against
/// Defences 1 or one guard ship it holds.
inline constexpr std::int64_t COLONY_RAID_LAUNCH_DAY = 24;
inline constexpr std::int64_t COLONY_RAID_LAUNCH_HOUR = 10;
inline constexpr std::int32_t COLONY_RAID_STRENGTH_POINTS = 1;

/// The guard of the raiders' base: the fewest section 14 allows. Nothing in stage A strikes it.
inline constexpr std::int32_t FIRST_WEEK_RAIDER_BASE_GUARD_POINTS = 2;

/// A contact first seen with its drive lit this near a body on no map of the seat's lit it there, so the
/// light says where the raiders fly from (D418). A 1 g burn covers it in about 75 minutes, and a sensor
/// in reach looks every SENSOR_SWEEP_SECONDS. A guess.
inline constexpr double RAID_SOURCE_SEEN_WITHIN_KILOMETERS = 100'000.0;

/// Raids that go on until the base falls. From RECURRING_RAID_FIRST_DAY at RECURRING_RAID_FIRST_HOUR the
/// raiders' standing base launches a raid on the home every RECURRING_RAID_INTERVAL_DAYS, at
/// RECURRING_RAID_THRUST_MILLI_G: a new force, so the base's guard stays. Its strength is
/// RECURRING_RAID_STRENGTH_POINTS from the first base and RECURRING_RAID_STRENGTH_STEP_POINTS more from each
/// base after it. RAIDS_RECUR says whether a run has them: the owner chose it (D435), and it ends D120's
/// set-aside. None leaves for a home that is besieged or whose output a sack still stops, so a home nobody
/// answers for is raided every other time at most.
inline constexpr bool RAIDS_RECUR = true;
inline constexpr std::int64_t RECURRING_RAID_FIRST_DAY = 38;
inline constexpr std::int64_t RECURRING_RAID_FIRST_HOUR = 10;
inline constexpr std::int64_t RECURRING_RAID_INTERVAL_DAYS = 14;
inline constexpr std::int32_t RECURRING_RAID_STRENGTH_POINTS = 1;
inline constexpr std::int32_t RECURRING_RAID_STRENGTH_STEP_POINTS = 1;
inline constexpr std::int32_t RECURRING_RAID_THRUST_MILLI_G = 1'000;

/// The base that follows one that fell: it stands RAIDER_BASE_FOLLOWS_DAYS after the fall, a lone moon of
/// Hollin as the first is, SECOND_RAIDER_BASE_FROM_HOLLIN_AU out, and every one after it
/// LATER_RAIDER_BASE_FROM_HOLLIN_AU out, inside the 0.82 AU where a retrograde moon of Hollin stays bound.
/// Its guard is RAIDER_BASE_GUARD_STEP_POINTS more than that of the base before it. It starts at least
/// RAIDER_BASE_APART_DEGREES round Hollin from every other distant moon, where there is room. As it stands,
/// RAIDER_BASE_SCAVENGER_POINTS leave it for the base that fell and come back, and their drives show where it
/// is. With raids that recur, its first leaves RECURRING_RAID_INTERVAL_DAYS after it stands.
inline constexpr std::int64_t RAIDER_BASE_FOLLOWS_DAYS = 14;
inline constexpr double SECOND_RAIDER_BASE_FROM_HOLLIN_AU = 0.65;
inline constexpr double LATER_RAIDER_BASE_FROM_HOLLIN_AU = 0.8;
inline constexpr std::int32_t RAIDER_BASE_GUARD_STEP_POINTS = 2;
inline constexpr std::int32_t RAIDER_BASE_APART_DEGREES = 60;
inline constexpr std::int32_t RAIDER_BASE_SCAVENGER_POINTS = 1;

/// The opportunity stream (D120): one about every OPPORTUNITY_EVERY_MINUTES from the end of the
/// first session, each shifted by up to OPPORTUNITY_JITTER_MINUTES either way, its time and its kind
/// drawn by a PCG32 of its own, pinned to OPPORTUNITY_SEED, so that every run sees the same stream.
/// The first arises inside the first session instead, OPPORTUNITY_FIRST_ARISES_MINUTES after the
/// stream starts and with no jitter, so that it is offered while the first builds run (D262).
inline constexpr std::int64_t OPPORTUNITY_EVERY_MINUTES = 360;
inline constexpr std::int64_t OPPORTUNITY_JITTER_MINUTES = 90;
inline constexpr std::int64_t OPPORTUNITY_FIRST_SESSION_MINUTES = 45;
inline constexpr std::int64_t OPPORTUNITY_FIRST_ARISES_MINUTES = 7;
inline constexpr std::uint64_t OPPORTUNITY_SEED = 120;

/// One kind of opportunity (D120, 3.1): its share of the stream in tenths, how long after it is
/// offered it expires, what taking it costs and gives, in whole units, and the hours of research it
/// saves.
struct OpportunityTuning
{
  std::int32_t shareTenths;
  std::int64_t expiryHours;
  std::int64_t costMaterials;
  std::int64_t costPropellant;
  std::int64_t gainMaterials;
  std::int64_t gainPropellant;
  std::int64_t researchHours;
};

/// In the order of OpportunityKind: a survey find, a trader's offer of propellant, one of
/// materials, a derelict, and a body worth claiming. The shares add up to ten.
inline constexpr std::array<OpportunityTuning, 5> OPPORTUNITY_KINDS = {{
  {3, 24, 0, 0, 0, 0, 2},
  {2, 14, 6, 0, 0, 4, 0},
  {1, 14, 0, 4, 6, 0, 0},
  {2, 16, 0, 1, 5, 0, 0},
  {2, 24, 1, 0, 0, 0, 0},
}};
} // namespace CommonLogic
