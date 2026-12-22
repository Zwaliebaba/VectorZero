#pragma once

#include "EventQueue.h"
#include "Fight.h"
#include "Flight.h"
#include "Ids.h"
#include "Message.h"
#include "Doctrine.h"
#include "Order.h"
#include "PlaceView.h"
#include "Pool.h"
#include "Random.h"
#include "ResponseBudget.h"
#include "Sensing.h"
#include "Settlement.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Trip.h"
#include "Vec2.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

class RunRecorder;

/// A force as it truly is: whose it is, how strong, where it is or is going, and what it carries.
/// One whose strength has fallen to zero has been destroyed, and takes no further part.
struct Force
{
  CommonLogic::EmpireId empire;
  std::int32_t strengthPoints = 0;
  CommonLogic::BodyId body; // where it is docked; while it has a flight, where the flight left from
  std::optional<CommonLogic::Flight> flight;

  /// Where the band of strength another empire sees sits round the truth, in points: drawn from the
  /// run's generator the first time it is seen burning, and the same at every sighting after (D52).
  std::optional<std::int32_t> strengthOffsetPoints;

  /// The leg it flew before its flight, which ended at body: a sensor far enough away still sees it
  /// on that leg while the light is on the way. One leg is kept; ADR-010 says why one is enough.
  std::optional<CommonLogic::Flight> previousLeg;

  /// Where it goes when it withdraws or has sacked: a raider's base. A force without one falls back
  /// to the nearest settlement of its empire.
  std::optional<CommonLogic::BodyId> home;

  /// Its own accepted odds, on an operation; without, its region's (section 13).
  std::optional<CommonLogic::AcceptedOdds> odds;

  /// A guard taken inside the walls (section 13): it does not stand in the way of a siege, and it is
  /// lost with the settlement or when a home is plundered.
  bool inside = false;

  /// What it carries away from a sack, in tenths.
  std::int64_t cargoMaterialsTenths = 0;
  std::int64_t cargoPropellantTenths = 0;

  /// A guard covering its settlement's approach (section 13): it is not dug in, and one that refuses
  /// battle withdraws rather than going inside the walls.
  bool covering = false;

  /// A shadow split off a guard (section 13): away, unable to fight or be fought, until back.
  struct Shadowing
  {
    CommonLogic::ForceId of;      // the force it split from, and rejoins
    CommonLogic::ForceId contact; // what it looks at
    CommonLogic::PlaceId region;  // whom it tells what it saw
    CommonLogic::SimTime back;
  };
  std::optional<Shadowing> shadowing;

  /// A scout on its operation (S4.6) is away until then: it passes its target without braking, and
  /// can neither fight nor be fought until it is back where it left.
  std::optional<CommonLogic::SimTime> scoutingUntil;

  /// The course of a shadow's or a scout's trip, planned as it left (D415): it lands when the trip
  /// does, at shadowing->back or scoutingUntil. None for one that left before trips had courses,
  /// which is away on its stored timer alone.
  std::optional<CommonLogic::Trip> trip;
};

/// Where a force is, how it moves, and how bright it is, at one moment.
struct ForceState
{
  CommonLogic::Vec2 positionMeters;
  CommonLogic::Vec2 velocityMetersPerSecond;
  CommonLogic::Vec2 accelerationMetersPerSecondSquared;
  CommonLogic::DrivePhase phase = CommonLogic::DrivePhase::Docked;
  CommonLogic::Brightness brightness = CommonLogic::Brightness::Coasting;
};

/// A contact a sensor has in view: how it was seen at the last sweep, and the burn it last
/// reported. A sweep sends a report only when the burn changes.
struct Sighting
{
  CommonLogic::ForceId force;
  CommonLogic::TrackReport lastSeen;
  CommonLogic::Brightness reportedBrightness = CommonLogic::Brightness::Coasting;
  bool reportedBraking = false;
};

/// A sensor pointed at a group (section 12's plain order for the Home array): it sees
/// POINTED_ARRAY_REACH_FACTOR times as far within POINTED_ARRAY_HALF_ANGLE_DEGREES of the line to
/// the group's centre, until the time given.
struct Pointing
{
  CommonLogic::GroupId toward;
  CommonLogic::SimTime until;
};

struct Sensor
{
  CommonLogic::EmpireId empire;
  CommonLogic::BodyId body;
  CommonLogic::PlaceId region; // the region whose view its reports go to
  CommonLogic::SensorReach reach;
  std::vector<Sighting> inView; // in the order of their forces
  std::optional<Pointing> pointing;
};

/// The values are saved, so they are never renumbered.
enum class PlaceKind : std::uint8_t
{
  Region = 0, // a region's governor: the view its local commanders read
  Seat = 1,   // where a ruler is: the view the player reads
  Command = 2 // a force's commander, aboard it: it can be sent orders
};

/// A place that keeps a view (MvpPlan 3.5): at a body, or aboard a force.
struct Place
{
  PlaceKind kind = PlaceKind::Region;
  CommonLogic::EmpireId empire;
  CommonLogic::BodyId body; // where it is, unless it is aboard a force
  std::optional<CommonLogic::ForceId> aboard;
  std::vector<std::uint32_t> pools;                                    // a region's stores, which its governor reports on
  CommonLogic::AcceptedOdds odds = CommonLogic::DEFAULT_ACCEPTED_ODDS; // a region's, for its forces
  CommonLogic::Doctrine doctrine;                                      // a region's standing answers
  CommonLogic::PlaceView view;
};

/// What a sack took from a region's stores, in tenths, as the Universe that holds them worked it out.
struct Plunder
{
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
};

/// The dug-in points a base's walls lost in a fight (D136), for the Universe to take from its Defences.
struct WallLoss
{
  SettlementId settlement;
  std::int32_t points = 0;
};

/// One meeting of two hostile sides at a body, for the operations whose forces were in it to report.
struct Clash
{
  std::vector<CommonLogic::ForceId> first; // the side that was there first
  std::vector<CommonLogic::ForceId> second;
  std::int32_t firstPoints = 0; // before
  std::int32_t secondPoints = 0;
  std::int32_t firstLeft = 0;
  std::int32_t secondLeft = 0;
  std::int32_t firstCounted = 0; // as the other side counts them where neither fought
  std::int32_t secondCounted = 0;
  bool fought = false;
  bool firstHolds = false;
  std::int64_t materialsTenths = 0; // what the side that holds took from one destroyed at its own base
  std::int64_t propellantTenths = 0;
  CommonLogic::BodyId body; // where they met
};

/// The truth of the world: its forces, its sensors, its places and the messages between them
/// (MvpPlan 3.5). It is internal to GameLogic; the client half reads only the views of its places,
/// which change only when a message reaches them.
///
/// The star system is the build's, not the save's: the build knows Arden and Valen (SystemKind),
/// the save says which of them a world is in, and a world loaded from a save is in that one.
class World
{
public:
  /// A world in Arden, the Ruler's Desk's system.
  World();

  /// A world in the system _system names (ADR-033).
  explicit World(CommonLogic::SystemKind _system);

  [[nodiscard]] const CommonLogic::StarSystem& System() const noexcept
  {
    return m_system;
  }
  [[nodiscard]] CommonLogic::SystemKind SystemOf() const noexcept
  {
    return m_systemKind;
  }

  // ── Building the world ──────────────────────────────────────────────────────────────────────────

  CommonLogic::ForceId AddForce(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints, CommonLogic::BodyId _body);

  /// A force already in flight. Nothing, and no force, when the flight cannot be planned. Its
  /// arrival is scheduled if it is still to come at _now.
  std::optional<CommonLogic::ForceId> AddForceInFlight(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints,
                                                       CommonLogic::BodyId _from, CommonLogic::BodyId _to, CommonLogic::SimTime _departure,
                                                       const CommonLogic::FlightProfile& _profile, CommonLogic::SimTime _now,
                                                       EventQueue& _queue);

  CommonLogic::PlaceId AddRegion(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body);

  /// A seat at _body, or aboard _aboard when it is given. Nothing for a force that does not exist.
  /// The seat starts knowing its empire's forces as they are at _now: in the MVP it is set up before
  /// the run begins.
  std::optional<CommonLogic::SeatId> AddSeat(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body,
                                             std::optional<CommonLogic::ForceId> _aboard, CommonLogic::SimTime _now);

  /// The commander of _force, a place that can be sent orders. Nothing for a force that does not
  /// exist.
  std::optional<CommonLogic::PlaceId> AddCommand(CommonLogic::ForceId _force);

  /// Puts _pool in the keeping of _region, whose governor reports on it. False for a place that is
  /// not a region.
  bool AssignPool(CommonLogic::PlaceId _region, std::uint32_t _pool);

  /// A sensor at _body that reports to _region, with its first sweep at _now. Every place of its
  /// empire learns its cover at once: in the MVP the sensors are built before the run begins.
  /// Nothing for a place that is not a region of the same empire.
  std::optional<CommonLogic::SensorId> AddSensor(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, CommonLogic::PlaceId _region,
                                                 const CommonLogic::SensorReach& _reach, CommonLogic::SimTime _now, EventQueue& _queue);

  /// A settlement of _empire at _body in _region. Nothing for a body that already has one, or a
  /// place that is not a region of the same empire. The pools of its shares are the Universe's to
  /// check.
  std::optional<SettlementId> AddSettlement(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, CommonLogic::PlaceId _region,
                                            CommonLogic::SettlementKind _kind, std::vector<Share> _shares);

  /// _a and _b fight wherever they meet, both ways. An empire is never hostile to itself.
  void SetHostile(CommonLogic::EmpireId _a, CommonLogic::EmpireId _b);

  /// _empire is raiders: they sack rather than capture, and can be bought off (section 13).
  void SetRaider(CommonLogic::EmpireId _empire);
  [[nodiscard]] bool IsRaider(CommonLogic::EmpireId _empire) const noexcept;

  /// Where _force goes when it withdraws or has sacked. False for a force or a body that does not
  /// exist.
  bool SetHome(CommonLogic::ForceId _force, CommonLogic::BodyId _home);

  /// The accepted odds of a region, which its forces fight by. False for a place that is not a region.
  bool SetAcceptedOdds(CommonLogic::PlaceId _region, CommonLogic::AcceptedOdds _odds);

  /// A force's own accepted odds, which it fights by instead of its region's: a raid's, from its
  /// raid plan (section 14). False for a force that does not exist.
  bool SetAcceptedOdds(CommonLogic::ForceId _force, CommonLogic::AcceptedOdds _odds);

  /// A body that is a group of its own, on _orbit round the star, or round _parent as a distant
  /// moon (D193): the raiders' base (section 14). The save holds it after the system's own groups.
  CommonLogic::BodyId AddLoneBody(std::string _name, const CommonLogic::Orbit& _orbit,
                                  std::optional<CommonLogic::GroupId> _parent = std::nullopt);

  /// The bodies added to the build's Valen, in the order they were added: the raiders' bases, the
  /// first and each that followed one that fell. None in Arden: the Ruler's Desk stays as it is (D86).
  [[nodiscard]] std::vector<CommonLogic::BodyId> LoneBodies() const;

  /// What a guard that refuses battle at its own settlement does (section 13). The game is played
  /// under GUARD_RULE; S4.11 runs the same night under the other.
  void SetGuardRule(CommonLogic::GuardRule _rule) noexcept
  {
    m_guardRule = _rule;
  }

  /// What records the run's logs, told of every message sent and every one that reaches a seat
  /// (ADR-019). It is not part of the world's state, and is not saved; none, by default.
  void SetRecorder(RunRecorder* _recorder) noexcept
  {
    m_recorder = _recorder;
  }
  [[nodiscard]] RunRecorder* Recorder() const noexcept
  {
    return m_recorder;
  }
  [[nodiscard]] CommonLogic::GuardRule GuardRuleInForce() const noexcept
  {
    return m_guardRule;
  }

  // ── Reading the truth ───────────────────────────────────────────────────────────────────────────

  [[nodiscard]] std::size_t ForceCount() const noexcept
  {
    return m_forces.size();
  }
  [[nodiscard]] std::size_t SensorCount() const noexcept
  {
    return m_sensors.size();
  }
  [[nodiscard]] std::size_t PlaceCount() const noexcept
  {
    return m_places.size();
  }
  [[nodiscard]] std::size_t SeatCount() const noexcept
  {
    return m_seats.size();
  }
  [[nodiscard]] std::size_t MessagesInFlight() const noexcept
  {
    return m_messages.size();
  }
  [[nodiscard]] std::size_t SettlementCount() const noexcept
  {
    return m_settlements.size();
  }
  [[nodiscard]] const Settlement& SettlementAt(SettlementId _settlement) const
  {
    return m_settlements.at(_settlement.index);
  }
  [[nodiscard]] std::span<const Settlement> Settlements() const noexcept
  {
    return m_settlements;
  }
  [[nodiscard]] std::optional<SettlementId> SettlementAtBody(CommonLogic::BodyId _body) const noexcept;
  [[nodiscard]] bool AreHostile(CommonLogic::EmpireId _a, CommonLogic::EmpireId _b) const noexcept;

  /// The body _force is docked at at _time: where it was before it left, or where it arrived, and
  /// nothing while it is in flight, away shadowing, or after it has been destroyed.
  [[nodiscard]] std::optional<CommonLogic::BodyId> DockedAt(CommonLogic::ForceId _force, CommonLogic::SimTime _time) const;

  /// The living forces of _empire docked at _body at _time and not inside the walls, in the order of
  /// their ids: a settlement's guard, or a region's reserve.
  [[nodiscard]] std::vector<CommonLogic::ForceId> ForcesAt(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire,
                                                           CommonLogic::SimTime _time) const;

  /// The sensor of _region at _body, the first if there are several: a region's array.
  [[nodiscard]] std::optional<CommonLogic::SensorId> SensorAt(CommonLogic::BodyId _body, CommonLogic::PlaceId _region) const noexcept;

  /// The living forces hostile to _empire docked at _body at _time and not inside the walls.
  [[nodiscard]] std::vector<CommonLogic::ForceId> HostilesAt(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire,
                                                             CommonLogic::SimTime _time) const;

  /// What _forces add up to as the region's view shows them to another empire: each burning band's
  /// middle, never under one.
  [[nodiscard]] std::int32_t CountedPoints(std::span<const CommonLogic::ForceId> _forces) const;
  [[nodiscard]] std::int32_t StrengthOf(std::span<const CommonLogic::ForceId> _forces) const;

  /// Every message sent since the run began, delivered or not.
  [[nodiscard]] std::uint64_t MessagesSent() const noexcept
  {
    return m_nextMessageId;
  }

  [[nodiscard]] const Force& ForceAt(CommonLogic::ForceId _force) const
  {
    return m_forces.at(_force.index);
  }
  [[nodiscard]] const Sensor& SensorAt(CommonLogic::SensorId _sensor) const
  {
    return m_sensors.at(_sensor.index);
  }
  [[nodiscard]] const Place& PlaceAt(CommonLogic::PlaceId _place) const
  {
    return m_places.at(_place.index);
  }
  [[nodiscard]] CommonLogic::PlaceId SeatPlace(CommonLogic::SeatId _seat) const
  {
    return m_seats.at(_seat.index);
  }
  [[nodiscard]] std::span<const std::uint32_t> PoolsOf(CommonLogic::PlaceId _place) const
  {
    return m_places.at(_place.index).pools;
  }

  /// _force as a report from its own side gives it.
  [[nodiscard]] CommonLogic::ForceReport ForceReportOf(CommonLogic::ForceId _force) const;

  [[nodiscard]] ForceState ForceStateAt(CommonLogic::ForceId _force, double _timeSeconds) const;

  /// Where _force is at _timeSeconds: the position of ForceStateAt, without the rest of its state.
  [[nodiscard]] CommonLogic::Vec2 ForcePositionAt(CommonLogic::ForceId _force, double _timeSeconds) const;
  [[nodiscard]] CommonLogic::Vec2 PlacePositionAt(CommonLogic::PlaceId _place, double _timeSeconds) const;

  /// The messages on their way, in the order they were sent.
  [[nodiscard]] const std::vector<CommonLogic::Message>& Messages() const noexcept
  {
    return m_messages;
  }

  // ── Events (MvpPlan 3.4) ────────────────────────────────────────────────────────────────────────

  /// One sweep of _sensor at _now: each contact of another empire, seen where its light left it,
  /// and a report to the sensor's region of each that has come into view, changed its burn or gone.
  /// The next sweep is scheduled SENSOR_SWEEP_SECONDS on.
  void Sweep(CommonLogic::SensorId _sensor, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
             NeuronCore::Random& _random);

  /// The message _messageId reaches _place at _now. A region passes a track change on to every seat
  /// of its empire.
  void Deliver(CommonLogic::PlaceId _place, std::uint64_t _messageId, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths,
               EventQueue& _queue);

  /// Whether _messageId is on its way to _place.
  [[nodiscard]] bool IsOnItsWay(CommonLogic::PlaceId _place, std::uint64_t _messageId) const noexcept;

  // ── Orders (MvpPlan 3.5) ────────────────────────────────────────────────────────────────────────

  /// The four moments of _request if _seat sent it at _now, worked out from what the seat knows:
  /// where it is itself, where a body must be, and where a force is on the plan the seat last heard
  /// of. Nothing for a recipient that is not a governor or a commander of the seat's empire, or a
  /// force the seat has heard nothing of.
  [[nodiscard]] std::optional<CommonLogic::OrderMoments> Draft(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request,
                                                               CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths) const;

  /// Sends _request from _seat at _now, and records it in the seat's view with its drafted moments.
  /// Its id, or nothing when Draft would give nothing.
  std::optional<std::uint64_t> Submit(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request, CommonLogic::SimTime _now,
                                      std::int32_t _delayScaleHundredths, EventQueue& _queue,
                                      std::vector<CommonLogic::Expectation> _expected = {});

  /// _place carries out _orderId at _now. A request for detail it answers itself, with _pools as its
  /// stores stand. Any other order is returned, for its governor to carry out and answer with
  /// ReportResult.
  std::optional<CommonLogic::Order> CarryOut(CommonLogic::PlaceId _place, std::uint64_t _orderId, CommonLogic::SimTime _now,
                                             std::int32_t _delayScaleHundredths, EventQueue& _queue,
                                             std::span<const CommonLogic::PoolReport> _pools);

  /// Tells the seat that sent _order whether _place carried it out or it lapsed, and for a build, a
  /// ship or a research item refused when it landed, why (ADR-034, ADR-031).
  void ReportResult(CommonLogic::PlaceId _place, const CommonLogic::Order& _order, bool _lapsed, CommonLogic::SimTime _now,
                    std::int32_t _delayScaleHundredths, EventQueue& _queue,
                    std::optional<CommonLogic::BuildRefusal> _refusal = std::nullopt,
                    std::optional<CommonLogic::ShipRefusal> _shipRefusal = std::nullopt,
                    std::optional<CommonLogic::SendRefusal> _sendRefusal = std::nullopt,
                    std::optional<CommonLogic::ResearchRefusal> _researchRefusal = std::nullopt);

  // ── What a region tells its seats (D51, S4.10) ─────────────────────────────────────────────────

  /// Sends _payload from _region to every seat of its empire at once: what breaks through.
  void Broadcast(CommonLogic::PlaceId _region, const CommonLogic::MessagePayload& _payload, CommonLogic::SimTime _now,
                 std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// _region is a governed colony's: it reports as a far region does, whatever its distance (D145).
  /// The universe says so when the colony is founded and when it is loaded; it is never saved here.
  void Govern(CommonLogic::PlaceId _region);

  /// Whether news from _region takes longer than SUMMARY_DELAY_SECONDS to reach _seatPlace at _now,
  /// or _region is governed (D145).
  [[nodiscard]] bool IsFar(CommonLogic::PlaceId _region, CommonLogic::PlaceId _seatPlace, CommonLogic::SimTime _now,
                           std::int32_t _delayScaleHundredths) const;

  /// Sends each seat of its empire _region's summary: _pools, and to a seat it is far from, the
  /// readings of the tracks it heard after _since as well.
  void SendSummary(CommonLogic::PlaceId _region, CommonLogic::SimTime _since, std::vector<CommonLogic::PoolReport> _pools,
                   CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// Sends _payload from _sender, from _fromMeters, to _seat: what a commander reports of its
  /// operation, and what a governor reports of a plain order.
  void Tell(std::optional<CommonLogic::PlaceId> _sender, CommonLogic::Vec2 _fromMeters, CommonLogic::SeatId _seat,
            const CommonLogic::MessagePayload& _payload, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// Sets the standing answers of a region. False for a place that is not a region.
  bool SetDoctrine(CommonLogic::PlaceId _region, const CommonLogic::Doctrine& _doctrine);

  /// Whether _place is carrying out _orderId.
  [[nodiscard]] bool IsCarryingOut(CommonLogic::PlaceId _place, std::uint64_t _orderId) const noexcept;
  [[nodiscard]] std::size_t OrdersBeingCarriedOut() const noexcept
  {
    return m_carrying.size();
  }

  // ── Conflict (MvpPlan section 13, S4.2, S4.3) ─────────────────────────────────────────────────

  /// Sends _force, docked, from where it is to _to at _now on _profile, and schedules its arrival. A
  /// siege it leaves is updated at once. False, and nothing changed, for a force that is not docked
  /// or has been destroyed, or a flight that cannot be planned.
  bool Dispatch(CommonLogic::ForceId _force, CommonLogic::BodyId _to, const CommonLogic::FlightProfile& _profile, CommonLogic::SimTime _now,
                std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// Tells _region what _identification names, at _now, as a shadow's sighting is told (section 13):
  /// the region hears it at once, and passes it on to its empire's seats. A trader's call names its
  /// ship this way (D140, ADR-037).
  void Announce(CommonLogic::PlaceId _region, const CommonLogic::Identification& _identification, CommonLogic::SimTime _now,
                std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// _force arrives at the end of the flight that arrives at _arrival: it meets what is there.
  /// Nothing happens for a flight that has since been replaced, or a force that has been destroyed.
  void Arrive(CommonLogic::ForceId _force, CommonLogic::SimTime _arrival, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths,
              EventQueue& _queue, NeuronCore::Random& _random);

  /// The forces that met an enemy at a place since this was last called: both sides of every
  /// engagement, as Engage found them, in the order they met. An operation's end condition answers
  /// to these, never to a sighting (D40). The Universe takes them inside the event that made them,
  /// so they are never saved.
  [[nodiscard]] std::vector<CommonLogic::ForceId> TakeEngaged() noexcept
  {
    return std::exchange(m_engaged, {});
  }

  /// The meetings behind TakeEngaged, in their order; one with a base's walls alone is not among them.
  [[nodiscard]] std::vector<Clash> TakeClashes() noexcept
  {
    return std::exchange(m_clashes, {});
  }

  /// Takes from _force all it carries, in tenths: materials, then propellant.
  [[nodiscard]] std::pair<std::int64_t, std::int64_t> UnloadCargo(CommonLogic::ForceId _force);

  /// The dug-in points the walls of bases lost since this was last called, in the order of the fights
  /// (D136). A settlement's dug-in points are lowered at once; the Universe takes these inside the
  /// event that made them and lowers each base's Defences to match, so they are never saved.
  [[nodiscard]] std::vector<WallLoss> TakeWallLosses() noexcept
  {
    return std::exchange(m_wallLosses, {});
  }

  // ── Operations and plain orders (section 12, S4.6) ────────────────────────────────────────────

  /// _force's own accepted odds while it is on an operation; nothing gives it back its region's.
  void SetOperationOdds(CommonLogic::ForceId _force, std::optional<CommonLogic::AcceptedOdds> _odds);

  /// A scout leaves where it is docked on _trip, and is away until the trip lands (D415). False for a
  /// force that is not docked, or a trip that is not from where it is docked.
  bool SendScout(CommonLogic::ForceId _force, const CommonLogic::Trip& _trip, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths,
                 EventQueue& _queue);

  /// A scout is back where it left, and meets what is there.
  void ScoutReturns(CommonLogic::ForceId _force, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
                    NeuronCore::Random& _random);

  /// The forces of empires other than _empire docked at _body at _now, inside the walls or not: what
  /// a scout passing the body sees, as identifications.
  [[nodiscard]] std::vector<CommonLogic::Identification> LookAt(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire,
                                                                CommonLogic::SimTime _now) const;

  /// A yard: it can build a point of strength (section 12).
  void SetYard(SettlementId _settlement, bool _yard);

  /// What _settlement adds to and takes from its region's stores each day, from now: what its base
  /// makes and uses (SA.1). The Universe sets the rates.
  void SetShares(SettlementId _settlement, std::vector<Share> _shares);

  /// What _settlement's guard gains by being dug in, from now: what its base's Defences give (SA.3).
  /// It marks the settlement as a base, whose walls defend it alone when no guard stands there (D135).
  void SetDugInPoints(SettlementId _settlement, std::int32_t _points);

  /// One point of strength built at _body: it joins the first force of _empire docked there, or is
  /// a force of its own with a commander. The force it is in.
  CommonLogic::ForceId BuildStrength(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, CommonLogic::SimTime _now);

  /// Points _sensor at _group until _until.
  void Point(CommonLogic::SensorId _sensor, CommonLogic::GroupId _group, CommonLogic::SimTime _until);

  // ── Responses (section 13, S4.4) ─────────────────────────────────────────────────────────────

  /// Stand to: what _settlement makes falls while it stands to. The Universe sets the rates.
  void SetStandingTo(SettlementId _settlement, bool _standingTo);

  /// Cover the approach: _empire's forces docked at _body cover it, or stop covering it.
  void SetCovering(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, bool _covering, CommonLogic::SimTime _now);

  /// Shadow: SHADOW_POINTS split off the first of _empire's forces docked at _body and fly out past
  /// _contact. It meets the contact when a 1 g flight from the body first reaches where the contact
  /// truly is, within SHADOW_SEARCH_HOURS, and tells _region what it saw; it flies a trip out past
  /// that point and back, and is back when the trip lands (D415). The settlement at _body tells its
  /// region it has left, with its course. Nothing when no force is there.
  std::optional<CommonLogic::ForceId> SendShadow(CommonLogic::BodyId _body, CommonLogic::EmpireId _empire, CommonLogic::ForceId _contact,
                                                 CommonLogic::PlaceId _region, CommonLogic::SimTime _now,
                                                 std::int32_t _delayScaleHundredths, EventQueue& _queue);
  void ShadowMeets(CommonLogic::ForceId _shadow, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue);
  void ShadowReturns(CommonLogic::ForceId _shadow, CommonLogic::SimTime _back, CommonLogic::SimTime _now,
                     std::int32_t _delayScaleHundredths, EventQueue& _queue, NeuronCore::Random& _random);

  /// Buy them off: the raiders besieging _settlement go home, and its clock stops.
  void BuyOff(SettlementId _settlement, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// Evacuate and scuttle, if the siege whose clock started at _since still runs: the garrison
  /// leaves, _destroyed has already gone from the region's stores, output stops as after a sack, the
  /// last transmission is sent, and the raiders go home with nothing. When output resumes, or nothing
  /// when the siege has ended.
  std::optional<CommonLogic::SimTime> Scuttle(SettlementId _settlement, CommonLogic::SimTime _since, const Plunder& _destroyed,
                                              CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// A convoy is raided: the first of _raiders carries off its cargo.
  void LoadCargo(CommonLogic::ForceId _raider, CommonLogic::Resource _resource, std::int64_t _amountTenths);

  /// Whether the siege of _settlement whose clock started at _since is still running.
  [[nodiscard]] bool IsSiegeRunning(SettlementId _settlement, CommonLogic::SimTime _since) const noexcept;

  /// The attackers of _settlement who take a sack, in the order of their ids.
  [[nodiscard]] std::vector<CommonLogic::ForceId> AttackersOf(SettlementId _settlement, CommonLogic::SimTime _now) const;

  /// The siege of _settlement runs out at _now and the raiders sack it (section 13), with _plunder
  /// already taken from its region's stores: they load it, the garrison inside is lost, the
  /// settlement's output stops for SACK_OUTPUT_STOP_DAYS and it sends its last transmission. A home
  /// is plundered, and its clock restarts; anywhere else the raiders go home. When output resumes is
  /// returned, for the Universe to schedule.
  CommonLogic::SimTime Sack(SettlementId _settlement, const Plunder& _plunder, CommonLogic::SimTime _now,
                            std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// Output resumes at _settlement if it was stopped until _until. False when it was not, because a
  /// later sack moved it.
  bool ResumeOutput(SettlementId _settlement, CommonLogic::SimTime _until);

  /// The response budget of _settlement as its own empire works it out at _now, for _seat (S4.3).
  /// From the truth: the desk works the same function from the seat's view (S4.7).
  [[nodiscard]] CommonLogic::ResponseBudget ResponseBudgetOf(SettlementId _settlement, CommonLogic::SeatId _seat, CommonLogic::SimTime _now,
                                                             std::int32_t _delayScaleHundredths) const;

  // ── Saving (ADR-006) ────────────────────────────────────────────────────────────────────────────

  /// _format is the universe format being read or written: format 12 holds no parent for a lone
  /// group, which then orbits the star (ADR-006, ADR-044).
  void Serialize(NeuronCore::SaveArchive& _archive, std::uint32_t _format);

  /// Each place's research reading, in the order of the places, apart from the rest of its view: the
  /// universe writes it last, so a save from before research orders reads unchanged (ADR-006).
  void SerializeResearchReadings(NeuronCore::SaveArchive& _archive);

  /// Each place's request readings, in the order of the places, apart from the rest of its view: the
  /// universe writes them with its requests, in format 14's trailing section (ADR-061).
  void SerializeRequestReadings(NeuronCore::SaveArchive& _archive);

  /// Each place's raid source readings, in the order of the places, which the universe writes last of
  /// all (ADR-090).
  void SerializeRaidSources(NeuronCore::SaveArchive& _archive);
  /// What each place has heard of the missing radio, saved after the raiders' bases, where the universe
  /// keeps the sites its records are found at.
  void SerializeDiscoveries(NeuronCore::SaveArchive& _archive);
  /// The chronicle of _seat's view, begun now (PlaceView::KeepChronicle), and each place's, saved last of all.
  bool KeepChronicle(CommonLogic::SeatId _seat);
  void SerializeChronicles(NeuronCore::SaveArchive& _archive);
  [[nodiscard]] bool KeepsChronicle() const noexcept;
  /// Whether any place holds one.
  [[nodiscard]] bool KnowsRaidSources() const noexcept;
  /// Gives a loaded world whose save is from before them the sources its places' tracks show: of every
  /// raid a seat holds a track of that burned from its start, the body it flew from, as if heard when it
  /// left (ADR-090).
  void MendRaidSources(CommonLogic::SimTime _now);

  /// What a loaded world must satisfy beyond its bytes reading cleanly: every name it holds names
  /// something that exists, and nothing has been sent from the future.
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now) const;

private:
  void Send(const CommonLogic::MessagePayload& _payload, CommonLogic::Vec2 _fromMeters, std::optional<CommonLogic::PlaceId> _sender,
            CommonLogic::PlaceId _recipient, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue);

  /// The report of _force as _sensor sees it in the light that left it at _lightLeft. The first time
  /// the force is seen burning, its band of strength is drawn.
  [[nodiscard]] CommonLogic::TrackReport Observe(CommonLogic::SensorId _sensor, CommonLogic::ForceId _force,
                                                 CommonLogic::SimTime _lightLeft, const ForceState& _state, NeuronCore::Random& _random);

  /// The cover of every sensor of _empire.
  [[nodiscard]] std::vector<CommonLogic::SensorCover> CoverOf(CommonLogic::EmpireId _empire) const;

  /// Where a force is and how it moves on one leg: docked at _docked until _leg leaves, if it has one.
  [[nodiscard]] ForceState LegStateAt(CommonLogic::BodyId _docked, const std::optional<CommonLogic::Flight>& _leg,
                                      double _timeSeconds) const;

  /// Since when _force has been docked at _time: from the start of the run, for one that has never
  /// flown, and otherwise when its last leg arrived.
  [[nodiscard]] CommonLogic::SimTime DockedSince(CommonLogic::ForceId _force, CommonLogic::SimTime _time) const;

  /// Everything that meets at _body when _newcomer has arrived at _now: each pair of hostile sides
  /// refuses or fights, by the rules of section 13, and then the siege there is updated.
  void Engage(CommonLogic::BodyId _body, CommonLogic::ForceId _newcomer, CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths,
              EventQueue& _queue, NeuronCore::Random& _random);

  /// The accepted odds a side of _forces fights by at _body: the most cautious of its forces' own,
  /// for those on an operation, and of its region's for the rest.
  [[nodiscard]] CommonLogic::AcceptedOdds OddsOf(std::span<const CommonLogic::ForceId> _forces, CommonLogic::BodyId _body) const;

  /// Where _force would go if it left _body: its home if it has one elsewhere, or else the nearest
  /// other settlement of its empire (of the region of the settlement at _body alone, when
  /// _sameRegion). Nothing for a force with nowhere to go.
  [[nodiscard]] std::optional<CommonLogic::BodyId> FallBackFrom(CommonLogic::ForceId _force, CommonLogic::BodyId _body, bool _sameRegion,
                                                                CommonLogic::SimTime _now) const;

  /// _force leaves _body whole: for its home if it has one, or else for the nearest other settlement
  /// of its empire (of its region alone, when _sameRegion). With nowhere to go, a force at a
  /// settlement of its own is taken inside the walls, and any other stays.
  void Withdraw(CommonLogic::ForceId _force, CommonLogic::BodyId _body, bool _sameRegion, CommonLogic::SimTime _now, EventQueue& _queue);

  /// Sends _force, docked, from where it is to _to at _now, and schedules its arrival: Dispatch
  /// without the siege update and the report, which whoever calls it makes once for everything.
  bool Launch(CommonLogic::ForceId _force, CommonLogic::BodyId _to, const CommonLogic::FlightProfile& _profile, CommonLogic::SimTime _now,
              EventQueue& _queue);

  /// Starts, keeps or ends the siege of the settlement at _body, if there is one. Whether its clock
  /// started or stopped.
  /// What the destroyed _from carried goes to the last of _to still standing, and _clash says how much.
  void TakeCargo(std::span<const CommonLogic::ForceId> _from, std::span<const CommonLogic::ForceId> _to, Clash& _clash);

  bool UpdateSiege(CommonLogic::BodyId _body, CommonLogic::SimTime _now, EventQueue& _queue);

  /// The settlement at _body, if there is one, tells its region what is there now: its siege, the
  /// enemy, and its own forces, with _involved among them whatever became of them (D51).
  void ReportFromSettlement(CommonLogic::BodyId _body, bool _fought, std::span<const CommonLogic::ForceId> _involved,
                            CommonLogic::SimTime _now, std::int32_t _delayScaleHundredths, EventQueue& _queue,
                            const std::optional<CommonLogic::SettlementFight>& _fight = std::nullopt);

  /// What a region says of _body, one of LoneBodies, as where raiders fly from: its orbit round the
  /// group it is a moon of (D418).
  [[nodiscard]] std::optional<CommonLogic::RaidSourceReport> RaidSourceAt(CommonLogic::BodyId _body, CommonLogic::ForceId _contact,
                                                                          CommonLogic::SimTime _lit) const;
  /// Where _report shows its contact's drive lit, when that is at a raiders' base: the nearest of them.
  [[nodiscard]] std::optional<CommonLogic::RaidSourceReport> RaidSourceSeen(const CommonLogic::TrackReport& _report) const;

  CommonLogic::SystemKind m_systemKind = CommonLogic::SystemKind::Arden;
  CommonLogic::StarSystem m_system;
  std::vector<Force> m_forces;
  std::vector<Sensor> m_sensors;
  std::vector<Place> m_places;
  std::vector<CommonLogic::PlaceId> m_seats;
  std::vector<CommonLogic::Message> m_messages; // on their way, in the order of their ids
  std::uint64_t m_nextMessageId = 0;
  RunRecorder* m_recorder = nullptr;          // not owned, not saved
  std::vector<CommonLogic::Order> m_carrying; // landed and not yet done, in the order of their ids
  std::uint64_t m_nextOrderId = 0;
  std::vector<Settlement> m_settlements;
  std::vector<std::pair<CommonLogic::EmpireId, CommonLogic::EmpireId>> m_hostile; // the lower first, sorted
  std::vector<CommonLogic::EmpireId> m_raiders;                                   // sorted
  CommonLogic::GuardRule m_guardRule = CommonLogic::GUARD_RULE;
  std::vector<CommonLogic::ForceId> m_engaged;  // taken within the event that made them; never saved
  std::vector<Clash> m_clashes;                 // taken within the event that made them; never saved
  std::vector<WallLoss> m_wallLosses;           // taken within the event that made them; never saved
  std::vector<CommonLogic::PlaceId> m_governed; // the colonies' regions, sorted; the universe's to say, never saved here
};

} // namespace GameLogic
