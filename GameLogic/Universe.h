#pragma once

#include "Colony.h"
#include "Convoy.h"
#include "DiscoverySites.h"
#include "EventQueue.h"
#include "Governor.h"
#include "GovernorRequest.h"
#include "Module.h"
#include "Operation.h"
#include "OpportunityOffer.h"
#include "OpportunityStream.h"
#include "Outpost.h"
#include "Pool.h"
#include "RaiderBases.h"
#include "Random.h"
#include "Research.h"
#include "Supply.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Temperament.h"
#include "Tuning.h"
#include "World.h"

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace GameLogic
{

/// The universe format of stage A's saves, the one G0's build writes (ADR-006, D142, D237). B's
/// build lifts a save of it into its own format, and the run file's clock anchor follows D155.
inline constexpr std::uint32_t STAGE_A_UNIVERSE_FORMAT = 13;

/// The universe format (ADR-006): the version of the universe's own save, counted apart from the
/// run-file frame around it. B's build wrote format 14, and read it and stage A's format 13, whose
/// bytes it lifted as they were: B's own state started empty, and B extended format 14 in place (SB.2,
/// D142). Station work writes format 15 (WORKS_UNIVERSE_FORMAT, ADR-084), and reads 14 and 13, whose
/// outposts it lifts with one module of each kind; its later items extend format 15 in place (Station-
/// Work 7.1). A save is always written in this format.
inline constexpr std::uint32_t UNIVERSE_FORMAT = WORKS_UNIVERSE_FORMAT;

/// The simulation, run by events (MvpPlan 3.5, 3.6): the clock, the event queue, the generator,
/// the pools, and the world with the views of its places. The orders of the seat join it in the
/// stage that needs them.
///
/// State is held in integers and changes only inside events (ADR-005). Running straight to a time,
/// and saving, loading and catching up to the same time, give the same state, bit for bit, within
/// one build on one machine.
class Universe
{
public:
  /// A new run at sim time 0. The seed and the stream start the run's one generator.
  Universe(std::uint64_t _seed, std::uint64_t _stream, std::int32_t _delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);

  /// A new run at sim time 0 in the star system _system names (ADR-033). The constructor above is
  /// this one in Arden.
  Universe(CommonLogic::SystemKind _system, std::uint64_t _seed, std::uint64_t _stream,
           std::int32_t _delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS);

  [[nodiscard]] CommonLogic::SimTime Now() const noexcept
  {
    return m_now;
  }
  [[nodiscard]] std::int32_t DelayScaleHundredths() const noexcept
  {
    return m_delayScaleHundredths;
  }
  [[nodiscard]] std::size_t PendingEventCount() const noexcept
  {
    return m_queue.Size();
  }
  /// How many events have fired since this universe was built or loaded. A measure (S3.8), not
  /// state: it is not saved, and a loaded universe starts it again at zero.
  [[nodiscard]] std::uint64_t EventsFired() const noexcept
  {
    return m_eventsFired;
  }

  /// Fires every event due at or before _target, in order, each at its own time, then sets the
  /// clock to _target. A target in the past changes nothing and returns false.
  bool AdvanceTo(CommonLogic::SimTime _target);

  // ── Pools (MvpPlan 3.6) ─────────────────────────────────────────────────────────────────────────

  /// A new pool of _resource, as of now, with _reserveTenths of it that cannot be plundered. Its
  /// rate is _ratePerDayTenths, its base, plus the shares of the settlements that feed it (S4.1).
  /// Its threshold events are scheduled at once.
  std::uint32_t AddPool(std::int64_t _amountTenths, std::int64_t _ratePerDayTenths,
                        CommonLogic::Resource _resource = CommonLogic::Resource::Propellant, std::int64_t _reserveTenths = 0);

  [[nodiscard]] std::size_t PoolCount() const noexcept
  {
    return m_pools.size();
  }
  [[nodiscard]] std::int64_t PoolAmountTenths(std::uint32_t _pool) const;
  [[nodiscard]] std::int64_t PoolRatePerDayTenths(std::uint32_t _pool) const;
  [[nodiscard]] CommonLogic::Resource PoolResource(std::uint32_t _pool) const;
  [[nodiscard]] std::int64_t PoolReserveTenths(std::uint32_t _pool) const;

  /// The most _pool holds: what is made beyond it is lost. NO_LIMIT_TENTHS for a store whose region
  /// has no outpost, as Arden's have none (SA.1, ADR-029).
  [[nodiscard]] std::int64_t PoolLimitTenths(std::uint32_t _pool) const;

  /// The first store of _resource that _region keeps, if it keeps one.
  [[nodiscard]] std::optional<std::uint32_t> StoreOf(CommonLogic::PlaceId _region, CommonLogic::Resource _resource) const;

  /// Whether _region's store of _resource is full now: what is made beyond its limit is lost (D127),
  /// and the rail warns of it (SA.6). False for a region that keeps no such store.
  [[nodiscard]] bool StoreIsFull(CommonLogic::PlaceId _region, CommonLogic::Resource _resource) const;

  /// Whether _pool holds _priceTenths above its reserve. A founding and a build are paid only from
  /// that (the owner's answer of 5 December 2026). The trader's price is an emergency payment, which
  /// is what a reserve is for, and may spend it. A buy-off is paid in kind from what lies above the
  /// reserves, as a sack would take it (D76).
  [[nodiscard]] bool CanPayAboveReserve(std::uint32_t _pool, std::int64_t _priceTenths) const;

  /// The supply alarm: the pool is falling and would last fewer than SUPPLY_ALARM_DAYS.
  [[nodiscard]] bool IsPoolLow(std::uint32_t _pool) const;

  /// The pool has run dry. It stays at zero, whatever its rate, until something is delivered.
  [[nodiscard]] bool IsPoolEmpty(std::uint32_t _pool) const;

  /// A delivery of _amountTenths at _time, or a withdrawal if it is negative. False, and nothing
  /// scheduled, for a time in the past or a pool that does not exist.
  bool ScheduleDelivery(std::uint32_t _pool, CommonLogic::SimTime _time, std::int64_t _amountTenths);

  /// A change of the pool's base rate at _time, on the same terms: what its settlements add stays.
  bool ScheduleRateChange(std::uint32_t _pool, CommonLogic::SimTime _time, std::int64_t _ratePerDayTenths);

  // ── The world and what each place knows (MvpPlan 3.4, 3.5) ─────────────────────────────────────

  [[nodiscard]] const CommonLogic::StarSystem& System() const noexcept
  {
    return m_world.System();
  }

  CommonLogic::ForceId AddForce(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints, CommonLogic::BodyId _body)
  {
    return m_world.AddForce(_empire, _strengthPoints, _body);
  }
  std::optional<CommonLogic::ForceId> AddForceInFlight(CommonLogic::EmpireId _empire, std::int32_t _strengthPoints,
                                                       CommonLogic::BodyId _from, CommonLogic::BodyId _to, CommonLogic::SimTime _departure,
                                                       const CommonLogic::FlightProfile& _profile)
  {
    return m_world.AddForceInFlight(_empire, _strengthPoints, _from, _to, _departure, _profile, m_now, m_queue);
  }
  /// A region and its governor, whose daily summary is scheduled from now (S4.10).
  CommonLogic::PlaceId AddRegion(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body);
  std::optional<CommonLogic::SeatId> AddSeat(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body,
                                             std::optional<CommonLogic::ForceId> _aboard = std::nullopt)
  {
    return m_world.AddSeat(_empire, _body, _aboard, m_now);
  }
  std::optional<CommonLogic::PlaceId> AddCommand(CommonLogic::ForceId _force)
  {
    return m_world.AddCommand(_force);
  }
  bool AssignPool(CommonLogic::PlaceId _region, std::uint32_t _pool)
  {
    return _pool < m_pools.size() && m_world.AssignPool(_region, _pool);
  }

  /// A settlement whose shares feed pools that exist and are in its region's keeping; its pools'
  /// rates change at once. Nothing when they are not, or when the world refuses it.
  std::optional<SettlementId> AddSettlement(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, CommonLogic::PlaceId _region,
                                            CommonLogic::SettlementKind _kind, std::vector<Share> _shares);

  void SetHostile(CommonLogic::EmpireId _a, CommonLogic::EmpireId _b)
  {
    m_world.SetHostile(_a, _b);
  }
  void SetRaider(CommonLogic::EmpireId _empire)
  {
    m_world.SetRaider(_empire);
  }

  /// A region's standing answers, as the run begins; in play they change by order.
  bool SetDoctrine(CommonLogic::PlaceId _region, const CommonLogic::Doctrine& _doctrine)
  {
    return m_world.SetDoctrine(_region, _doctrine);
  }
  bool SetHome(CommonLogic::ForceId _force, CommonLogic::BodyId _home)
  {
    return m_world.SetHome(_force, _home);
  }
  bool SetAcceptedOdds(CommonLogic::PlaceId _region, CommonLogic::AcceptedOdds _odds)
  {
    return m_world.SetAcceptedOdds(_region, _odds);
  }
  bool SetAcceptedOdds(CommonLogic::ForceId _force, CommonLogic::AcceptedOdds _odds)
  {
    return m_world.SetAcceptedOdds(_force, _odds);
  }
  /// The raiders' base: a group of one body on its own orbit, round the star or round _parent
  /// (section 14, D193).
  CommonLogic::BodyId AddLoneBody(std::string _name, const CommonLogic::Orbit& _orbit,
                                  std::optional<CommonLogic::GroupId> _parent = std::nullopt)
  {
    return m_world.AddLoneBody(std::move(_name), _orbit, _parent);
  }
  void SetGuardRule(CommonLogic::GuardRule _rule) noexcept
  {
    m_world.SetGuardRule(_rule);
  }

  /// What records the run's logs from inside its events (ADR-019). Not owned and not saved: a
  /// loaded universe has none until it is given one.
  void SetRecorder(RunRecorder* _recorder) noexcept
  {
    m_world.SetRecorder(_recorder);
  }

  /// Sends a docked force to _to now. The primitive the operations of S4.6 are built on.
  bool Dispatch(CommonLogic::ForceId _force, CommonLogic::BodyId _to, const CommonLogic::FlightProfile& _profile)
  {
    return m_world.Dispatch(_force, _to, _profile, m_now, m_delayScaleHundredths, m_queue);
  }

  // ── Doctrine, convoys and the trader (S4.4, S4.5) ──────────────────────────────────────────────

  /// The governor of _region, or nothing for a place that is not a region.
  [[nodiscard]] const Governor* GovernorOf(CommonLogic::PlaceId _region) const noexcept;
  [[nodiscard]] std::span<const Governor> Governors() const noexcept
  {
    return m_governors;
  }

  /// A convoy between two settlements of one empire, with its stores in their regions' keeping.
  /// One due to leave is scheduled to; one whose departure has passed is already loaded and on its
  /// way. Its index, or nothing when it is not such a convoy or its flight cannot be planned.
  std::optional<std::uint32_t> AddConvoy(Convoy _convoy);
  [[nodiscard]] std::span<const Convoy> Convoys() const noexcept
  {
    return m_convoys;
  }

  /// A convoy that leaves every _route.intervalDays from _route.next.
  bool AddRoute(ConvoyRoute _route);
  [[nodiscard]] std::span<const ConvoyRoute> Routes() const noexcept
  {
    return m_routes;
  }

  /// The trader calls at _body every TRADER_CALL_INTERVAL_DAYS, counted from the start of the run.
  void AddTraderPort(CommonLogic::BodyId _body);
  [[nodiscard]] bool IsTraderPort(CommonLogic::BodyId _body) const noexcept;

  /// Who a buy-off is paid to: a raider base, or, for raiders that have none, their empire (D61).
  struct BuyOffPayee
  {
    CommonLogic::EmpireId empire;
    std::optional<CommonLogic::BodyId> base;

    [[nodiscard]] friend bool operator==(const BuyOffPayee&, const BuyOffPayee&) noexcept = default;
  };

  /// How many buy-offs have been paid to _payee so far, by whichever region (D61).
  [[nodiscard]] std::int32_t BuyOffsPaidTo(const BuyOffPayee& _payee) const noexcept;

  /// What a sack in _region would carry off now, in tenths: half of what each of its stores holds
  /// above its reserve, as a fallen siege takes it. A buy-off is priced from it (D63).
  [[nodiscard]] Plunder SackLootOf(CommonLogic::PlaceId _region) const;

  /// _settlement's response budget now, for _seat (S4.3).
  [[nodiscard]] CommonLogic::ResponseBudget ResponseBudgetOf(SettlementId _settlement, CommonLogic::SeatId _seat) const
  {
    return m_world.ResponseBudgetOf(_settlement, _seat, m_now, m_delayScaleHundredths);
  }

  // ── Outposts (D85, D94 to D98; SA.1, ADR-029) ───────────────────────────────────────────────────────

  /// An outpost at _desc.settlement, its modules standing at _desc.levels and its queue empty. The
  /// region of its settlement keeps a store of materials and one of propellant (StoreOf): from now,
  /// what the outpost makes and uses flows into them as its settlement's shares, and they take
  /// Command's limit and reserve once and each Depot's of the region on top. Its index, or nothing
  /// when the settlement does not exist or has an outpost, its region keeps no such stores, or the
  /// levels break an outpost's rules (Outpost::IsConsistent).
  std::optional<std::uint32_t> AddOutpost(const Outpost::Desc& _desc);

  [[nodiscard]] std::span<const Outpost> Outposts() const noexcept
  {
    return m_outposts;
  }

  /// Why the next level of _kind may not be queued at _outpost now, on _site, its cost included;
  /// nothing when it may. A new module needs the free site the player tapped, and an upgrade stays on
  /// its own (D85); a works is named by its site, and the home may build a second on a free one (D392).
  /// A build is paid only from what the stores hold above their reserves (D45).
  /// At home, a new Mine or Ice works takes _field of the ground, or the free field nearest the foot,
  /// and draws power (C-58, CommonLogic::RefusalFor).
  [[nodiscard]] std::optional<CommonLogic::BuildRefusal> BuildRefusalAt(std::uint32_t _outpost, CommonLogic::ModuleKind _kind,
                                                                        std::optional<std::int32_t> _site = std::nullopt,
                                                                        std::optional<std::int32_t> _field = std::nullopt) const;

  /// Queues the next level of _kind at _outpost now, a new module on _site, and takes its cost from the stores of its region
  /// at once (D21, D45). A crew starts it as soon as one is free, and it is built in its time, by an
  /// event, whether the game is open or not. The level queued; or, with nothing paid or queued, why
  /// not. An order given at the outpost itself: the seat's path to it comes with its screens (SA.5).
  std::expected<std::int32_t, CommonLogic::BuildRefusal> OrderBuild(std::uint32_t _outpost, CommonLogic::ModuleKind _kind,
                                                                    std::optional<std::int32_t> _site = std::nullopt, bool _urgent = false,
                                                                    std::optional<std::int32_t> _field = std::nullopt);

  /// Cancels the build of _kind queued at _outpost now, of the works on _site where several stand
  /// (D126, D392). A build that waits gives back its whole cost and one under way half of it
  /// (CancelRefund), into the stores of its region up to their limits; what does not fit is lost (D127).
  /// Its site, staff and slot are freed, a build under way no longer completes, and its crew starts the
  /// next build that waits. What was given back, or why nothing was canceled.
  std::expected<CommonLogic::ModuleCost, CommonLogic::CancelRefusal> CancelBuild(std::uint32_t _outpost, CommonLogic::ModuleKind _kind,
                                                                                 std::optional<std::int32_t> _site = std::nullopt);

  // ── The ground (D379, D384, D385; C-58, ADR-086) ───────────────────────────────────────────────────

  /// Moves the Mine or Ice works on _site at _outpost to _field of its ground (CommonLogic::
  /// MoveRefusalFor). It costs nothing, and makes nothing for WORKS_MOVE_MINUTES. When it is there; or,
  /// with nothing moved, why not.
  std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> MoveWorks(std::uint32_t _outpost, std::int32_t _site, std::int32_t _field);

  /// Moves the foot of _outpost's lifter to _field of its ground (CommonLogic::FootRefusalFor), and
  /// takes the move's cost from its region's stores at once, above their reserves (D45). Every works
  /// makes nothing for FOOT_MOVE_MINUTES. When it is there; or, with nothing paid or moved, why not.
  std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> MoveFoot(std::uint32_t _outpost, std::int32_t _field);

  /// Sets the Mine or Ice works on _site at _outpost on _run, an index into RUN_MINUTES (D378;
  /// CommonLogic::RunRefusalFor). It starts now and ends any run that was going; the works makes its
  /// run's share of its rate until it ends, and nothing after. When it ends; or, with nothing set, why not.
  std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> SetRun(std::uint32_t _outpost, std::int32_t _site, std::int32_t _run);
  /// Spends a look of _outpost's Array on _field (D379; C-60, ADR-086; CommonLogic::ProspectRefusalFor):
  /// the field is read now, as the Array's level tells it, and its reading reaches the seat with the
  /// outpost's report. When it was read; or, with nothing spent, why not.
  std::expected<CommonLogic::SimTime, CommonLogic::BuildRefusal> Prospect(std::uint32_t _outpost, std::int32_t _field);
  /// Spends a look on the sky for _region's array (D379; C-60): at the home, a look of its Array, and
  /// false when it holds none; a region with no ground spends none, as before the looks.
  bool SpendSkyLook(CommonLogic::PlaceId _region);

  // ── Ships and founding (D97, D125; SA.3, ADR-032) ─────────────────────────────────────────────────

  /// Whether _empire has the research _kind needs (D108, ResearchNeededFor): the Settler ship item
  /// for the settler and the Guard ship item for the guard ship; the survey ship needs none. A
  /// Shipyard refuses a locked kind with ShipRefusal::NotResearched.
  [[nodiscard]] bool IsShipUnlocked(CommonLogic::EmpireId _empire, CommonLogic::ShipKind _kind) const noexcept;

  /// The berths of _outpost (D97), and how many its ships and its Shipyard's orders hold: every ship
  /// it built that is not gone or destroyed, wherever it is, and every ship in its Shipyard's queue.
  [[nodiscard]] std::int32_t BerthsOf(std::uint32_t _outpost) const;
  [[nodiscard]] std::int32_t BerthsUsed(std::uint32_t _outpost) const;

  /// Why _outpost's Shipyard may not take an order for a ship of _kind now, its cost included;
  /// nothing when it may.
  [[nodiscard]] std::optional<CommonLogic::ShipRefusal> ShipRefusalAt(std::uint32_t _outpost, CommonLogic::ShipKind _kind) const;

  /// Orders a ship of _kind at _outpost's Shipyard now, and takes its cost from the stores of its
  /// region at once, as a module's build is paid (D126). The Shipyard builds its ships one at a time
  /// in the order they were ordered, each in its time, by an event, whether the game is open or not.
  /// Its place in the queue, the first being the one under way; or, with nothing paid or queued, why
  /// not.
  std::expected<std::size_t, CommonLogic::ShipRefusal> OrderShip(std::uint32_t _outpost, CommonLogic::ShipKind _kind);

  /// Why _outpost's Shipyard may not take a batch of parts now, its cost included (D389; C-66);
  /// nothing when it may.
  [[nodiscard]] std::optional<CommonLogic::ShipRefusal> PartsRefusalAt(std::uint32_t _outpost) const;

  /// Orders a batch of parts at _outpost's Shipyard now, of the size its level makes, and takes its
  /// cost at once, as a ship's order does (D389; C-66). The batch waits in the queue beside the ships,
  /// takes no berth, and adds its parts to the home's count when it is done. Its place in the queue;
  /// or, with nothing paid or queued, why not.
  std::expected<std::size_t, CommonLogic::ShipRefusal> OrderParts(std::uint32_t _outpost);

  /// Cancels the ship, or the batch of parts, at _place in _outpost's Shipyard queue, and gives back
  /// what ShipCancelRefund, or PartsBatchCancelRefund, says into the region's stores, up to their
  /// limits (D126, D127). One under way stops, and the next
  /// starts at once. What was given back, or why nothing was canceled.
  std::expected<CommonLogic::ModuleCost, CommonLogic::ShipCancelRefusal> CancelShip(std::uint32_t _outpost, std::size_t _place);

  /// _outpost's Shipyard queue: the ship under way first, then those that wait.
  [[nodiscard]] std::span<const ShipOrder> ShipQueue(std::uint32_t _outpost) const;

  /// Every ship, gone ones included, in the order they were built or called.
  [[nodiscard]] std::span<const Ship> Ships() const noexcept
  {
    return m_ships;
  }

  /// Whether _ship is gone, or is a guard ship whose force has been destroyed.
  [[nodiscard]] bool IsShipLost(std::uint32_t _ship) const;

  /// Where _ship is at _time, by the flight rules (S1.3).
  [[nodiscard]] CommonLogic::Vec2 ShipPositionAt(std::uint32_t _ship, CommonLogic::SimTime _time) const;

  /// Why _ship may not be sent to _to on _errand at _thrustMilliG now; nothing when it may.
  [[nodiscard]] std::optional<CommonLogic::SendRefusal> SendRefusalAt(std::uint32_t _ship, CommonLogic::BodyId _to,
                                                                      CommonLogic::ShipErrand _errand,
                                                                      std::int32_t _thrustMilliG = CommonLogic::OWN_THRUST) const;

  /// Sends _ship, docked, to _to now on _errand, at _thrustMilliG or its kind's thrust (D425), and takes the flight's
  /// propellant from its base's region. A survey ship surveys _to when it lands, and its report
  /// reaches each seat of its empire by light (S3.2). A settler founds a settlement on _to, which takes
  /// FOUND_BUILD_DAYS. On a body of its base's bound group the settlement is in its base's region and
  /// shares its stores (D21), with an outpost of fewer sites (D314). In another bound group it needs the
  /// Governor's charter (D90): it carries the colony's cargo, paid from its base's region when it is
  /// first sent, and the governor of _temperament (D146, D156), and founds a colony (FoundColony). On
  /// Govern, any ship of the home base docked at home carries a new governor of _temperament to a
  /// colony of its empire, who takes it when the ship lands (D113, D157; GovernorLands). A guard ship
  /// flies as the force it is. On Inspect, a survey ship inspects the site at _to, the body it is docked
  /// at, and flies nowhere (DiscoverySites): INSPECTION_PROPELLANT_TENTHS are taken from its base's
  /// region, and it is busy there for INSPECTION_MINUTES. When it lands, or its inspection ends; or why
  /// it was not sent. A settler docked where it may found, its founding there prevented before, begins it
  /// where it is (D447): it flies nowhere and pays nothing, and what is returned is when it is done.
  std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal>
  SendShip(std::uint32_t _ship, CommonLogic::BodyId _to, CommonLogic::ShipErrand _errand = CommonLogic::ShipErrand::Move,
           CommonLogic::Temperament _temperament = CommonLogic::Temperament::Steady, std::int32_t _thrustMilliG = CommonLogic::OWN_THRUST);
  /// _ship, a freighter docked at its base, carries _materialsTenths and _propellantTenths, at most a
  /// freighter's hold together, to the settlement of its empire at _to in another region, paid with its
  /// flight from above its region's reserves: the convoy a governor's goods request drafts (D114,
  /// SB.6). It hauls as under a supply rule, and comes home empty. When it lands, or why it was not sent.
  std::expected<CommonLogic::SimTime, CommonLogic::SendRefusal> SendCargo(std::uint32_t _ship, CommonLogic::BodyId _to,
                                                                          std::int64_t _materialsTenths, std::int64_t _propellantTenths);

  /// The governed colonies, in the order they were founded, and the settlers sent under the charter
  /// that have not yet founded (SB.3).
  [[nodiscard]] std::span<const Colony> Colonies() const noexcept
  {
    return m_colonies;
  }
  [[nodiscard]] std::span<const Charter> Charters() const noexcept
  {
    return m_charters;
  }
  /// The new governors on their way to colonies, in the order they were sent (D113, SB.7).
  [[nodiscard]] std::span<const Passage> Passages() const noexcept
  {
    return m_passages;
  }
  /// The colony whose region is _region, or nothing for a region that is not a colony's.
  [[nodiscard]] const Colony* ColonyOf(CommonLogic::PlaceId _region) const noexcept;

  /// The requests colonies' governors have drafted, in the order drafted; a request's index is its
  /// events' subject and the answer's (D114, SB.6).
  [[nodiscard]] std::span<const CommonLogic::GovernorRequest> Requests() const noexcept
  {
    return m_requests;
  }

  /// The supply rules of regions that are not colonies, in the order they were first set, and the
  /// freighters' cargoes on their way (SB.4).
  [[nodiscard]] std::span<const SupplyRule> SupplyRules() const noexcept
  {
    return m_supplyRules;
  }
  [[nodiscard]] std::span<const Haul> Hauls() const noexcept
  {
    return m_hauls;
  }
  /// _region's supply rule (D148): a colony's, from its plan, or the one set for another region;
  /// nothing for a region without one, or whose rule was lifted (D260).
  [[nodiscard]] std::optional<SupplyRule> SupplyRuleOf(CommonLogic::PlaceId _region) const;
  /// What _region's guard ships do by themselves (D433); nothing, where none was ordered.
  [[nodiscard]] CommonLogic::GuardOrders GuardOrdersOf(CommonLogic::PlaceId _region) const;
  [[nodiscard]] std::span<const Escort> Escorts() const noexcept
  {
    return m_escorts;
  }
  /// Whether _region's governor looks at it every GOVERNOR_LOOKS_EVERY_MINUTES (SB.5, SB.4): a colony's,
  /// and any region whose rule was ever set, lifted or not.
  [[nodiscard]] bool IsLookedAt(CommonLogic::PlaceId _region) const;

  /// What a rule of _keepDays keeps in _region's store of _resource (D216): so many days of the
  /// region's own output of it, gross, from the Mines or Ice works of its outposts at their built
  /// levels, and never less than the store's reserve. Zero for a region that keeps no such store.
  [[nodiscard]] std::int64_t KeepTenths(CommonLogic::PlaceId _region, CommonLogic::Resource _resource, std::int32_t _keepDays) const;

  /// A trader's ship (D125) leaves _from now for _outpost's body, at TRADER_SHIP_THRUST_MILLI_G. When
  /// it docks, the goods change hands through the region's stores: it delivers _goods.brings, up to
  /// the stores' limits, and takes _goods.takes, if the stores hold it above their reserves; if they
  /// do not, nothing changes hands. Then it goes back to _from, and is gone when it is there. The call
  /// SA.4 makes when an offer is taken. The ship's index, or nothing when there is no such outpost or
  /// body, _from is the outpost's own body, or the flight cannot be planned.
  std::optional<std::uint32_t> DispatchTrader(std::uint32_t _outpost, CommonLogic::BodyId _from, const TraderGoods& _goods);

  /// Every survey made, in the order they were made, and when a seat first heard of each.
  [[nodiscard]] std::span<const SurveyRecord> Surveys() const noexcept
  {
    return m_surveys;
  }
  // ── The opportunity stream (D120; SA.4, ADR-033) ───────────────────────────────────────────────

  /// Starts the stream of opportunities: they arise at _origin and are offered to _seat when their
  /// light arrives; what the seat takes, _region carries out and pays for from its stores. The first
  /// arises OPPORTUNITY_FIRST_ARISES_MINUTES from now (D262), and the next about
  /// OPPORTUNITY_EVERY_MINUTES after _firstSessionEnds. False, with nothing started, when
  /// a stream runs already, _seat, _region or _origin does not exist, _region is not a region, or
  /// _firstSessionEnds is past.
  bool StartOpportunities(CommonLogic::SeatId _seat, CommonLogic::PlaceId _region, CommonLogic::BodyId _origin,
                          CommonLogic::SimTime _firstSessionEnds);

  /// Every opportunity that has arisen, in order, whatever became of it. Empty when no stream runs.
  [[nodiscard]] std::span<const CommonLogic::OpportunityOffer> Opportunities() const noexcept
  {
    return m_stream.Opportunities();
  }
  [[nodiscard]] const OpportunityStream& Stream() const noexcept
  {
    return m_stream;
  }

  /// _seat takes or declines opportunity _index now. A taking travels to the stream's region at the
  /// speed of light and is carried out there. Nothing when the answer is accepted; otherwise why not.
  std::optional<CommonLogic::OpportunityRefusal> AnswerOpportunity(CommonLogic::SeatId _seat, std::uint32_t _index, bool _take)
  {
    return m_stream.Answer(*this, _seat, _index, _take);
  }

  /// What _outpost tells its empire's seats of itself now (ADR-034): its state as the rules read it,
  /// its queue with when each build finishes if nothing more is added and what canceling it would
  /// give back, and its region's stores. It is sent whenever the outpost or one of those stores
  /// changes; the seat's base view is drawn from the last one that reached it.
  [[nodiscard]] CommonLogic::OutpostReport OutpostReportOf(std::uint32_t _outpost) const;

  /// What _empire's research tells its seats now (ADR-031, "research orders"): what it has
  /// researched, and the Lab's queue with when each item finishes if nothing more is queued and what
  /// cancelling it would give back. It is sent from the home region whenever the research changes.
  [[nodiscard]] CommonLogic::ResearchReport ResearchReportOf(CommonLogic::EmpireId _empire) const;

  // ── Research (D88, D89, D106, D108, D109; SA.2, ADR-031) ────────────────────────────────────────

  /// _empire's home outpost: the first outpost at one of its settlements of the Home kind. Its Lab
  /// is the empire's Lab, and its region's stores pay for research (D89).
  [[nodiscard]] std::optional<std::uint32_t> HomeOutpostOf(CommonLogic::EmpireId _empire) const;

  /// The level of _empire's Lab: 0 while none stands, when there is no research (D106).
  [[nodiscard]] std::int32_t LabLevelOf(CommonLogic::EmpireId _empire) const;

  /// _empire's research, or nothing before its first item is ordered.
  [[nodiscard]] const Research* ResearchOf(CommonLogic::EmpireId _empire) const noexcept;

  /// Whether _item is researched for _empire, which is whether what it names is unlocked: a ship
  /// type, a drive, an ability, a standing order or the charter (D88). What each unlocks is given its
  /// effect by whoever builds that thing, which asks here.
  [[nodiscard]] bool IsUnlocked(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item) const noexcept;

  /// Whether research lets _empire build _level of _kind (ResearchNeededFor).
  [[nodiscard]] bool IsModuleLevelUnlocked(CommonLogic::EmpireId _empire, CommonLogic::ModuleKind _kind,
                                           std::int32_t _level) const noexcept;

  /// Whether _empire has researched the whole tree: its research has ended (D109).
  [[nodiscard]] bool IsResearchDone(CommonLogic::EmpireId _empire) const noexcept;

  /// Why _empire's Lab may not queue _item now, its cost included; nothing when it may.
  [[nodiscard]] std::optional<CommonLogic::ResearchRefusal> ResearchRefusalFor(CommonLogic::EmpireId _empire,
                                                                               CommonLogic::ResearchItem _item) const;

  /// Queues _item in _empire's Lab now, and takes its cost from its home region's stores at once
  /// (D45). The Lab starts it as soon as the item before it is done, and it is researched in its
  /// time, by an event, whether the game is open or not. Or, with nothing paid or queued, why not.
  /// Ordered at home, where the Lab is (D89).
  std::expected<void, CommonLogic::ResearchRefusal> OrderResearch(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item);

  /// _empire has _item researched from now, without its Lab, as a scenario's start or a test gives
  /// it, as AddOutpost gives levels. False, with nothing changed, for an item already researched or
  /// queued, or one whose earlier item in its branch is not researched.
  bool AddResearched(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item);

  /// Takes _item out of _empire's Lab queue now. An item that waits gives back its whole cost, and
  /// the one under way half of it (ResearchRefund), into the home region's stores up to their
  /// limits; the Lab starts what waits next. What was given back, or why not.
  std::expected<CommonLogic::ModuleCost, CommonLogic::ResearchCancelRefusal> CancelResearch(CommonLogic::EmpireId _empire,
                                                                                            CommonLogic::ResearchItem _item);

  /// A sensor that sweeps from now on, every SENSOR_SWEEP_SECONDS.
  std::optional<CommonLogic::SensorId> AddSensor(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body, CommonLogic::PlaceId _region,
                                                 const CommonLogic::SensorReach& _reach)
  {
    return m_world.AddSensor(_empire, _body, _region, _reach, m_now, m_queue);
  }

  /// What the seat knows. This, and nothing else of the universe, is what the client half reads.
  [[nodiscard]] const CommonLogic::PlaceView& View(CommonLogic::SeatId _seat) const
  {
    return m_world.PlaceAt(m_world.SeatPlace(_seat)).view;
  }

  // ── Orders (MvpPlan 3.5) ────────────────────────────────────────────────────────────────────────

  /// The four moments _request would have if _seat sent it now, from what the seat knows. Nothing
  /// for an operation that cannot be previewed.
  [[nodiscard]] std::optional<CommonLogic::OrderMoments> Draft(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request) const;

  /// Sends _request from _seat now. Its id, or nothing when it cannot be drafted. An operation is
  /// recorded with the marks its preview expects.
  std::optional<std::uint64_t> Submit(CommonLogic::SeatId _seat, const CommonLogic::OrderRequest& _request);

  // ── Operations and plain orders (D40, section 12, S4.6) ────────────────────────────────────────

  /// What _seat would be shown of _request, an operation, if it sent it now (MvpPlan 3.10).
  [[nodiscard]] std::optional<CommonLogic::OperationPreview> PreviewOperation(CommonLogic::SeatId _seat,
                                                                              const CommonLogic::OrderRequest& _request) const
  {
    return Operation::Preview(*this, _seat, _request);
  }

  /// Every operation taken in hand, ended ones included, in the order they were.
  [[nodiscard]] std::span<const Operation> Operations() const noexcept
  {
    return m_operations;
  }

  /// The store of _resource that _empire keeps nearest _body: its region's at that body, or else
  /// that of the first of its regions in the same group. What an operation leaving _body pays from.
  [[nodiscard]] std::optional<std::uint32_t> StoreNear(CommonLogic::EmpireId _empire, CommonLogic::BodyId _body,
                                                       CommonLogic::Resource _resource) const;

  /// A yard can build a point of strength (section 12).
  void SetYard(SettlementId _settlement, bool _yard)
  {
    m_world.SetYard(_settlement, _yard);
  }

  /// The truth, for GameLogic and its tests: the regions' commanders read their own views from it.
  [[nodiscard]] const World& Truth() const noexcept
  {
    return m_world;
  }

  // ── Saving (ADR-006) ────────────────────────────────────────────────────────────────────────────

  [[nodiscard]] NeuronCore::SaveArchive Save() const;

  /// The universe a save holds, or nothing when the archive is not one this build wrote: a wrong
  /// magic number, another version, a value out of range, or bytes left over.
  [[nodiscard]] static std::optional<Universe> Load(NeuronCore::SaveArchive& _archive);

  /// A hash of the whole state, which is the hash of its save.
  [[nodiscard]] std::uint64_t StateHash() const;

  /// The raiders' bases, where the scenario keeps them: which stands, if one does.
  [[nodiscard]] const RaiderBases& KeptBases() const noexcept
  {
    return m_raiderBases;
  }

  /// Starts keeping the raiders' bases, with raids that recur from _firstRaid or none (RaiderBases::Keep):
  /// the first week's, in Valen. The Ruler's
  /// Desk keeps none (D86).
  bool KeepRaiderBases(CommonLogic::BodyId _base, bool _stands, std::optional<CommonLogic::SimTime> _firstRaid)
  {
    return m_raiderBases.Keep(*this, _base, _stands, _firstRaid);
  }

  /// The bases it keeps raid from now on (RaiderBases::StartRaids).
  bool StartRaiderRaids(CommonLogic::SimTime _firstRaid)
  {
    return m_raiderBases.StartRaids(*this, _firstRaid);
  }

  /// The sites of the missing radio, where the scenario keeps them, and which records were found.
  [[nodiscard]] const DiscoverySites& KeptSites() const noexcept
  {
    return m_discoverySites;
  }

  /// Starts keeping the sites of the missing radio for _empire, the wreck at _wreck and the rack at _rack
  /// (DiscoverySites::Keep): the first week's, in Valen. The Ruler's Desk keeps none (D86).
  bool KeepDiscoverySites(CommonLogic::EmpireId _empire, CommonLogic::BodyId _wreck, CommonLogic::BodyId _rack)
  {
    return m_discoverySites.Keep(*this, _empire, _wreck, _rack);
  }

  /// Adds the last site of them, the landing pad and the dark hull at _pad (DiscoverySites::KeepPad).
  bool KeepDiscoveryPad(CommonLogic::BodyId _pad)
  {
    return m_discoverySites.KeepPad(*this, _pad);
  }

  /// Every request its governor would take unanswered, whose raid is still to come and whose taking is not
  /// scheduled, has it scheduled: those of a save from before governors took any (D431).
  void AwaitAnswers();

  /// Adds the door at _door, and the tallies that name it (DiscoverySites::KeepDoor); _fallen is where a
  /// raiders' base fell already, if one did.
  bool KeepDiscoveryDoor(CommonLogic::BodyId _door, std::optional<CommonLogic::BodyId> _fallen = std::nullopt)
  {
    return m_discoverySites.KeepDoor(*this, _door, _fallen);
  }

  /// Adds the records of the old war, with the shelter at _shelter where the system has its body
  /// (DiscoverySites::KeepOldWar).
  bool KeepDiscoveryOldWar(std::optional<CommonLogic::BodyId> _shelter)
  {
    return m_discoverySites.KeepOldWar(*this, _shelter);
  }

  /// _seat's view keeps a chronicle from now on (PlaceView::KeepChronicle), in a universe that keeps the
  /// sites of the missing radio, after which it is saved: the first week's.
  bool KeepChronicle(CommonLogic::SeatId _seat)
  {
    return m_discoverySites.IsKept() && m_world.KeepChronicle(_seat);
  }

  /// The universe format the save it was loaded from was written in: STAGE_A_UNIVERSE_FORMAT for a
  /// stage-A save lifted into B's build (SB.2), and this build's own otherwise, as for a universe
  /// that was built rather than loaded. It is not saved.
  [[nodiscard]] std::uint32_t LoadedFormat() const noexcept
  {
    return m_loadedFormat;
  }

private:
  friend class Governor;
  friend class Operation;
  friend class OpportunityStream;
  friend class RaiderBases;
  friend class DiscoverySites;

  struct BuyOffTally
  {
    BuyOffPayee payee;
    std::int32_t payments = 0;
  };

  struct PoolState
  {
    CommonLogic::Pool pool; // at its rate: the base and its settlements' shares
    CommonLogic::Resource resource = CommonLogic::Resource::Propellant;
    std::int64_t reserveTenths = 0;
    std::int64_t baseRatePerDayTenths = 0;
    bool low = false;
    bool empty = false;
    std::optional<EventHandle> lowEvent;
    std::optional<EventHandle> emptyEvent;

    void Serialize(NeuronCore::SaveArchive& _archive);
  };

  Universe() = default;

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// What a loaded universe must satisfy beyond its bytes reading cleanly: no event in the past or
  /// for a pool that does not exist, and every predicted event still pending.
  [[nodiscard]] bool IsConsistent() const;

  void Fire(const Event& _event);
  void FirePool(const Event& _event);

  /// The siege of the settlement runs out: half of what each store of its region holds above its
  /// reserve is taken, and the world does the rest (section 13).
  void FireSiegeFalls(SettlementId _settlement, CommonLogic::SimTime _since);

  /// Half of what each store of _region holds above its reserve, rounded down to the tenth, taken
  /// from the stores: what a sack carries off, and what a scuttle destroys.
  [[nodiscard]] Plunder TakeHalfAboveReserve(CommonLogic::PlaceId _region);

  /// What a sack takes of _pool now: half of what it holds above its reserve, rounded down.
  [[nodiscard]] std::int64_t SackTakesTenths(std::uint32_t _pool) const;

  /// Counts a buy-off paid to _payee.
  void CountBuyOff(const BuyOffPayee& _payee);

  void FireScuttle(SettlementId _settlement, CommonLogic::SimTime _since);
  void FireConvoyDeparts(std::uint32_t _convoy, CommonLogic::SimTime _departure);
  void FireConvoyArrives(std::uint32_t _convoy, CommonLogic::SimTime _arrival);
  void FireRouteDue(std::uint32_t _route);

  /// The build of _kind at _outpost is done: its module stands a level higher, what that level gives
  /// takes effect, and a crew it frees starts the next build that waits.
  void FireModuleBuilt(std::uint32_t _outpost, const ModuleBuiltValue& _built);
  /// Gives _outpost, at home, its ground: drawn from a fork of the run's generator, its works on it as
  /// the first expedition left them, each that stands on _run from now, and its first step a step from
  /// now (C-58, C-59, ADR-086).
  void GiveGround(std::uint32_t _outpost, std::int32_t _run);
  /// Starts _run on the works on _site at _outpost's ground, and schedules its end (D378): the time it ends.
  CommonLogic::SimTime StartRun(std::uint32_t _outpost, std::int32_t _site, std::int32_t _run);
  /// A step of _outpost's ground, the works rated again, and the next one scheduled; and the moves, and
  /// the runs, done at _now ended.
  void FireGroundStep(std::uint32_t _outpost);
  void FireGroundMoveEnds(std::uint32_t _outpost);
  void FireRunEnds(std::uint32_t _outpost);
  /// Sends the empire's seats the report of every outpost of _region (ADR-034).
  void ReportOutposts(CommonLogic::PlaceId _region);
  /// Sends _empire's seats the report of every outpost of every region it holds one in: what its
  /// empire has researched is part of each (ADR-031).
  void ReportOutposts(CommonLogic::EmpireId _empire);
  /// Sends _empire's seats its research report from its home region; nothing while it has no home
  /// outpost, and so no Lab (ADR-031).
  void ReportResearch(CommonLogic::EmpireId _empire);

  /// _outpost as the rules of its builds read it (CommonLogic::RefusalFor): its own state, with
  /// whether it stands at home and what its empire has researched (SA.2, ADR-031, ADR-034).
  [[nodiscard]] CommonLogic::OutpostState StateOf(const Outpost& _outpost) const;

  /// _empire's Lab finishes _item: it is researched, and the Lab starts the next that waits.
  void FireResearchDone(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item);

  /// Takes the one completion pending for _item, under way in _empire's Lab until _done, out of the
  /// event queue.
  void CancelResearchDone(CommonLogic::EmpireId _empire, CommonLogic::ResearchItem _item, CommonLogic::SimTime _done);

  /// Takes _by off the item under way in _empire's Lab now, as a survey find does (D120, ADR-033):
  /// it is done _by sooner, and now at the soonest, and its completion moves with it; what is left
  /// over is lost. False, changing nothing, when no Lab stands or nothing is under way.
  bool HastenResearch(CommonLogic::EmpireId _empire, CommonLogic::SimDuration _by);

  /// _empire's research, or nothing before its first item is ordered.
  [[nodiscard]] Research* ResearchFor(CommonLogic::EmpireId _empire) noexcept;

  /// The region of _outpost's settlement.
  [[nodiscard]] CommonLogic::PlaceId RegionOf(const Outpost& _outpost) const;

  /// What _outpost's settlement adds to and takes from its region's stores each day: its Mines'
  /// materials and its Ice works' propellant, summed over every works of each kind (D392), and the
  /// propellant its industry uses.
  [[nodiscard]] std::vector<Share> SharesOf(const Outpost& _outpost) const;

  /// Sets _outpost's settlement's shares to SharesOf, and the rates of the stores they feed.
  void UpdateOutput(std::uint32_t _outpost);

  /// The limit and reserve of _region's store of _resource: Command's once, and each Depot's of the
  /// region on top (D45).
  [[nodiscard]] CommonLogic::StoreLimits StoreLimitsOf(CommonLogic::PlaceId _region, CommonLogic::Resource _resource) const;

  /// Sets the limit and reserve of _region's stores to StoreLimitsOf.
  void UpdateStores(CommonLogic::PlaceId _region);

  /// Takes _priceTenths from _pool now, if there is a price.
  void Pay(std::uint32_t _pool, std::int64_t _priceTenths);

  /// Puts _refundTenths back into _pool now, if there is a refund, up to its limit.
  void Refund(std::uint32_t _pool, std::int64_t _refundTenths);

  // Ships (SA.3, ADR-032).

  /// Whether the stores of _region hold _cost above their reserves.
  [[nodiscard]] bool CanPayAboveReserves(CommonLogic::PlaceId _region, const CommonLogic::ModuleCost& _cost) const;

  /// Takes _cost from the stores of _region, and adds _gain to them, now.
  void Exchange(CommonLogic::PlaceId _region, const CommonLogic::ModuleCost& _cost, const CommonLogic::ModuleCost& _gain);

  /// Sets what _outpost's settlement's guard gains by being dug in, from its Defences (D97).
  void UpdateDugIn(std::uint32_t _outpost);

  /// A base's walls lost _loss's dug-in points in a fight: its Defences fall to the level whose
  /// dug-in points are what is left (D136), canceling a Defences build in its queue as D126 cancels
  /// one, and its dug-in points are set again from them.
  void LowerDefenses(const WallLoss& _loss);

  /// Starts the first ship of _outpost's Shipyard queue, if one waits and none is under way.
  void StartShip(std::uint32_t _outpost);

  /// What an entry of a Shipyard's queue takes, gives back when canceled, and carries on its
  /// ShipBuilt event: a ship's kind, or a batch's parts negated (C-66).
  [[nodiscard]] static CommonLogic::SimDuration ShipOrderDuration(const ShipOrder& _order) noexcept;
  [[nodiscard]] static CommonLogic::ModuleCost ShipOrderRefund(const ShipOrder& _order) noexcept;
  [[nodiscard]] static std::int64_t ShipBuiltValue(const ShipOrder& _order) noexcept;
  /// Sends the report of _ship's base, when it is a ship of the empire's own (ADR-034).
  void ReportShipBase(std::uint32_t _ship);

  /// The propellant _ship's flight would cost, charged on its strength, and on one point for a ship
  /// of none.
  [[nodiscard]] static std::int64_t ShipFlightChargeTenths(const Ship& _ship, const CommonLogic::Flight& _flight) noexcept;

  /// Puts _ship on _flight now, docked or not, and schedules its arrival.
  void Fly(std::uint32_t _ship, const CommonLogic::Flight& _flight, CommonLogic::ShipErrand _errand);
  /// The force of the trader empire that flies a trader's ship from _body (D140, ADR-037): one waiting
  /// there from an earlier call that is not calling now, or a new one.
  [[nodiscard]] CommonLogic::ForceId TraderForceAt(CommonLogic::BodyId _body);

  void FireShipBuilt(std::uint32_t _outpost, EventHandle _event);
  void FireShipArrives(std::uint32_t _ship, CommonLogic::SimTime _arrival);
  void FireFoundingDone(std::uint32_t _ship, CommonLogic::SimTime _done);

  /// Whether _ship, docked at _here, may be told to found where it is (D447): a settler, on a body with no
  /// settlement, in its base's bound group or with the colony's cargo already aboard.
  [[nodiscard]] bool FoundsWhereDocked(std::uint32_t _ship, CommonLogic::BodyId _here) const;
  /// _ship, a settler docked at a free body, begins its founding there. When it is done.
  CommonLogic::SimTime BeginFounding(std::uint32_t _ship);

  /// Whether a settler of _ship's base founding on _to founds in another bound group than its base's,
  /// under the charter (D90).
  [[nodiscard]] bool FoundsAColony(const Ship& _ship, CommonLogic::BodyId _to) const;
  /// What sending _ship to _to on _errand takes from its base's region: the flight's propellant, and
  /// for a settler's first send under the charter the colony's cargo (D146).
  [[nodiscard]] CommonLogic::ModuleCost SendChargeTenths(std::uint32_t _ship, const CommonLogic::Flight& _flight, CommonLogic::BodyId _to,
                                                         CommonLogic::ShipErrand _errand) const;
  /// _ship, a settler under the charter, has founded on the body it is docked at: a colony, a region
  /// of its own with stores holding its cargo, an outpost of Command 1 with fewer sites (D314), and a
  /// governor of the charter's temperament (D37, D21, D146, D156). False if the colony could not be made.
  bool FoundColony(std::uint32_t _ship);
  /// _ship has landed with a new governor, or a guard ship carrying one has arrived as its force: if it
  /// is not lost and is at its passage's colony, the governor takes the colony, its temperament's preset
  /// replacing the old (D113, D156); otherwise the governor is lost with it, or did not arrive.
  void GovernorLands(std::uint32_t _ship);
  /// The colony of _region takes _plan, landed by the seat's order (SB.5): one a governor can take
  /// (IsValidPlan), whose surplus goes to another region of the colony's empire. False, and the plan in
  /// force kept, for any other, or for a region that is not a colony's.
  bool SetPlan(CommonLogic::PlaceId _region, const CommonLogic::GovernorPlan& _plan);
  /// _region, a region that is not a colony's, takes a supply rule of _keepDays sending to _sendTo,
  /// another region of its empire, landed by the seat's order (D148, SB.4); its governor then looks
  /// at it every GOVERNOR_LOOKS_EVERY_MINUTES. A colony's rule is its plan's. _keepDays of
  /// SUPPLY_RULE_LIFTED_DAYS lifts the rule, whatever _sendTo is, and with none is taken and changes
  /// nothing (D260). False, and nothing changed, for any other.
  bool SetSupplyRule(CommonLogic::PlaceId _region, std::int32_t _keepDays, CommonLogic::PlaceId _sendTo);
  /// _region's governor drafts _request (D114, SB.6), addressed to the first seat of its empire, which
  /// hears it when its light gets there (D51). Its index; nothing, with nothing drafted, for a region
  /// that is not a colony's or an empire with no seat.
  std::optional<std::uint32_t> DraftRequest(CommonLogic::PlaceId _region, CommonLogic::GovernorRequest _request);
  /// Tells the seat of request _request as it stands now, from its colony, by light (ADR-061).
  void TellRequest(std::uint32_t _request);
  /// Schedules when request _request's governor takes it, no earlier than now: once an answer the seat
  /// sent within its time would have landed (D431).
  void ScheduleTaking(std::uint32_t _request);
  /// _region, a region that is not a colony's, takes _rule for its guard ships, landed by the seat's
  /// order (D433), and a relief order hears the requests still open. False, and nothing changed, for a
  /// rule it cannot take or one whose research is not done.
  bool SetGuardOrders(CommonLogic::PlaceId _region, const CommonLogic::GuardOrders& _rule);
  /// _region will hear request _request when the colony's light gets there, or now if it has; never
  /// before the seat has, so that word of the relief follows the request itself.
  void HearForRelief(std::uint32_t _request, CommonLogic::PlaceId _region);
  /// _region has heard request _request: under its relief order it sends one guard for each raider the
  /// colony counts, if it can spare and pay for them all and they would land before the raid's siege
  /// could end, and tells the seat (D433). Otherwise the request stays the seat's.
  void Relieve(std::uint32_t _request, CommonLogic::PlaceId _region);
  /// The guard ships of _region's bases docked at _body that fly with no freighter.
  [[nodiscard]] std::vector<std::uint32_t> GuardsAt(CommonLogic::PlaceId _region, CommonLogic::BodyId _body) const;
  /// The escorts of _freighter, about to leave for _to loaded: as many of the guards docked with it as its
  /// region's rule has fly with it, on its profile, each paid from above the reserve (D433).
  void SendEscorts(std::uint32_t _freighter, CommonLogic::BodyId _to);
  /// Frees _freighter's escorts, as it has landed: the guards that flew with it.
  std::vector<std::uint32_t> ReleaseEscorts(std::uint32_t _freighter);
  /// Those of _guards still docked at _body, away from their base, fly home.
  void SendEscortsHome(std::span<const std::uint32_t> _guards, CommonLogic::BodyId _body);
  /// _temperament's preset takes _region (D111, SB.6): its accepted odds and standing answers. SB.7
  /// applies it again when a new governor lands.
  void ApplyTemperament(CommonLogic::PlaceId _region, CommonLogic::Temperament _temperament);

  /// The freighters docked in _region that carry nothing: each loads what lies above the keep under
  /// the region's rule, or, away from its base, flies home empty (SB.4).
  void ServeFreighters(CommonLogic::PlaceId _region);
  /// _ship, a freighter docked at its base and carrying nothing, loads a full cargo of what lies above its region's
  /// keep, its flight paid above the keep too, and leaves for the region its rule sends to, in one
  /// convoy for each good it carries (ADR-011, D148, D215). False, and nothing taken, when there is no
  /// rule, no full cargo, or no flight.
  bool LoadFreighter(std::uint32_t _ship);
  /// _ship sets off for _to with _loadTenths of materials and propellant, taken from the stores _from
  /// and bound for the stores _into, its flight's _chargeTenths paid from _from's propellant: one convoy
  /// for each good it carries, and the ship hauling until the last lands (ADR-011, SB.4).
  void StartHaul(std::uint32_t _ship, CommonLogic::BodyId _to, std::array<std::uint32_t, 2> _from, std::array<std::uint32_t, 2> _into,
                 std::array<std::int64_t, 2> _loadTenths, std::int64_t _chargeTenths);
  /// _ship, a freighter, has docked with nothing aboard: it loads where it is, or, away from its
  /// base, flies home empty (D217), where it waits for the next cargo.
  void FreighterDocked(std::uint32_t _ship);

  /// _ship has surveyed the body it is docked at: the survey is recorded, and its report leaves for
  /// each seat of its empire by light. A drone is spent, and a buoy begins its watch (D432).
  void Survey(std::uint32_t _ship);

  /// What _ship finds at its body now, and its telling.
  [[nodiscard]] CommonLogic::SurveyReport SurveyedBy(std::uint32_t _ship) const;
  void TellSurvey(std::uint32_t _ship, const CommonLogic::SurveyReport& _report);

  /// A buoy on watch looks again, and tells what has changed; or its watch ends (D432).
  void FireBuoyLooks(std::uint32_t _ship);
  void ScheduleLook(std::uint32_t _ship);

  /// THE HOOK FOR SA.4: the report of survey _survey has reached a seat, the first to hear of it. A
  /// find's opportunities start from here; SA.3 records only when it was heard.
  void SurveyHeard(std::size_t _survey);

  /// The trader's ship _ship has docked at its outpost: its goods change hands, if they can.
  void Trade(std::uint32_t _ship);

  /// Convoys held at _body by its standing to leave now, unless an order holds them.
  void ReleaseHeld(CommonLogic::BodyId _body);

  /// The escorts waiting for _convoy leave with it, or fail when it did not leave.
  void ConvoyLeaves(std::uint32_t _convoy, bool _left);

  /// _engaged met an enemy: each operation whose force is among them hears of it.
  void Engagements(std::span<const CommonLogic::ForceId> _engaged, std::span<const Clash> _clashes);

  /// Adds _amountTenths to _pool now, or takes it when negative, and predicts the pool again.
  void Deliver(std::uint32_t _pool, std::int64_t _amountTenths);

  /// The governor of _region, and of the region that keeps _pool.
  [[nodiscard]] Governor* GovernorFor(CommonLogic::PlaceId _region) noexcept;
  [[nodiscard]] Governor* GovernorOfPool(std::uint32_t _pool) noexcept;
  void Assess(CommonLogic::PlaceId _region);
  void AssessAll();

  /// Sets the rate of each pool _settlement has a share of to its base and every settlement's share
  /// that is flowing now: a share that makes nothing while output is stopped, and one that uses
  /// always. Rebases and predicts each pool whose rate changes.
  void UpdateRates(SettlementId _settlement);
  void UpdateRate(std::uint32_t _pool);

  /// Works out again the rates of every store of _pool's region: an empty store stops what the
  /// whole region makes (the owner's answer of 5 December 2026).
  void UpdateRegionOf(std::uint32_t _pool);

  /// The rate of _pool from its base and its settlements' shares as they flow now: a share that
  /// makes nothing while output is stopped, a quarter less while its settlement stands to, and every
  /// share halved in a region that rations, when _rationing.
  [[nodiscard]] std::int64_t RateOf(std::uint32_t _pool, bool _rationing) const;

  /// Recomputes the pool's alarm and reschedules its threshold events, cancelling those it had.
  /// Called inside an event, and when the pool is added; never between events.
  void Predict(std::uint32_t _pool);

  /// Schedules _pool's alarm and its emptying, from _amount and _rate as they stand now.
  void ScheduleAlarms(std::uint32_t _pool, std::int64_t _amount, std::int64_t _rate);

  CommonLogic::SimTime m_now;
  std::uint32_t m_loadedFormat = UNIVERSE_FORMAT;
  std::int32_t m_delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS;
  NeuronCore::Random m_random;
  EventQueue m_queue;
  std::vector<PoolState> m_pools;
  World m_world;
  std::vector<Governor> m_governors; // one for each region, in the order of their places
  std::vector<Convoy> m_convoys;
  std::vector<ConvoyRoute> m_routes;
  std::vector<CommonLogic::BodyId> m_traderPorts;
  std::vector<Operation> m_operations;        // every one taken in hand; an operation's index is its events' subject
  std::vector<BuyOffTally> m_buyOffTallies;   // one for each payee paid, in the order first paid
  std::vector<Outpost> m_outposts;            // an outpost's index is its events' subject
  std::vector<Shipyard> m_shipyards;          // one for each outpost, in the same order (SA.3)
  std::vector<Ship> m_ships;                  // a ship's index is its events' subject (SA.3)
  std::vector<SurveyRecord> m_surveys;        // in the order they were made (SA.3)
  OpportunityStream m_stream;                 // D120's opportunities, when the scenario runs them
  std::vector<Research> m_research;           // one for each empire that has ordered research, in the order first ordered
  std::vector<Colony> m_colonies;             // in the order they were founded (SB.3)
  std::vector<Charter> m_charters;            // one for each settler sent under the charter that has not founded, in the order first sent
  std::vector<Passage> m_passages;            // one for each new governor on its way, in the order sent (SB.7)
  std::vector<SupplyRule> m_supplyRules;      // the rules of regions that are not colonies, in the order first set (SB.4)
  std::vector<HeldGuardOrders> m_guardOrders; // what regions' guard ships do by themselves, in the order first ordered (D433)
  std::vector<Escort> m_escorts;              // the guards flying with a freighter, in the order they left (D433)
  std::vector<Haul> m_hauls;                  // the freighters' cargoes on their way, in the order they left (SB.4)
  std::vector<CommonLogic::GovernorRequest> m_requests; // the governors' requests, in the order drafted (SB.6)
  RaiderBases m_raiderBases;                            // the raiders' bases, when the scenario keeps them
  DiscoverySites m_discoverySites;                      // the sites of the missing radio, when the scenario keeps them
  std::uint64_t m_eventsFired = 0;
};

} // namespace GameLogic
