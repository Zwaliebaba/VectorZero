#include "pch.h"

#include "Catalogue.h"
#include "Convoy.h"
#include "Doctrine.h"
#include "SaveArchive.h"
#include "Flight.h"
#include "Governor.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "Situation.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::PlaceId;
using CommonLogic::Response;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::Situation;
using CommonLogic::SituationKind;
using CommonLogic::SituationSubject;
using GameLogic::Convoy;
using GameLogic::ConvoyState;
using GameLogic::PLAYER_EMPIRE;
using GameLogic::RAIDER_EMPIRE;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 12;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

[[nodiscard]] SimTime ArrivalOf(const GameLogic::Universe& _universe, ForceId _force)
{
  const std::optional<CommonLogic::Flight>& flight = _universe.Truth().ForceAt(_force).flight;
  if (!flight.has_value())
  {
    throw std::logic_error("The force is not in flight.");
  }
  return flight->arrival;
}

/// A raider of _points that leaves Ashfall, its home, at _departure for _to.
[[nodiscard]] ForceId RaiderLeaving(GameLogic::Universe& _universe, std::int32_t _points, BodyId _to, SimTime _departure)
{
  const std::optional<ForceId> raider = _universe.AddForceInFlight(RAIDER_EMPIRE, _points, ASHFALL, _to, _departure, ONE_G);
  if (!raider.has_value() || !_universe.SetHome(*raider, ASHFALL))
  {
    throw std::logic_error("A raider could not be placed.");
  }
  return *raider;
}

/// A raider of _points that leaves Ashfall, its home, so as to arrive at _to near _arrival: the
/// orbits drift while it flies, so the departure is corrected twice from the flight it gives.
[[nodiscard]] ForceId RaiderArriving(GameLogic::Universe& _universe, std::int32_t _points, BodyId _to, SimTime _arrival)
{
  SimTime departure = _arrival;
  for (int step = 0; step < 3; ++step)
  {
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(_universe.System(), ASHFALL, _to, departure, ONE_G);
    if (!flight.has_value())
    {
      throw std::logic_error("The flight cannot be flown.");
    }
    departure = departure + (_arrival - flight->arrival);
  }
  return RaiderLeaving(_universe, _points, _to, departure);
}

/// A convoy of 30 propellant from Vesper Works to _to, leaving at _departure.
[[nodiscard]] std::uint32_t Sail(GameLogic::RulersDesk& _desk, BodyId _to, SimTime _departure)
{
  Convoy convoy;
  convoy.empire = PLAYER_EMPIRE;
  convoy.from = VESPER_WORKS;
  convoy.to = _to;
  convoy.fromPool = _desk.vesperPropellant;
  convoy.toPool = _desk.homePropellant;
  convoy.loadedTenths = 300;
  convoy.cargoTenths = 300;
  convoy.departure = _departure;
  const std::optional<std::uint32_t> sailed = _desk.universe.AddConvoy(convoy);
  if (!sailed.has_value())
  {
    throw std::logic_error("The convoy cannot sail.");
  }
  return *sailed;
}

[[nodiscard]] const Convoy& ConvoyOf(const GameLogic::Universe& _universe, std::uint32_t _convoy)
{
  return _universe.Convoys()[_convoy];
}

[[nodiscard]] const Situation* Raised(const GameLogic::Universe& _universe, PlaceId _region, const SituationSubject& _about)
{
  const GameLogic::Governor* governor = _universe.GovernorOf(_region);
  if (governor == nullptr)
  {
    throw std::logic_error("The region has no governor.");
  }
  for (const Situation& situation : governor->Situations())
  {
    if (situation.about == _about)
    {
      return &situation;
    }
  }
  return nullptr;
}

[[nodiscard]] CommonLogic::Doctrine Standing(Response _response)
{
  CommonLogic::Doctrine doctrine;
  doctrine.Stand(_response);
  return doctrine;
}

} // namespace

// MvpPlan S4.5: convoys, met only at the ends of their flights (the owner's answer of 5 December
// 2026).
TEST_CLASS(ConvoyTests)
{
public:
  // Section 12's convoys: V-7 lands 30 propellant at Halla on Wednesday at 12:00, P-2 its 20 and the
  // consignment on Saturday at 18:00, and Vesper's own leaves on Tuesday at 07:00.
  TEST_METHOD(SectionTwelvesConvoysArriveWhenTheySay)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddConvoys(desk);
    GameLogic::Universe& universe = desk.universe;
    const SimTime v7 = SimTime::Start() + SimDuration::Hours(53);
    const SimTime p2 = SimTime::Start() + SimDuration::Hours(131);
    // To the millisecond, or one after where the departure's search rounds the arrival up.
    const auto lands = [&](std::uint32_t _convoy, SimTime _due)
    {
      const SimDuration late = ConvoyOf(universe, _convoy).arrival - _due;
      return late >= SimDuration::Milliseconds(0) && late <= SimDuration::Milliseconds(1);
    };
    Assert::IsTrue(lands(desk.v7, v7) && ConvoyOf(universe, desk.v7).state == ConvoyState::InFlight);
    Assert::IsTrue(lands(desk.p2, p2) && ConvoyOf(universe, desk.p2).consignment);

    const std::int64_t vesper = universe.PoolAmountTenths(desk.vesperPropellant);
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(1)));
    Assert::AreEqual(std::size_t{3}, universe.Convoys().size());
    const Convoy& weekly = universe.Convoys()[2];
    Assert::IsTrue(weekly.state == ConvoyState::InFlight && weekly.departure == SimTime::Start() + SimDuration::Days(1));
    Assert::AreEqual(vesper + 60 - 300, universe.PoolAmountTenths(desk.vesperPropellant)); // a day of 6, less the load

    const SimTime v7Lands = ConvoyOf(universe, desk.v7).arrival;
    static_cast<void>(universe.AdvanceTo(v7Lands - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolAmountTenths(desk.homePropellant);
    static_cast<void>(universe.AdvanceTo(v7Lands));
    Assert::AreEqual(before + 300, universe.PoolAmountTenths(desk.homePropellant));
    Assert::IsTrue(ConvoyOf(universe, desk.v7).state == ConvoyState::Delivered);

    static_cast<void>(universe.AdvanceTo(ConvoyOf(universe, desk.p2).arrival));
    Assert::IsTrue(ConvoyOf(universe, desk.p2).state == ConvoyState::Delivered);
  }

  // A raider that docks at Brask two hours before the convoy lands, and leaves after one, does not
  // touch it: there is nothing between the ends of a flight to meet it in. One still docked there
  // when it lands takes its cargo. (A raider docked for days would have sacked Brask and gone home.)
  TEST_METHOD(AConvoyIsMetOnlyAtTheEndsOfItsFlight)
  {
    const auto landing = [](bool _raiderStays)
    {
      GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
      GameLogic::Universe& universe = desk.universe;
      Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::Stay)));
      const std::uint32_t convoy = Sail(desk, BRASK, SimTime::Start());
      const SimTime lands = ConvoyOf(universe, convoy).arrival;
      const ForceId raider = RaiderArriving(universe, 2, BRASK, lands - SimDuration::Hours(2));
      Assert::IsTrue(ArrivalOf(universe, raider) > lands - SimDuration::Hours(3) &&
                     ArrivalOf(universe, raider) < lands - SimDuration::Hours(1));
      static_cast<void>(universe.AdvanceTo(ArrivalOf(universe, raider) + SimDuration::Hours(1)));
      if (!_raiderStays)
      {
        Assert::IsTrue(universe.Dispatch(raider, ASHFALL, ONE_G));
      }
      static_cast<void>(universe.AdvanceTo(lands));
      return std::pair{ConvoyOf(universe, convoy).state, universe.Truth().ForceAt(raider).cargoPropellantTenths};
    };
    const auto [gone, nothing] = landing(false);
    Assert::IsTrue(gone == ConvoyState::Delivered);
    Assert::AreEqual(std::int64_t{0}, nothing);
    const auto [stayed, taken] = landing(true);
    Assert::IsTrue(stayed == ConvoyState::Raided);
    Assert::AreEqual(std::int64_t{300}, taken);
  }

  // A raider of 8 at Vesper Works sends the guard inside the walls and stays: the convoy due to leave
  // two hours later is taken as it goes, and what it loaded rides with the raider.
  TEST_METHOD(AConvoyLeavingPastARaiderIsTaken)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ForceId raider = RaiderLeaving(universe, 8, VESPER_WORKS, SimTime::Start());
    const SimTime arrives = ArrivalOf(universe, raider);
    const std::uint32_t convoy = Sail(desk, HALLA, arrives + SimDuration::Hours(2));
    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Hours(3)));
    Assert::IsTrue(universe.Truth().DockedAt(raider, universe.Now()) == VESPER_WORKS);
    Assert::IsTrue(ConvoyOf(universe, convoy).state == ConvoyState::Raided);
    Assert::AreEqual(std::int64_t{300}, universe.Truth().ForceAt(raider).cargoPropellantTenths);
  }

  // Standing to, Vesper Works keeps a convoy due to leave in port until the contact arrives.
  TEST_METHOD(AConvoyWaitsInPortWhileItsSettlementStandsTo)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SimTime launch = SimTime::Start() + SimDuration::Hours(40);
    static_cast<void>(universe.AdvanceTo(launch));
    const ForceId raider = RaiderLeaving(universe, 2, VESPER_WORKS, launch);
    const SimTime arrives = ArrivalOf(universe, raider);
    const SimTime due = launch + SimDuration::Hours(2);
    Assert::IsTrue(due < arrives);
    const std::uint32_t convoy = Sail(desk, HALLA, due);

    static_cast<void>(universe.AdvanceTo(due + SimDuration::Minutes(1)));
    Assert::IsTrue(universe.Truth().SettlementAt(desk.vesperWorks).standingTo);
    Assert::IsTrue(ConvoyOf(universe, convoy).state == ConvoyState::Waiting);
    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Minutes(1)));
    Assert::IsTrue(ConvoyOf(universe, convoy).state == ConvoyState::InFlight);
    Assert::IsTrue(ConvoyOf(universe, convoy).departure >= arrives);
  }

  // A raider is seen burning for Home. V-7, bound for Halla, is threatened before it enters the
  // approach; standing off, it arrives a day late.
  TEST_METHOD(StandingOffAddsADay)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddConvoys(desk);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::StandOff)));
    const ForceId raider = RaiderLeaving(universe, 3, HALLA, SimTime::Start());
    const SimTime due = ConvoyOf(universe, desk.v7).arrival;
    Assert::IsTrue(ArrivalOf(universe, raider) > due + SimDuration::Days(1));

    const SituationSubject about{SituationKind::ConvoyThreatened, desk.v7};
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(1)));
    const Situation* threatened = Raised(universe, desk.home, about);
    Assert::IsTrue(threatened != nullptr);
    // It carries V-7's passage, which names the convoy to the seat (the owner's decision of 5
    // December 2026).
    const GameLogic::Convoy& v7 = ConvoyOf(universe, desk.v7);
    const std::optional<CommonLogic::ConvoyPassage> passage = threatened != nullptr ? threatened->convoy : std::nullopt;
    Assert::IsTrue(passage.has_value() && passage->from == v7.from && passage->to == v7.to && passage->departure == v7.departure);
    const SimTime actBy = threatened != nullptr ? threatened->actBy.value_or(SimTime::Start()) : SimTime::Start();
    Assert::IsTrue(actBy == ConvoyOf(universe, desk.v7).EntersApproach() - SimDuration::Hours(CommonLogic::CONVOY_ACT_BY_HOURS));

    static_cast<void>(universe.AdvanceTo(actBy + SimDuration::Minutes(1)));
    Assert::IsTrue(ConvoyOf(universe, desk.v7).stoodOff);
    Assert::IsTrue(ConvoyOf(universe, desk.v7).arrival == due + SimDuration::Days(CommonLogic::STAND_OFF_DAYS));
    static_cast<void>(universe.AdvanceTo(due + SimDuration::Hours(1)));
    Assert::IsTrue(ConvoyOf(universe, desk.v7).state == ConvoyState::InFlight);
    static_cast<void>(universe.AdvanceTo(due + SimDuration::Days(1)));
    Assert::IsTrue(ConvoyOf(universe, desk.v7).state == ConvoyState::Delivered);
  }

  // Turning back is offered only before the midpoint. Vesper's Tuesday convoy, an hour out, is
  // turned back by the seat's answer and comes home as long after as it had flown, its cargo whole;
  // V-7, past its midpoint, cannot be, and presses on.
  TEST_METHOD(TurningBackIsOfferedOnlyBeforeTheMidpoint)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddConvoys(desk);
    GameLogic::Universe& universe = desk.universe;
    static_cast<void>(RaiderLeaving(universe, 3, HALLA, SimTime::Start()));
    const SimTime tuesday = SimTime::Start() + SimDuration::Days(1);
    static_cast<void>(universe.AdvanceTo(tuesday + SimDuration::Hours(1)));
    const std::uint32_t weekly = 2;
    Assert::IsTrue(ConvoyOf(universe, weekly).state == ConvoyState::InFlight);
    Assert::IsTrue(universe.Now() < ConvoyOf(universe, weekly).Midpoint());
    Assert::IsTrue(universe.Now() > ConvoyOf(universe, desk.v7).Midpoint());

    const auto turnBack = [&](std::uint32_t _convoy)
    {
      CommonLogic::OrderRequest answer{CommonLogic::OrderKind::Answer, desk.home};
      answer.response = Response::TurnBack;
      answer.premise = {SituationKind::ConvoyThreatened, _convoy};
      Assert::IsTrue(universe.Submit(desk.seat, answer).has_value());
    };
    turnBack(weekly);
    turnBack(desk.v7);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));

    const Convoy& home = ConvoyOf(universe, weekly);
    Assert::IsTrue(home.turnedBack && home.Destination() == VESPER_WORKS);
    const Situation* weeklyThreat = Raised(universe, desk.home, {SituationKind::ConvoyThreatened, weekly});
    Assert::IsTrue(weeklyThreat != nullptr && weeklyThreat->applied == Response::TurnBack && weeklyThreat->byOrder);
    const Situation* v7Threat = Raised(universe, desk.home, {SituationKind::ConvoyThreatened, desk.v7});
    Assert::IsTrue(v7Threat != nullptr && v7Threat->applied == Response::PressOn);
    Assert::IsFalse(ConvoyOf(universe, desk.v7).turnedBack);

    const SimTime back = home.arrival;
    static_cast<void>(universe.AdvanceTo(back - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolAmountTenths(desk.vesperPropellant);
    static_cast<void>(universe.AdvanceTo(back));
    Assert::IsTrue(ConvoyOf(universe, weekly).state == ConvoyState::Delivered);
    Assert::AreEqual(before + 300, universe.PoolAmountTenths(desk.vesperPropellant));
  }

  // A standing Turn back is given early enough to land before the midpoint (the owner's answer of
  // 5 December 2026): Vesper's Tuesday convoy, threatened by a raider bound for Halla, is given the
  // word from Halla minutes of light before its midpoint, is still on its way two seconds before it,
  // and has turned back by it. V-7, already past its midpoint, cannot be turned back, and presses
  // on by default.
  TEST_METHOD(AStandingTurnBackLandsBeforeTheMidpoint)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddConvoys(desk);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::TurnBack)));
    const ForceId raider = RaiderLeaving(universe, 3, HALLA, SimTime::Start() + SimDuration::Days(2));
    const std::uint32_t weekly = 2;

    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Days(1) + SimDuration::Hours(1)));
    const SimTime midpoint = ConvoyOf(universe, weekly).Midpoint();
    Assert::IsTrue(ArrivalOf(universe, raider) > midpoint);
    static_cast<void>(universe.AdvanceTo(midpoint - SimDuration::Seconds(2)));
    Assert::IsFalse(ConvoyOf(universe, weekly).turnedBack);
    static_cast<void>(universe.AdvanceTo(midpoint));
    Assert::IsTrue(ConvoyOf(universe, weekly).turnedBack);
    const Situation* threat = Raised(universe, desk.home, {SituationKind::ConvoyThreatened, weekly});
    Assert::IsTrue(threat != nullptr && threat->applied == Response::TurnBack && !threat->byOrder);

    const Situation* v7Threat = Raised(universe, desk.home, {SituationKind::ConvoyThreatened, desk.v7});
    Assert::IsTrue(v7Threat == nullptr || v7Threat->applied != Response::TurnBack);
    Assert::IsFalse(ConvoyOf(universe, desk.v7).turnedBack);
  }

  // A run saved with convoys in flight, one held and one on its route, catches up to the run that was
  // not saved.
  TEST_METHOD(ConvoysSurviveASave)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::AddConvoys(desk);
    GameLogic::Universe& universe = desk.universe;
    static_cast<void>(RaiderLeaving(universe, 3, HALLA, SimTime::Start()));
    const SimTime end = SimTime::Start() + SimDuration::Days(9);
    GameLogic::Universe straight = universe;
    static_cast<void>(straight.AdvanceTo(end));

    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(30)));
    // Saved with situations open and convoys in flight.
    const auto open = [](const GameLogic::Governor& _governor)
    { return std::ranges::any_of(_governor.Situations(), [](const Situation& _situation) { return !_situation.ended.has_value(); }); };
    Assert::IsTrue(std::ranges::any_of(universe.Governors(), open));
    Assert::IsTrue(std::ranges::any_of(universe.Convoys(), [](const Convoy& _convoy) { return _convoy.state == ConvoyState::InFlight; }));
    const NeuronCore::SaveArchive written = universe.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    if (loaded.has_value())
    {
      static_cast<void>(loaded->AdvanceTo(end));
      Assert::AreEqual(straight.StateHash(), loaded->StateHash());
    }
  }
};

} // namespace GameLogicTests
