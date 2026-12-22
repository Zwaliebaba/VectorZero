#pragma once

#include "Catalogue.h"
#include "EventQueue.h"
#include "Ids.h"
#include "Order.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

class Universe;

/// What a sack's loot is worth, in tenths of a material: its materials, and its propellant at the
/// trader's TRADER_MATERIALS_PER_PROPELLANT (D63).
[[nodiscard]] std::int64_t LootValueTenths(std::int64_t _materialsTenths, std::int64_t _propellantTenths) noexcept;

/// The price of buying off raiders who could sack _lootTenths, worth as LootValueTenths counts it,
/// and whose base has already been paid _paid times, by any region, in tenths of a material: the
/// larger of BUY_OFF_FIRST_PRICE_MATERIALS and BUY_OFF_LOOT_SHARE_PERCENT of the loot in whole
/// materials, raised by BUY_OFF_PRICE_RISE_PERCENT for each payment before it (D61, D63, D75).
[[nodiscard]] std::int64_t BuyOffPriceTenths(std::int64_t _lootTenths, std::int32_t _paid) noexcept;

/// A region's governor and its local commanders (MvpPlan 3.11, section 13, S4.4). It raises the
/// situations its own region's view shows, and nothing the view does not: a contact as its sensors
/// last reported it, a settlement as the settlement last reported, a convoy bound for it, a store it
/// keeps. It waits until each situation's act-by for an order, and then applies the region's
/// standing answer, or its default. What it decides takes effect where it acts after the light
/// delay from the governor.
///
/// It works through the Universe that holds it, inside the Universe's events (ADR-005).
class Governor
{
public:
  /// What a plain order set building (section 12): a point of strength at a yard, or a sensor. It is
  /// finished by event kind 22, whose value is its index, and the seat that ordered it is told then.
  struct Build
  {
    std::uint64_t order = 0;
    CommonLogic::SeatId seat;
    CommonLogic::OrderKind kind = CommonLogic::OrderKind::BuildStrength;
    CommonLogic::BodyId site;
    bool finished = false;
  };

  Governor() = default;
  explicit Governor(CommonLogic::PlaceId _region) noexcept
    : m_region(_region)
  {
  }

  [[nodiscard]] CommonLogic::PlaceId Region() const noexcept
  {
    return m_region;
  }

  /// Every situation it has raised, in the order of their ids, ended ones included.
  [[nodiscard]] std::span<const CommonLogic::Situation> Situations() const noexcept
  {
    return m_situations;
  }

  /// The open situation about _about, the first if there are several; nothing if there is none.
  [[nodiscard]] const CommonLogic::Situation* FindOpen(const CommonLogic::SituationSubject& _about) const noexcept;

  [[nodiscard]] bool IsRationing() const noexcept
  {
    return m_rationing;
  }

  /// Something landed in _pool. Rationing bridges to the next delivery (the owner's answer of
  /// 5 December 2026): one that lands in the store it was answered for ends it, unless another of
  /// the region's stores is still rationed.
  void Delivered(Universe& _universe, std::uint32_t _pool);
  [[nodiscard]] std::int32_t BuyOffs() const noexcept
  {
    return m_buyOffs;
  }

  /// What the region has paid raiders in all, in kind, valued in tenths of a material (D76).
  [[nodiscard]] std::int64_t BuyOffTenths() const noexcept
  {
    return m_buyOffTenths;
  }

  /// What buying off the raiders of _situation would cost now: a settlement under assault whose
  /// contacts, as the view reports them, are all raiders, in a region with something to pay them in
  /// kind. None for any other.
  [[nodiscard]] std::optional<std::int64_t> BuyOffQuoteTenths(const Universe& _universe, const CommonLogic::Situation& _situation) const;

  /// Raises what the view now shows, ends what it no longer does, and keeps act-by up to date.
  void Assess(Universe& _universe);

  /// Act-by of _situation has come: doctrine applies, unless an order has.
  void ActBy(Universe& _universe, std::uint32_t _situation);

  /// What was decided for _situation reaches where it acts, and is done, unless it has since been
  /// replaced or the situation has ended.
  void Apply(Universe& _universe, std::uint32_t _situation, CommonLogic::Response _response);

  /// An order for the governor has landed: a change of doctrine, or an answer to a situation, which
  /// lapses if its premise has gone (D41).
  void Carry(Universe& _universe, const CommonLogic::Order& _order);

  /// A build is finished: the point joins the yard's force, or the sensor sweeps, and the seat that
  /// ordered it is sent the forces at the site and the region's stores as they are now.
  void BuildDone(Universe& _universe, std::uint32_t _build);

  /// Every build ordered here, finished or not, in the order they were started.
  [[nodiscard]] std::span<const Build> Builds() const noexcept
  {
    return m_builds;
  }

  /// Whether the region's spare freighter is away: on an emergency run, or sent by an order.
  [[nodiscard]] bool SpareAway(const Universe& _universe) const;

  /// The trader calls: what was bought here is delivered.
  void TraderCalls(Universe& _universe);

  /// The daily summary, to every seat the region is far from (S4.10).
  void Summarize(Universe& _universe);

  /// A colony's governor queues at its outpost what its plan allows, while its stores above the
  /// plan's keep pay for it (D147, SB.5): the project's next level first, up to the project's level;
  /// then, with leave to found granted, a settler docked at the colony is sent to the second body, or
  /// one is built, the Shipyard first where it stands too low (D245); otherwise, on grow, the cheapest
  /// useful level of the economy, and on arm, Defences and then guard ships. Each build is one the
  /// rules allow (CommonLogic::RefusalFor), as the seat's would be. Nothing for a region that is not a
  /// colony's.
  void BuildByPlan(Universe& _universe);

  /// A colony's governor asks the seat on sighting a raid inbound to its settlement (D114, SB.6): for
  /// reinforcements, as readily as its temperament asks against what it foresees (AsksForReinforcements),
  /// and for Defences as its project when it foresees a siege or no defender. Once for each raid and
  /// kind. Nothing for a region that is not a colony's.
  void AskOnSighting(Universe& _universe);

  /// The seat's time to answer _request, for Defences against a raid, is over (D431): unanswered, the
  /// governor makes it its project at once, closes the request, and tells the seat by light. Nothing
  /// where an answer or another project has landed, or the raid could be there.
  void TakeUnanswered(Universe& _universe, std::uint32_t _request);

  /// A colony's governor has finished _kind at _level: when that is its plan's project, it asks the
  /// seat for a new one, drafting the project's next level (D114, SB.6).
  void AskForANewProject(Universe& _universe, CommonLogic::ModuleKind _kind, std::int32_t _level);

  /// A colony's governor, at its look, asks the seat for a convoy when a store is below its reserve,
  /// once until every store is back at its reserve (D114, D244, SB.6): the stage-B model's rule.
  void AskForGoods(Universe& _universe);

  /// A colony's governor has finished _kind at _level: when that is Command reaching
  /// FOUND_ASK_COMMAND_LEVEL, and its group has a body no one has settled, it asks the seat for leave
  /// to found there, once (D160, D245). Refused, it does not ask again, as its reason does not come
  /// round again (D244). Nothing for a region that is not a colony's.
  void AskToFound(Universe& _universe, CommonLogic::ModuleKind _kind, std::int32_t _level);

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// What a loaded governor must satisfy: its situations are in the order of their ids, and its
  /// builds are of things that can be built.
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now) const;

private:
  struct Purchase
  {
    std::uint32_t pool = 0;
    std::int64_t amountTenths = 0;
  };

  /// Where an emergency run for _pool would come from, and how long it would fly.
  struct Source
  {
    std::size_t governor = 0;
    std::uint32_t pool = 0;
    CommonLogic::SimDuration flight;
  };

  void Open(Universe& _universe, const CommonLogic::SituationSubject& _about, std::optional<CommonLogic::ForceId> _contact);
  void End(Universe& _universe, CommonLogic::Situation& _situation);

  /// Applies _response to _situation, or the default where its condition does not hold.
  void Decide(Universe& _universe, CommonLogic::Situation& _situation, CommonLogic::Response _response, bool _byOrder);

  /// Whether _response's own condition holds for _situation now (section 13).
  [[nodiscard]] bool Allows(const Universe& _universe, const CommonLogic::Situation& _situation, CommonLogic::Response _response) const;

  /// The governor's default for _situation now, where its region has no standing answer or an
  /// answer's condition does not hold: the catalogue's, except that an unknown contact the guard
  /// would refuse without its dug-in point is shadowed, as a ruler at the desk would (the owner's
  /// decision of 5 December 2026).
  [[nodiscard]] CommonLogic::Response DefaultFor(const Universe& _universe, const CommonLogic::Situation& _situation) const;

  [[nodiscard]] std::optional<CommonLogic::SimTime> ActByOf(const Universe& _universe, const CommonLogic::Situation& _situation) const;

  /// Works _situation's act-by out again and schedules it where it moved. True when it moved, and
  /// the seat is then to be told (the owner's decision of 5 December 2026).
  [[nodiscard]] bool UpdateActBy(Universe& _universe, CommonLogic::Situation& _situation);

  /// How long the governor's word, given at _at, takes to reach where _situation is answered.
  [[nodiscard]] CommonLogic::SimDuration WordDelay(const Universe& _universe, const CommonLogic::Situation& _situation,
                                                   CommonLogic::SimTime _at) const;

  /// Whether _settlement is, of the region's settlements now threatened, the one that would fall
  /// first: the reserve goes there at once (the owner's answer of 5 December 2026).
  [[nodiscard]] bool FallsFirst(const Universe& _universe, CommonLogic::BodyId _settlement) const;

  /// Takes back what can be taken back of _response: standing to, covering and rationing.
  void Undo(Universe& _universe, const CommonLogic::Situation& _situation, CommonLogic::Response _response);

  /// Reports _situation to the seats, with the buy-off price of the moment while it is open.
  void Report(Universe& _universe, CommonLogic::Situation& _situation);

  /// What the region's stores hold above their reserves, valued as LootValueTenths counts loot.
  [[nodiscard]] std::int64_t PayableTenths(const Universe& _universe) const;

  /// Whether raiders can be bought off here: there is loot to take, or the stores above their
  /// reserves cover the least price (D76).
  [[nodiscard]] bool CanBuyOff(const Universe& _universe) const;

  /// The price of buying off _raiders now, from what a sack of the region would take (D63, D75),
  /// and never more than the stores hold above their reserves (D76).
  [[nodiscard]] std::int64_t PriceToBuyOff(const Universe& _universe, const std::vector<CommonLogic::ForceId>& _raiders) const;

  /// Pays _priceTenths in kind from the region's stores, materials first and then propellant at
  /// TRADER_MATERIALS_PER_PROPELLANT, none below its reserve, and returns what was paid, valued so.
  std::int64_t PayInKind(Universe& _universe, std::int64_t _priceTenths) const;

  /// Whether _empire's Lab stands in this region: its home outpost is here (D89, ADR-031).
  [[nodiscard]] bool HoldsTheLab(const Universe& _universe, CommonLogic::EmpireId _empire) const;

  /// The plain orders of section 12. Each returns false when it cannot be carried out, and the
  /// order then lapses.
  [[nodiscard]] bool HoldConvoy(Universe& _universe, const CommonLogic::Order& _order);
  [[nodiscard]] bool SendFreighter(Universe& _universe, const CommonLogic::Order& _order);
  [[nodiscard]] bool StartBuild(Universe& _universe, const CommonLogic::Order& _order);
  [[nodiscard]] bool PointArray(Universe& _universe, const CommonLogic::Order& _order, std::optional<CommonLogic::BuildRefusal>& _refusal);

  [[nodiscard]] std::optional<Source> SourceFor(const Universe& _universe, std::uint32_t _pool) const;
  [[nodiscard]] std::optional<std::uint32_t> MaterialsPool(const Universe& _universe) const;

  /// The body a colony's governor founds on (D160, D245): the first, by id, of the other bodies of its
  /// colony's group that no one has settled. Nothing for a region that is not a colony's, or a group
  /// with no such body, as stage A's Valen has none (SB.2).
  [[nodiscard]] std::optional<CommonLogic::BodyId> SecondBody(const Universe& _universe) const;

  /// Whether the seat has granted this region's governor leave to found, and the grant has reached it.
  [[nodiscard]] bool MayFound(const Universe& _universe) const;

  /// Whether a colony's outpost has a settler to found with (D245): one built and not yet gone, or one
  /// in its Shipyard's queue.
  [[nodiscard]] bool HasSettler(const Universe& _universe) const;

  CommonLogic::PlaceId m_region;
  std::vector<CommonLogic::Situation> m_situations; // every one raised; a situation's id is its index
  std::int32_t m_buyOffs = 0;
  std::int64_t m_buyOffTenths = 0; // what those buy-offs cost
  bool m_rationing = false;
  CommonLogic::SimTime m_lastSummary;
  std::optional<EventHandle> m_reassess; // the next Reassess it scheduled, canceled when another replaces it
  std::vector<Purchase> m_purchases;     // bought, and due at the trader's next call
  std::vector<Build> m_builds;           // every build ordered here; a build's index is its event's value
};

} // namespace GameLogic
