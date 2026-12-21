#include "pch.h"

#include "AnswerComparison.h"
#include "Catalogue.h"
#include "Doctrine.h"
#include "Fight.h"
#include "Flight.h"
#include "Governor.h"
#include "Message.h"
#include "RulersDesk.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Situation.h"
#include "Track.h"
#include "Trip.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <cstdlib>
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
using CommonLogic::Situation;
using CommonLogic::SituationKind;
using CommonLogic::SituationSubject;
using GameLogic::PLAYER_EMPIRE;
using GameLogic::RAIDER_EMPIRE;
using GameLogic::SettlementId;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 11;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId BRASK{1};
constexpr BodyId TUVE{2};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId VESPER_CUT{4};

// Where a universe's save keeps its format, and the size of its buy-off tallies (ADR-006).
constexpr std::size_t FORMAT_OFFSET = 4;
constexpr std::size_t TALLY_COUNT_BYTES = 8;
constexpr std::size_t BASE_COUNT_BYTES = 8;                   // format 12's count of bases, after the tallies (ADR-029)
constexpr std::size_t STREAM_BYTES = 1;                       // format 12's presence byte of the opportunity stream, before them (ADR-033)
constexpr std::size_t SHIPS_COUNT_BYTES = 3 * std::size_t{8}; // its counts of Shipyards, ships and surveys, after the bases (ADR-032)
constexpr std::size_t RESEARCH_COUNT_BYTES = 8;               // and its count of empires' research, after those (ADR-031)
constexpr std::size_t TALLY_BYTES = 1 + 1 + 2 + 4;
constexpr BodyId ASHFALL{5};
constexpr BodyId PALE_HARBOR{6};
constexpr BodyId FARPOINT{7};

const CommonLogic::FlightProfile ONE_G = {CommonLogic::MILLI_G_PER_G, std::nullopt};

/// A flight's departure moved until it arrives at _arrival, to the millisecond: the orbits drift,
/// so a long flight is planned from its own date.
[[nodiscard]] SimTime DepartureFor(const GameLogic::Universe& _universe, BodyId _from, BodyId _to, SimTime _arrival,
                                   const CommonLogic::FlightProfile& _profile)
{
  const auto arrivalFrom = [&](SimTime _departure)
  {
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(_universe.System(), _from, _to, _departure, _profile);
    if (!flight.has_value())
    {
      throw std::logic_error("The flight cannot be flown.");
    }
    return flight->arrival;
  };

  // A secant search: a flight of years sees its ends move, so the arrival does not follow the
  // departure one for one.
  SimTime before = _arrival - (arrivalFrom(_arrival) - _arrival);
  SimTime after = before + SimDuration::Days(1);
  double missBefore = (arrivalFrom(before) - _arrival).InSeconds();
  for (int step = 0; step < 64; ++step)
  {
    const double missAfter = (arrivalFrom(after) - _arrival).InSeconds();
    if (std::abs(missAfter) <= 0.001)
    {
      return after;
    }
    const double slope = (missAfter - missBefore) / (after - before).InSeconds();
    if (slope == 0.0)
    {
      break;
    }
    before = after;
    missBefore = missAfter;
    after = after - SimDuration::Milliseconds(static_cast<std::int64_t>(std::llround(missAfter / slope * 1000.0)));
  }
  throw std::logic_error("The departure did not settle.");
}

/// A raider of _points from _from, its home, that arrives at _to at _arrival on _profile.
[[nodiscard]] ForceId RaiderArriving(GameLogic::Universe& _universe, std::int32_t _points, BodyId _from, BodyId _to, SimTime _arrival,
                                     const CommonLogic::FlightProfile& _profile = ONE_G)
{
  const SimTime departure = DepartureFor(_universe, _from, _to, _arrival, _profile);
  const std::optional<ForceId> raider = _universe.AddForceInFlight(RAIDER_EMPIRE, _points, _from, _to, departure, _profile);
  if (!raider.has_value() || !_universe.SetHome(*raider, _from))
  {
    throw std::logic_error("A raider could not be placed.");
  }
  return *raider;
}

[[nodiscard]] SimTime ArrivalOf(const GameLogic::Universe& _universe, ForceId _force)
{
  const std::optional<CommonLogic::Flight>& flight = _universe.Truth().ForceAt(_force).flight;
  if (!flight.has_value())
  {
    throw std::logic_error("The force is not in flight.");
  }
  return flight->arrival;
}

[[nodiscard]] const GameLogic::Governor& GovernorOf(const GameLogic::Universe& _universe, PlaceId _region)
{
  const GameLogic::Governor* governor = _universe.GovernorOf(_region);
  if (governor == nullptr)
  {
    throw std::logic_error("The region has no governor.");
  }
  return *governor;
}

/// The first situation the governor of _region raised about _about, open or not.
[[nodiscard]] const Situation* Raised(const GameLogic::Universe& _universe, PlaceId _region, const SituationSubject& _about)
{
  for (const Situation& situation : GovernorOf(_universe, _region).Situations())
  {
    if (situation.about == _about)
    {
      return &situation;
    }
  }
  return nullptr;
}

/// Advances until the governor of _region has applied a response to a situation about _about, and
/// returns the situation as it stands then.
[[nodiscard]] Situation AppliedBy(GameLogic::Universe& _universe, PlaceId _region, const SituationSubject& _about, SimTime _limit)
{
  for (SimTime at = _universe.Now(); at <= _limit; at = at + SimDuration::Minutes(1))
  {
    static_cast<void>(_universe.AdvanceTo(at));
    const Situation* situation = Raised(_universe, _region, _about);
    if (situation != nullptr && situation->applied.has_value())
    {
      return *situation;
    }
  }
  throw std::logic_error("No response was applied in time.");
}

/// A buy-off as a test reads it: what each store paid, what that is worth as the price counts it,
/// and what a sack of the region would have taken the moment before, valued the same way.
struct Payment
{
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
  std::int64_t paidTenths = 0;
  std::int64_t lootTenths = 0;
};

/// What the stores _materials and _propellant of _region pay for a buy-off to _payee, stepping a
/// second at a time until the payment is counted, by _limit: each store's drop across that second,
/// which is too short for the works to add anything, and the loot as it stood at the start of it.
[[nodiscard]] Payment PaidFor(GameLogic::Universe& _universe, PlaceId _region, std::uint32_t _materials, std::uint32_t _propellant,
                              const GameLogic::Universe::BuyOffPayee& _payee, SimTime _limit)
{
  const std::int32_t paid = _universe.BuyOffsPaidTo(_payee);
  for (SimTime at = _universe.Now(); at <= _limit; at = at + SimDuration::Seconds(1))
  {
    const std::int64_t materials = _universe.PoolAmountTenths(_materials);
    const std::int64_t propellant = _universe.PoolAmountTenths(_propellant);
    const GameLogic::Plunder loot = _universe.SackLootOf(_region);
    static_cast<void>(_universe.AdvanceTo(at));
    if (_universe.BuyOffsPaidTo(_payee) != paid)
    {
      Payment payment;
      payment.materialsTenths = materials - _universe.PoolAmountTenths(_materials);
      payment.propellantTenths = propellant - _universe.PoolAmountTenths(_propellant);
      payment.paidTenths = GameLogic::LootValueTenths(payment.materialsTenths, payment.propellantTenths);
      payment.lootTenths = GameLogic::LootValueTenths(loot.materialsTenths, loot.propellantTenths);
      return payment;
    }
  }
  throw std::logic_error("No buy-off was paid in time.");
}

[[nodiscard]] CommonLogic::Doctrine Standing(Response _response)
{
  CommonLogic::Doctrine doctrine;
  doctrine.Stand(_response);
  return doctrine;
}

[[nodiscard]] SituationSubject About(SituationKind _kind, BodyId _body)
{
  return {_kind, _body.index};
}

[[nodiscard]] double Minutes(SimDuration _duration)
{
  return _duration.InSeconds() / 60.0;
}

/// The Pale shadows a raider of 3 bound for Pale Harbor from Ashfall, as AShadowSplitsOffLooksAndRejoins
/// has it, and the run is advanced until the shadow has left on its trip (D415).
struct ShadowOut
{
  ForceId raider;
  ForceId shadow;
  CommonLogic::Trip trip;
};
[[nodiscard]] ShadowOut ShadowLeaves(GameLogic::RulersDesk& _desk)
{
  GameLogic::Universe& universe = _desk.universe;
  if (!universe.SetDoctrine(_desk.pale, Standing(Response::Shadow)))
  {
    throw std::logic_error("The doctrine was not set.");
  }
  const std::size_t forces = universe.Truth().ForceCount();
  const ForceId raider = RaiderArriving(universe, 3, ASHFALL, PALE_HARBOR, SimTime::Start() + SimDuration::Hours(30));
  static_cast<void>(AppliedBy(universe, _desk.pale, About(SituationKind::UnknownContactInbound, PALE_HARBOR),
                              ArrivalOf(universe, raider) - SimDuration::Minutes(1)));
  const ForceId shadow{static_cast<std::uint16_t>(forces + 1)};
  for (int second = 0; second < 3'600; ++second)
  {
    if (universe.Truth().ForceCount() > shadow.index)
    {
      if (const std::optional<CommonLogic::Trip>& trip = universe.Truth().ForceAt(shadow).trip; trip.has_value())
      {
        return {raider, shadow, *trip};
      }
    }
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(1)));
  }
  throw std::logic_error("No shadow left.");
}

/// The bytes of _trip as a save holds them (ADR-006, ADR-088).
[[nodiscard]] std::vector<std::byte> TripBytes(CommonLogic::Trip _trip)
{
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
  _trip.Serialize(archive);
  return archive.Bytes();
}

/// _bytes as a build from before D415 wrote them: every copy of _trip taken out, a shadow's presence
/// byte of 2 set back to 1, and a force report's byte that says a trip follows set back to 0. The
/// shadow it is for is a force of its own, which has no flight. How many copies were taken out.
[[nodiscard]] std::size_t WithoutTrip(std::vector<std::byte>& _bytes, const CommonLogic::Trip& _trip)
{
  constexpr std::size_t SHADOWING_BYTES = 2 + 2 + 2 + 8; // of, contact, region and back, before the trip
  const std::vector<std::byte> trip = TripBytes(_trip);
  std::size_t taken = 0;
  for (auto found = std::ranges::search(_bytes, trip); !found.empty(); found = std::ranges::search(_bytes, trip))
  {
    const auto at = static_cast<std::size_t>(found.begin() - _bytes.begin());
    if (_bytes[at - 1] == std::byte{2})
    {
      _bytes[at - 1] = std::byte{0}; // a force report's: no flight, and now no trip
    }
    else if (_bytes[at - SHADOWING_BYTES - 1] == std::byte{2})
    {
      _bytes[at - SHADOWING_BYTES - 1] = std::byte{1}; // the shadow's own: away on its timer alone
    }
    else
    {
      throw std::logic_error("A trip was found where none goes.");
    }
    _bytes.erase(found.begin(), found.end());
    ++taken;
  }
  return taken;
}

} // namespace

// MvpPlan S4.4: the catalogue of section 13 as data.
TEST_CLASS(CatalogueTests)
{
public:
  TEST_METHOD(EachSituationHasThreeResponsesAndTheFirstIsItsDefault)
  {
    std::vector<int> seen(CommonLogic::RESPONSE_COUNT, 0);
    for (std::uint8_t kind = 0; kind < CommonLogic::SITUATION_KIND_COUNT; ++kind)
    {
      const auto situation = static_cast<SituationKind>(kind);
      for (const Response response : CommonLogic::ResponsesTo(situation))
      {
        Assert::IsTrue(CommonLogic::SituationOf(response) == situation);
        ++seen[static_cast<std::size_t>(response)];
      }
      Assert::IsTrue(CommonLogic::DefaultResponse(situation) == CommonLogic::ResponsesTo(situation)[0]);
    }
    for (const int count : seen)
    {
      Assert::AreEqual(1, count);
    }
    Assert::IsTrue(CommonLogic::DefaultResponse(SituationKind::UnknownContactInbound) == Response::StandTo);
    Assert::IsTrue(CommonLogic::DefaultResponse(SituationKind::SettlementUnderAssault) == Response::Hold);
    Assert::IsTrue(CommonLogic::DefaultResponse(SituationKind::SettlementThreatened) == Response::RelieveWhenTheClockStarts);
    Assert::IsTrue(CommonLogic::DefaultResponse(SituationKind::ConvoyThreatened) == Response::PressOn);
    Assert::IsTrue(CommonLogic::DefaultResponse(SituationKind::SupplyLow) == Response::Ration);
  }

  TEST_METHOD(ADoctrineAnswersWithItsStandingAnswerOrTheDefault)
  {
    CommonLogic::Doctrine doctrine;
    Assert::IsTrue(doctrine.AnswerTo(SituationKind::SupplyLow) == Response::Ration);
    doctrine.Stand(Response::Buy);
    doctrine.Stand(Response::Shadow);
    Assert::IsTrue(doctrine.AnswerTo(SituationKind::SupplyLow) == Response::Buy);
    Assert::IsTrue(doctrine.AnswerTo(SituationKind::UnknownContactInbound) == Response::Shadow);
    Assert::IsTrue(doctrine.AnswerTo(SituationKind::ConvoyThreatened) == Response::PressOn);
  }
};

// MvpPlan S4.4: each response of section 13 as the governor carries it out.
TEST_CLASS(ResponseTests)
{
public:
  // A raider burns for Farpoint, which has no guard: with no standing answer the Pale stands to, and
  // Farpoint makes a quarter less until the raider arrives.
  TEST_METHOD(StandToCutsWhatTheSettlementMakesUntilTheContactArrives)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(30));
    const SimTime arrives = ArrivalOf(universe, raider);

    const Situation inbound =
      AppliedBy(universe, desk.pale, About(SituationKind::UnknownContactInbound, FARPOINT), arrives - SimDuration::Minutes(1));
    Assert::IsTrue(inbound.applied == Response::StandTo && !inbound.byOrder);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(10)));
    Assert::IsTrue(universe.Truth().SettlementAt(desk.farpoint).standingTo);

    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Minutes(1)));
    Assert::IsFalse(universe.Truth().SettlementAt(desk.farpoint).standingTo);
    const Situation* ended = Raised(universe, desk.pale, About(SituationKind::UnknownContactInbound, FARPOINT));
    Assert::IsTrue(ended != nullptr && ended->ended.has_value());
  }

  // The Pale shadows a raider bound for Pale Harbor: one point of the guard splits off, sees who it
  // is and how strong, and rejoins the guard when it is back. Once it is identified the contact is
  // no longer unknown.
  TEST_METHOD(AShadowSplitsOffLooksAndRejoins)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.pale, Standing(Response::Shadow)));
    const std::size_t forces = universe.Truth().ForceCount();
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, PALE_HARBOR, SimTime::Start() + SimDuration::Hours(30));
    const SimTime arrives = ArrivalOf(universe, raider);

    const Situation inbound =
      AppliedBy(universe, desk.pale, About(SituationKind::UnknownContactInbound, PALE_HARBOR), arrives - SimDuration::Minutes(1));
    Assert::IsTrue(inbound.applied == Response::Shadow);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(10)));
    Assert::AreEqual(forces + 2, universe.Truth().ForceCount()); // the raider and the shadow
    const ForceId shadow{static_cast<std::uint16_t>(forces + 1)};
    const GameLogic::Force& split = universe.Truth().ForceAt(shadow);
    Assert::AreEqual(CommonLogic::SHADOW_POINTS, split.strengthPoints);
    Assert::IsTrue(split.shadowing.has_value());
    Assert::AreEqual(1, universe.Truth().ForceAt(desk.paleGuard).strengthPoints);
    const SimTime back = split.shadowing.has_value() ? split.shadowing->back : SimTime::Start();

    // What it saw reaches the Pale before the raider does, and ends the situation.
    static_cast<void>(universe.AdvanceTo(arrives - SimDuration::Minutes(1)));
    const CommonLogic::IdentificationReading* seen = universe.Truth().PlaceAt(desk.pale).view.FindIdentification(raider);
    Assert::IsTrue(seen != nullptr);
    Assert::AreEqual(3, seen != nullptr ? seen->identification.strengthPoints : 0);
    Assert::IsTrue(seen != nullptr && seen->identification.empire == RAIDER_EMPIRE);
    const Situation* identified = Raised(universe, desk.pale, About(SituationKind::UnknownContactInbound, PALE_HARBOR));
    Assert::IsTrue(identified != nullptr && identified->ended.has_value());

    static_cast<void>(universe.AdvanceTo(back + SimDuration::Seconds(1)));
    Assert::IsFalse(universe.Truth().ForceAt(shadow).shadowing.has_value());
  }

  // The shadow's trip (D415): it burns out at the raider from Pale Harbor's frame and passes where the
  // raider truly is at the meeting, minute-rounded as the meeting is, never above 1 g; it is at rest at
  // twice the gap at twice the time, and home when the flight home lands, rest to rest at 1 g. That is
  // when it is back: not a millisecond before.
  TEST_METHOD(AShadowFliesItsTripPastTheContactAndHome)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ShadowOut out = ShadowLeaves(desk);
    const CommonLogic::Trip& trip = out.trip;
    const CommonLogic::StarSystem& system = universe.System();
    Assert::IsTrue(trip.kind == CommonLogic::TripKind::Shadow && trip.subject == out.raider.index && trip.home == PALE_HARBOR);
    const auto& shadowing = universe.Truth().ForceAt(out.shadow).shadowing;
    Assert::IsTrue(shadowing.has_value() && shadowing->back == trip.lands);
    Assert::AreEqual(std::int64_t{0}, (trip.passes - trip.departure).InMilliseconds() % SimDuration::Minutes(1).InMilliseconds());

    const double passes = trip.passes.InSeconds();
    Assert::AreEqual(0.0, Distance(trip.PositionAt(system, passes), universe.Truth().ForcePositionAt(out.raider, passes)), 1.0);
    const double g = CommonLogic::AccelerationMetersPerSecondSquared(CommonLogic::MILLI_G_PER_G);
    Assert::IsTrue(trip.OutboundAccelerationMetersPerSecondSquared() <= g);
    Assert::AreEqual(trip.OutboundAccelerationMetersPerSecondSquared() * (passes - trip.departure.InSeconds()),
                     trip.SpeedOutMetersPerSecondAt(passes), 1e-6);
    const double turns = trip.TurnsForHome().InSeconds();
    Assert::AreEqual(2.0 * trip.passMeters, trip.DistanceOutMetersAt(turns), 1e-3);
    Assert::AreEqual(0.0, trip.SpeedOutMetersPerSecondAt(turns), 1e-9);
    Assert::IsTrue(trip.lands == trip.TurnsForHome() + SimDuration::SecondsRoundedUp(2.0 * std::sqrt(2.0 * trip.passMeters / g)));
    Assert::IsTrue(trip.lands <= trip.departure + (trip.passes - trip.departure) * std::int64_t{4});
    Assert::AreEqual(
      0.0, Distance(trip.PositionAt(system, trip.lands.InSeconds()), system.BodyPositionAt(PALE_HARBOR, trip.lands.InSeconds())), 1e-6);
    Assert::IsTrue(trip.PhaseAt(passes - 1.0) == CommonLogic::TripPhase::Accelerating &&
                   trip.PhaseAt(passes) == CommonLogic::TripPhase::Braking &&
                   trip.PhaseAt(turns) == CommonLogic::TripPhase::HomeAccelerating &&
                   trip.PhaseAt(trip.lands.InSeconds() - 1.0) == CommonLogic::TripPhase::HomeBraking &&
                   trip.PhaseAt(trip.lands.InSeconds()) == CommonLogic::TripPhase::Landed);

    static_cast<void>(universe.AdvanceTo(trip.lands - SimDuration::Milliseconds(1)));
    Assert::IsTrue(universe.Truth().ForceAt(out.shadow).shadowing.has_value());
    static_cast<void>(universe.AdvanceTo(trip.lands));
    Assert::IsFalse(universe.Truth().ForceAt(out.shadow).shadowing.has_value());
    Assert::IsFalse(universe.Truth().ForceAt(out.shadow).trip.has_value());
  }

  // On its trip the shadow is unseen and untouchable, as it always was (D415): no one's sensor sees it
  // move, for its truth stays at Pale Harbor, and it is neither docked there nor in the way of anyone.
  TEST_METHOD(AShadowOnItsTripIsUnseenAndUntouchable)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ShadowOut out = ShadowLeaves(desk);
    for (const SimTime at : {out.trip.passes, out.trip.TurnsForHome(), out.trip.lands - SimDuration::Seconds(1)})
    {
      static_cast<void>(universe.AdvanceTo(at));
      const GameLogic::World& truth = universe.Truth();
      Assert::IsFalse(truth.DockedAt(out.shadow, at).has_value());
      Assert::AreEqual(
        0.0, Distance(truth.ForcePositionAt(out.shadow, at.InSeconds()), universe.System().BodyPositionAt(PALE_HARBOR, at.InSeconds())),
        1e-6);
      Assert::IsTrue(truth.ForceStateAt(out.shadow, at.InSeconds()).phase == CommonLogic::DrivePhase::Docked);
      const std::vector<ForceId> present = truth.ForcesAt(PALE_HARBOR, PLAYER_EMPIRE, at);
      const std::vector<ForceId> hostile = truth.HostilesAt(PALE_HARBOR, RAIDER_EMPIRE, at);
      Assert::IsTrue(std::ranges::find(present, out.shadow) == present.end());
      Assert::IsTrue(std::ranges::find(hostile, out.shadow) == hostile.end());
    }
  }

  // The seat hears the shadow leave from Pale Harbor's report, carried by the Pale, with its course,
  // which it could not work out itself (D415): Pale Harbor's light takes some five hours to the court
  // ship at Vesper Works, so it hears late, but of the moment it left. Once it has landed, it hears
  // that it is back, of the moment it landed, with no course.
  TEST_METHOD(TheSeatHearsTheShadowLeaveOnItsCourseAndLand)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ShadowOut out = ShadowLeaves(desk);
    static_cast<void>(universe.AdvanceTo(out.trip.passes));
    Assert::IsTrue(universe.View(desk.seat).FindForce(out.shadow) == nullptr);

    static_cast<void>(universe.AdvanceTo(out.trip.lands));
    const CommonLogic::ForceReading* left = universe.View(desk.seat).FindForce(out.shadow);
    Assert::IsTrue(left != nullptr && left->report.trip == out.trip && left->asOf == out.trip.departure);
    Assert::IsTrue(left != nullptr && left->received > out.trip.passes);

    static_cast<void>(universe.AdvanceTo(out.trip.lands + SimDuration::Hours(12)));
    const CommonLogic::ForceReading* landed = universe.View(desk.seat).FindForce(out.shadow);
    Assert::IsTrue(landed != nullptr && !landed->report.trip.has_value() && landed->report.strengthPoints == 0);
    Assert::IsTrue(landed != nullptr && landed->asOf == out.trip.lands);
  }

  // A shadow away saves with its trip and loads to the same bytes, and the loaded run brings it home at
  // the same moment as the one it was saved from (ADR-006, ADR-088).
  // D416: a shadow back while raiders are at its settlement lands as a force of its own and meets them.
  // At the Desk its guard is already lost to the raider of 3; the shadow is lost too, and leaves the
  // raider at 1, which the relief of 2 drives off: nothing is sacked.
  TEST_METHOD(AShadowBackIntoARaidMeetsItAlone)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ShadowOut out = ShadowLeaves(desk);
    static_cast<void>(universe.AdvanceTo(out.trip.lands - SimDuration::Seconds(1)));
    Assert::IsTrue(universe.Truth().SettlementAt(desk.paleHarbor).siegeSince.has_value(), L"back into a siege");
    Assert::AreEqual(0, universe.Truth().ForceAt(desk.paleGuard).strengthPoints, L"its guard already lost");
    Assert::AreEqual(2, universe.Truth().ForceAt(out.raider).strengthPoints);

    static_cast<void>(universe.AdvanceTo(out.trip.lands + SimDuration::Seconds(1)));
    const GameLogic::Force& shadow = universe.Truth().ForceAt(out.shadow);
    Assert::IsTrue(shadow.strengthPoints == 0 && !shadow.inside, L"lost, not taken inside");
    Assert::AreEqual(1, universe.Truth().ForceAt(out.raider).strengthPoints);

    static_cast<void>(universe.AdvanceTo(out.trip.lands + SimDuration::Days(4)));
    Assert::IsFalse(universe.Truth().SettlementAt(desk.paleHarbor).OutputStoppedAt(universe.Now()), L"nothing sacked");
    Assert::IsFalse(universe.Truth().SettlementAt(desk.paleHarbor).siegeSince.has_value());
  }

  TEST_METHOD(AShadowAwaySavesWithItsTrip)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ShadowOut out = ShadowLeaves(desk);
    static_cast<void>(universe.AdvanceTo(out.trip.passes + SimDuration::Minutes(5)));
    const std::vector<std::byte> written = universe.Save().Bytes();
    auto reader = NeuronCore::SaveArchive::ForReading(written);
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    if (!loaded.has_value())
    {
      return;
    }
    Assert::IsTrue(loaded->Truth().ForceAt(out.shadow).trip == out.trip);
    Assert::IsTrue(loaded->Save().Bytes() == written);

    const SimTime after = out.trip.lands + SimDuration::Hours(2);
    static_cast<void>(universe.AdvanceTo(after));
    static_cast<void>(loaded->AdvanceTo(after));
    Assert::AreEqual(universe.StateHash(), loaded->StateHash());
    Assert::IsTrue(loaded->Save().Bytes() == universe.Save().Bytes());
  }

  // A save of the current format from before D415, with a shadow away, still loads: the shadow has no
  // course and is back on its stored timer, as it was then, and the run saves its bytes again
  // unchanged (ADR-006's in-place extension, ADR-088).
  TEST_METHOD(ASaveFromBeforeTripsBringsItsShadowHomeOnItsTimer)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ShadowOut out = ShadowLeaves(desk);
    static_cast<void>(universe.AdvanceTo(out.trip.passes + SimDuration::Minutes(5)));
    std::vector<std::byte> before = universe.Save().Bytes();
    // The shadow's own, and its report in the Pale's view, in the seat's, and in their settlement readings.
    Assert::IsTrue(WithoutTrip(before, out.trip) >= 3);

    auto reader = NeuronCore::SaveArchive::ForReading(before);
    std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    if (!loaded.has_value())
    {
      return;
    }
    const GameLogic::Force& shadow = loaded->Truth().ForceAt(out.shadow);
    Assert::IsFalse(shadow.trip.has_value());
    Assert::IsTrue(shadow.shadowing.has_value() && shadow.shadowing->back == out.trip.lands);
    Assert::IsTrue(loaded->Save().Bytes() == before);

    static_cast<void>(loaded->AdvanceTo(out.trip.lands - SimDuration::Milliseconds(1)));
    Assert::IsTrue(loaded->Truth().ForceAt(out.shadow).shadowing.has_value());
    static_cast<void>(loaded->AdvanceTo(out.trip.lands));
    Assert::IsFalse(loaded->Truth().ForceAt(out.shadow).shadowing.has_value());
  }

  // The trip is planned once, as the shadow leaves: two runs of the same seed and the same orders fly
  // the same trip and save the same bytes, before it lands and after.
  TEST_METHOD(AShadowsTripIsTheSameOnEveryRun)
  {
    GameLogic::RulersDesk first = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::RulersDesk second = GameLogic::MakeRulersDesk(SEED, STREAM);
    const ShadowOut one = ShadowLeaves(first);
    const ShadowOut two = ShadowLeaves(second);
    Assert::IsTrue(one.trip == two.trip);
    for (const SimTime at : {one.trip.TurnsForHome(), one.trip.lands + SimDuration::Hours(1)})
    {
      static_cast<void>(first.universe.AdvanceTo(at));
      static_cast<void>(second.universe.AdvanceTo(at));
      Assert::IsTrue(first.universe.Save().Bytes() == second.universe.Save().Bytes());
    }
  }

  // Shadow needs a guard to split from; Farpoint has none, and the default applies.
  TEST_METHOD(AShadowWithNoGuardGivesWayToTheDefault)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.pale, Standing(Response::Shadow)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(30));
    const Situation inbound = AppliedBy(universe, desk.pale, About(SituationKind::UnknownContactInbound, FARPOINT),
                                        ArrivalOf(universe, raider) - SimDuration::Minutes(1));
    Assert::IsTrue(inbound.applied == Response::StandTo);
  }

  // A raider of 3 comes for Vesper Works, guarded by 3 and the court ship. Covering the approach,
  // they meet it without the dug-in point; standing to, they are counted with it. Either way the raider fights only
  // at odds it accepts, counting the guard a point either way as its view shows it, so the cover is
  // what decides whether it fights at all.
  TEST_METHOD(CoverTheApproachFightsWithoutTheDugInPoint)
  {
    struct Outcome
    {
      std::int32_t raiderLeft;
      std::int32_t guardCounted; // the side at Vesper Works as the raider counts it, without the dug-in point
    };
    const auto meet = [](Response _answer)
    {
      GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
      GameLogic::Universe& universe = desk.universe;
      Assert::IsTrue(universe.SetDoctrine(desk.vesper, Standing(_answer)));
      const ForceId raider = RaiderArriving(universe, 3, ASHFALL, VESPER_WORKS, SimTime::Start() + SimDuration::Hours(30));
      const SimTime arrives = ArrivalOf(universe, raider);
      const Situation inbound =
        AppliedBy(universe, desk.vesper, About(SituationKind::UnknownContactInbound, VESPER_WORKS), arrives - SimDuration::Minutes(1));
      Assert::IsTrue(inbound.applied == _answer);
      static_cast<void>(universe.AdvanceTo(arrives - SimDuration::Minutes(1)));
      Assert::AreEqual(_answer == Response::CoverTheApproach, universe.Truth().ForceAt(desk.vesperGuard).covering);
      const std::vector<ForceId> side = universe.Truth().ForcesAt(VESPER_WORKS, PLAYER_EMPIRE, universe.Now());
      const std::int32_t counted = universe.Truth().CountedPoints(side);
      static_cast<void>(universe.AdvanceTo(arrives));
      Assert::IsFalse(universe.Truth().ForceAt(desk.vesperGuard).covering); // spent in the meeting
      return Outcome{universe.Truth().ForceAt(raider).strengthPoints, counted};
    };
    const Outcome covered = meet(Response::CoverTheApproach);
    const Outcome stood = meet(Response::StandTo);
    Assert::AreEqual(covered.guardCounted, stood.guardCounted);
    const auto fights = [](std::int32_t _counted) { return CommonLogic::Accepts(CommonLogic::DEFAULT_ACCEPTED_ODDS, 3, _counted); };
    Assert::AreEqual(fights(covered.guardCounted), covered.raiderLeft < 3);
    Assert::AreEqual(fights(stood.guardCounted + 1), stood.raiderLeft < 3);
  }

  // Cover the approach applies only at odds the region accepts: the Pale guard of 2 does not cover
  // against a raider of 5, and the default applies. The guard would refuse it, so the default is a
  // shadow.
  TEST_METHOD(CoverTheApproachAtWorseOddsGivesWayToTheDefault)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.pale, Standing(Response::CoverTheApproach)));
    const ForceId raider = RaiderArriving(universe, 5, ASHFALL, PALE_HARBOR, SimTime::Start() + SimDuration::Hours(30));
    const Situation inbound = AppliedBy(universe, desk.pale, About(SituationKind::UnknownContactInbound, PALE_HARBOR),
                                        ArrivalOf(universe, raider) - SimDuration::Minutes(1));
    Assert::IsTrue(inbound.applied == Response::Shadow);
  }

  // A cover never trades the works for a losing field (the owner's decision of 5 December 2026). On
  // this stream the Pale counts a raider of 3 a point low, at 2. Without its dug-in point the Pale
  // guard of 2 is level with that, which it accepts, but it does not outnumber it, and the band
  // allows the 3 that would beat it in the approach: it stays in its works, and the default,
  // standing to, applies.
  TEST_METHOD(ACoverThatWouldNotHoldTheFieldStaysInItsWorks)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.pale, Standing(Response::CoverTheApproach)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, PALE_HARBOR, SimTime::Start() + SimDuration::Hours(30));
    const Situation inbound = AppliedBy(universe, desk.pale, About(SituationKind::UnknownContactInbound, PALE_HARBOR),
                                        ArrivalOf(universe, raider) - SimDuration::Minutes(1));

    const CommonLogic::Track* track = universe.Truth().PlaceAt(desk.pale).view.Find(raider);
    Assert::IsTrue(track != nullptr);
    const CommonLogic::TrackReport& seen = track->Current().report;
    Assert::AreEqual(2, (seen.strengthLowPoints + seen.strengthHighPoints) / 2);
    Assert::AreEqual(3, seen.strengthHighPoints);
    Assert::IsTrue(CommonLogic::Accepts(CommonLogic::DEFAULT_ACCEPTED_ODDS, 2, 2));

    Assert::IsTrue(inbound.applied == Response::StandTo);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(10)));
    Assert::IsFalse(universe.Truth().ForceAt(desk.paleGuard).covering);
  }

  // With no standing answer the governor does what a ruler at the desk would (the owner's decision
  // of 5 December 2026). Without its dug-in point the Pale guard of 2 would refuse a raider of 5,
  // counted at 4 to 6, so the governor shadows it; it would accept a raider of 2, counted at 1 to 3,
  // and the governor stands to.
  TEST_METHOD(TheDefaultShadowsAContactTheGuardWouldRefuseOutsideItsWorks)
  {
    const auto answer = [](std::int32_t _points)
    {
      GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
      GameLogic::Universe& universe = desk.universe;
      const ForceId raider = RaiderArriving(universe, _points, ASHFALL, PALE_HARBOR, SimTime::Start() + SimDuration::Hours(30));
      const Situation inbound = AppliedBy(universe, desk.pale, About(SituationKind::UnknownContactInbound, PALE_HARBOR),
                                          ArrivalOf(universe, raider) - SimDuration::Minutes(1));
      Assert::IsFalse(inbound.byOrder);
      return inbound.applied;
    };
    Assert::IsTrue(answer(5) == Response::Shadow);
    Assert::IsTrue(answer(2) == Response::StandTo);
  }

  // Holding, Farpoint waits for relief that does not come, and falls when its clock runs out.
  TEST_METHOD(HoldWaitsAndTheClockRunsOut)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.pale, Standing(Response::Stay)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const SimTime arrives = ArrivalOf(universe, raider);
    const Situation assault =
      AppliedBy(universe, desk.pale, About(SituationKind::SettlementUnderAssault, FARPOINT), arrives + SimDuration::Hours(2));
    Assert::IsTrue(assault.applied == Response::Hold);
    Assert::IsTrue(assault.actBy == arrives + SimDuration::Hours(CommonLogic::ASSAULT_ACT_BY_HOURS));

    const SimTime falls = arrives + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS);
    static_cast<void>(universe.AdvanceTo(falls));
    Assert::IsTrue(universe.Truth().SettlementAt(desk.farpoint).OutputStoppedAt(falls));
    Assert::IsTrue(universe.Truth().ForceAt(raider).cargoPropellantTenths > 0);
  }

  // Scuttled six hours before its clock runs out, Farpoint destroys what a sack would have taken,
  // stops as if sacked, says so in its last transmission, and the raiders go home with nothing.
  TEST_METHOD(EvacuateAndScuttleLeavesTheRaidersNothing)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine doctrine = Standing(Response::EvacuateAndScuttle);
    doctrine.Stand(Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.pale, doctrine));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const SimTime arrives = ArrivalOf(universe, raider);
    const SimTime scuttled = arrives + SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS - CommonLogic::SCUTTLE_WINDOW_HOURS);

    static_cast<void>(universe.AdvanceTo(scuttled - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolAmountTenths(desk.palePropellant);
    const std::int64_t reserve = universe.PoolReserveTenths(desk.palePropellant);
    Assert::IsFalse(universe.Truth().SettlementAt(desk.farpoint).outputStoppedUntil.has_value());
    static_cast<void>(universe.AdvanceTo(scuttled));
    Assert::IsTrue(universe.Truth().SettlementAt(desk.farpoint).OutputStoppedAt(scuttled));
    Assert::AreEqual(before - (before - reserve) / 2, universe.PoolAmountTenths(desk.palePropellant));
    Assert::AreEqual(std::int64_t{0}, universe.Truth().ForceAt(raider).cargoPropellantTenths);
    Assert::AreEqual(std::int64_t{0}, universe.Truth().ForceAt(raider).cargoMaterialsTenths);
    Assert::IsFalse(universe.Truth().DockedAt(raider, scuttled).has_value()); // gone home

    static_cast<void>(universe.AdvanceTo(scuttled + SimDuration::Minutes(1)));
    const auto transmissions = universe.Truth().PlaceAt(desk.pale).view.LastTransmissions();
    Assert::AreEqual(std::size_t{1}, transmissions.size());
    Assert::IsTrue(transmissions[0].transmission.scuttled);
  }

  // Bought off, the raiders leave and the clock stops. The Pale holds 330 materials, and the price is
  // half of what the raiders could sack there, which is more than the least price of 20; the next
  // raid from the same base asks twice the half of its own moment (D61, D63, D75).
  TEST_METHOD(BuyThemOffPaysHalfTheLootThenTwiceIt)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine doctrine = Standing(Response::BuyThemOff);
    doctrine.Stand(Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.pale, doctrine));
    Assert::IsTrue(universe.ScheduleDelivery(desk.paleMaterials, SimTime::Start(), 3'000)); // the Pale holds 330
    const GameLogic::Universe::BuyOffPayee ashfall{RAIDER_EMPIRE, ASHFALL};

    const ForceId first = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const Payment once =
      PaidFor(universe, desk.pale, desk.paleMaterials, desk.palePropellant, ashfall, ArrivalOf(universe, first) + SimDuration::Hours(2));
    Assert::AreEqual(GameLogic::BuyOffPriceTenths(once.lootTenths, 0), once.paidTenths);
    Assert::AreEqual(std::int64_t{1'040}, once.paidTenths);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(10)));
    Assert::IsFalse(universe.Truth().SettlementAt(desk.farpoint).siegeSince.has_value());
    Assert::IsFalse(universe.Truth().DockedAt(first, universe.Now()).has_value());

    const ForceId second = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Days(3));
    const Payment twice =
      PaidFor(universe, desk.pale, desk.paleMaterials, desk.palePropellant, ashfall, ArrivalOf(universe, second) + SimDuration::Hours(2));
    Assert::AreEqual(GameLogic::BuyOffPriceTenths(twice.lootTenths, 1), twice.paidTenths);
    Assert::AreEqual(2 * GameLogic::BuyOffPriceTenths(twice.lootTenths, 0), twice.paidTenths);
    Assert::AreEqual(std::int64_t{2'000}, twice.paidTenths);
    Assert::AreEqual(2, GovernorOf(universe, desk.pale).BuyOffs());
    Assert::AreEqual(once.paidTenths + twice.paidTenths, GovernorOf(universe, desk.pale).BuyOffTenths());
  }

  // The seat is told the price of the moment with the situation, and its comparison shows that
  // price, not the least first price: the Pale, holding 330 materials, is quoted 104, and once it
  // has paid, the next raid from the same base is quoted 200, twice the half of the loot then.
  TEST_METHOD(TheSeatHearsTheBuyOffPriceOfTheMoment)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine doctrine = Standing(Response::BuyThemOff);
    doctrine.Stand(Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.pale, doctrine));
    Assert::IsTrue(universe.ScheduleDelivery(desk.paleMaterials, SimTime::Start(), 3'000));

    // The price the seat's comparison shows for buying them off, once its view holds the _nth
    // assault on Farpoint.
    const auto shown = [&](std::size_t _nth, SimTime _limit) -> std::optional<std::int64_t>
    {
      for (SimTime at = universe.Now(); at <= _limit; at = at + SimDuration::Minutes(1))
      {
        static_cast<void>(universe.AdvanceTo(at));
        std::size_t seen = 0;
        for (const CommonLogic::SituationReading& reading : universe.View(desk.seat).Situations())
        {
          const Situation& situation = reading.report.situation;
          if (reading.report.region != desk.pale || situation.about != About(SituationKind::SettlementUnderAssault, FARPOINT) ||
              seen++ != _nth)
          {
            continue;
          }
          const CommonLogic::CompareInputs inputs =
            CommonLogic::CompareInputsFor(universe.View(desk.seat), situation, PALE_HARBOR, CommonLogic::DEFAULT_ACCEPTED_ODDS);
          const auto answers = CommonLogic::CompareAnswers(inputs);
          Assert::IsTrue(answers[2].response == Response::BuyThemOff);
          Assert::IsTrue(situation.buyOffPriceTenths.has_value());
          Assert::IsTrue(answers[2].priceMaterials == (situation.buyOffPriceTenths.value_or(0) + 9) / 10);
          return answers[2].priceMaterials;
        }
      }
      return std::nullopt;
    };

    const ForceId first = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const std::optional<std::int64_t> before = shown(0, ArrivalOf(universe, first) + SimDuration::Hours(12));
    Assert::AreEqual(std::int64_t{104}, before.value_or(0));
    const ForceId second = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Days(3));
    const std::optional<std::int64_t> after = shown(1, ArrivalOf(universe, second) + SimDuration::Hours(12));
    Assert::AreEqual(std::int64_t{200}, after.value_or(0));
  }

  // The price is the larger of the least first price and half the loot, in whole materials, and
  // doubles with each earlier payment to the same base (D61, D63, D75). Propellant in the loot is
  // valued at the trader's four materials a unit.
  TEST_METHOD(TheBuyOffPriceIsHalfTheLootAndNeverUnderTwenty)
  {
    Assert::AreEqual(std::int64_t{1'083}, GameLogic::LootValueTenths(575, 127));
    Assert::AreEqual(std::int64_t{0}, GameLogic::LootValueTenths(-5, 0));
    Assert::AreEqual(std::int64_t{200}, GameLogic::BuyOffPriceTenths(0, 0));
    Assert::AreEqual(std::int64_t{200}, GameLogic::BuyOffPriceTenths(419, 0));
    Assert::AreEqual(std::int64_t{210}, GameLogic::BuyOffPriceTenths(420, 0));
    Assert::AreEqual(std::int64_t{540}, GameLogic::BuyOffPriceTenths(1'083, 0));
    Assert::AreEqual(std::int64_t{1'080}, GameLogic::BuyOffPriceTenths(1'083, 1));
    Assert::AreEqual(std::int64_t{800}, GameLogic::BuyOffPriceTenths(0, 2));
    Assert::AreEqual(std::int64_t{1} << 50, GameLogic::BuyOffPriceTenths(1'083, 100));
  }

  // A buy-off's price rises with what the raider base has been paid, by any region (D61): the Pale
  // pays Ashfall's raiders 29 at Farpoint, half its loot, so Home pays them 58 at Brask, twice the
  // half of its own; and it pays raiders from Vesper Cut, a base not yet paid, 20, the least price,
  // which is more than half of what is left to sack (D63, D75). Each region still counts its own
  // buy-offs and what they cost, and a save keeps what each base was paid.
  TEST_METHOD(BuyOffPriceRisesWithTheBaseWhereverPaid)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine doctrine = Standing(Response::BuyThemOff);
    doctrine.Stand(Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.pale, doctrine));
    Assert::IsTrue(universe.SetDoctrine(desk.home, doctrine));
    const GameLogic::Universe::BuyOffPayee ashfall{RAIDER_EMPIRE, ASHFALL};
    const GameLogic::Universe::BuyOffPayee vesperCut{RAIDER_EMPIRE, VESPER_CUT};

    const ForceId first = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const Payment pale =
      PaidFor(universe, desk.pale, desk.paleMaterials, desk.palePropellant, ashfall, ArrivalOf(universe, first) + SimDuration::Hours(2));
    Assert::AreEqual(GameLogic::BuyOffPriceTenths(pale.lootTenths, 0), pale.paidTenths);
    Assert::AreEqual(std::int64_t{290}, pale.paidTenths);
    const ForceId second = RaiderArriving(universe, 3, ASHFALL, BRASK, SimTime::Start() + SimDuration::Days(3));
    const Payment home =
      PaidFor(universe, desk.home, desk.homeMaterials, desk.homePropellant, ashfall, ArrivalOf(universe, second) + SimDuration::Hours(2));
    Assert::AreEqual(GameLogic::BuyOffPriceTenths(home.lootTenths, 1), home.paidTenths);
    Assert::AreEqual(std::int64_t{580}, home.paidTenths);
    const ForceId third = RaiderArriving(universe, 3, VESPER_CUT, BRASK, SimTime::Start() + SimDuration::Days(6));
    const Payment fresh =
      PaidFor(universe, desk.home, desk.homeMaterials, desk.homePropellant, vesperCut, ArrivalOf(universe, third) + SimDuration::Hours(2));
    Assert::AreEqual(GameLogic::BuyOffPriceTenths(fresh.lootTenths, 0), fresh.paidTenths);
    Assert::AreEqual(std::int64_t{200}, fresh.paidTenths);
    Assert::AreEqual(2, universe.BuyOffsPaidTo(ashfall));
    Assert::AreEqual(1, universe.BuyOffsPaidTo(vesperCut));
    Assert::AreEqual(1, GovernorOf(universe, desk.pale).BuyOffs());
    Assert::AreEqual(2, GovernorOf(universe, desk.home).BuyOffs());
    Assert::AreEqual(home.paidTenths + fresh.paidTenths, GovernorOf(universe, desk.home).BuyOffTenths());

    const NeuronCore::SaveArchive written = universe.Save();
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    const std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
    Assert::IsTrue(loaded.has_value());
    if (loaded.has_value())
    {
      Assert::AreEqual(2, loaded->BuyOffsPaidTo(ashfall));
      Assert::AreEqual(1, loaded->BuyOffsPaidTo(vesperCut));
      Assert::AreEqual(home.paidTenths + fresh.paidTenths, GovernorOf(*loaded, desk.home).BuyOffTenths());
      Assert::AreEqual(universe.StateHash(), loaded->StateHash());
    }

    // A loader reads its own format only (ADR-006): the same save with its format, the four bytes
    // after the magic number, set to 11, 10 or 9 is refused; and cut back to format 8's layout, by
    // taking off the counts of research, of Shipyards, ships and surveys, and of bases (none), the
    // stream's byte, the count of two
    // tallies and the tallies, and set to 8 or to 7, it is refused too. Format 12 changed the pools
    // too, so this cut is format 8's at its end only.
    std::vector<std::byte> bytes = written.Bytes();
    for (const std::uint8_t format : {std::uint8_t{11}, std::uint8_t{10}, std::uint8_t{9}})
    {
      bytes[FORMAT_OFFSET] = std::byte{format};
      auto earlier = NeuronCore::SaveArchive::ForReading(bytes);
      Assert::IsFalse(GameLogic::Universe::Load(earlier).has_value());
    }
    bytes.resize(bytes.size() - RESEARCH_COUNT_BYTES - SHIPS_COUNT_BYTES - BASE_COUNT_BYTES - STREAM_BYTES - TALLY_COUNT_BYTES -
                 2 * TALLY_BYTES);
    for (const std::uint8_t format : {std::uint8_t{8}, std::uint8_t{7}})
    {
      bytes[FORMAT_OFFSET] = std::byte{format};
      auto earlier = NeuronCore::SaveArchive::ForReading(bytes);
      Assert::IsFalse(GameLogic::Universe::Load(earlier).has_value());
    }
  }

  // A buy-off is paid in kind, from what the raiders would have looted (D76): materials first, then
  // propellant at the trader's four materials a unit, and neither store below its reserve. The Pale
  // holds 30 materials with a reserve of 15, and pays 29, half of what the raiders could sack: the
  // 15 materials above its reserve, then 3.5 units of propellant for the 14 left.
  TEST_METHOD(BuyThemOffPaysInKindAboveTheReserves)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine doctrine = Standing(Response::BuyThemOff);
    doctrine.Stand(Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.pale, doctrine));
    Assert::AreEqual(std::int64_t{300}, universe.PoolAmountTenths(desk.paleMaterials));
    Assert::AreEqual(std::int64_t{150}, universe.PoolReserveTenths(desk.paleMaterials));

    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const Payment paid =
      PaidFor(universe, desk.pale, desk.paleMaterials, desk.palePropellant, GameLogic::Universe::BuyOffPayee{RAIDER_EMPIRE, ASHFALL},
              ArrivalOf(universe, raider) + SimDuration::Hours(2));
    Assert::AreEqual(std::int64_t{290}, paid.paidTenths);
    Assert::AreEqual(std::int64_t{150}, paid.materialsTenths);
    Assert::AreEqual(std::int64_t{35}, paid.propellantTenths);
    Assert::AreEqual(universe.PoolReserveTenths(desk.paleMaterials), universe.PoolAmountTenths(desk.paleMaterials));
    Assert::IsTrue(universe.PoolAmountTenths(desk.palePropellant) > universe.PoolReserveTenths(desk.palePropellant));
    Assert::AreEqual(std::int64_t{290}, GovernorOf(universe, desk.pale).BuyOffTenths());
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(10)));
    Assert::IsFalse(universe.Truth().SettlementAt(desk.farpoint).siegeSince.has_value());
  }

  // Where the stores hold less above their reserves than the least price, the raiders take all of
  // it and go (D76): the Pale holds 2 materials above its reserve and no propellant above its own,
  // and pays the 2.
  TEST_METHOD(BuyThemOffShortOfTheFloorTakesAllAboveTheReserves)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine doctrine = Standing(Response::BuyThemOff);
    doctrine.Stand(Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.pale, doctrine));
    Assert::IsTrue(universe.ScheduleDelivery(desk.paleMaterials, SimTime::Start(), 170 - universe.PoolAmountTenths(desk.paleMaterials)));
    Assert::IsTrue(universe.ScheduleDelivery(desk.palePropellant, SimTime::Start(), -universe.PoolAmountTenths(desk.palePropellant)));

    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const Payment paid =
      PaidFor(universe, desk.pale, desk.paleMaterials, desk.palePropellant, GameLogic::Universe::BuyOffPayee{RAIDER_EMPIRE, ASHFALL},
              ArrivalOf(universe, raider) + SimDuration::Hours(2));
    Assert::AreEqual(std::int64_t{20}, paid.paidTenths);
    Assert::IsTrue(paid.paidTenths < CommonLogic::BUY_OFF_FIRST_PRICE_MATERIALS * 10);
    Assert::AreEqual(universe.PoolReserveTenths(desk.paleMaterials), universe.PoolAmountTenths(desk.paleMaterials));
    Assert::IsTrue(universe.PoolAmountTenths(desk.palePropellant) <= universe.PoolReserveTenths(desk.palePropellant));
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Seconds(10)));
    Assert::IsFalse(universe.Truth().SettlementAt(desk.farpoint).siegeSince.has_value());
  }

  // Buy them off is for raiders, and needs something to pay them in kind: with both of the Pale's
  // stores emptied below their reserves, there is nothing to loot, and the default applies.
  TEST_METHOD(BuyThemOffWithNothingAboveTheReservesGivesWayToHold)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::Doctrine doctrine = Standing(Response::BuyThemOff);
    doctrine.Stand(Response::Stay);
    Assert::IsTrue(universe.SetDoctrine(desk.pale, doctrine));
    Assert::IsTrue(universe.ScheduleDelivery(desk.paleMaterials, SimTime::Start(), -universe.PoolAmountTenths(desk.paleMaterials)));
    Assert::IsTrue(universe.ScheduleDelivery(desk.palePropellant, SimTime::Start(), -universe.PoolAmountTenths(desk.palePropellant)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, FARPOINT, SimTime::Start() + SimDuration::Hours(6));
    const Situation assault = AppliedBy(universe, desk.pale, About(SituationKind::SettlementUnderAssault, FARPOINT),
                                        ArrivalOf(universe, raider) + SimDuration::Hours(2));
    Assert::IsTrue(assault.applied == Response::Hold);
    Assert::IsFalse(assault.buyOffPriceTenths.has_value());
  }

  // D13's siege at Brask: the Home Squadron and the escort, Home's reserve, leave when the clock
  // starts and arrive 3.5 hours later.
  TEST_METHOD(RelieveWhenTheClockStartsLeavesOnTheClock)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, BRASK, SimTime::Start() + SimDuration::Days(5));
    const SimTime arrives = ArrivalOf(universe, raider);
    static_cast<void>(universe.AdvanceTo(arrives - SimDuration::Minutes(1)));
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == HALLA);

    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Minutes(1)));
    const std::optional<CommonLogic::Flight>& relief = universe.Truth().ForceAt(desk.homeSquadron).flight;
    Assert::IsTrue(relief.has_value() && relief->to == BRASK);
    Assert::IsTrue(universe.Truth().ForceAt(desk.escort).flight.has_value());
    Assert::AreEqual(3.5, (relief.has_value() ? relief->arrival - arrives : SimDuration{}).InHours(), 0.1);
  }

  // Relieve at once: the reserve leaves on the sighting, and is Brask's guard before the raider
  // arrives.
  TEST_METHOD(RelieveAtOnceLeavesOnTheSighting)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::RelieveAtOnce)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, BRASK, SimTime::Start() + SimDuration::Days(5));
    const SimTime arrives = ArrivalOf(universe, raider);
    const Situation threatened =
      AppliedBy(universe, desk.home, About(SituationKind::SettlementThreatened, BRASK), arrives - SimDuration::Hours(4));
    Assert::IsTrue(threatened.applied == Response::RelieveAtOnce);
    static_cast<void>(universe.AdvanceTo(arrives - SimDuration::Minutes(1)));
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == BRASK);
    static_cast<void>(universe.AdvanceTo(arrives));
    Assert::IsFalse(universe.Truth().SettlementAt(desk.brask).siegeSince.has_value());
  }

  // While a raid into the Home group threatens Brask and Tuve alike, relieve at once sends the
  // reserve to the one that would fall first: Brask, an outpost with a 24-hour clock, before Tuve's
  // 72. A raid on Tuve draws it there, and Tuve is besieged (the owner's answer of 5 December 2026).
  TEST_METHOD(RelieveAtOnceGoesWhereTheClockIsShortest)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::RelieveAtOnce)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, TUVE, SimTime::Start() + SimDuration::Days(5));
    const SimTime arrives = ArrivalOf(universe, raider);
    const Situation brask =
      AppliedBy(universe, desk.home, About(SituationKind::SettlementThreatened, BRASK), arrives - SimDuration::Hours(4));
    Assert::IsTrue(brask.applied == Response::RelieveAtOnce);
    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Hours(1)));
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == BRASK);
    Assert::IsTrue(universe.Truth().SettlementAt(desk.tuve).siegeSince == arrives);
  }

  // A guard counts before the clock: with a guard at Brask, unguarded Tuve would fall first, and
  // the reserve goes there, though Brask's clock is the shorter and Brask comes first in Arden.
  TEST_METHOD(RelieveAtOnceGoesFirstWhereThereIsNoGuard)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    static_cast<void>(universe.AddForce(PLAYER_EMPIRE, 1, BRASK));
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::RelieveAtOnce)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, TUVE, SimTime::Start() + SimDuration::Days(5));
    const SimTime arrives = ArrivalOf(universe, raider);
    const Situation tuve =
      AppliedBy(universe, desk.home, About(SituationKind::SettlementThreatened, TUVE), arrives - SimDuration::Hours(4));
    Assert::IsTrue(tuve.applied == Response::RelieveAtOnce);
    const Situation* brask = Raised(universe, desk.home, About(SituationKind::SettlementThreatened, BRASK));
    Assert::IsTrue(brask != nullptr && !brask->applied.has_value());
    static_cast<void>(universe.AdvanceTo(arrives - SimDuration::Minutes(1)));
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == TUVE);
  }

  // Stay: the reserve moves only on an order, and Brask is besieged.
  TEST_METHOD(StayKeepsTheReserveHome)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::Stay)));
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, BRASK, SimTime::Start() + SimDuration::Days(5));
    const SimTime arrives = ArrivalOf(universe, raider);
    static_cast<void>(universe.AdvanceTo(arrives + SimDuration::Hours(4)));
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == HALLA);
    Assert::IsTrue(universe.Truth().SettlementAt(desk.brask).siegeSince == arrives);
  }

  // Rationing bridges to the next delivery (the owner's answer of 5 December 2026): Home rations
  // when its propellant runs low, and stops when 30 land, though the store is still low and the
  // situation still answered.
  TEST_METHOD(RationingEndsAtTheNextDelivery)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const std::int64_t keep = 80; // two days of Home's use
    Assert::IsTrue(universe.ScheduleDelivery(desk.homePropellant, SimTime::Start(), keep - universe.PoolAmountTenths(desk.homePropellant)));
    const SituationSubject low{SituationKind::SupplyLow, desk.homePropellant};
    const Situation rationed = AppliedBy(universe, desk.home, low, SimTime::Start() + SimDuration::Days(2));
    Assert::IsTrue(rationed.applied == Response::Ration);
    Assert::IsTrue(universe.GovernorOf(desk.home)->IsRationing());

    const SimTime lands = universe.Now() + SimDuration::Hours(1);
    Assert::IsTrue(universe.ScheduleDelivery(desk.homePropellant, lands, 300));
    static_cast<void>(universe.AdvanceTo(lands + SimDuration::Minutes(1)));
    Assert::IsFalse(universe.GovernorOf(desk.home)->IsRationing());
    const Situation* still = Raised(universe, desk.home, low);
    Assert::IsTrue(still != nullptr && !still->ended.has_value() && still->applied == Response::Ration);
  }

  // While a store is empty its whole region makes nothing (the owner's answer of 5 December 2026):
  // Home's propellant run dry stops Brask's materials, and a delivery starts them again.
  TEST_METHOD(AnEmptyStoreStopsItsRegion)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.PoolRatePerDayTenths(desk.homeMaterials) > 0);
    Assert::IsTrue(universe.ScheduleDelivery(desk.homePropellant, SimTime::Start(), -universe.PoolAmountTenths(desk.homePropellant)));
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Minutes(1)));
    Assert::IsTrue(universe.IsPoolEmpty(desk.homePropellant));
    Assert::AreEqual(std::int64_t{0}, universe.PoolRatePerDayTenths(desk.homeMaterials));
    Assert::IsTrue(universe.PoolRatePerDayTenths(desk.vesperPropellant) > 0); // another region makes on

    const SimTime delivered = SimTime::Start() + SimDuration::Days(1);
    Assert::IsTrue(universe.ScheduleDelivery(desk.homePropellant, delivered, 300));
    static_cast<void>(universe.AdvanceTo(delivered + SimDuration::Minutes(1)));
    Assert::IsFalse(universe.IsPoolEmpty(desk.homePropellant));
    Assert::IsTrue(universe.PoolRatePerDayTenths(desk.homeMaterials) > 0);
  }

  // Ration halves every share of the region, what is made and what is used.
  TEST_METHOD(RationHalvesEveryShare)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const Situation low =
      AppliedBy(universe, desk.home, {SituationKind::SupplyLow, desk.homePropellant}, SimTime::Start() + SimDuration::Days(7));
    Assert::IsTrue(low.applied == Response::Ration);
    Assert::AreEqual(std::int64_t{-20}, universe.PoolRatePerDayTenths(desk.homePropellant));
    Assert::AreEqual(std::int64_t{50}, universe.PoolRatePerDayTenths(desk.homeMaterials)); // Brask makes 5 a day
  }

  // An emergency run for Home comes from Vesper, the nearest region with a convoy load above its
  // reserve: 30 leave Vesper's store, and 20 arrive at Halla by a 0.5 g flight.
  TEST_METHOD(AnEmergencyRunBringsTwentyOfThirty)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::EmergencyRun)));
    const Situation low =
      AppliedBy(universe, desk.home, {SituationKind::SupplyLow, desk.homePropellant}, SimTime::Start() + SimDuration::Days(7));
    Assert::IsTrue(low.applied == Response::EmergencyRun);
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));

    const std::span<const GameLogic::Convoy> convoys = universe.Convoys();
    Assert::AreEqual(std::size_t{1}, convoys.size());
    const GameLogic::Convoy& run = convoys[0];
    Assert::IsTrue(run.spareOf == desk.vesper && run.from == VESPER_WORKS && run.to == HALLA);
    Assert::AreEqual(std::int64_t{300}, run.loadedTenths);
    Assert::AreEqual(std::int64_t{200}, run.cargoTenths);
    Assert::AreEqual(CommonLogic::EMERGENCY_RUN_THRUST_MILLI_G, run.thrustMilliG);
    Assert::IsTrue(run.state == GameLogic::ConvoyState::InFlight);

    const SimTime lands = run.arrival;
    static_cast<void>(universe.AdvanceTo(lands - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolAmountTenths(desk.homePropellant);
    static_cast<void>(universe.AdvanceTo(lands));
    Assert::IsTrue(universe.Convoys()[0].state == GameLogic::ConvoyState::Delivered);
    Assert::AreEqual(before + 200, universe.PoolAmountTenths(desk.homePropellant));
  }

  // Buy is open where the trader calls: Halla pays 120 materials at once, 4 a propellant, and 30
  // propellant come at the trader's next call.
  TEST_METHOD(BuyPaysTheTradersPriceAndTheTraderDeliversThirty)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const std::int64_t materialsAtStart = universe.PoolAmountTenths(desk.homeMaterials);
    const std::int64_t materialsPerDay = universe.PoolRatePerDayTenths(desk.homeMaterials);
    Assert::IsTrue(universe.SetDoctrine(desk.home, Standing(Response::Buy)));
    const Situation low =
      AppliedBy(universe, desk.home, {SituationKind::SupplyLow, desk.homePropellant}, SimTime::Start() + SimDuration::Days(7));
    Assert::IsTrue(low.applied == Response::Buy);
    const SimTime bought = universe.Now();

    // Halla is the governor's own settlement, so the word lands at once and the price is paid.
    static_cast<void>(universe.AdvanceTo(bought + SimDuration::Minutes(1)));
    const std::int64_t made = materialsPerDay * (universe.Now() - SimTime::Start()).InMilliseconds() / CommonLogic::MILLISECONDS_PER_DAY;
    Assert::IsTrue(std::abs(materialsAtStart + made - 1'200 - universe.PoolAmountTenths(desk.homeMaterials)) <= 1);

    // The trader calls every three days from the start.
    const std::int64_t calls = (bought - SimTime::Start()).InMilliseconds() / SimDuration::Days(3).InMilliseconds() + 1;
    const SimTime call = SimTime::Start() + SimDuration::Days(3 * calls);
    static_cast<void>(universe.AdvanceTo(call - SimDuration::Milliseconds(1)));
    const std::int64_t before = universe.PoolAmountTenths(desk.homePropellant);
    static_cast<void>(universe.AdvanceTo(call));
    Assert::AreEqual(before + 300, universe.PoolAmountTenths(desk.homePropellant));
  }

  // The Pale is not a trader port: Buy gives way to the default.
  TEST_METHOD(BuyWhereNoTraderCallsGivesWayToRation)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.pale, Standing(Response::Buy)));
    Assert::IsTrue(universe.ScheduleRateChange(desk.palePropellant, SimTime::Start(), -180)); // 100 a day, net of its shares
    const Situation low =
      AppliedBy(universe, desk.pale, {SituationKind::SupplyLow, desk.palePropellant}, SimTime::Start() + SimDuration::Days(10));
    Assert::IsTrue(low.applied == Response::Ration);
  }
};

// MvpPlan S4.4 and section 13: an answer sent to a region carries its premise, and lapses without
// it; a change of doctrine is in force when it lands.
TEST_CLASS(DoctrineOrderTests)
{
public:
  TEST_METHOD(AnAnswerWhosePremiseStandsIsCarriedOutWhenItLands)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, BRASK, SimTime::Start() + SimDuration::Days(5));
    const SimTime arrives = ArrivalOf(universe, raider);

    // The seat hears of the threat and answers it before act-by: relieve at once.
    const SituationSubject about = About(SituationKind::SettlementThreatened, BRASK);
    for (SimTime at = universe.Now(); Raised(universe, desk.home, about) == nullptr; at = at + SimDuration::Minutes(10))
    {
      static_cast<void>(universe.AdvanceTo(at));
    }
    static_cast<void>(universe.AdvanceTo(universe.Now() + SimDuration::Hours(1)));
    CommonLogic::OrderRequest answer{CommonLogic::OrderKind::Answer, desk.home};
    answer.response = Response::RelieveAtOnce;
    answer.premise = about;
    const std::optional<std::uint64_t> sent = universe.Submit(desk.seat, answer);
    Assert::IsTrue(sent.has_value());

    static_cast<void>(universe.AdvanceTo(arrives - SimDuration::Minutes(1)));
    const Situation* threatened = Raised(universe, desk.home, about);
    Assert::IsTrue(threatened != nullptr && threatened->applied == Response::RelieveAtOnce && threatened->byOrder);
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == BRASK);
  }

  TEST_METHOD(AnAnswerWhosePremiseHasGoneLapses)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::OrderRequest answer{CommonLogic::OrderKind::Answer, desk.home};
    answer.response = Response::RelieveAtOnce;
    answer.premise = About(SituationKind::SettlementThreatened, BRASK);
    const std::optional<std::uint64_t> sent = universe.Submit(desk.seat, answer);
    Assert::IsTrue(sent.has_value());

    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(2)));
    const std::span<const CommonLogic::OrderRecord> orders = universe.View(desk.seat).Orders();
    Assert::AreEqual(std::size_t{1}, orders.size());
    Assert::IsTrue(orders[0].resultKnown.has_value() && orders[0].lapsed);
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == HALLA);
  }

  // A standing answer sent to the Pale is in force there when it lands, five hours on, and not before.
  TEST_METHOD(ADoctrineChangeIsInForceWhenItLands)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::OrderRequest change{CommonLogic::OrderKind::SetStandingAnswer, desk.pale};
    change.response = Response::Stay;
    const std::optional<CommonLogic::OrderMoments> moments = universe.Draft(desk.seat, change);
    Assert::IsTrue(moments.has_value());
    Assert::IsTrue(universe.Submit(desk.seat, change).has_value());
    const SimTime lands = moments.has_value() ? moments->lands : SimTime::Start();
    Assert::AreEqual(5.0, (lands - SimTime::Start()).InHours(), 0.5);

    const auto answer = [&] { return universe.Truth().PlaceAt(desk.pale).doctrine.AnswerTo(SituationKind::SettlementThreatened); };
    static_cast<void>(universe.AdvanceTo(lands - SimDuration::Seconds(1)));
    Assert::IsTrue(answer() == Response::RelieveWhenTheClockStarts);
    static_cast<void>(universe.AdvanceTo(lands + SimDuration::Seconds(1)));
    Assert::IsTrue(answer() == Response::Stay);
  }

  TEST_METHOD(AcceptedOddsAreSetByOrder)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    CommonLogic::OrderRequest change{CommonLogic::OrderKind::SetAcceptedOdds, desk.vesper};
    change.odds = CommonLogic::AcceptedOdds::TwoToOne;
    Assert::IsTrue(universe.Submit(desk.seat, change).has_value());
    static_cast<void>(universe.AdvanceTo(SimTime::Start() + SimDuration::Hours(1)));
    Assert::IsTrue(universe.Truth().PlaceAt(desk.vesper).odds == CommonLogic::AcceptedOdds::TwoToOne);
  }

  // An order for a governor goes only to a region.
  TEST_METHOD(AGovernorsOrderGoesOnlyToARegion)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    CommonLogic::OrderRequest change{CommonLogic::OrderKind::SetStandingAnswer, desk.paleGuardCommand};
    change.response = Response::Stay;
    Assert::IsFalse(desk.universe.Draft(desk.seat, change).has_value());
  }
};

// MvpPlan S4.4: the timelines of GameDesign.md, played out.
TEST_CLASS(TimelineTests)
{
public:
  // D7 (GameDesign.md 4): a mine five light-hours from the seat sights raiders at 02:00, 34 minutes
  // out, and doctrine applies on the spot. At 07:00 the seat reads that the raiders were sighted
  // and the doctrine applied; the outcome is still in flight, and arrives from 07:34. The doctrine
  // is the night order of that story (GameDesign.md 5.1), "pull the freighters in, hold with the
  // guard": a standing Stand to.
  TEST_METHOD(TheRaidOfD7)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    Assert::IsTrue(universe.SetDoctrine(desk.pale, Standing(Response::StandTo)));
    const ForceId guard = universe.AddForce(PLAYER_EMPIRE, 1, FARPOINT);
    const SimTime twoAm = SimTime::Start() + SimDuration::Hours(19); // Tuesday 02:00
    const SimTime arrival = twoAm + SimDuration::Minutes(34);

    // A dark approach: 34 minutes of burn at each end, coasting unseen between. Arden has nothing
    // within a short coast of Farpoint but Pale Harbor, so the raider is placed on that line, in
    // mid-coast and out of every sensor's reach, once its first burn is long over.
    const CommonLogic::FlightProfile dark{CommonLogic::MILLI_G_PER_G, SimDuration::Minutes(34)};
    const SimTime departure = DepartureFor(universe, PALE_HARBOR, FARPOINT, arrival, dark);
    static_cast<void>(universe.AdvanceTo(departure + SimDuration::Minutes(70)));
    const std::optional<ForceId> placed = universe.AddForceInFlight(RAIDER_EMPIRE, 3, PALE_HARBOR, FARPOINT, departure, dark);
    Assert::IsTrue(placed.has_value() && universe.SetHome(placed.value_or(ForceId{}), ASHFALL));
    const ForceId raider = placed.value_or(ForceId{});
    Assert::AreEqual(0.0, (ArrivalOf(universe, raider) - arrival).InSeconds(), 0.01);
    const SituationSubject about = About(SituationKind::UnknownContactInbound, FARPOINT);

    static_cast<void>(universe.AdvanceTo(twoAm - SimDuration::Minutes(1)));
    Assert::IsTrue(Raised(universe, desk.pale, about) == nullptr);
    static_cast<void>(universe.AdvanceTo(twoAm + SimDuration::Minutes(1)));
    const Situation* sighted = Raised(universe, desk.pale, about);
    Assert::IsTrue(sighted != nullptr && sighted->applied == Response::StandTo && !sighted->byOrder);

    // At the seat, five light-hours away: the sighting and the answer at 07:00, the outcome at 07:34.
    const auto heard = [&]() -> const CommonLogic::SituationReading*
    {
      for (const CommonLogic::SituationReading& reading : universe.View(desk.seat).Situations())
      {
        if (reading.report.region == desk.pale && reading.report.situation.about == about)
        {
          return &reading;
        }
      }
      return nullptr;
    };
    const SimDuration light = SimDuration::Hours(5);
    static_cast<void>(universe.AdvanceTo(twoAm + light - SimDuration::Minutes(15)));
    Assert::IsTrue(heard() == nullptr);
    static_cast<void>(universe.AdvanceTo(twoAm + light + SimDuration::Minutes(15)));
    Assert::IsTrue(heard() != nullptr && heard()->report.situation.applied == Response::StandTo);
    Assert::IsTrue(universe.View(desk.seat).FindSettlement(FARPOINT) == nullptr ||
                   !universe.View(desk.seat).FindSettlement(FARPOINT)->report.siegeSince.has_value());

    static_cast<void>(universe.AdvanceTo(arrival + light + SimDuration::Minutes(15)));
    const CommonLogic::SettlementReading* outcome = universe.View(desk.seat).FindSettlement(FARPOINT);
    Assert::IsTrue(outcome != nullptr && outcome->report.fought && outcome->report.siegeSince == arrival);
    Assert::AreEqual(Minutes(arrival - twoAm), Minutes(outcome != nullptr ? outcome->received - (twoAm + light) : SimDuration{}), 15.0);
    Assert::AreEqual(0, universe.Truth().ForceAt(guard).strengthPoints); // the guard is lost
    Assert::IsTrue(universe.Truth().ForceAt(raider).strengthPoints > 0);
  }

  // D13 (GameDesign.md 7.2): at 02:00 a raider lights its drives 3.5 hours from Brask and is seen at
  // once. At 05:30 it arrives, and the siege clock starts. At 07:00 the seat reads that Brask has
  // been under assault since 05:30 and cannot fall before 05:30 tomorrow, and the Home Squadron,
  // 3.5 hours away, relieves it before noon.
  TEST_METHOD(TheSiegeOfD13)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const SimTime twoAm = SimTime::Start() + SimDuration::Hours(19);
    static_cast<void>(universe.AdvanceTo(twoAm));

    // 3.5 hours at 1 g is Halla's distance from Brask; the raider is placed there for its length.
    const std::optional<ForceId> raider = universe.AddForceInFlight(RAIDER_EMPIRE, 3, HALLA, BRASK, twoAm, ONE_G);
    Assert::IsTrue(raider.has_value() && universe.SetHome(raider.value_or(ForceId{}), ASHFALL));
    const SimTime arrives = ArrivalOf(universe, raider.value_or(ForceId{}));
    Assert::AreEqual(5.5, (arrives - (twoAm - SimDuration::Hours(2))).InHours(), 0.05); // 05:30

    static_cast<void>(universe.AdvanceTo(twoAm + SimDuration::Minutes(1)));
    Assert::IsTrue(Raised(universe, desk.home, About(SituationKind::UnknownContactInbound, BRASK)) != nullptr);

    const SimTime sevenAm = SimTime::Start() + SimDuration::Days(1);
    static_cast<void>(universe.AdvanceTo(sevenAm));
    const CommonLogic::SettlementReading* read = universe.View(desk.seat).FindSettlement(BRASK);
    Assert::IsTrue(read != nullptr && read->report.siegeSince == arrives);
    Assert::IsTrue(universe.ResponseBudgetOf(desk.brask, desk.seat).clock == SimDuration::Hours(CommonLogic::OUTPOST_SIEGE_CLOCK_HOURS));

    static_cast<void>(universe.AdvanceTo(sevenAm + SimDuration::Hours(5))); // noon
    Assert::IsFalse(universe.Truth().SettlementAt(desk.brask).siegeSince.has_value());
    Assert::IsFalse(universe.Truth().SettlementAt(desk.brask).outputStoppedUntil.has_value());
    Assert::IsTrue(universe.Truth().DockedAt(desk.homeSquadron, universe.Now()) == BRASK);
  }

  // D27 (GameDesign.md 3.4): a raider 0.5 AU out burns low far off and then coasts. It needs three
  // weeks, and nothing is seen of it until its drives light to brake, about an hour out.
  TEST_METHOD(TheCoastingRaiderOfD27)
  {
    GameLogic::Universe universe(SEED, STREAM);
    const PlaceId home = universe.AddRegion(PLAYER_EMPIRE, HALLA);
    Assert::IsTrue(universe.AddSettlement(PLAYER_EMPIRE, BRASK, home, CommonLogic::SettlementKind::Outpost, {}).has_value());
    Assert::IsTrue(universe.AddSensor(PLAYER_EMPIRE, HALLA, home, GameLogic::HomeArrayReach()).has_value());
    universe.SetHostile(PLAYER_EMPIRE, RAIDER_EMPIRE);

    const SimDuration brake = SimDuration::Minutes(70);
    const CommonLogic::FlightProfile coasting{CommonLogic::MILLI_G_PER_G, brake};
    const SimTime arrival = SimTime::Start() + SimDuration::Days(21);
    const ForceId raider = RaiderArriving(universe, 3, ASHFALL, BRASK, arrival, coasting);
    const double startAu =
      CommonLogic::Distance(universe.Truth().ForcePositionAt(raider, 0.0), universe.System().BodyPositionAt(BRASK, 0.0)) /
      CommonLogic::METERS_PER_AU;
    Assert::AreEqual(0.5, startAu, 0.1);

    const SituationSubject about = About(SituationKind::UnknownContactInbound, BRASK);
    static_cast<void>(universe.AdvanceTo(arrival - brake - SimDuration::Minutes(1)));
    Assert::IsTrue(Raised(universe, home, about) == nullptr);
    Assert::IsTrue(universe.Truth().PlaceAt(home).view.Find(raider) == nullptr);
    static_cast<void>(universe.AdvanceTo(arrival - brake + SimDuration::Minutes(1)));
    const Situation* seen = Raised(universe, home, about);
    Assert::IsTrue(seen != nullptr);
    Assert::AreEqual(70.0, Minutes(arrival - (seen != nullptr ? seen->opened : SimTime::Start())), 2.0);
  }
};

} // namespace GameLogicTests
