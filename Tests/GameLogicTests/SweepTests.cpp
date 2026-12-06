#include "pch.h"

#include "Catalogue.h"
#include "Convoy.h"
#include "Doctrine.h"
#include "Flight.h"
#include "FortnightCheck.h"
#include "Governor.h"
#include "RulersDesk.h"
#include "Settlement.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::PlaceId;
using CommonLogic::Response;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::RulersDesk;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 100;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId TUVE{2};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId VESPER_CUT{4};
constexpr BodyId ASHFALL{5};
constexpr BodyId FARPOINT{7};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

// D57: what is lost for good, in materials. A point of strength is 20, a unit of propellant 3.
constexpr std::int64_t MATERIALS_PER_POINT = 20;
constexpr std::int64_t MATERIALS_PER_PROPELLANT = 3;

// A response is the best answer when it loses no more than a material over the least.
constexpr std::int64_t BEST_MARGIN_TENTHS = 10;

// The ledger is read this often, to count the use that rationing saved.
constexpr SimDuration LEDGER_STEP = SimDuration::Minutes(10);

/// What the empire holds at the end of a run. Use that rationing saved is not a gain: the stores
/// hold it only because the region went without, so it is counted apart and taken off.
struct Ledger
{
  std::int64_t strengthPoints = 0;
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
  // Tenths of a unit times percent times milliseconds, divided out once at the end.
  std::int64_t savedMaterials = 0;
  std::int64_t savedPropellant = 0;
};

[[nodiscard]] bool IsMaterials(const RulersDesk& _desk, std::uint32_t _pool) noexcept
{
  return _pool == _desk.homeMaterials || _pool == _desk.vesperMaterials || _pool == _desk.paleMaterials;
}

/// Runs _desk to _end, adding to _ledger the use that rationing saved on the way.
void RunTo(RulersDesk& _desk, SimTime _end, Ledger& _ledger)
{
  const GameLogic::World& world = _desk.universe.Truth();
  while (_desk.universe.Now() < _end)
  {
    const SimTime next = std::min(_end, _desk.universe.Now() + LEDGER_STEP);
    const std::int64_t stepMilliseconds = (next - _desk.universe.Now()).InMilliseconds();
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
          const std::int64_t saved = -share.ratePerDayTenths * (100 - CommonLogic::RATION_PERCENT) * stepMilliseconds;
          (IsMaterials(_desk, share.pool) ? _ledger.savedMaterials : _ledger.savedPropellant) += saved;
        }
      }
    }
    static_cast<void>(_desk.universe.AdvanceTo(next));
  }
}

/// Reads the stores, the cargo still to arrive and the strength at the end of a run into _ledger.
void Tally(const RulersDesk& _desk, Ledger& _ledger)
{
  const GameLogic::World& world = _desk.universe.Truth();
  for (std::size_t index = 0; index < world.ForceCount(); ++index)
  {
    const GameLogic::Force& force = world.ForceAt(ForceId{static_cast<std::uint16_t>(index)});
    if (force.empire == GameLogic::PLAYER_EMPIRE)
    {
      _ledger.strengthPoints += force.strengthPoints;
    }
  }
  for (const std::uint32_t pool : {_desk.homeMaterials, _desk.vesperMaterials, _desk.paleMaterials})
  {
    _ledger.materialsTenths += _desk.universe.PoolAmountTenths(pool);
  }
  for (const std::uint32_t pool : {_desk.homePropellant, _desk.vesperPropellant, _desk.palePropellant})
  {
    _ledger.propellantTenths += _desk.universe.PoolAmountTenths(pool);
  }
  const CargoAboard aboard = CargoAboardOf(_desk);
  _ledger.materialsTenths += aboard.materialsTenths;
  _ledger.propellantTenths += aboard.propellantTenths;
}

/// What a run lost for good against _base, in tenths of a material (D57).
[[nodiscard]] std::int64_t LossTenths(const Ledger& _base, const Ledger& _run) noexcept
{
  constexpr std::int64_t SAVED_DIVISOR = 100 * CommonLogic::MILLISECONDS_PER_DAY;
  const auto held = [](std::int64_t _storeTenths, std::int64_t _saved) { return _storeTenths - _saved / SAVED_DIVISOR; };
  return MATERIALS_PER_POINT * 10 * (_base.strengthPoints - _run.strengthPoints) +
         (held(_base.materialsTenths, _base.savedMaterials) - held(_run.materialsTenths, _run.savedMaterials)) +
         MATERIALS_PER_PROPELLANT *
           (held(_base.propellantTenths, _base.savedPropellant) - held(_run.propellantTenths, _run.savedPropellant));
}

/// A state of the world a response is tried in. It sets up the desk, with the threat only when
/// asked, runs it as far as it needs to, adding to the ledger, and returns when the run ends. The run without
/// the threat, under the default doctrine, is the one every response is measured against.
using Setup = std::function<SimTime(RulersDesk&, bool, Ledger&)>;

struct State
{
  PlaceId RulersDesk::*region;
  Setup setup;
};

[[nodiscard]] Ledger Run(const State& _state, std::optional<Response> _response)
{
  RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
  if (_response.has_value())
  {
    CommonLogic::Doctrine doctrine;
    doctrine.Stand(*_response);
    if (!desk.universe.SetDoctrine(desk.*_state.region, doctrine))
    {
      throw std::logic_error("The doctrine could not be set.");
    }
  }
  Ledger ledger;
  const SimTime end = _state.setup(desk, _response.has_value(), ledger);
  RunTo(desk, end, ledger);
  Tally(desk, ledger);
  return ledger;
}

/// What each of _responses lost in _state.
[[nodiscard]] std::array<std::int64_t, CommonLogic::RESPONSES_PER_SITUATION>
Losses(const State& _state, const std::array<Response, CommonLogic::RESPONSES_PER_SITUATION>& _responses)
{
  const Ledger base = Run(_state, std::nullopt);
  std::array<std::int64_t, CommonLogic::RESPONSES_PER_SITUATION> losses{};
  for (std::size_t index = 0; index < _responses.size(); ++index)
  {
    losses[index] = LossTenths(base, Run(_state, _responses[index]));
  }
  return losses;
}

[[nodiscard]] bool IsBest(const std::array<std::int64_t, CommonLogic::RESPONSES_PER_SITUATION>& _losses, std::size_t _index)
{
  return _losses[_index] <= *std::ranges::min_element(_losses) + BEST_MARGIN_TENTHS;
}

/// The sweep's rule: response i is the best answer in _states[i], and is not in the state after it.
/// So no response of the situation is never the best answer, and none always is.
void AssertEachIsBestSomewhereAndNoneAlways(const std::array<Response, CommonLogic::RESPONSES_PER_SITUATION>& _responses,
                                            const std::array<State, CommonLogic::RESPONSES_PER_SITUATION>& _states)
{
  std::array<std::array<std::int64_t, CommonLogic::RESPONSES_PER_SITUATION>, CommonLogic::RESPONSES_PER_SITUATION> losses{};
  for (std::size_t index = 0; index < _states.size(); ++index)
  {
    losses[index] = Losses(_states[index], _responses);
  }
  for (std::size_t index = 0; index < _responses.size(); ++index)
  {
    Assert::IsTrue(IsBest(losses[index], index), L"A response is not the best answer in its own state.");
    Assert::IsFalse(IsBest(losses[(index + 1) % losses.size()], index), L"A response is the best answer in every state.");
  }
}

/// A raider of _points, at home at Ashfall, flown at 1 g from the start of the run to _to, with
/// Vesper's stores first drawn down by what is taken. The run without the threat ends at the same
/// time.
[[nodiscard]] Setup RaidOn(BodyId _to, std::int32_t _points, std::int64_t _vesperMaterialsTakenTenths = 0,
                           std::int64_t _vesperPropellantTakenTenths = 0)
{
  return [=](RulersDesk& _desk, bool _threat, Ledger&)
  {
    if (_vesperMaterialsTakenTenths != 0 &&
        !_desk.universe.ScheduleDelivery(_desk.vesperMaterials, SimTime::Start(), -_vesperMaterialsTakenTenths))
    {
      throw std::logic_error("Vesper's materials could not be taken.");
    }
    if (_vesperPropellantTakenTenths != 0 &&
        !_desk.universe.ScheduleDelivery(_desk.vesperPropellant, SimTime::Start(), -_vesperPropellantTakenTenths))
    {
      throw std::logic_error("Vesper's propellant could not be taken.");
    }
    const std::optional<CommonLogic::Flight> flight =
      CommonLogic::PlanFlight(_desk.universe.System(), ASHFALL, _to, SimTime::Start(), ONE_G);
    if (!flight.has_value())
    {
      throw std::logic_error("The raid cannot be flown.");
    }
    if (_threat)
    {
      const std::optional<ForceId> raider =
        _desk.universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, _points, ASHFALL, _to, SimTime::Start(), ONE_G);
      if (!raider.has_value() || !_desk.universe.SetHome(*raider, ASHFALL))
      {
        throw std::logic_error("A raider could not be placed.");
      }
    }
    return flight->arrival + SimDuration::Days(10);
  };
}

/// A convoy of 30 propellant from Vesper Works to Halla, sailing at the start of the run. With the
/// threat, a raider of 12 from Ashfall docks at Halla two hours before the convoy is due, stays
/// _stayHours, and goes home. A raider of 12 beats the Home Squadron and holds the port; a weaker
/// one is chased off by Home's reserve, and at Brask any raider is gone at the sack, a day after it
/// docked, so the stay would never outlast a convoy standing off.
[[nodiscard]] Setup ConvoyIntoARaid(std::int64_t _stayHours)
{
  constexpr std::int32_t RAIDER_POINTS = 12;
  return [=](RulersDesk& _desk, bool _threat, Ledger& _ledger)
  {
    GameLogic::Convoy convoy;
    convoy.empire = GameLogic::PLAYER_EMPIRE;
    convoy.from = VESPER_WORKS;
    convoy.to = HALLA;
    convoy.fromPool = _desk.vesperPropellant;
    convoy.toPool = _desk.homePropellant;
    convoy.loadedTenths = CommonLogic::CONVOY_LOAD_UNITS * 10;
    convoy.cargoTenths = CommonLogic::CONVOY_LOAD_UNITS * 10;
    convoy.departure = SimTime::Start();
    const std::optional<std::uint32_t> sailed = _desk.universe.AddConvoy(convoy);
    if (!sailed.has_value())
    {
      throw std::logic_error("The convoy could not sail.");
    }
    const SimTime lands = _desk.universe.Convoys()[*sailed].arrival;
    if (_threat)
    {
      const SimTime docks = lands - SimDuration::Hours(2);
      SimTime departure = docks;
      for (int correction = 0; correction < 3; ++correction)
      {
        const std::optional<CommonLogic::Flight> flight =
          CommonLogic::PlanFlight(_desk.universe.System(), ASHFALL, HALLA, departure, ONE_G);
        if (!flight.has_value())
        {
          throw std::logic_error("The raid cannot be flown.");
        }
        departure = departure + (docks - flight->arrival);
      }
      const std::optional<ForceId> raider =
        _desk.universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, RAIDER_POINTS, ASHFALL, HALLA, departure, ONE_G);
      if (!raider.has_value() || !_desk.universe.SetHome(*raider, ASHFALL))
      {
        throw std::logic_error("A raider could not be placed.");
      }
      RunTo(_desk, _desk.universe.Truth().ForceAt(*raider).flight->arrival + SimDuration::Hours(_stayHours), _ledger);
      static_cast<void>(_desk.universe.Dispatch(*raider, ASHFALL, ONE_G));
    }
    return lands + SimDuration::Days(5);
  };
}

/// Home's propellant, drawn down at the start to _days of use; with _convoysDue, the convoys of
/// section 12 sail; with _noRunPossible, Vesper's and the Pale's propellant are at their reserves,
/// so no region can spare an emergency run. The run without the threat keeps its stock.
[[nodiscard]] Setup HomeRunningLow(std::int64_t _days, bool _convoysDue, bool _noRunPossible)
{
  return [=](RulersDesk& _desk, bool _threat, Ledger&)
  {
    if (_convoysDue)
    {
      GameLogic::AddConvoys(_desk);
    }
    if (_noRunPossible)
    {
      // Since cargo in flight is held at the read (ADR-011), a run from the Pale, still on its way,
      // is no longer a loss, so the Pale is drawn down as well as Vesper.
      for (const std::uint32_t pool : {_desk.vesperPropellant, _desk.palePropellant})
      {
        if (!_desk.universe.ScheduleDelivery(pool, SimTime::Start(),
                                             _desk.universe.PoolReserveTenths(pool) - _desk.universe.PoolAmountTenths(pool)))
        {
          throw std::logic_error("A region's propellant could not be drawn down.");
        }
      }
    }
    if (_threat)
    {
      const std::int64_t leftTenths = -_desk.universe.PoolRatePerDayTenths(_desk.homePropellant) * _days;
      const std::int64_t haveTenths = _desk.universe.PoolAmountTenths(_desk.homePropellant);
      if (haveTenths > leftTenths && !_desk.universe.ScheduleDelivery(_desk.homePropellant, SimTime::Start(), leftTenths - haveTenths))
      {
        throw std::logic_error("Home's propellant could not be drawn down.");
      }
    }
    return SimTime::Start() + SimDuration::Days(12);
  };
}

} // namespace

// S4.4: each response of the catalogue is the best answer in a state the designer can name, and
// none is the best answer in every state (D57). The states are the named ones the sweep of
// ADR-011 found; the sweep itself, through every strength, stay and stock, is in that ADR.
TEST_CLASS(SweepTests)
{
public:
  TEST_METHOD(UnknownContactInbound)
  {
    // Stand to against a raider of 4 at Vesper Works; shadow against 4 at Farpoint; cover the
    // approach against 3 at Farpoint.
    AssertEachIsBestSomewhereAndNoneAlways({Response::StandTo, Response::Shadow, Response::CoverTheApproach},
                                           {State{&RulersDesk::vesper, RaidOn(VESPER_WORKS, 4)},
                                            State{&RulersDesk::pale, RaidOn(FARPOINT, 4)}, State{&RulersDesk::pale, RaidOn(FARPOINT, 3)}});
  }

  TEST_METHOD(SettlementUnderAssault)
  {
    // Hold at Tuve against 3, which Home's relief beats; scuttle at Vesper Works against 8 with both
    // stores under their reserves, 10 materials and 20 propellant, so that there is nothing to pay
    // the raiders in kind (D76); buy them off at Tuve against 8, beyond the relief.
    AssertEachIsBestSomewhereAndNoneAlways({Response::Hold, Response::EvacuateAndScuttle, Response::BuyThemOff},
                                           {State{&RulersDesk::home, RaidOn(TUVE, 3)},
                                            State{&RulersDesk::vesper, RaidOn(VESPER_WORKS, 8, 300, 700)},
                                            State{&RulersDesk::home, RaidOn(TUVE, 8)}});
  }

  TEST_METHOD(SettlementThreatened)
  {
    // Relieve when the clock starts at Tuve against 3: relief at once would go to Brask, which
    // falls first. Relieve at once at Vesper Cut against 3. Stay at Brask against 10, which the
    // reserve cannot beat.
    AssertEachIsBestSomewhereAndNoneAlways({Response::RelieveWhenTheClockStarts, Response::RelieveAtOnce, Response::Stay},
                                           {State{&RulersDesk::home, RaidOn(TUVE, 3)}, State{&RulersDesk::vesper, RaidOn(VESPER_CUT, 3)},
                                            State{&RulersDesk::home, RaidOn(BRASK, 10)}});
  }

  TEST_METHOD(ConvoyThreatened)
  {
    // Press on when the raider leaves as the convoy lands; stand off when it stays half a day;
    // turn back when it stays a day and a half.
    AssertEachIsBestSomewhereAndNoneAlways({Response::PressOn, Response::StandOff, Response::TurnBack},
                                           {State{&RulersDesk::home, ConvoyIntoARaid(0)}, State{&RulersDesk::home, ConvoyIntoARaid(12)},
                                            State{&RulersDesk::home, ConvoyIntoARaid(36)}});
  }

  TEST_METHOD(SupplyRunningLow)
  {
    // Four days of Home's propellant left: ration with convoys due, an emergency run with none.
    // Three days left, with none due and no region able to spare a run: buy.
    AssertEachIsBestSomewhereAndNoneAlways({Response::Ration, Response::EmergencyRun, Response::Buy},
                                           {State{&RulersDesk::home, HomeRunningLow(4, true, false)},
                                            State{&RulersDesk::home, HomeRunningLow(4, false, false)},
                                            State{&RulersDesk::home, HomeRunningLow(3, false, true)}});
  }
};

} // namespace GameLogicTests
