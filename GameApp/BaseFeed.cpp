#include "pch.h"

#include "BaseFeed.h"

#include "Discovery.h"
#include "Module.h"
#include "OutpostState.h"
#include "Flight.h"
#include "Pool.h"
#include "ResearchTree.h"
#include "ShipKind.h"
#include "StrikeReport.h"
#include "Temperament.h"
#include "Tuning.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimTime;

[[nodiscard]] std::uint32_t SiteOfKind(const CommonLogic::OutpostState& _state, ModuleKind _kind)
{
  if (_kind == ModuleKind::Defenses)
  {
    return WALLS;
  }
  const std::optional<std::int32_t> site = _state.SiteOf(_kind);
  return site.has_value() ? static_cast<std::uint32_t>(*site) : WALLS;
}

/// A module as built, on its site: WALLS for Defences.
struct ModuleAtSite
{
  ModuleKind kind = ModuleKind::Command;
  std::uint32_t site = WALLS;
  std::int32_t level = 0;
};

/// Every module of _state as built, in the order of ModuleKind, each works beyond the first of its kind
/// after the first, in the order of their sites (D392).
[[nodiscard]] std::vector<ModuleAtSite> Modules(const CommonLogic::OutpostState& _state)
{
  std::vector<ModuleAtSite> modules;
  for (const ModuleKind kind : ALL_MODULE_KINDS)
  {
    modules.push_back({kind, SiteOfKind(_state, kind), _state.levels[static_cast<std::size_t>(kind)]});
    for (const CommonLogic::ExtraWorks& works : _state.Extras())
    {
      if (works.kind == kind)
      {
        modules.push_back({kind, static_cast<std::uint32_t>(works.site), works.level});
      }
    }
  }
  return modules;
}

/// The site of the module a queued build builds: a works beyond the first names its own (D392).
[[nodiscard]] std::uint32_t SiteOfBuild(const CommonLogic::OutpostState& _state, const CommonLogic::QueuedBuildReport& _build)
{
  return _build.site != CommonLogic::NO_SITE ? static_cast<std::uint32_t>(_build.site) : SiteOfKind(_state, _build.kind);
}

/// The site a build order is about: the one it carries, or its module's.
[[nodiscard]] std::uint32_t SiteOfOrder(const CommonLogic::OutpostState& _state, const CommonLogic::Order& _order)
{
  return _order.outpostSite != CommonLogic::NO_SITE ? static_cast<std::uint32_t>(_order.outpostSite) : SiteOfKind(_state, _order.module);
}

/// How long a refusal stands on its site's mark: past it, the news alone tells of it.
constexpr CommonLogic::SimDuration REFUSAL_STANDS = CommonLogic::SimDuration::Days(1);

/// The site an order for _kind carries when the player taps _site (CommonLogic::OrderSiteFor).
[[nodiscard]] std::optional<std::int32_t> OrderSite(const CommonLogic::OutpostState& _state, ModuleKind _kind, std::uint32_t _site)
{
  return CommonLogic::OrderSiteFor(_state, _kind,
                                   _site != WALLS ? std::optional<std::int32_t>{static_cast<std::int32_t>(_site)} : std::nullopt);
}

/// The lowest Command level that lets _kind stand at _level beside it.
[[nodiscard]] std::int32_t CommandFor(ModuleKind _kind, std::int32_t _level)
{
  for (std::int32_t command = 1; command <= CommonLogic::HighestLevel(ModuleKind::Command); ++command)
  {
    if ((_level > 1 || command >= CommonLogic::CommandLevelFor(_kind)) && _level <= CommonLogic::HighestLevelBesideCommand(command))
    {
      return command;
    }
  }
  return CommonLogic::HighestLevel(ModuleKind::Command);
}

/// When an order drafted now lands and when its result is heard, in words; nothing when it was not drafted.
[[nodiscard]] std::wstring LandsText(const std::optional<CommonLogic::OrderMoments>& _moments, SimTime _now,
                                     CommonLogic::SimDuration _startSinceMonday)
{
  return _moments.has_value()
           ? std::format(L"Arrives there {}. You hear the result from {}.", ClockText(_moments->lands, _now, _startSinceMonday),
                         ClockText(_moments->resultKnown, _now, _startSinceMonday))
           : std::wstring{};
}

/// An order for _region's supply rule: keep _keepDays of its own output and send the rest to _sendTo
/// (SB.4). The plan's other half keeps its defaults, which the server checks as valid and then ignores.
[[nodiscard]] CommonLogic::OrderRequest SupplyRuleOrder(CommonLogic::PlaceId _region, std::int32_t _keepDays, CommonLogic::PlaceId _sendTo)
{
  CommonLogic::OrderRequest request;
  request.kind = CommonLogic::OrderKind::SetSupplyRule;
  request.recipient = _region;
  request.plan.keepDays = _keepDays;
  request.plan.sendTo = _sendTo;
  return request;
}

/// An order for what _region's guard ships do by themselves (D433).
[[nodiscard]] CommonLogic::OrderRequest GuardOrdersOrder(CommonLogic::PlaceId _region, const CommonLogic::GuardOrders& _guards)
{
  CommonLogic::OrderRequest request;
  request.kind = CommonLogic::OrderKind::SetGuardOrders;
  request.recipient = _region;
  request.guards = _guards;
  return request;
}

} // namespace

std::vector<std::wstring> BaseFeed::Gives(ModuleKind _kind, std::int32_t _level)
{
  switch (_kind)
  {
  case ModuleKind::Command:
  {
    const std::int32_t crews = CommonLogic::CommandCrews(_level);
    std::vector<std::wstring> gives = {
      std::format(L"{} build sites, staff for {}", CommonLogic::CommandSites(_level), CommonLogic::CommandStaff(_level)),
      std::format(L"{} queue slots, {} {} building at once", CommonLogic::CommandQueueSlots(_level), crews,
                  crews == 1 ? L"crew" : L"crews"),
      std::format(L"Other modules up to level {}", CommonLogic::HighestLevelBesideCommand(_level))};
    if (_level == CommonLogic::CommandLevelFor(ModuleKind::Dock))
    {
      gives.emplace_back(L"Allows the Dock");
    }
    return gives;
  }
  case ModuleKind::Mine:
    return {std::format(L"{} materials a day", UnitsText(CommonLogic::MineMaterialsPerDayTenths(_level)))};
  case ModuleKind::IceWorks:
    return {std::format(L"{} propellant a day", UnitsText(CommonLogic::IceWorksPropellantPerDayTenths(_level)))};
  case ModuleKind::Depot:
  {
    const CommonLogic::StoreLimits materials = CommonLogic::DepotStore(CommonLogic::Resource::Materials, _level);
    const CommonLogic::StoreLimits propellant = CommonLogic::DepotStore(CommonLogic::Resource::Propellant, _level);
    return {
      std::format(L"Stores {} more materials, {} kept in reserve", UnitsText(materials.limitTenths), UnitsText(materials.reserveTenths)),
      std::format(L"Stores {} more propellant, {} kept in reserve", UnitsText(propellant.limitTenths),
                  UnitsText(propellant.reserveTenths))};
  }
  case ModuleKind::Habitat:
    return {std::format(L"Houses {} staff beyond Command's", CommonLogic::HabitatStaff(_level))};
  // What these give comes with the later tasks of stage A (ADR-029); until then the sheet says what
  // Game/Outpost-Modules.md 3.1 proposes, in words, and states no figure a rule does not compute.
  case ModuleKind::Lab:
    return {_level == 1 ? L"Opens research, tier 1" : _level == 2 ? L"Opens research, tier 2" : L"Opens research, tiers 3 and 4"};
  case ModuleKind::Shipyard:
    return {_level == 1   ? L"Builds the survey ship"
            : _level == 2 ? L"Builds the settler and the guard ship, once each is researched"
                          : L"Builds the freighter, once researched"};
  case ModuleKind::Array:
    return {L"Sees further, and sees more of what it sees"};
  case ModuleKind::Defenses:
    return {L"A shield round the base, which fights on its own"};
  case ModuleKind::Dock:
    return {L"Berths for more ships"};
  }
  return {};
}

void BaseFeed::Read(const CommonLogic::OutpostReport& _report, SimTime _received)
{
  if (m_report.has_value() && _report.asOf < m_report->asOf)
  {
    return;
  }
  if (m_report.has_value() && m_report->outpost == _report.outpost)
  {
    // Each module, a works beyond the first of its kind on its own site among them (D392), says when
    // a level of it is finished.
    const std::vector<ModuleAtSite> earlier = Modules(m_report->state);
    for (const ModuleAtSite& module : Modules(_report.state))
    {
      const auto found = std::ranges::find_if(earlier, [&](const ModuleAtSite& _earlier)
                                              { return _earlier.kind == module.kind && _earlier.site == module.site; });
      if (module.level > (found != earlier.end() ? found->level : 0))
      {
        RailItem news;
        news.section = RailSection::News;
        news.title = ModuleLevelName(module.kind, module.level) + L" finished";
        const std::vector<std::wstring> gives = Gives(module.kind, module.level);
        news.detail = gives.empty() ? std::wstring{} : gives.front() + L".";
        news.at = _report.asOf;
        news.jump = {RailJump::Kind::Site, module.site};
        m_news.push_back(std::move(news));
      }
    }
  }
  m_report = _report;
  m_received = _received;
}

void BaseFeed::ReadOrders(std::span<const CommonLogic::OrderRecord> _orders)
{
  if (!m_report.has_value())
  {
    return;
  }
  for (const CommonLogic::OrderRecord& record : _orders)
  {
    const CommonLogic::Order& order = record.order;
    if (!record.resultKnown.has_value() || std::ranges::find(m_refusalsHeard, order.id) != m_refusalsHeard.end())
    {
      continue;
    }
    // A ship the Shipyard was ordered and refused, with why (SA.3).
    if (order.kind == CommonLogic::OrderKind::BuildShip && order.outpost == m_report->outpost && record.shipRefusal.has_value())
    {
      m_refusalsHeard.push_back(order.id);
      ShipOffer refused;
      refused.kind = order.shipKind;
      refused.cost = CommonLogic::ShipCost(order.shipKind);
      refused.refusal = record.shipRefusal;
      RailItem news;
      news.section = RailSection::News;
      news.title = std::format(L"{} was not ordered", ShipLabel(order.shipKind));
      news.detail = ShipRefusalText(refused, Snapshot(*record.resultKnown));
      news.at = record.resultKnown;
      news.orderId = order.id;
      m_news.push_back(std::move(news));
      continue;
    }
    // An item the Lab was asked for and refused, with why (ADR-031).
    if (order.kind == CommonLogic::OrderKind::StartResearch && m_report->state.atHome && order.recipient == m_report->region &&
        record.researchRefusal.has_value())
    {
      m_refusalsHeard.push_back(order.id);
      ResearchOffer refused;
      refused.item = order.research;
      refused.cost = CommonLogic::ResearchCost(order.research);
      refused.refusal = record.researchRefusal;
      RailItem news;
      news.section = RailSection::News;
      news.title = std::format(L"{} was not researched", ResearchLabel(order.research));
      news.detail = ResearchRefusalText(refused, Snapshot(*record.resultKnown));
      news.at = record.resultKnown;
      news.orderId = order.id;
      m_news.push_back(std::move(news));
      continue;
    }
    // A plan the governor could not take: the plan in force stands (SB.5, SB.9).
    if (order.kind == CommonLogic::OrderKind::SetPlan && order.recipient == m_report->region && record.lapsed)
    {
      m_refusalsHeard.push_back(order.id);
      RailItem news;
      news.section = RailSection::News;
      news.title = L"Your plan was not taken";
      news.detail = L"It reached the governor, who could not take it. The plan in force stands.";
      news.at = record.resultKnown;
      news.orderId = order.id;
      m_news.push_back(std::move(news));
      continue;
    }
    // A supply rule that could not be taken, at home: the rule in force stands (SB.4).
    if (order.kind == CommonLogic::OrderKind::SetSupplyRule && order.recipient == m_report->region && m_report->state.atHome &&
        record.lapsed)
    {
      m_refusalsHeard.push_back(order.id);
      RailItem news;
      news.section = RailSection::News;
      news.title = L"Your supply rule was not taken";
      news.detail = L"It could not be taken where it landed. The rule in force stands.";
      news.at = record.resultKnown;
      news.orderId = order.id;
      m_news.push_back(std::move(news));
      continue;
    }
    // Guard orders that could not be taken, the same (D433).
    if (order.kind == CommonLogic::OrderKind::SetGuardOrders && order.recipient == m_report->region && m_report->state.atHome &&
        record.lapsed)
    {
      m_refusalsHeard.push_back(order.id);
      RailItem news;
      news.section = RailSection::News;
      news.title = L"Your guard orders were not taken";
      news.detail = L"They could not be taken where they landed. Those in force stand.";
      news.at = record.resultKnown;
      news.orderId = order.id;
      m_news.push_back(std::move(news));
      continue;
    }
    if (order.kind != CommonLogic::OrderKind::Build || order.outpost != m_report->outpost || !record.refusal.has_value())
    {
      continue;
    }
    m_refusalsHeard.push_back(order.id);
    const SiteOffer refused = RefusedOffer(record);
    RailItem news;
    news.section = RailSection::News;
    news.title = std::format(L"{} was not built", ModuleLabel(order.module));
    news.detail = RefusalText(refused, Snapshot(*record.resultKnown));
    news.at = record.resultKnown;
    news.orderId = order.id;
    m_news.push_back(std::move(news));
  }
}

void BaseFeed::ReadResearch(const CommonLogic::ResearchReading* _reading)
{
  if (_reading == nullptr)
  {
    // The seat has heard nothing of the Lab: whatever this feed held was of another run, and an item
    // it showed under way would count down past zero for ever (a run begun on the developer page).
    m_research.reset();
    return;
  }
  if (m_research.has_value() && _reading->report.asOf < m_research->asOf)
  {
    return;
  }
  const CommonLogic::ResearchReport& report = _reading->report;
  if (m_research.has_value() && m_report.has_value() && m_report->state.atHome && report.outpost == m_report->outpost)
  {
    // Each item researched since the last report is news, and lands on the Lab.
    const std::optional<std::int32_t> lab = m_report->state.SiteOf(ModuleKind::Lab);
    for (std::size_t index = 0; index < report.researched.size(); ++index)
    {
      if (report.researched[index] && !m_research->researched[index])
      {
        const auto item = static_cast<CommonLogic::ResearchItem>(index);
        RailItem news;
        news.section = RailSection::News;
        news.title = ResearchLabel(item) + L" researched";
        news.at = report.asOf;
        if (lab.has_value())
        {
          news.jump = {RailJump::Kind::Site, static_cast<std::uint32_t>(*lab)};
        }
        m_news.push_back(std::move(news));
      }
    }
  }
  m_research = report;
}

std::optional<CommonLogic::ResearchReport> BaseFeed::ShownResearch() const
{
  if (!m_report.has_value() || !m_report->state.atHome)
  {
    return std::nullopt;
  }
  CommonLogic::ResearchReport research;
  if (m_research.has_value() && m_research->outpost == m_report->outpost)
  {
    research = *m_research;
  }
  research.outpost = m_report->outpost;
  // The two reports are sent together when an item is researched; whichever is newer says so.
  for (std::size_t index = 0; index < research.researched.size(); ++index)
  {
    research.researched[index] = research.researched[index] || m_report->state.researched[index];
  }
  std::erase_if(research.queue, [&](const CommonLogic::QueuedResearchReport& _queued)
                { return research.researched[static_cast<std::size_t>(_queued.item)]; });
  return research;
}

std::vector<ResearchOffer> BaseFeed::ResearchOffers(SimTime _now) const
{
  std::vector<ResearchOffer> offers;
  const std::optional<CommonLogic::ResearchReport> research = ShownResearch();
  if (!research.has_value() || !m_report.has_value())
  {
    return offers;
  }
  const std::vector<CommonLogic::ResearchItem> queued = research->QueuedItems();
  const CommonLogic::ResearchState state{research->researched, queued};
  const std::int32_t lab = m_report->state.Level(ModuleKind::Lab);
  // The Lab researches one item at a time: a new one is done after those already queued.
  SimTime free = _now;
  for (const CommonLogic::QueuedResearchReport& item : research->queue)
  {
    free = std::max(free, item.finishes);
  }
  const GoodReading materials = StoreAt(CommonLogic::Resource::Materials, _now);
  const GoodReading propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
  for (const CommonLogic::ResearchBranch branch : {CommonLogic::ResearchBranch::Reach, CommonLogic::ResearchBranch::Sight,
                                                   CommonLogic::ResearchBranch::Drive, CommonLogic::ResearchBranch::Guard})
  {
    for (std::uint8_t index = 0; index < CommonLogic::RESEARCH_ITEM_COUNT; ++index)
    {
      const auto item = static_cast<CommonLogic::ResearchItem>(index);
      // Only an item whose rule exists (D266): the seven others are not offered.
      if (CommonLogic::BranchOf(item) != branch || !LabListsItem(item))
      {
        continue;
      }
      ResearchOffer offer;
      offer.item = item;
      offer.branch = branch;
      offer.tier = CommonLogic::TierOf(item);
      offer.cost = CommonLogic::ResearchCost(item);
      offer.duration = CommonLogic::ResearchDuration(item);
      offer.finishes = free + offer.duration;
      // The shared rules first (ADR-031), then the stores, as the server asks them.
      offer.refusal = CommonLogic::ResearchRefusalFor(state, item, lab);
      if (!offer.refusal.has_value() && (materials.amountTenths - materials.reserveTenths < offer.cost.materialsTenths ||
                                         propellant.amountTenths - propellant.reserveTenths < offer.cost.propellantTenths))
      {
        offer.refusal = CommonLogic::ResearchRefusal::GoodsShort;
      }
      offers.push_back(offer);
    }
  }
  return offers;
}

GoodReading BaseFeed::StoreAt(CommonLogic::Resource _resource, SimTime _now) const
{
  GoodReading good;
  if (!m_report.has_value())
  {
    return good;
  }
  const CommonLogic::OutpostReport& report = *m_report;
  const CommonLogic::StoreReport* store = report.Store(_resource);
  if (store == nullptr)
  {
    return good;
  }
  // The store as reported, carried to now by the pool's own rule: at its rate, never past its limit.
  const CommonLogic::Pool pool(store->amountTenths, store->ratePerDayTenths, report.asOf, store->limitTenths);
  good.amountTenths = pool.AmountTenthsAt(std::max(_now, report.asOf));
  good.limitTenths = store->limitTenths;
  good.reserveTenths = store->reserveTenths;
  good.ratePerDayTenths = store->ratePerDayTenths;
  return good;
}

std::optional<ColonyPlan> BaseFeed::PlanNow() const
{
  if (!m_names.governed || !m_report.has_value())
  {
    return std::nullopt;
  }
  ColonyPlan plan;
  // Until a plan the seat sent is taken, the founding's: the model's default, sending home (D240).
  plan.inForce.sendTo = m_names.homeRegion;
  if (m_names.view != nullptr)
  {
    const CommonLogic::PlaceView::PlanKnown known = m_names.view->PlanOf(m_report->region);
    plan.confirmed = known.confirmed.has_value();
    plan.inForce = known.confirmed.value_or(plan.inForce);
    plan.sent = known.sent;
  }
  plan.sendTo = L"home";
  if (plan.inForce.sendTo != m_names.homeRegion)
  {
    // Another region of the empire: named for the body of its outpost, as the seat last heard of it.
    if (const std::wstring name = BodyNameOf(plan.inForce.sendTo); !name.empty())
    {
      plan.sendTo = L"to " + name;
    }
  }
  return plan;
}

std::wstring BaseFeed::BodyNameOf(CommonLogic::PlaceId _region) const
{
  if (m_names.view == nullptr || m_names.system == nullptr)
  {
    return {};
  }
  for (const CommonLogic::OutpostReading& base : m_names.view->Outposts())
  {
    if (base.report.region == _region && base.report.body.index < m_names.system->BodyCount())
    {
      return Widen(m_names.system->BodyAt(base.report.body).name);
    }
  }
  return {};
}

std::optional<SupplyRuleKnown> BaseFeed::SupplyNow() const
{
  // Home's, once the seat knows a colony to send to: a region of the empire other than this one, whose
  // outposts are all governed (SB.3).
  if (m_names.governed || !m_report.has_value() || !m_report->state.atHome || m_names.view == nullptr)
  {
    return std::nullopt;
  }
  SupplyRuleKnown supply;
  for (const CommonLogic::OutpostReading& base : m_names.view->Outposts())
  {
    const CommonLogic::PlaceId region = base.report.region;
    if (region != m_report->region && std::ranges::find(supply.targets, region, &SupplyTarget::region) == supply.targets.end())
    {
      const std::wstring name = BodyNameOf(region);
      supply.targets.push_back({region, name.empty() ? std::wstring(L"a colony") : name});
    }
  }
  if (supply.targets.empty())
  {
    return std::nullopt;
  }
  // A rule taken with the days that lift it is none in force (D260); one sent so is on its way to lift it.
  const CommonLogic::PlaceView::PlanKnown known = m_names.view->SupplyRuleOf(m_report->region);
  if (known.confirmed.has_value() && known.confirmed->keepDays != CommonLogic::SUPPLY_RULE_LIFTED_DAYS)
  {
    supply.inForce = known.confirmed;
  }
  supply.sent = known.sent;
  return supply;
}

std::optional<GuardOrdersKnown> BaseFeed::GuardsNow() const
{
  if (!m_report.has_value() || m_names.view == nullptr || !SupplyNow().has_value())
  {
    return std::nullopt; // not home, or no colony to relieve or supply
  }
  const CommonLogic::PlaceView::GuardsKnown known = m_names.view->GuardOrdersOf(m_report->region);
  const auto done = [this](CommonLogic::ResearchItem _item) { return m_report->state.researched[static_cast<std::size_t>(_item)]; };
  GuardOrdersKnown guards{known.inForce, known.sent, done(CommonLogic::ResearchItem::ReliefStandingOrder),
                          done(CommonLogic::ResearchItem::ConvoyEscort)};
  return guards.relief || guards.escort ? std::optional<GuardOrdersKnown>{guards} : std::nullopt;
}

bool BaseFeed::SentAlready(ModuleKind _kind, std::optional<std::int32_t> _site) const
{
  if (m_names.view == nullptr || !m_report.has_value())
  {
    return false;
  }
  const CommonLogic::OutpostReport& report = *m_report;
  return std::ranges::any_of(m_names.view->Orders(),
                             [&](const CommonLogic::OrderRecord& _record)
                             {
                               const CommonLogic::Order& order = _record.order;
                               return order.kind == CommonLogic::OrderKind::Build && order.recipient == report.region &&
                                      order.outpost == report.outpost && order.module == _kind && !_record.refusal.has_value() &&
                                      !_record.lapsed && report.asOf < _record.drafted.lands &&
                                      (!CommonLogic::IsWorks(_kind) || order.outpostSite == _site.value_or(CommonLogic::NO_SITE));
                             });
}

SiteOffer BaseFeed::RefusedOffer(const CommonLogic::OrderRecord& _record) const
{
  const CommonLogic::Order& order = _record.order;
  SiteOffer refused;
  refused.kind = order.module;
  refused.refusal = _record.refusal;
  if (!m_report.has_value())
  {
    return refused;
  }
  // The level it would have been, by the outpost as last heard, so that what it lacked reads against it.
  refused.level = m_report->state.NextLevel(
    order.module, order.outpostSite != CommonLogic::NO_SITE ? std::optional<std::int32_t>{order.outpostSite} : std::nullopt);
  refused.commandLevelNeeded = CommandFor(order.module, refused.level);
  return refused;
}

void BaseFeed::ReadSentOrders(BaseSnapshot& _snapshot) const
{
  if (m_names.view == nullptr || !m_report.has_value())
  {
    return;
  }
  for (const CommonLogic::OrderRecord& record : m_names.view->Orders())
  {
    const CommonLogic::Order& order = record.order;
    if (order.recipient != m_report->region)
    {
      continue;
    }
    // The outpost's report shows what an order did once it was made after the order landed: until then it is only sent.
    const bool waits = !record.lapsed && m_report->asOf < record.drafted.lands;
    const bool here = order.outpost == m_report->outpost;
    if (order.kind == CommonLogic::OrderKind::StartResearch && m_report->state.atHome && waits && !record.researchRefusal.has_value())
    {
      _snapshot.sentResearch.push_back({ResearchLabel(order.research), record.drafted.lands, record.drafted.resultKnown});
    }
    if ((order.kind == CommonLogic::OrderKind::BuildShip || order.kind == CommonLogic::OrderKind::BuildParts) && here && waits &&
        !record.shipRefusal.has_value())
    {
      const bool parts = order.kind == CommonLogic::OrderKind::BuildParts;
      _snapshot.sentShips.push_back({parts ? std::wstring(L"A batch of parts") : std::wstring(ShipLabel(order.shipKind)),
                                     record.drafted.lands, record.drafted.resultKnown});
    }
    const bool cancels = order.kind == CommonLogic::OrderKind::CancelBuild;
    if ((order.kind != CommonLogic::OrderKind::Build && !cancels) || !here)
    {
      continue;
    }
    // Each order sent for a site takes the place of what the last one came to.
    const std::uint32_t site = SiteOfOrder(m_report->state, order);
    std::erase_if(_snapshot.refusedBuilds, [site](const RefusedBuild& _refused) { return _refused.site == site; });
    if (record.refusal.has_value())
    {
      if (record.resultKnown.has_value() && _snapshot.now - *record.resultKnown < REFUSAL_STANDS)
      {
        _snapshot.refusedBuilds.push_back({order.id, site, order.module, RefusalText(RefusedOffer(record), _snapshot)});
      }
      continue;
    }
    if (waits)
    {
      const std::optional<std::int32_t> on =
        order.outpostSite != CommonLogic::NO_SITE ? std::optional<std::int32_t>{order.outpostSite} : std::nullopt;
      _snapshot.sentBuilds.push_back(
        {site, order.module, m_report->state.NextLevel(order.module, on), cancels, record.drafted.lands, record.drafted.resultKnown});
    }
  }
}

BaseSnapshot BaseFeed::Snapshot(SimTime _now) const
{
  BaseSnapshot snapshot;
  snapshot.place = m_names.place;
  snapshot.placeLine = m_names.placeLine;
  snapshot.nearPlaces = m_names.nearPlaces;
  snapshot.now = _now;
  snapshot.startSinceMonday = m_names.startSinceMonday;
  if (!m_report.has_value())
  {
    return snapshot;
  }
  snapshot.plan = PlanNow();
  snapshot.supply = SupplyNow();
  snapshot.guards = GuardsNow();
  const CommonLogic::OutpostState& state = m_report->state;
  snapshot.commandLevel = state.Level(ModuleKind::Command);
  snapshot.queueSlots = state.QueueSlots();
  snapshot.staffNeeded = state.StaffNeeded();
  snapshot.staffHoused = state.StaffHoused();
  snapshot.powerUsedTenths = state.PowerUsedTenths();
  snapshot.powerHeldTenths = state.PowerHeldTenths();
  snapshot.walls = state.Level(ModuleKind::Defenses);

  // The sites, each with what stands on it, a works beyond the first of its kind on its own (D392); a
  // site queued for a new module is free until it is built.
  snapshot.sites.assign(static_cast<std::size_t>(std::max(0, state.Sites())), BaseSite{});
  for (const ModuleAtSite& module : Modules(state))
  {
    if (module.site != WALLS && module.site < snapshot.sites.size() && module.level > 0)
    {
      snapshot.sites[module.site] = {module.kind, module.level};
    }
  }
  // A works that stands on the home's ground carries its run (C-59, D378): the site sheet sets it, and
  // the site reads idle once it has ended.
  for (const CommonLogic::WorksPlace& works : state.ground.Works())
  {
    if (works.site >= 0 && static_cast<std::size_t>(works.site) < snapshot.sites.size())
    {
      BaseSite& site = snapshot.sites[static_cast<std::size_t>(works.site)];
      if (site.kind.has_value() && CommonLogic::IsWorks(*site.kind))
      {
        site.run = WorksRun{works.run, works.runUntil, works.moving};
      }
    }
  }
  for (const CommonLogic::QueuedBuildReport& build : m_report->queue)
  {
    snapshot.queue.push_back({SiteOfBuild(state, build), build.kind, build.level, CommonLogic::BuildDuration(build.kind, build.level),
                              build.done, build.finishes, build.refund});
  }
  // The Shipyard's queue and the berths (SA.3).
  for (const CommonLogic::QueuedShipReport& ship : m_report->ships)
  {
    snapshot.shipQueue.push_back({ship.kind, ship.done, ship.finishes, ship.refund, ship.parts});
  }
  snapshot.berths = state.Berths();
  snapshot.berthsUsed = state.berthsUsed;
  snapshot.parts = state.parts;
  // The Lab and its queue, at home (ADR-031).
  if (const std::optional<CommonLogic::ResearchReport> research = ShownResearch())
  {
    snapshot.labLevel = state.Level(ModuleKind::Lab);
    for (const CommonLogic::QueuedResearchReport& item : research->queue)
    {
      snapshot.research.push_back({item.item, CommonLogic::ResearchDuration(item.item), item.done, item.finishes, item.refund});
    }
  }
  const auto placeName = [this](CommonLogic::BodyId _body)
  {
    return m_names.system != nullptr && _body.index < m_names.system->BodyCount()
             ? std::wstring(m_names.system->BodyAt(_body).name.begin(), m_names.system->BodyAt(_body).name.end())
             : std::wstring();
  };
  for (const CommonLogic::ShipReport& reported : m_report->fleet)
  {
    const CommonLogic::ShipReport ship = ShipAsOf(reported, m_names.view, _now);
    snapshot.ships.push_back({ship.ship, ship.kind, ship.status, ship.body, ship.to, placeName(ship.body),
                              ship.status == CommonLogic::ShipStatus::Flying ? placeName(ship.to) : std::wstring(), ship.ends,
                              ship.errand});
  }

  snapshot.pool.materials = StoreAt(CommonLogic::Resource::Materials, _now);
  snapshot.pool.propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
  // Live when the report crossed no more than a summary's delay (D81); otherwise its age shows.
  if ((m_received - m_report->asOf).InSeconds() > static_cast<double>(CommonLogic::SUMMARY_DELAY_SECONDS))
  {
    snapshot.pool.reportedAt = m_report->asOf;
  }

  ReadSentOrders(snapshot);
  snapshot.rail.insert(snapshot.rail.end(), m_news.begin(), m_news.end());
  return snapshot;
}

SiteOffer BaseFeed::OfferFor(std::uint32_t _site, ModuleKind _kind, SimTime _now) const
{
  SiteOffer offer;
  offer.kind = _kind;
  if (!m_report.has_value())
  {
    return offer;
  }
  const CommonLogic::OutpostReport& report = *m_report;
  const CommonLogic::OutpostState& state = report.state;
  // The rules, as the server will ask them when the order lands, on the site the order will carry: a
  // new module's, a works' always (D392).
  const std::optional<std::int32_t> site = OrderSite(state, _kind, _site);
  offer.level = state.NextLevel(_kind, site);
  const std::int32_t shown = std::min(offer.level, state.HighestLevelOf(_kind));
  offer.cost = CommonLogic::BuildCost(_kind, shown);
  offer.parts = CommonLogic::PartsFor(_kind, shown, state.atHome);
  offer.duration = CommonLogic::BuildDuration(_kind, shown);
  offer.gives = Gives(_kind, shown);
  offer.staffHoused = state.StaffHoused();
  offer.staffAfter = state.StaffNeeded() - CommonLogic::StaffFor(_kind, offer.level - 1) + CommonLogic::StaffFor(_kind, offer.level);

  offer.refusal = m_names.governed ? std::optional<BuildRefusal>{BuildRefusal::Governed} : CommonLogic::RefusalFor(state, _kind, site);
  if (!offer.refusal.has_value())
  {
    const GoodReading materials = StoreAt(CommonLogic::Resource::Materials, _now);
    const GoodReading propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
    if (materials.amountTenths - materials.reserveTenths < offer.cost.materialsTenths ||
        propellant.amountTenths - propellant.reserveTenths < offer.cost.propellantTenths)
    {
      offer.refusal = BuildRefusal::GoodsShort;
    }
  }
  if (offer.refusal == BuildRefusal::NotAllowedYet || offer.refusal == BuildRefusal::TooFarAboveCommand)
  {
    offer.commandLevelNeeded = CommandFor(_kind, offer.level);
  }

  offer.sent = SentAlready(_kind, site);
  if (offer.Allowed())
  {
    // A crew is free for it when fewer are building than Command has, and nothing waits before it.
    const auto underWay =
      std::ranges::count_if(report.queue, [](const CommonLogic::QueuedBuildReport& _build) { return _build.done.has_value(); });
    offer.startsNow = static_cast<std::int32_t>(underWay) < state.Crews() && static_cast<std::size_t>(underWay) == report.queue.size();
    if (offer.startsNow)
    {
      offer.finishes = _now + offer.duration;
    }
  }
  return offer;
}

std::vector<SiteOffer> BaseFeed::Offers(std::uint32_t _site, SimTime _now) const
{
  std::vector<SiteOffer> offers;
  if (!m_report.has_value())
  {
    return offers;
  }
  const CommonLogic::OutpostState& state = m_report->state;
  if (_site == WALLS)
  {
    offers.push_back(OfferFor(WALLS, ModuleKind::Defenses, _now));
    return offers;
  }
  if (_site >= static_cast<std::uint32_t>(std::max(0, state.Sites())))
  {
    return offers;
  }
  if (const std::optional<ModuleKind> held = state.ModuleAt(static_cast<std::int32_t>(_site)); held.has_value())
  {
    offers.push_back(OfferFor(_site, *held, _now));
    return offers;
  }
  for (const ModuleKind kind : ALL_MODULE_KINDS)
  {
    // Command stands from the start, and Defences take no site (D131).
    if (kind == ModuleKind::Command || kind == ModuleKind::Defenses)
    {
      continue;
    }
    // At home a works that stands already is offered again, as a second on this site (D392).
    if (const std::optional<std::int32_t> stands = state.SiteOf(kind); stands.has_value() && !(CommonLogic::IsWorks(kind) && state.atHome))
    {
      SiteOffer elsewhere = OfferFor(_site, kind, _now);
      elsewhere.standsOnSite = static_cast<std::uint32_t>(*stands);
      offers.push_back(std::move(elsewhere));
      continue;
    }
    offers.push_back(OfferFor(_site, kind, _now));
  }
  // What can be built first, in the order of ModuleKind; what cannot after it.
  std::ranges::stable_partition(offers, &SiteOffer::Allowed);
  return offers;
}

GroundView BaseFeed::Ground(SimTime _now) const
{
  GroundView view;
  if (!m_report.has_value() || !m_report->state.ground.Has())
  {
    return view;
  }
  const CommonLogic::OutpostState& state = m_report->state;
  const CommonLogic::GroundState& ground = state.ground;
  const GoodReading materials = StoreAt(CommonLogic::Resource::Materials, _now);
  const GoodReading propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
  // The rules first, as the server asks them when the order lands, then the stores above their reserves.
  const auto rule = [&](std::optional<BuildRefusal> _refusal, const ModuleCost& _cost)
  {
    if (m_names.governed)
    {
      return std::optional<BuildRefusal>{BuildRefusal::Governed};
    }
    if (!_refusal.has_value() && (materials.amountTenths - materials.reserveTenths < _cost.materialsTenths ||
                                  propellant.amountTenths - propellant.reserveTenths < _cost.propellantTenths))
    {
      return std::optional<BuildRefusal>{BuildRefusal::GoodsShort};
    }
    return _refusal;
  };
  // A new works goes on the lowest free site, as a tap there would put it.
  std::optional<std::int32_t> freeSite;
  for (std::int32_t site = 0; site < state.Sites() && !freeSite.has_value(); ++site)
  {
    if (!state.ModuleAt(site).has_value())
    {
      freeSite = site;
    }
  }
  const std::int32_t arrayLevel = state.Level(ModuleKind::Array);
  view.footMoving = ground.footMoving;
  view.arrayLevel = arrayLevel;
  view.looksHeld = CommonLogic::LooksAt(ground.looks, arrayLevel, std::max(_now, ground.looks.since)).held;
  view.looksAtMost = CommonLogic::LooksHeldAtMost(arrayLevel);
  view.looksPerDay = CommonLogic::LooksPerDay(arrayLevel);
  view.powerUsedTenths = state.PowerUsedTenths();
  view.powerHeldTenths = state.PowerHeldTenths();
  for (std::int32_t index = 0; index < ground.fieldCount; ++index)
  {
    GroundField field;
    field.index = index;
    field.place = ground.fields[static_cast<std::size_t>(index)];
    field.reading = ground.readings[static_cast<std::size_t>(index)];
    field.foot = ground.foot == index;
    const auto standing = std::ranges::find(ground.Works(), index, &CommonLogic::WorksPlace::field);
    if (standing != ground.Works().end())
    {
      GroundWorks works;
      works.kind = state.ModuleAt(standing->site).value_or(ModuleKind::Mine);
      works.site = standing->site;
      works.level = state.LevelAt(standing->site);
      works.moving = standing->moving;
      works.run = standing->run;
      works.runUntil = standing->runUntil;
      works.drawTenths = ground.DrawTenths(index, ground.foot);
      field.works = works;
    }

    GroundAction look;
    look.kind = GroundActionKind::Prospect;
    look.refusal =
      m_names.governed ? std::optional<BuildRefusal>{BuildRefusal::Governed} : CommonLogic::ProspectRefusalFor(state, index, _now);
    field.actions.push_back(look);
    if (!field.works.has_value())
    {
      for (const ModuleKind kind : {ModuleKind::Mine, ModuleKind::IceWorks})
      {
        GroundAction build;
        build.kind = GroundActionKind::Build;
        build.module = kind;
        build.site = freeSite.value_or(CommonLogic::NO_SITE);
        build.cost = CommonLogic::BuildCost(kind, 1);
        build.duration = CommonLogic::BuildDuration(kind, 1);
        build.drawTenths = ground.DrawTenths(index, ground.foot);
        // With no free site the core would name the works standing, so the field says why none can be built.
        build.refusal = rule(freeSite.has_value() ? CommonLogic::RefusalFor(state, kind, freeSite, index)
                                                  : std::optional<BuildRefusal>{BuildRefusal::NoFreeSite},
                             build.cost);
        field.actions.push_back(build);
      }
      for (const CommonLogic::WorksPlace& works : ground.Works())
      {
        GroundAction move;
        move.kind = GroundActionKind::MoveWorks;
        move.module = state.ModuleAt(works.site).value_or(ModuleKind::Mine);
        move.site = works.site;
        move.duration = CommonLogic::SimDuration::Minutes(CommonLogic::WORKS_MOVE_MINUTES);
        move.drawTenths = ground.DrawTenths(index, ground.foot);
        move.refusal = rule(CommonLogic::MoveRefusalFor(state, works.site, index), {});
        field.actions.push_back(move);
      }
    }
    if (!field.foot)
    {
      GroundAction foot;
      foot.kind = GroundActionKind::MoveFoot;
      foot.cost = {std::int64_t{CommonLogic::FOOT_MOVE_MATERIALS} * CommonLogic::TENTHS_PER_UNIT,
                   std::int64_t{CommonLogic::FOOT_MOVE_PROPELLANT} * CommonLogic::TENTHS_PER_UNIT};
      foot.duration = CommonLogic::SimDuration::Minutes(CommonLogic::FOOT_MOVE_MINUTES);
      foot.drawTenths = ground.DrawnTenths(index);
      foot.refusal = rule(CommonLogic::FootRefusalFor(state, index), foot.cost);
      field.actions.push_back(foot);
    }
    if (field.works.has_value())
    {
      for (std::int32_t run = 0; run < static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS); ++run)
      {
        GroundAction set;
        set.kind = GroundActionKind::SetRun;
        set.module = field.works->kind;
        set.site = field.works->site;
        set.run = run;
        set.duration = CommonLogic::SimDuration::Minutes(CommonLogic::RUN_MINUTES[static_cast<std::size_t>(run)]);
        set.rateThousandths = CommonLogic::RUN_RATE_THOUSANDTHS[static_cast<std::size_t>(run)];
        set.refusal = rule(CommonLogic::RunRefusalFor(state, field.works->site, run), {});
        field.actions.push_back(set);
      }
    }
    view.fields.push_back(std::move(field));
  }
  return view;
}

std::vector<BoardRow> BaseFeed::Board(SimTime _now) const
{
  std::vector<BoardRow> rows;
  if (!m_report.has_value())
  {
    return rows;
  }
  const CommonLogic::OutpostState& state = m_report->state;
  const std::vector<ModuleAtSite> modules = Modules(state);
  const std::int32_t command = state.Level(ModuleKind::Command);
  // A new module is offered on the lowest free site, as a tap there would offer it.
  std::uint32_t free = WALLS;
  for (std::int32_t site = 0; site < state.Sites(); ++site)
  {
    if (!state.ModuleAt(site).has_value())
    {
      free = static_cast<std::uint32_t>(site);
      break;
    }
  }
  for (const ModuleKind kind : ALL_MODULE_KINDS)
  {
    BoardRow row;
    row.kind = kind;
    // Of several works, the one queued highest is the one the board raises (D383, D392).
    std::int32_t raised = -1;
    for (const ModuleAtSite& module : modules)
    {
      if (module.kind != kind)
      {
        continue;
      }
      if (module.level > 0)
      {
        row.standing.push_back(module.level);
      }
      const std::int32_t queued =
        module.site == WALLS ? state.QueuedLevel(kind) : state.QueuedLevelAt(static_cast<std::int32_t>(module.site));
      if (queued > raised && (module.site == WALLS || queued > 0))
      {
        raised = queued;
        row.site = module.site;
      }
    }
    if (raised <= 0 && kind != ModuleKind::Defenses)
    {
      row.site = free;
    }
    const std::int32_t highest = state.HighestLevelOf(kind);
    const std::int32_t level = state.Level(kind);
    const std::int32_t queued = state.QueuedLevel(kind);
    if (queued < highest)
    {
      row.next = OfferFor(row.site, kind, _now);
    }
    for (std::int32_t at = 1; at <= highest; ++at)
    {
      BoardLevel step;
      step.level = at;
      // The gates in the order RefusalFor asks them.
      if (at == 1 && command < CommonLogic::CommandLevelFor(kind))
      {
        step.lock = BuildRefusal::NotAllowedYet;
      }
      else if (!state.IsLevelResearched(kind, at))
      {
        step.lock = BuildRefusal::NotResearched;
      }
      else if (CommonLogic::AtHomeOnly(kind) && !state.atHome)
      {
        step.lock = BuildRefusal::NotAtHome;
      }
      else if (kind != ModuleKind::Command && at > CommonLogic::HighestLevelBesideCommand(command))
      {
        step.lock = BuildRefusal::TooFarAboveCommand;
      }
      if (at <= level)
      {
        step.step = BoardStep::Standing;
        step.lock.reset();
      }
      else if (at <= queued)
      {
        step.step = BoardStep::Queued;
        step.lock.reset();
      }
      else if (step.lock.has_value())
      {
        step.step = BoardStep::Locked;
        if (step.lock == BuildRefusal::NotAllowedYet || step.lock == BuildRefusal::TooFarAboveCommand)
        {
          step.commandLevelNeeded = CommandFor(kind, at);
        }
      }
      else if (at == queued + 1)
      {
        // A level held only by the one before it in the queue follows it, and is not waiting on anything.
        const bool follows = row.next.has_value() && row.next->refusal == BuildRefusal::AlreadyQueued;
        step.step = row.next.has_value() && row.next->Allowed() ? BoardStep::Now : follows ? BoardStep::Later : BoardStep::Waiting;
      }
      row.levels.push_back(step);
    }
    rows.push_back(std::move(row));
  }
  return rows;
}

std::vector<ShipOffer> BaseFeed::ShipOffers(SimTime _now) const
{
  std::vector<ShipOffer> offers;
  if (!m_report.has_value())
  {
    return offers;
  }
  const CommonLogic::OutpostReport& report = *m_report;
  // The Shipyard builds one ship at a time: a new one is done after those already queued.
  SimTime free = _now;
  for (const CommonLogic::QueuedShipReport& queued : report.ships)
  {
    free = std::max(free, queued.finishes);
  }
  const GoodReading materials = StoreAt(CommonLogic::Resource::Materials, _now);
  const GoodReading propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
  for (const CommonLogic::ShipKind kind :
       {CommonLogic::ShipKind::Survey, CommonLogic::ShipKind::Settler, CommonLogic::ShipKind::Guard, CommonLogic::ShipKind::Freighter,
        CommonLogic::ShipKind::PicketBuoy, CommonLogic::ShipKind::SurveyDrone})
  {
    // The Sight branch's two are listed once the Lab has them (D432): until then the Lab names them.
    if (CommonLogic::SurveysAgain(kind) && CommonLogic::ShipRefusalFor(report.state, kind) == CommonLogic::ShipRefusal::NotResearched)
    {
      continue;
    }
    ShipOffer offer;
    offer.kind = kind;
    offer.cost = CommonLogic::ShipCost(kind);
    offer.duration = CommonLogic::ShipBuildDuration(kind);
    offer.finishes = free + offer.duration;
    // The shared rules first (ADR-034), then the stores, as the server asks them.
    offer.refusal = CommonLogic::ShipRefusalFor(report.state, kind);
    if (!offer.refusal.has_value() && (materials.amountTenths - materials.reserveTenths < offer.cost.materialsTenths ||
                                       propellant.amountTenths - propellant.reserveTenths < offer.cost.propellantTenths))
    {
      offer.refusal = CommonLogic::ShipRefusal::GoodsShort;
    }
    offers.push_back(offer);
  }
  // At home, a batch of parts for the levels from the fourth up (D389; C-67), refused as the server
  // refuses it: the shared rules, then the stores.
  if (report.state.atHome)
  {
    ShipOffer batch;
    batch.parts = std::max(1, CommonLogic::PartsBatchSize(report.state.Level(ModuleKind::Shipyard)));
    batch.cost = CommonLogic::PartsBatchCost(batch.parts);
    batch.duration = CommonLogic::PartsBatchDuration();
    batch.finishes = free + batch.duration;
    batch.refusal = CommonLogic::PartsRefusalFor(report.state);
    if (!batch.refusal.has_value() && (materials.amountTenths - materials.reserveTenths < batch.cost.materialsTenths ||
                                       propellant.amountTenths - propellant.reserveTenths < batch.cost.propellantTenths))
    {
      batch.refusal = CommonLogic::ShipRefusal::GoodsShort;
    }
    offers.push_back(batch);
  }
  return offers;
}

CommonLogic::ShipReport ShipAsOf(const CommonLogic::ShipReport& _ship, const CommonLogic::PlaceView* _view, SimTime _now)
{
  if (_ship.kind != CommonLogic::ShipKind::Guard || _ship.status != CommonLogic::ShipStatus::Flying || !_ship.ends.has_value() ||
      *_ship.ends > _now)
  {
    return _ship;
  }
  if (_view != nullptr && _view->FindRaidSource(_ship.to) != nullptr)
  {
    const bool holds =
      std::ranges::any_of(_view->Orders(),
                          [&_ship](const CommonLogic::OrderRecord& _record)
                          {
                            const CommonLogic::OperationPlan& plan = _record.order.operation;
                            return _record.order.kind == CommonLogic::OrderKind::Operation && plan.end == CommonLogic::EndCondition::Stay &&
                                   plan.target == _ship.to && std::ranges::find(plan.ships, _ship.ship) != plan.ships.end() &&
                                   std::ranges::any_of(_record.expected,
                                                       [&_ship](const CommonLogic::Expectation& _mark) {
                                                         return _mark.moment == CommonLogic::OperationMoment::Acts &&
                                                                _mark.heard.has_value() && !_mark.failed && _mark.at >= *_ship.ends;
                                                       });
                          });
    if (!holds)
    {
      return _ship;
    }
  }
  CommonLogic::ShipReport docked = _ship;
  docked.status = CommonLogic::ShipStatus::Docked;
  docked.body = _ship.to;
  docked.departs.reset();
  docked.ends.reset();
  return docked;
}

InspectOffer BaseFeed::OfferInspection(CommonLogic::BodyId _body, SimTime _now) const
{
  InspectOffer offer;
  if (!m_report.has_value())
  {
    return offer;
  }
  for (const CommonLogic::ShipReport& ship : m_report->fleet)
  {
    if (!offer.ship.has_value() && CommonLogic::CanInspectFrom(ship, _body))
    {
      offer.ship = ship.ship;
    }
    if (ship.status == CommonLogic::ShipStatus::Inspecting && ship.body == _body)
    {
      offer.ends = ship.ends;
    }
  }
  const GoodReading propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
  offer.propellantSpareTenths = std::max(std::int64_t{0}, propellant.amountTenths - propellant.reserveTenths);
  return offer;
}

std::optional<StrikeOffer> BaseFeed::OfferStrike(CommonLogic::BodyId _target, SimTime _now) const
{
  if (!m_report.has_value() || m_names.system == nullptr || m_names.view == nullptr || _target.index >= m_names.system->BodyCount())
  {
    return std::nullopt;
  }
  const CommonLogic::SurveyReading* survey = m_names.view->FindSurvey(_target);
  if (survey == nullptr || m_names.view->FindRaidSource(_target) == nullptr)
  {
    return std::nullopt;
  }
  StrikeOffer offer;
  for (const CommonLogic::ShipReport& ship : m_report->fleet)
  {
    if (CommonLogic::CanStrikeFrom(ship, m_report->body, _now))
    {
      offer.ships.push_back(ship.ship);
    }
  }
  if (offer.ships.empty())
  {
    return std::nullopt;
  }
  std::ranges::sort(offer.ships);
  // A guard ship's own thrust, and what the drives open below it.
  std::erase_if(offer.thrusts, [](std::int32_t _thrust) { return _thrust != CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Guard); });
  for (const std::int32_t thrust : SendThrusts(m_report->state.researched))
  {
    if (thrust != CommonLogic::OWN_THRUST && std::ranges::find(offer.thrusts, thrust) == offer.thrusts.end())
    {
      offer.thrusts.push_back(thrust);
    }
  }
  if (m_report->state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::RunningDark)])
  {
    const std::optional<CommonLogic::Flight> dark =
      CommonLogic::PlanFlight(*m_names.system, m_report->body, _target, _now, CommonLogic::DarkProfile());
    offer.canRunDark = dark.has_value() && dark->coastSeconds > 0.0;
  }
  const std::string& name = m_names.system->BodyAt(_target).name;
  offer.fromPlace = m_names.place;
  offer.targetPlace = std::wstring(name.begin(), name.end());
  offer.target = _target;
  if (const std::optional<GuardHeard> guard = GuardHeardAt(*m_names.view, _target); guard.has_value())
  {
    offer.guardPoints = guard->points;
    offer.surveyed = guard->at;
    offer.struck = guard->byStrike;
  }
  offer.watched = WatchedUntil(*m_names.view, _target, _now).has_value();
  const GoodReading propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
  offer.propellantSpareTenths = std::max(std::int64_t{0}, propellant.amountTenths - propellant.reserveTenths);
  return offer;
}

std::vector<SendOption> BaseFeed::SendOptions(const SendRequest& _request, SimTime _now) const
{
  std::vector<SendOption> options;
  if (!m_report.has_value() || m_names.system == nullptr)
  {
    return options;
  }
  const CommonLogic::StarSystem& system = *m_names.system;
  const GoodReading materials = StoreAt(CommonLogic::Resource::Materials, _now);
  const GoodReading propellant = StoreAt(CommonLogic::Resource::Propellant, _now);
  // The Governor's charter lets a settler found in another bound group, carrying a governor and the
  // colony's cargo (D90, D146, D156).
  const bool chartered = m_report->state.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::GovernorsCharter)];
  for (const CommonLogic::ShipReport& reported : m_report->fleet)
  {
    const CommonLogic::ShipReport ship = ShipAsOf(reported, m_names.view, _now);
    if ((_request.ship.has_value() && *_request.ship != ship.ship) || ship.status != CommonLogic::ShipStatus::Docked)
    {
      continue;
    }
    // The errands its kind does: a survey ship surveys, a settler founds, and any ship goes but a drone and
    // a buoy, which do their one errand where they are sent (D432).
    std::vector<CommonLogic::ShipErrand> errands;
    if (CommonLogic::Surveys(ship.kind))
    {
      errands.push_back(CommonLogic::ShipErrand::Survey);
    }
    if (ship.kind == CommonLogic::ShipKind::Settler)
    {
      errands.push_back(CommonLogic::ShipErrand::Found);
    }
    if (!CommonLogic::SurveysAgain(ship.kind))
    {
      errands.push_back(CommonLogic::ShipErrand::Move);
    }
    // A settler already sent under the charter has the colony's cargo aboard, and pays for it no more (D146). One
    // whose founding was prevented where it is docked may begin it there (D447).
    const bool loaded = ship.kind == CommonLogic::ShipKind::Settler && m_names.view != nullptr &&
                        m_names.view->CarriesColonyCargo(ship.ship, system, m_report->body);
    const bool foundsHere =
      ship.kind == CommonLogic::ShipKind::Settler && ship.body != m_report->body &&
      (system.SameGroup(m_report->body, ship.body) || loaded) &&
      !(m_names.view != nullptr && std::ranges::any_of(m_names.view->Outposts(), [&](const CommonLogic::OutpostReading& _base)
                                                       { return _base.report.body == ship.body; }));
    for (std::size_t index = 0; index < system.BodyCount(); ++index)
    {
      const CommonLogic::BodyId to{static_cast<std::uint16_t>(index)};
      if ((_request.to.has_value() && *_request.to != to) || (!_request.to.has_value() && to == ship.body && !foundsHere))
      {
        continue;
      }
      // A survey finds what the player does not know: not a body with a base of theirs, nor one the
      // seat has heard surveyed (D233). The server refuses it as well.
      const bool own =
        to == m_report->body ||
        (m_names.view != nullptr &&
         std::ranges::any_of(m_names.view->Outposts(), [&](const CommonLogic::OutpostReading& _base) { return _base.report.body == to; }));
      const bool known = own || (m_names.view != nullptr && m_names.view->FindSurvey(to) != nullptr);
      // A colony of the seat's is a base in a region not this one's, as the system map reads it (SB.3).
      // A ship of the home base docked at home may carry it a new governor (D113, D157).
      const bool governs = m_report->state.atHome && ship.body == m_report->body && m_names.view != nullptr &&
                           std::ranges::any_of(m_names.view->Outposts(), [&](const CommonLogic::OutpostReading& _base)
                                               { return _base.report.body == to && _base.report.region != m_report->region; });
      // A send of one errand, one way, and one for each temperament of governor where it founds a
      // colony under the charter, or carries a new governor to one.
      std::vector<std::pair<CommonLogic::ShipErrand, std::optional<CommonLogic::Temperament>>> sends;
      // Where raiders fly from, only a survey ship is sent, once; any other ship is shown why not (D418). A
      // drone or a buoy may be sent there again.
      const bool source = m_names.view != nullptr && m_names.view->FindRaidSource(to) != nullptr;
      if (source && _request.to.has_value())
      {
        sends.emplace_back(CommonLogic::ShipErrand::Survey, std::nullopt);
      }
      for (const CommonLogic::ShipErrand errand : errands)
      {
        if (source && (_request.to.has_value() || errand != CommonLogic::ShipErrand::Survey))
        {
          continue;
        }
        if (errand == CommonLogic::ShipErrand::Found && chartered && !system.SameGroup(m_report->body, to))
        {
          for (const CommonLogic::Temperament temperament : CommonLogic::TEMPERAMENTS)
          {
            sends.emplace_back(errand, temperament);
          }
          continue;
        }
        sends.emplace_back(errand, std::nullopt);
      }
      if (governs)
      {
        for (const CommonLogic::Temperament temperament : CommonLogic::TEMPERAMENTS)
        {
          sends.emplace_back(CommonLogic::ShipErrand::Govern, temperament);
        }
      }
      for (const auto& [errand, temperament] : sends)
      {
        const bool here = to == ship.body && foundsHere && errand == CommonLogic::ShipErrand::Found;
        if (to == ship.body && foundsHere && !here)
        {
          continue; // where it is docked, founding there is all there is to do
        }
        if (errand == CommonLogic::ShipErrand::Survey && known && !(source && CommonLogic::SurveysAgain(ship.kind)))
        {
          continue;
        }
        SendOption option;
        option.ship = ship.ship;
        option.kind = ship.kind;
        option.to = to;
        option.toPlace = std::wstring(system.BodyAt(to).name.begin(), system.BodyAt(to).name.end());
        option.errand = errand;
        option.temperament = temperament;
        // Asked for what it is built for, it is sent at its own.
        option.thrustMilliG =
          _request.thrustMilliG == CommonLogic::ShipThrustMilliG(ship.kind) ? CommonLogic::OWN_THRUST : _request.thrustMilliG;
        const std::optional<CommonLogic::ResearchItem> drive = CommonLogic::DriveNeededFor(ship.kind, option.thrustMilliG);
        // What the seat can tell, in the server's order (SA.3): where it is, what its kind does, the
        // charter, a settlement it has heard of, the flight and the propellant.
        if (here)
        {
          option.thrustMilliG = CommonLogic::OWN_THRUST;
          option.founded = _now + CommonLogic::SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
        }
        else if (to == ship.body)
        {
          option.refusal = CommonLogic::SendRefusal::AlreadyThere;
        }
        else if (errand == CommonLogic::ShipErrand::Survey && !CommonLogic::Surveys(ship.kind))
        {
          option.refusal = CommonLogic::SendRefusal::WrongKind;
        }
        else if (errand == CommonLogic::ShipErrand::Found && !system.SameGroup(m_report->body, to) && !chartered)
        {
          option.refusal = CommonLogic::SendRefusal::OutsideHomeGroup;
        }
        else if (errand == CommonLogic::ShipErrand::Found && to == m_report->body)
        {
          option.refusal = CommonLogic::SendRefusal::Settled;
        }
        else if (drive.has_value() && !m_report->state.researched[static_cast<std::size_t>(*drive)])
        {
          option.refusal = CommonLogic::SendRefusal::DriveNeeded;
        }
        else if (const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(
                   system, ship.body, to, _now, {CommonLogic::SendThrustMilliG(ship.kind, option.thrustMilliG), std::nullopt});
                 !flight.has_value())
        {
          option.refusal = CommonLogic::SendRefusal::NoFlight;
        }
        else
        {
          option.lands = flight->arrival;
          option.propellantTenths = CommonLogic::PropellantChargeTenths(*flight, std::max(1, CommonLogic::ShipStrengthPoints(ship.kind)));
          if (errand == CommonLogic::ShipErrand::Found && option.temperament.has_value() && !loaded)
          {
            option.materialsTenths = CommonLogic::COLONY_CARGO_MATERIALS * CommonLogic::TENTHS_PER_UNIT;
            option.propellantTenths += CommonLogic::COLONY_CARGO_PROPELLANT * CommonLogic::TENTHS_PER_UNIT;
          }
          if (materials.amountTenths - materials.reserveTenths < option.materialsTenths ||
              propellant.amountTenths - propellant.reserveTenths < option.propellantTenths)
          {
            option.refusal = CommonLogic::SendRefusal::GoodsShort;
          }
        }
        options.push_back(std::move(option));
      }
    }
  }
  // The body a hint names first, the rest after it in their order (C-04).
  if (const std::optional<CommonLogic::BodyId> first = _request.first; first.has_value())
  {
    const CommonLogic::BodyId body = *first;
    static_cast<void>(std::ranges::stable_partition(options, [body](const SendOption& _option) { return _option.to == body; }));
  }
  return options;
}

BaseOrders BaseFeed::Orders(const SeatOrders& _orders, SimTime _now) const
{
  BaseOrders orders;
  orders.offers = [this, _now](std::uint32_t _site) { return Offers(_site, _now); };
  orders.board = [this, _now] { return Board(_now); };
  orders.ground = [this, _now] { return Ground(_now); };
  orders.shipOffers = [this, _now]() { return ShipOffers(_now); };
  orders.sendOptions = [this, _now](const SendRequest& _request) { return SendOptions(_request, _now); };
  orders.researchOffers = [this, _now]() { return ResearchOffers(_now); };
  if (!m_report.has_value())
  {
    return orders;
  }
  const CommonLogic::PlaceId region = m_report->region;
  const std::uint32_t outpost = m_report->outpost;
  orders.enqueue = [this, _orders, region, outpost](std::uint32_t _site, ModuleKind _kind)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Build;
    request.recipient = region;
    request.outpost = outpost;
    request.module = _kind;
    request.outpostSite =
      m_report.has_value() ? OrderSite(m_report->state, _kind, _site).value_or(CommonLogic::NO_SITE) : CommonLogic::NO_SITE;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  // A cancel names a works by its site, as a build does (D392).
  orders.cancelAt = [this, _orders, region, outpost](std::uint32_t _site, ModuleKind _kind)
  {
    if (m_names.governed)
    {
      // The governor's queue is its own (D101): the server lets the seat's cancel lapse there.
      return false;
    }
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::CancelBuild;
    request.recipient = region;
    request.outpost = outpost;
    request.module = _kind;
    request.outpostSite = CommonLogic::IsWorks(_kind) && _site != WALLS ? static_cast<std::int32_t>(_site) : CommonLogic::NO_SITE;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  orders.cancel = [cancelAt = orders.cancelAt](ModuleKind _kind) { return cancelAt(WALLS, _kind); };
  // A works at home is set on a run by its site (C-59, D378), refused before it is sent by the rules the
  // server applies when it lands.
  orders.setRun = [this, _orders, region, outpost](std::uint32_t _site, std::int32_t _run)
  {
    if (!m_report.has_value() || CommonLogic::RunRefusalFor(m_report->state, static_cast<std::int32_t>(_site), _run).has_value())
    {
      return false;
    }
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SetRun;
    request.recipient = region;
    request.outpost = outpost;
    request.outpostSite = static_cast<std::int32_t>(_site);
    request.pool = static_cast<std::uint32_t>(_run);
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  // The sky look (C-63): a look of the home's Array spent to point it at another group's body, which the
  // order names with its toward on the home's own region (Order.h). Refused before it is sent with none.
  if (m_report->state.ground.Has() && m_report->state.Level(ModuleKind::Array) >= 1)
  {
    orders.skyLooks = [this, _now]() -> std::optional<std::int32_t>
    {
      if (!m_report.has_value())
      {
        return std::nullopt;
      }
      const CommonLogic::Looks& looks = m_report->state.ground.looks;
      return CommonLogic::LooksAt(looks, m_report->state.Level(ModuleKind::Array), std::max(_now, looks.since)).held;
    };
    orders.pointArray = [_orders, region, skyLooks = orders.skyLooks](CommonLogic::BodyId _body)
    {
      if (skyLooks().value_or(0) < 1)
      {
        return false;
      }
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::PointArray;
      request.recipient = region;
      request.toward = region;
      request.site = _body;
      return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
    };
  }
  // The ground's orders (C-58 to C-60): each names the field it is for as the field + 1 (Order.h).
  orders.groundAct = [_orders, region, outpost](std::int32_t _field, const GroundAction& _action)
  {
    CommonLogic::OrderRequest request;
    request.recipient = region;
    request.outpost = outpost;
    request.pool = static_cast<std::uint32_t>(_field + 1);
    switch (_action.kind)
    {
    case GroundActionKind::Prospect:
      request.kind = CommonLogic::OrderKind::Prospect;
      break;
    case GroundActionKind::Build:
      request.kind = CommonLogic::OrderKind::Build;
      request.module = _action.module;
      request.outpostSite = _action.site;
      break;
    case GroundActionKind::MoveWorks:
      request.kind = CommonLogic::OrderKind::MoveWorks;
      request.outpostSite = _action.site;
      break;
    case GroundActionKind::MoveFoot:
      request.kind = CommonLogic::OrderKind::MoveFoot;
      break;
    case GroundActionKind::SetRun:
      request.kind = CommonLogic::OrderKind::SetRun;
      request.outpostSite = _action.site;
      request.pool = static_cast<std::uint32_t>(_action.run);
      break;
    }
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  // The Shipyard's orders (SA.3, ADR-034).
  orders.orderShip = [_orders, region, outpost](CommonLogic::ShipKind _kind)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::BuildShip;
    request.recipient = region;
    request.outpost = outpost;
    request.shipKind = _kind;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  orders.orderParts = [_orders, region, outpost]()
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::BuildParts;
    request.recipient = region;
    request.outpost = outpost;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  orders.sendThrusts = SendThrusts(m_report->state.researched);
  orders.sendShip = [_orders, region](std::uint32_t _ship, CommonLogic::BodyId _to, CommonLogic::ShipErrand _errand,
                                      CommonLogic::Temperament _temperament, std::int32_t _thrustMilliG)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SendShip;
    request.recipient = region;
    request.ship = _ship;
    request.site = _to;
    request.errand = _errand;
    request.temperament = _temperament;
    request.thrustMilliG = _thrustMilliG;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  // A strike (D419): one order to the region's governor, naming the ships that fly it together.
  const CommonLogic::BodyId base = m_report->body;
  const auto strikeOrder = [region, outpost](const StrikeOffer& _offer, const StrikeChoice& _choice)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Operation;
    request.recipient = region;
    request.outpost = outpost;
    request.operation.aim = CommonLogic::Aim::Strike;
    request.operation.target = _offer.target;
    request.operation.thrustMilliG = _choice.thrustMilliG;
    request.operation.runsDark = _choice.runsDark;
    request.operation.end = _choice.end;
    request.operation.odds = _choice.odds;
    const std::size_t count = std::min({_choice.ships, _offer.ships.size(), CommonLogic::STRIKE_MOST_SHIPS});
    request.operation.ships.assign(_offer.ships.begin(), _offer.ships.begin() + static_cast<std::ptrdiff_t>(count));
    return request;
  };
  orders.inspectOffer = [this, _now](CommonLogic::BodyId _body) { return OfferInspection(_body, _now); };
  orders.strikeOffer = [this, _now](CommonLogic::BodyId _target) { return OfferStrike(_target, _now); };
  orders.strikePreview = [this, _orders, _now, base, strikeOrder](const StrikeOffer& _offer, const StrikeChoice& _choice,
                                                                  CommonLogic::BodyId _seat) -> std::optional<CommonLogic::StrikePreview>
  {
    if (m_names.system == nullptr)
    {
      return std::nullopt;
    }
    // They leave as the order reaches their governor.
    const CommonLogic::OrderRequest request = strikeOrder(_offer, _choice);
    const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(request);
    const std::int32_t strength = static_cast<std::int32_t>(_choice.ships) * CommonLogic::ShipStrengthPoints(CommonLogic::ShipKind::Guard);
    return CommonLogic::PreviewStrike(*m_names.system, base, _offer.target, _seat, strength, request.operation.Profile(), _choice.end, _now,
                                      moments.has_value() ? moments->lands : _now);
  };
  orders.sendStrike = [_orders, strikeOrder](const StrikeOffer& _offer, const StrikeChoice& _choice)
  { return _orders.Submit(strikeOrder(_offer, _choice), CommonLogic::OrderOrigin::Player).has_value(); };
  orders.cancelShip = [_orders, region, outpost](std::uint32_t _place)
  {
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::CancelShip;
    request.recipient = region;
    request.outpost = outpost;
    request.shipPlace = _place;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  // The Lab's orders, to the home region, where the Lab stands (D89, ADR-031).
  if (m_report->state.atHome)
  {
    orders.startResearch = [_orders, region](CommonLogic::ResearchItem _item)
    {
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::StartResearch;
      request.recipient = region;
      request.research = _item;
      return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
    };
    orders.cancelResearch = [_orders, region](CommonLogic::ResearchItem _item)
    {
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::CancelResearch;
      request.recipient = region;
      request.research = _item;
      return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
    };
  }
  // A governed colony's plan (SB.9): sent whole to its governor, as SB.5's order (D101).
  if (m_names.governed)
  {
    const auto planOrder = [region](const CommonLogic::GovernorPlan& _plan)
    {
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::SetPlan;
      request.recipient = region;
      request.plan = _plan;
      return request;
    };
    orders.planLands = [this, _orders, _now, planOrder]
    {
      const std::optional<ColonyPlan> plan = PlanNow();
      return LandsText(plan.has_value() ? _orders.Draft(planOrder(plan->inForce)) : std::optional<CommonLogic::OrderMoments>{}, _now,
                       m_names.startSinceMonday);
    };
    orders.setPlan = [_orders, planOrder](const CommonLogic::GovernorPlan& _plan)
    { return _orders.Submit(planOrder(_plan), CommonLogic::OrderOrigin::Player).has_value(); };
  }
  // Home's supply rule (SB.4, ADR-057): sent to its own region, where it lands as it is sent.
  if (!m_names.governed && m_report->state.atHome)
  {
    orders.supplyRuleLands = [this, _orders, _now, region]
    {
      const std::optional<SupplyRuleKnown> supply = SupplyNow();
      return LandsText(supply.has_value() ? _orders.Draft(SupplyRuleOrder(region, CommonLogic::SUPPLY_KEEP_DAYS_CHOICES.front(),
                                                                          supply->targets.front().region))
                                          : std::optional<CommonLogic::OrderMoments>{},
                       _now, m_names.startSinceMonday);
    };
    orders.setSupplyRule = [_orders, region](std::int32_t _keepDays, CommonLogic::PlaceId _sendTo)
    { return _orders.Submit(SupplyRuleOrder(region, _keepDays, _sendTo), CommonLogic::OrderOrigin::Player).has_value(); };
    // What its guard ships do by themselves (D433), the same way.
    orders.guardOrdersLand = [this, _orders, _now, region]
    { return LandsText(_orders.Draft(GuardOrdersOrder(region, {})), _now, m_names.startSinceMonday); };
    orders.setGuardOrders = [_orders, region](const CommonLogic::GuardOrders& _guards)
    { return _orders.Submit(GuardOrdersOrder(region, _guards), CommonLogic::OrderOrigin::Player).has_value(); };
  }
  return orders;
}

} // namespace GameApp
