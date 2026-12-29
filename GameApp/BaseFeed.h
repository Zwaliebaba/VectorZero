#pragma once

#include "BaseModel.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "ResearchReport.h"
#include "SeatFeed.h"
#include "SeatText.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

/// _ship as it stands at _now, as far as the seat can tell. A report has a guard ship flying until the
/// next one, also after it has landed; one whose flight has ended is docked where it was bound. Not so at
/// a raid source, where it may have been lost or thrown back: there only word of a strike that stays,
/// heard and not failed, says it is docked (D419).
[[nodiscard]] CommonLogic::ShipReport ShipAsOf(const CommonLogic::ShipReport& _ship, const CommonLogic::PlaceView* _view,
                                               CommonLogic::SimTime _now);

/// The base view's model, read from what the seat was told (ADR-034): the last report of one outpost,
/// the seat's orders to it, and the rules both halves share. It works out nothing the rules do not:
/// a site's offers are CommonLogic::RefusalFor's answers on the report's state, and the stores are
/// the report's, carried to now by CommonLogic::Pool. What changed since the last report it read it
/// keeps as news.
class BaseFeed
{
public:
  /// What the view calls the place, which the report does not carry.
  struct Names
  {
    std::wstring place;     // "Cradle"
    std::wstring placeLine; // "Home base · moon of Hollin · home group"
    std::vector<NearPlace> nearPlaces;
    // When the run starts, counted from the Monday 00:00 of its first day: 07:00 for the Ruler's Desk
    // (MvpPlan 3.2), FIRST_WEEK_START_HOUR for the first week (ADR-035).
    CommonLogic::SimDuration startSinceMonday = CommonLogic::SimDuration::Hours(RUN_START_HOUR);
    // The client's own map of the run's system (ADR-014, ADR-035): the ships' places by name, and
    // their flights planned by the flight rules. Nothing when it has none; it must outlive the feed.
    const CommonLogic::StarSystem* system = nullptr;
    // The seat's view, for the surveys it has heard and its other bases (D233). Nothing when it has
    // none; it must outlive the feed.
    const CommonLogic::PlaceView* view = nullptr;
    // A governed colony's base, in a region of its own (SB.3): its governor builds there, and the
    // seat's build order is refused (D101).
    bool governed = false;
    // The home base's region: where a colony's surplus goes unless its plan says otherwise (SB.5), and
    // what its plan sends by default (SB.9).
    CommonLogic::PlaceId homeRegion{};
  };

  void SetNames(Names _names)
  {
    m_names = std::move(_names);
  }

  /// Reads _report, which reached the seat at _received. A report older than the one held changes
  /// nothing; a newer one replaces it, and every module that stands higher than before is news.
  void Read(const CommonLogic::OutpostReport& _report, CommonLogic::SimTime _received);

  /// Reads the seat's records of its orders to the outpost: a build refused when it landed is news,
  /// with why.
  void ReadOrders(std::span<const CommonLogic::OrderRecord> _orders);

  /// Reads the seat's latest research report (ADR-031, "research orders"), or nothing while none has
  /// reached it. Only the home outpost's feed shows it, as the Lab stands at home (D89). An item newly
  /// researched is news. Without a report, the Lab's queue is empty and what is researched is what
  /// the outpost's report says, whatever an earlier reading held.
  void ReadResearch(const CommonLogic::ResearchReading* _reading);

  [[nodiscard]] bool HasReport() const noexcept
  {
    return m_report.has_value();
  }
  [[nodiscard]] const CommonLogic::OutpostReport* Report() const noexcept
  {
    return m_report.has_value() ? &*m_report : nullptr;
  }

  /// What the base view draws at _now. Its rail holds the news this feed has kept, newest last; the
  /// nudge to build on a free site (D106) is the chamberlain's first hint now (SA.7, ChamberlainRail).
  [[nodiscard]] BaseSnapshot Snapshot(CommonLogic::SimTime _now) const;

  /// Every module that could go on _site at _now: its next level, allowed or not, and why. On a free
  /// site, every kind that takes a site; on a built one, its own; on WALLS, Defences.
  [[nodiscard]] std::vector<SiteOffer> Offers(std::uint32_t _site, CommonLogic::SimTime _now) const;

  /// Every kind of module at _now, and each level its table has: what stands, what is queued, what can
  /// be queued now, and what is locked and by what (Game/Station-Work.md, "The board"). A works'
  /// next level is its highest one's.
  [[nodiscard]] std::vector<BoardRow> Board(CommonLogic::SimTime _now) const;

  /// The ground below the home station at _now (C-61): each field, its last reading, the works on it
  /// and the foot, and what can be done there, allowed or not, by the shared rules and then the stores.
  /// Empty where the outpost has no ground.
  [[nodiscard]] GroundView Ground(CommonLogic::SimTime _now) const;

  /// The ships the Shipyard could build at _now (SA.3): survey ship, settler and guard ship, each with
  /// its cost and time and, when it may not be ordered, why, by the shared rules and then the stores.
  [[nodiscard]] std::vector<ShipOffer> ShipOffers(CommonLogic::SimTime _now) const;

  /// Every item of the tree at _now, branch by branch and each branch in its order (ADR-031): its cost
  /// and time, when it would be done after what is queued, and, when it may not be queued, why, by
  /// the shared rules and then the stores. Empty away from home.
  [[nodiscard]] std::vector<ResearchOffer> ResearchOffers(CommonLogic::SimTime _now) const;

  /// What the base can strike _target with at _now (D419): its docked guard ships and what the survey said;
  /// nothing for a place that is not a surveyed raid source, or with no guard ship docked.
  [[nodiscard]] InspectOffer OfferInspection(CommonLogic::BodyId _body, CommonLogic::SimTime _now) const;
  [[nodiscard]] std::optional<StrikeOffer> OfferStrike(CommonLogic::BodyId _target, CommonLogic::SimTime _now) const;

  /// Every send that fits _request at _now (SA.3, D166): each docked ship of the base, to each body
  /// of the system but its own, on each errand its kind does, and from home a new governor of each
  /// temperament to each colony (SB.7, D113). Each is planned on the client's map, and refused for
  /// what the seat can tell from its report and its view; the rest is the server's.
  [[nodiscard]] std::vector<SendOption> SendOptions(const SendRequest& _request, CommonLogic::SimTime _now) const;

  /// The base view's orders through the seat's: a build or a cancel, as an order to the outpost's
  /// region (ADR-034). The feed must outlive them.
  [[nodiscard]] BaseOrders Orders(const SeatOrders& _orders, CommonLogic::SimTime _now) const;

  /// What one level of a module gives, in words: from the rules for what SA.1 built, from
  /// Game/Outpost-Modules.md 3.1 for what later tasks of stage A give.
  [[nodiscard]] static std::vector<std::wstring> Gives(ModuleKind _kind, std::int32_t _level);

private:
  /// A governed colony's plan as the seat knows it; nothing at a base the seat runs itself (SB.9).
  [[nodiscard]] std::optional<ColonyPlan> PlanNow() const;
  /// Home's supply rule as the seat knows it, once it knows a colony to send to; nothing elsewhere (SB.4).
  [[nodiscard]] std::optional<SupplyRuleKnown> SupplyNow() const;
  /// What home's guard ships do by themselves (D433), where SupplyNow has a rule and its research is done.
  [[nodiscard]] std::optional<GuardOrdersKnown> GuardsNow() const;
  /// The name of the body of _region's first outpost the seat has heard of; nothing when it knows none.
  [[nodiscard]] std::wstring BodyNameOf(CommonLogic::PlaceId _region) const;
  /// What a refused build would have been, with why it was not, for RefusalText.
  [[nodiscard]] SiteOffer RefusedOffer(const CommonLogic::OrderRecord& _record) const;
  /// Whether a build of _kind is sent and not seen in a report: a works' for _site, any other's anywhere (D392).
  [[nodiscard]] bool SentAlready(ModuleKind _kind, std::optional<std::int32_t> _site) const;
  /// The orders the seat has sent for the base's queues and not seen in a report, and the builds refused, into _snapshot
  /// (D464).
  void ReadSentOrders(BaseSnapshot& _snapshot) const;
  [[nodiscard]] SiteOffer OfferFor(std::uint32_t _site, ModuleKind _kind, CommonLogic::SimTime _now) const;
  [[nodiscard]] GoodReading StoreAt(CommonLogic::Resource _resource, CommonLogic::SimTime _now) const;
  /// The empire's research as this feed shows it: the latest report's, with what the outpost's report
  /// says is researched; nothing away from home.
  [[nodiscard]] std::optional<CommonLogic::ResearchReport> ShownResearch() const;

  Names m_names;
  std::optional<CommonLogic::OutpostReport> m_report;
  CommonLogic::SimTime m_received;
  std::vector<RailItem> m_news;               // oldest first
  std::vector<std::uint64_t> m_refusalsHeard; // orders whose refusal is already news
  std::optional<CommonLogic::ResearchReport> m_research;
};

} // namespace GameApp
