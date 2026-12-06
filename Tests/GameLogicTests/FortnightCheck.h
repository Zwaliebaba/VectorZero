#pragma once

#include "Catalogue.h"
#include "Convoy.h"
#include "Desk.h"
#include "Doctrine.h"
#include "Governor.h"
#include "Ids.h"
#include "Ledger.h"
#include "RaidPlan.h"
#include "RulersDesk.h"
#include "Settlement.h"
#include "SimTime.h"
#include "Situation.h"
#include "Tuning.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

// MvpPlan S4.11's first two checks, on a generated fortnight (ADR-014): how often each response is
// the best answer to its situation by D57, and which decisions the delay scale changes. The
// measurement is the sweep's (ADR-011), carried from a state the designer names to a state the
// generator draws. It is shared by FortnightCheckTests and by the driver that runs a thousand
// fortnights outside CI, so it is kept in this header alone: the driver compiles no file of this
// project but this one.
//
// **The policy.** No order is sent. Every region answers by the doctrine and the accepted odds the
// desk starts with: the governor's defaults, unless the desk stands other answers. That is the run
// the occurrences are read from.
//
// **A counterfactual** starts from the state at the last ledger step before the situation opened:
// the region's standing answer to the situation becomes the response tried, and goes back to what it
// was once the situation has been answered. The run then goes on to the horizon under the policy.
// The response the policy applied needs no branch: its counterfactual is the policy's run.
//
// **Buy them off is a habit.** It alone is measured as a standing habit: once it has answered the
// occurrence it stays the region's standing answer to an assault until the horizon, and so answers
// the region's later assaults by raiders from the same base, at the price that base has risen to
// by then. Every other response goes back to the standing answer once it has answered. The cost the
// owner wants Buy them off to carry, a price that rises with each payment to the same base (D61),
// exists only when it is paid again, so measured once it would never be seen (ADR-011).

namespace GameLogicTests
{

/// What a fortnight is run with.
struct FortnightCheck
{
  std::uint64_t seed = 0; // the raid plan's, and the run's
  std::uint64_t stream = 100;
  std::int32_t delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS;

  /// Situations that open before this are the fortnight's occurrences.
  CommonLogic::SimDuration fortnight = CommonLogic::SimDuration::Days(CommonLogic::RAID_PLAN_DAYS);

  /// How long after an occurrence opens what it lost for good is read, as the sweep reads a raid
  /// ten days after it arrives.
  CommonLogic::SimDuration horizon = CommonLogic::SimDuration::Days(10);

  /// Whether each response's counterfactual is run, or only the policy.
  bool counterfactuals = true;

  /// Whether the response the policy applied is branched as well, to hold that its branch is the
  /// policy's run. Not needed for a figure.
  bool branchApplied = false;
};

/// What became of a response tried as an occurrence's answer.
enum class Trial : std::uint8_t
{
  Measured,   // it was applied, and what the empire held at the horizon was read
  NotOnOffer, // its condition did not hold, and the governor applied another (section 13)
  Unanswered, // the situation ended, or the horizon came, before anything was applied
  Diverged    // the branch did not raise the situation again; nothing was measured
};

/// A situation the policy's run raised in the fortnight, in one of the player's regions.
struct Occurrence
{
  CommonLogic::PlaceId region;
  std::uint32_t situation = 0; // its id in its region
  CommonLogic::SituationSubject about;
  std::optional<CommonLogic::ForceId> contact;
  std::uint32_t ordinal = 0; // how many of its region's earlier situations had the same subject and contact

  CommonLogic::SimTime opened;
  std::optional<CommonLogic::SimTime> actBy;
  std::optional<CommonLogic::Response> applied;                    // by the policy, by the horizon
  CommonLogic::Response doctrine = CommonLogic::Response::StandTo; // what its region's doctrine answers it with
  std::optional<CommonLogic::SimTime> ended;

  /// Whether the seat's desk ever offered it as a decision (MvpPlan 3.5, 3.11): an order sent then
  /// would land before act-by, and the window is at least SHORT_WINDOW_HOURS.
  bool offered = false;

  /// Whether an order sent from the seat while it knew of the situation, unanswered, would ever have
  /// landed before its act-by, however short the window.
  bool reachable = false;

  /// For each of the situation's responses, in the catalogue's order: what became of it, and what
  /// the empire held at the horizon, priced by D57, in tenths of a material. A response not on offer
  /// holds nothing; one unanswered holds the policy's figure.
  std::array<Trial, CommonLogic::RESPONSES_PER_SITUATION> trials{};
  std::array<std::optional<std::int64_t>, CommonLogic::RESPONSES_PER_SITUATION> heldTenths{};

  /// Other situations of the same kind in the region that the response tried answered while it
  /// stood, and the policy did not: the branch is not this occurrence's alone.
  std::uint32_t spills = 0;

  /// With FortnightCheck::branchApplied: the figure of a branch that stands the response the policy
  /// applied, which is the policy's own unless that branch spilled. Standing the answer the governor
  /// gives by default changes nothing, but a default that depends on the contact, as the inbound one
  /// does, can differ from the standing answer for another contact in the region.
  std::optional<std::int64_t> appliedBranchHeldTenths;
  std::uint32_t appliedBranchSpills = 0;

  /// In the Buy them off branch, the habit: each buy-off the region paid from the branch's start to
  /// the horizon, the first included, at its price in tenths, in the order paid: what the region
  /// spent on it, read across the ledger step it was paid in, and where a step held more than one,
  /// what they cost each on average. A price is -1 where a step's payments were not all to the
  /// fortnight's raider base, which the habit is not meant to pay; a generated fortnight has one
  /// base, so none is expected.
  std::vector<std::int64_t> habitPricesTenths;
};

// D57: a point of strength is 20 materials, a unit of propellant 3 (ADR-011).
inline constexpr std::int64_t CHECK_MATERIALS_PER_POINT = 20;
inline constexpr std::int64_t CHECK_MATERIALS_PER_PROPELLANT = 3;

/// The ledger is read this often; every run and branch reads it on the same grid from the start.
inline constexpr CommonLogic::SimDuration CHECK_LEDGER_STEP = CommonLogic::SimDuration::Minutes(10);

/// What the empire holds, counted as SweepTests counts it: use that rationing saved is not a gain,
/// so it is counted apart, in tenths of a unit times percent times milliseconds, and taken off.
struct CheckLedger
{
  std::int64_t savedMaterials = 0;
  std::int64_t savedPropellant = 0;
};

/// What the empire's convoys still in flight carry, in tenths, by the kind of store it goes to.
struct CargoAboard
{
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
};

/// The cargo aboard every convoy of the player's that is in flight, and so still to arrive: held,
/// not lost, at the read (the owner's decision of 5 December 2026, ADR-011). A convoy waiting in
/// port has loaded nothing yet; one raided or delivered carries nothing. What it carries is what it
/// will deliver: an emergency run's cargo after the burn, and a convoy that turned back its whole load.
[[nodiscard]] inline CargoAboard CargoAboardOf(const GameLogic::RulersDesk& _desk)
{
  CargoAboard aboard;
  for (const GameLogic::Convoy& convoy : _desk.universe.Convoys())
  {
    if (convoy.empire != GameLogic::PLAYER_EMPIRE || convoy.state != GameLogic::ConvoyState::InFlight)
    {
      continue;
    }
    const std::uint32_t pool = convoy.turnedBack ? convoy.fromPool : convoy.toPool;
    const bool materials = pool == _desk.homeMaterials || pool == _desk.vesperMaterials || pool == _desk.paleMaterials;
    (materials ? aboard.materialsTenths : aboard.propellantTenths) += convoy.turnedBack ? convoy.loadedTenths : convoy.cargoTenths;
  }
  return aboard;
}

/// _desk as it stands, with _ledger, priced by D57 in tenths of a material: the stores, and the
/// cargo still to arrive.
[[nodiscard]] inline std::int64_t HeldTenths(const GameLogic::RulersDesk& _desk, const CheckLedger& _ledger)
{
  const GameLogic::World& world = _desk.universe.Truth();
  std::int64_t strengthPoints = 0;
  for (std::size_t index = 0; index < world.ForceCount(); ++index)
  {
    const GameLogic::Force& force = world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(index)});
    if (force.empire == GameLogic::PLAYER_EMPIRE)
    {
      strengthPoints += force.strengthPoints;
    }
  }
  std::int64_t materialsTenths = 0;
  for (const std::uint32_t pool : {_desk.homeMaterials, _desk.vesperMaterials, _desk.paleMaterials})
  {
    materialsTenths += _desk.universe.PoolAmountTenths(pool);
  }
  std::int64_t propellantTenths = 0;
  for (const std::uint32_t pool : {_desk.homePropellant, _desk.vesperPropellant, _desk.palePropellant})
  {
    propellantTenths += _desk.universe.PoolAmountTenths(pool);
  }
  const CargoAboard aboard = CargoAboardOf(_desk);
  materialsTenths += aboard.materialsTenths;
  propellantTenths += aboard.propellantTenths;
  constexpr std::int64_t SAVED_DIVISOR = 100 * CommonLogic::MILLISECONDS_PER_DAY;
  return CHECK_MATERIALS_PER_POINT * 10 * strengthPoints + (materialsTenths - _ledger.savedMaterials / SAVED_DIVISOR) +
         CHECK_MATERIALS_PER_PROPELLANT * (propellantTenths - _ledger.savedPropellant / SAVED_DIVISOR);
}

/// Advances _desk one step of the ledger's grid, not past _end, adding the use rationing saved.
inline void StepLedger(GameLogic::RulersDesk& _desk, CommonLogic::SimTime _end, CheckLedger& _ledger)
{
  const GameLogic::World& world = _desk.universe.Truth();
  const std::int64_t stepMilliseconds = CHECK_LEDGER_STEP.InMilliseconds();
  const std::int64_t nowMilliseconds = _desk.universe.Now().InMilliseconds();
  const CommonLogic::SimTime next =
    std::min(_end, CommonLogic::SimTime::Milliseconds((nowMilliseconds / stepMilliseconds + 1) * stepMilliseconds));
  const std::int64_t spanMilliseconds = (next - _desk.universe.Now()).InMilliseconds();
  for (const GameLogic::Settlement& settlement : world.Settlements())
  {
    const GameLogic::Governor* governor = _desk.universe.GovernorOf(settlement.region);
    if (governor == nullptr || !governor->IsRationing())
    {
      continue;
    }
    for (const GameLogic::Share& share : settlement.shares)
    {
      if (share.ratePerDayTenths < 0)
      {
        const std::int64_t saved = -share.ratePerDayTenths * (100 - CommonLogic::RATION_PERCENT) * spanMilliseconds;
        const bool materials =
          share.pool == _desk.homeMaterials || share.pool == _desk.vesperMaterials || share.pool == _desk.paleMaterials;
        (materials ? _ledger.savedMaterials : _ledger.savedPropellant) += saved;
      }
    }
  }
  static_cast<void>(_desk.universe.AdvanceTo(next));
}

/// The Ruler's Desk with the plan generated from _check's seed, and section 12's convoys where the
/// generator has them due.
[[nodiscard]] inline GameLogic::RulersDesk MakeGeneratedFortnight(const FortnightCheck& _check)
{
  GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(_check.seed, _check.stream, _check.delayScaleHundredths);
  if (GameLogic::ConvoysDue(_check.seed))
  {
    GameLogic::AddConvoys(desk);
  }
  static_cast<void>(GameLogic::ApplyRaidPlan(desk, GameLogic::GenerateRaidPlan(desk, _check.seed)));
  return desk;
}

/// The player's regions, in the order the desk lists them.
[[nodiscard]] inline std::array<CommonLogic::PlaceId, 3> PlayerRegions(const GameLogic::RulersDesk& _desk) noexcept
{
  return {_desk.home, _desk.vesper, _desk.pale};
}

/// A situation of one of the player's regions, by region and id.
using SituationRef = std::pair<CommonLogic::PlaceId, std::uint32_t>;

/// What the seat could do about the situations it has heard of, now.
struct SeatReading
{
  std::vector<SituationRef> offered;   // on the desk as decisions (MvpPlan 3.11)
  std::vector<SituationRef> reachable; // unanswered, and an order sent now lands before the governor's act-by
};

/// The seat's desk now, and which situations an order could still reach.
[[nodiscard]] inline SeatReading ReadSeat(const GameLogic::RulersDesk& _desk)
{
  const GameLogic::World& world = _desk.universe.Truth();
  const GameLogic::Place& seat = world.PlaceAt(world.SeatPlace(_desk.seat));
  CommonLogic::SeatLocation location{seat.body, std::nullopt};
  if (seat.aboard.has_value())
  {
    const GameLogic::Force& ship = world.ForceAt(*seat.aboard);
    location = CommonLogic::SeatLocation{ship.body, ship.flight};
  }
  std::vector<CommonLogic::DeskRegion> regions;
  for (const CommonLogic::PlaceId region : PlayerRegions(_desk))
  {
    regions.push_back(CommonLogic::DeskRegion{region, world.PlaceAt(region).body});
  }
  const CommonLogic::SimTime now = _desk.universe.Now();
  const std::int32_t scale = _desk.universe.DelayScaleHundredths();
  const CommonLogic::PlaceView& view = _desk.universe.View(_desk.seat);
  const CommonLogic::DeskInputs inputs{now, location, scale, regions, {}, {}};
  const CommonLogic::Desk desk = CommonLogic::ReadDesk(view, _desk.universe.System(), inputs);
  SeatReading reading;
  for (const CommonLogic::DeskEntry& entry : desk.entries)
  {
    if (const CommonLogic::DecisionLine* line = std::get_if<CommonLogic::DecisionLine>(&entry))
    {
      reading.offered.emplace_back(line->region, line->situation);
    }
  }
  // The seat holds the act-by the governor last reported, which light may not yet have brought up to
  // date, so whether an order would land in time is read against the governor's own, which decides.
  for (const CommonLogic::SituationReading& heard : view.Situations())
  {
    const auto region = std::ranges::find(regions, heard.report.region, &CommonLogic::DeskRegion::region);
    if (region == regions.end() || heard.report.situation.applied.has_value() || heard.report.situation.ended.has_value())
    {
      continue;
    }
    const CommonLogic::Situation& truth = _desk.universe.GovernorOf(heard.report.region)->Situations()[heard.report.situation.id];
    const CommonLogic::SeatLink link{location, region->governor, scale};
    if (!truth.applied.has_value() && !truth.ended.has_value() &&
        (!truth.actBy.has_value() || link.Lands(_desk.universe.System(), now) < *truth.actBy))
    {
      reading.reachable.emplace_back(heard.report.region, heard.report.situation.id);
    }
  }
  return reading;
}

/// The index of _response among its situation's three.
[[nodiscard]] constexpr std::size_t SlotOf(CommonLogic::Response _response) noexcept
{
  return static_cast<std::size_t>(static_cast<std::uint8_t>(_response) % CommonLogic::RESPONSES_PER_SITUATION);
}

/// When _occurrence's figures are read: the first step of the ledger at least _check's horizon after
/// it opened.
[[nodiscard]] inline CommonLogic::SimTime HorizonOf(const Occurrence& _occurrence, const FortnightCheck& _check) noexcept
{
  const std::int64_t stepMilliseconds = CHECK_LEDGER_STEP.InMilliseconds();
  const std::int64_t after = (_occurrence.opened + _check.horizon).InMilliseconds();
  return CommonLogic::SimTime::Milliseconds((after + stepMilliseconds - 1) / stepMilliseconds * stepMilliseconds);
}

/// One branch: from _start, the state at a step of the ledger before _occurrence opened, with
/// _response as its region's standing answer until the occurrence is answered or ends. _policy is
/// the policy's run, which _occurrence was read from. Fills the response's trial and figure. A
/// branch in which nothing was answered, as in the policy's run, is the policy's run, and takes
/// _policyHeld without running on.
inline void TryResponse(const GameLogic::RulersDesk& _start, const CheckLedger& _startLedger, const GameLogic::Universe& _policy,
                        const FortnightCheck& _check, Occurrence& _occurrence, CommonLogic::Response _response,
                        std::optional<std::int64_t> _policyHeld)
{
  GameLogic::RulersDesk desk = _start;
  CheckLedger ledger = _startLedger;
  const CommonLogic::Doctrine policy = _start.universe.Truth().PlaceAt(_occurrence.region).doctrine;
  CommonLogic::Doctrine tried = policy;
  tried.Stand(_response);
  if (!desk.universe.SetDoctrine(_occurrence.region, tried))
  {
    throw std::logic_error("The doctrine could not be set.");
  }
  const std::size_t slot = SlotOf(_response);
  const CommonLogic::SimTime end = HorizonOf(_occurrence, _check);
  const GameLogic::Governor* governor = desk.universe.GovernorOf(_occurrence.region);
  const GameLogic::Governor* policyGovernor = _policy.GovernorOf(_occurrence.region);
  std::optional<Trial> trial;

  // The habit's payee: the fortnight's raider base, the home of every raider the plan sends. An
  // assault names no contact, so the base is read from the raiders.
  const bool habit = _response == CommonLogic::Response::BuyThemOff;
  std::optional<GameLogic::Universe::BuyOffPayee> payee;
  const GameLogic::World& world = desk.universe.Truth();
  for (std::size_t index = 0; habit && !payee.has_value() && index < world.ForceCount(); ++index)
  {
    const GameLogic::Force& force = world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(index)});
    if (force.empire == GameLogic::RAIDER_EMPIRE && force.home.has_value())
    {
      payee = GameLogic::Universe::BuyOffPayee{force.empire, force.home};
    }
  }
  std::int32_t regionPaid = governor->BuyOffs();
  std::int64_t regionSpentTenths = governor->BuyOffTenths();
  std::int32_t payeePaid = payee.has_value() ? desk.universe.BuyOffsPaidTo(*payee) : 0;
  const auto countPayments = [&]
  {
    const std::int32_t nowRegion = governor->BuyOffs();
    const std::int32_t nowPayee = payee.has_value() ? desk.universe.BuyOffsPaidTo(*payee) : 0;
    const std::int32_t payments = nowRegion - regionPaid;
    const std::int64_t spent = governor->BuyOffTenths() - regionSpentTenths;
    for (std::int32_t payment = 0; payment < payments; ++payment)
    {
      _occurrence.habitPricesTenths.push_back(nowPayee - payeePaid == payments ? spent / payments : -1);
    }
    regionPaid = nowRegion;
    regionSpentTenths = governor->BuyOffTenths();
    payeePaid = nowPayee;
  };

  while (desk.universe.Now() < end)
  {
    StepLedger(desk, end, ledger);
    if (habit)
    {
      countPayments();
    }
    if (trial.has_value() || desk.universe.Now() < _occurrence.opened)
    {
      continue;
    }
    const std::span<const CommonLogic::Situation> situations = governor->Situations();
    if (_occurrence.situation >= situations.size() || situations[_occurrence.situation].about != _occurrence.about ||
        situations[_occurrence.situation].contact != _occurrence.contact)
    {
      _occurrence.trials[slot] = Trial::Diverged;
      return;
    }
    const CommonLogic::Situation& situation = situations[_occurrence.situation];
    if (situation.applied.has_value())
    {
      if (*situation.applied != _response)
      {
        _occurrence.trials[slot] = Trial::NotOnOffer;
        return;
      }
      // What else the standing answer answered that the policy did not.
      const std::span<const CommonLogic::Situation> policySituations = policyGovernor->Situations();
      for (const CommonLogic::Situation& other : situations)
      {
        if (other.id != situation.id && other.about.kind == situation.about.kind && other.applied == _response && !other.byOrder &&
            (other.id >= policySituations.size() || policySituations[other.id].applied != _response))
        {
          ++_occurrence.spills;
        }
      }
      trial = Trial::Measured;
    }
    else if (situation.ended.has_value())
    {
      if (!_occurrence.applied.has_value())
      {
        _occurrence.trials[slot] = Trial::Unanswered;
        _occurrence.heldTenths[slot] = _policyHeld;
        return;
      }
      trial = Trial::Unanswered;
    }
    // Buy them off, once it has answered, stays as the habit; anything else goes back.
    if (trial.has_value() && !(habit && trial == Trial::Measured) && !desk.universe.SetDoctrine(_occurrence.region, policy))
    {
      throw std::logic_error("The doctrine could not be restored.");
    }
  }
  _occurrence.trials[slot] = trial.value_or(Trial::Unanswered);
  _occurrence.heldTenths[slot] = HeldTenths(desk, ledger);
}

/// Runs the fortnight _check names under the policy, and, if asked, each response's counterfactual
/// for every occurrence. The occurrences are in the order they opened, region by region within a
/// step.
[[nodiscard]] inline std::vector<Occurrence> RunFortnightCheck(const FortnightCheck& _check)
{
  struct Snapshot
  {
    GameLogic::RulersDesk desk;
    CheckLedger ledger;
  };

  GameLogic::RulersDesk desk = MakeGeneratedFortnight(_check);
  CheckLedger ledger;
  const std::array<CommonLogic::PlaceId, 3> regions = PlayerRegions(desk);
  std::array<std::size_t, 3> seen{};
  std::vector<Occurrence> occurrences;
  std::vector<std::size_t> snapshotOf; // for each occurrence, its snapshot
  std::vector<Snapshot> snapshots;
  const CommonLogic::SimTime fortnightEnd = CommonLogic::SimTime::Start() + _check.fortnight;
  const CommonLogic::SimTime end = fortnightEnd + _check.horizon;

  while (desk.universe.Now() < end)
  {
    std::optional<Snapshot> before;
    if (_check.counterfactuals && desk.universe.Now() < fortnightEnd)
    {
      before = Snapshot{desk, ledger};
    }
    StepLedger(desk, end, ledger);
    const CommonLogic::SimTime now = desk.universe.Now();

    for (std::size_t index = 0; index < regions.size(); ++index)
    {
      const std::span<const CommonLogic::Situation> situations = desk.universe.GovernorOf(regions[index])->Situations();
      for (; seen[index] < situations.size(); ++seen[index])
      {
        const CommonLogic::Situation& situation = situations[seen[index]];
        if (situation.opened >= fortnightEnd)
        {
          continue;
        }
        Occurrence occurrence;
        occurrence.region = regions[index];
        occurrence.situation = situation.id;
        occurrence.about = situation.about;
        occurrence.contact = situation.contact;
        occurrence.opened = situation.opened;
        occurrence.ordinal = static_cast<std::uint32_t>(
          std::ranges::count_if(situations.first(seen[index]), [&](const CommonLogic::Situation& _earlier)
                                { return _earlier.about == situation.about && _earlier.contact == situation.contact; }));
        if (before.has_value())
        {
          if (snapshots.empty() || snapshots.back().desk.universe.Now() != before->desk.universe.Now())
          {
            snapshots.push_back(*before);
          }
          snapshotOf.push_back(snapshots.size() - 1);
        }
        occurrences.push_back(occurrence);
      }
    }

    const SeatReading seat = ReadSeat(desk);
    for (Occurrence& occurrence : occurrences)
    {
      const SituationRef ref{occurrence.region, occurrence.situation};
      occurrence.offered = occurrence.offered || std::ranges::find(seat.offered, ref) != seat.offered.end();
      occurrence.reachable = occurrence.reachable || std::ranges::find(seat.reachable, ref) != seat.reachable.end();
    }

    // The policy's figure for every occurrence whose horizon is now, and its answer by then.
    for (Occurrence& occurrence : occurrences)
    {
      if (now != HorizonOf(occurrence, _check))
      {
        continue;
      }
      const CommonLogic::Situation& situation = desk.universe.GovernorOf(occurrence.region)->Situations()[occurrence.situation];
      occurrence.actBy = situation.actBy;
      occurrence.applied = situation.applied;
      occurrence.ended = situation.ended;
      occurrence.doctrine = desk.universe.Truth().PlaceAt(occurrence.region).doctrine.AnswerTo(occurrence.about.kind);
      const std::int64_t held = HeldTenths(desk, ledger);
      const std::array<CommonLogic::Response, CommonLogic::RESPONSES_PER_SITUATION> responses =
        CommonLogic::ResponsesTo(occurrence.about.kind);
      for (std::size_t slot = 0; slot < responses.size(); ++slot)
      {
        if (situation.applied == responses[slot])
        {
          occurrence.trials[slot] = Trial::Measured;
          occurrence.heldTenths[slot] = held;
        }
        else if (!situation.applied.has_value() && responses[slot] == occurrence.doctrine)
        {
          occurrence.trials[slot] = Trial::Unanswered;
          occurrence.heldTenths[slot] = held;
        }
      }
    }
  }

  if (!_check.counterfactuals)
  {
    return occurrences;
  }
  for (std::size_t index = 0; index < occurrences.size(); ++index)
  {
    Occurrence& occurrence = occurrences[index];
    const Snapshot& start = snapshots[snapshotOf[index]];
    const std::array<CommonLogic::Response, CommonLogic::RESPONSES_PER_SITUATION> responses =
      CommonLogic::ResponsesTo(occurrence.about.kind);
    std::optional<std::int64_t> policyHeld;
    for (const std::optional<std::int64_t>& held : occurrence.heldTenths)
    {
      if (held.has_value())
      {
        policyHeld = held;
      }
    }
    for (std::size_t slot = 0; slot < responses.size(); ++slot)
    {
      if (occurrence.heldTenths[slot].has_value())
      {
        continue;
      }
      TryResponse(start.desk, start.ledger, desk.universe, _check, occurrence, responses[slot], policyHeld);
    }
    if (_check.branchApplied && occurrence.applied.has_value())
    {
      Occurrence again = occurrence;
      const std::size_t slot = SlotOf(*occurrence.applied);
      again.heldTenths[slot].reset();
      TryResponse(start.desk, start.ledger, desk.universe, _check, again, *occurrence.applied, policyHeld);
      occurrence.appliedBranchHeldTenths = again.heldTenths[slot];
      occurrence.appliedBranchSpills = again.spills - occurrence.spills;
    }
  }
  return occurrences;
}

/// A response is the best answer when it was on offer and lost no more than a material over the
/// least, as in ADR-011's sweep.
inline constexpr std::int64_t CHECK_BEST_MARGIN_TENTHS = 10;

/// Which of _occurrence's responses are the best answer, by D57.
[[nodiscard]] inline std::array<bool, CommonLogic::RESPONSES_PER_SITUATION> BestAnswers(const Occurrence& _occurrence)
{
  std::optional<std::int64_t> most;
  for (const std::optional<std::int64_t>& held : _occurrence.heldTenths)
  {
    if (held.has_value() && (!most.has_value() || *held > *most))
    {
      most = held;
    }
  }
  std::array<bool, CommonLogic::RESPONSES_PER_SITUATION> best{};
  for (std::size_t slot = 0; slot < best.size(); ++slot)
  {
    const std::optional<std::int64_t>& held = _occurrence.heldTenths[slot];
    best[slot] = held.has_value() && most.has_value() && *held + CHECK_BEST_MARGIN_TENTHS >= *most;
  }
  return best;
}

} // namespace GameLogicTests
