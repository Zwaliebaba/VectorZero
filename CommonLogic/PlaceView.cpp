#include "pch.h"

#include "PlaceView.h"

#include "SaveArchive.h"

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace CommonLogic
{

namespace
{

// The least a track takes on disk: its contact and the count of its readings.
constexpr std::size_t TRACK_BYTES = 2 + 8;

// A sensor's cover: its body and its three reaches.
constexpr std::size_t COVER_BYTES = 2 + 3 * 8;

// An order record: the order with its terms, four moments and a flag, the presence bytes of two
// times, and whether it lapsed.
constexpr std::size_t ORDER_RECORD_BYTES = (8 + 1 + 2 + 2 + 8 + 1 + 1 + 1 + 4 + 4 + 1 + 4 + 4) + (4 * 8 + 1) + 2 + 1 + 2 + 8;
constexpr std::size_t EXPECTATION_BYTES = 1 + 8 + 8 + 1 + 1;
constexpr std::size_t FORCE_READING_BYTES = (2 + 4 + 2 + 1) + 8 + 8;
constexpr std::size_t POOL_READING_BYTES = (4 + 8 + 8) + 8 + 8;
constexpr std::size_t LAST_TRANSMISSION_READING_BYTES = (2 + 8 + 4 + 8 + 8 + 4 + 1 + 1) + 8;
// An outpost's report and when it arrived: the outpost, its body and region, the time, its state
// (three arrays of ten, three counts, whether at home and a flag for each of the thirteen items of
// research), two empty lists, and the time it was received.
constexpr std::size_t OUTPOST_READING_BYTES = (4 + 2 + 2 + 8 + (3 * 10 * 4 + 3 * 4 + 1 + 13) + 8 + 8) + 8;
constexpr std::size_t SETTLEMENT_READING_BYTES = (2 + 8 + 1 + 8 + 4 + 8 + 1) + 8;
constexpr std::size_t IDENTIFICATION_READING_BYTES = (2 + 1 + 4 + 8) + 8;
constexpr std::size_t SITUATION_READING_BYTES = (2 + (4 + 1 + 4 + 1 + 8 + 1 + 1 + 1 + 1 + 1 + 1)) + 8;
constexpr std::size_t SURVEY_READING_BYTES = (2 + 8 + 1 + 1) + 8;
constexpr std::size_t RAID_SOURCE_READING_BYTES = (2 + 2 + 8 + 2 + 3 * 8) + 8;
constexpr std::size_t DISCOVERY_READING_BYTES = (1 + 2 + 8) + 8;
constexpr std::size_t OPPORTUNITY_READING_BYTES = (4 + 2 + (1 + 1 + 2 + 3 * 8 + 1 + 1) + 1) + 8;
// The request's index, the request as drafted, the colony's body and its plan, and when it arrived.
constexpr std::size_t REQUEST_READING_BYTES = (4 + (1 + 2 + 2 + 8 + 8 + 1 + 1 + 2 + 4 + 8 + 1 + 4 + 1 + 1) + 2 + (1 + 1 + 4 + 4 + 2)) + 8;

/// The place in _items, kept in rising order of _key, where an item with _wanted is or would go.
template <typename T, typename Wanted, typename Key>
[[nodiscard]] auto PlaceFor(std::vector<T>& _items, const Wanted& _wanted, const Key& _key)
{
  return std::ranges::lower_bound(_items, _wanted, {}, _key);
}

template <typename T>
[[nodiscard]] bool SerializeItems(NeuronCore::SaveArchive& _archive, std::vector<T>& _items, std::size_t _minimumBytesEach)
{
  std::uint64_t count = _items.size();
  _archive.Count(count, _minimumBytesEach);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return false;
    }
    _items.assign(static_cast<std::size_t>(count), T{});
  }
  for (T& item : _items)
  {
    item.Serialize(_archive);
  }
  return true;
}

void SerializeOptionalTime(NeuronCore::SaveArchive& _archive, std::optional<SimTime>& _time)
{
  bool present = _time.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _time.reset();
    if (present && _archive.IsGood())
    {
      _time.emplace();
    }
  }
  if (_time.has_value())
  {
    _time->Serialize(_archive);
  }
}

/// Whether the items are in strictly rising order of _key.
template <typename T, typename Key> [[nodiscard]] bool StrictlyRising(const std::vector<T>& _items, const Key& _key)
{
  return std::ranges::adjacent_find(_items, [&_key](const T& _a, const T& _b) { return _key(_a) >= _key(_b); }) == _items.end();
}

} // namespace

const Expectation* OrderRecord::NextExpected() const noexcept
{
  const auto next = std::ranges::find_if(expected, [](const Expectation& _mark) { return !_mark.heard.has_value(); });
  return next == expected.end() ? nullptr : &*next;
}

std::optional<Overdue> OrderRecord::OverdueAt(SimTime _now) const noexcept
{
  const auto late =
    std::ranges::find_if(expected, [_now](const Expectation& _mark) { return !_mark.heard.has_value() && _mark.due < _now; });
  if (late == expected.end())
  {
    return std::nullopt;
  }
  return Overdue{late->moment, late->due, LastWord()};
}

SimTime OrderRecord::LastWord() const noexcept
{
  SimTime last = order.sent;
  for (const std::optional<SimTime>& word : {acknowledged, resultKnown})
  {
    if (word.has_value())
    {
      last = std::max(last, *word);
    }
  }
  for (const Expectation& mark : expected)
  {
    if (mark.heard.has_value())
    {
      last = std::max(last, *mark.heard);
    }
  }
  return last;
}

namespace
{

/// An optional reason, as a flag and the reason, refused past _last.
template <typename Reason> void SerializeRefusal(NeuronCore::SaveArchive& _archive, std::optional<Reason>& _refusal, Reason _last)
{
  bool refused = _refusal.has_value();
  _archive.Value(refused);
  auto reason = _refusal.value_or(Reason{});
  _archive.Value(reason);
  if (_archive.IsReading())
  {
    _refusal = refused ? std::optional<Reason>{reason} : std::nullopt;
  }
  if (static_cast<std::uint8_t>(reason) > static_cast<std::uint8_t>(_last))
  {
    _archive.Fail();
  }
}

} // namespace

void OrderRecord::Serialize(NeuronCore::SaveArchive& _archive)
{
  order.Serialize(_archive);
  drafted.Serialize(_archive);
  SerializeOptionalTime(_archive, acknowledged);
  SerializeOptionalTime(_archive, resultKnown);
  _archive.Value(lapsed);
  SerializeBuildRefusal(_archive, refusal, researchRefusal);
  // A ship order refused when it landed, and why (SA.3, ADR-034).
  SerializeRefusal(_archive, shipRefusal, ShipRefusal::NotAtHome);
  SerializeRefusal(_archive, sendRefusal, SendRefusal::HostilesThere);
  static_cast<void>(SerializeItems(_archive, expected, EXPECTATION_BYTES));
}

void OutpostReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void SettlementReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void IdentificationReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  identification.Serialize(_archive);
  received.Serialize(_archive);
}

void SituationReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void SurveyReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void OpportunityReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void ForceReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  asOf.Serialize(_archive);
  received.Serialize(_archive);
}

void LastTransmissionReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  transmission.Serialize(_archive);
  received.Serialize(_archive);
}

void PoolReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  asOf.Serialize(_archive);
  received.Serialize(_archive);
}

void PlaceView::Receive(const Message& _message, SimTime _received)
{
  std::visit(
    [this, _received](const auto& _payload)
    {
      using Payload = std::decay_t<decltype(_payload)>;
      if constexpr (!std::is_same_v<Payload, Order>)
      {
        Receive(_payload, _received);
      }
    },
    _message.payload);
}

void PlaceView::Receive(const LastTransmission& _transmission, SimTime _received)
{
  m_lastTransmissions.push_back(LastTransmissionReading{_transmission, _received});
  if (m_chronicle.has_value())
  {
    m_chronicle->Hear(_transmission, _received);
  }
}

void PlaceView::Receive(const ForceReport& _report, SimTime _asOf, SimTime _received)
{
  auto reading = std::ranges::lower_bound(m_forces, _report.force, {}, [](const ForceReading& _held) { return _held.report.force; });
  if (reading == m_forces.end() || reading->report.force != _report.force)
  {
    m_forces.insert(reading, ForceReading{_report, _asOf, _received});
    return;
  }
  if (reading->asOf <= _asOf)
  {
    *reading = ForceReading{_report, _asOf, _received};
  }
}

void PlaceView::Record(const Order& _order, const OrderMoments& _drafted, std::vector<Expectation> _expected)
{
  const auto place = std::ranges::lower_bound(m_orders, _order.id, {}, [](const OrderRecord& _record) { return _record.order.id; });
  m_orders.insert(place, OrderRecord{_order, _drafted, std::nullopt, std::nullopt, false, std::nullopt, std::nullopt, std::nullopt,
                                     std::move(_expected)});
}

void PlaceView::Receive(const Acknowledgement& _acknowledgement, SimTime _received)
{
  const auto record =
    std::ranges::lower_bound(m_orders, _acknowledgement.order, {}, [](const OrderRecord& _held) { return _held.order.id; });
  if (record != m_orders.end() && record->order.id == _acknowledgement.order && !record->acknowledged.has_value())
  {
    record->acknowledged = _received;
  }
}

void PlaceView::Receive(const DetailReport& _report, SimTime _received)
{
  const auto record = std::ranges::lower_bound(m_orders, _report.order, {}, [](const OrderRecord& _held) { return _held.order.id; });
  if (record != m_orders.end() && record->order.id == _report.order && !record->resultKnown.has_value())
  {
    record->resultKnown = _received;
  }

  for (const ForceReport& force : _report.forces)
  {
    Receive(force, _report.asOf, _received);
  }
  for (const PoolReport& pool : _report.pools)
  {
    Receive(pool, _report.asOf, _received);
  }
}

void PlaceView::Receive(const PoolReport& _report, SimTime _asOf, SimTime _received)
{
  auto reading = std::ranges::lower_bound(m_pools, _report.pool, {}, [](const PoolReading& _held) { return _held.report.pool; });
  if (reading == m_pools.end() || reading->report.pool != _report.pool)
  {
    m_pools.insert(reading, PoolReading{_report, _asOf, _received});
  }
  else if (reading->asOf <= _asOf)
  {
    *reading = PoolReading{_report, _asOf, _received};
  }
}

void PlaceView::Receive(const OrderResult& _result, SimTime _received)
{
  const auto record = std::ranges::lower_bound(m_orders, _result.order, {}, [](const OrderRecord& _held) { return _held.order.id; });
  if (record != m_orders.end() && record->order.id == _result.order && !record->resultKnown.has_value())
  {
    record->resultKnown = _received;
    record->lapsed = _result.lapsed;
    record->refusal = _result.refusal;
    record->shipRefusal = _result.shipRefusal;
    record->sendRefusal = _result.sendRefusal;
    record->researchRefusal = _result.researchRefusal;
  }
}

void PlaceView::Receive(const OutpostReport& _report, SimTime _received)
{
  // The latest of each outpost's reports: one sent earlier that arrives later changes nothing.
  const auto reading =
    std::ranges::lower_bound(m_outposts, _report.outpost, {}, [](const OutpostReading& _held) { return _held.report.outpost; });
  if (reading == m_outposts.end() || reading->report.outpost != _report.outpost)
  {
    // The first of them is where the run starts; any after it was founded.
    if (m_chronicle.has_value() && !m_outposts.empty())
    {
      m_chronicle->Add({ChronicleKind::Founded, 0, 0, _report.body, _report.asOf, _received});
    }
    m_outposts.insert(reading, OutpostReading{_report, _received});
  }
  else if (reading->report.asOf <= _report.asOf)
  {
    if (m_chronicle.has_value())
    {
      std::vector<std::uint32_t> known;
      for (const OutpostReading& outpost : m_outposts)
      {
        std::ranges::transform(outpost.report.fleet, std::back_inserter(known), &ShipReport::ship);
      }
      m_chronicle->Compare(reading->report, _report, _received, known);
    }
    *reading = OutpostReading{_report, _received};
  }
}

const OutpostReading* PlaceView::FindOutpost(std::uint32_t _outpost) const noexcept
{
  const auto reading = std::ranges::lower_bound(m_outposts, _outpost, {}, [](const OutpostReading& _held) { return _held.report.outpost; });
  return reading != m_outposts.end() && reading->report.outpost == _outpost ? &*reading : nullptr;
}

void PlaceView::Receive(const SettlementReport& _report, SimTime _received)
{
  const auto reading = PlaceFor(m_settlements, _report.settlement, [](const SettlementReading& _held) { return _held.report.settlement; });
  if (reading == m_settlements.end() || reading->report.settlement != _report.settlement)
  {
    m_settlements.insert(reading, SettlementReading{_report, _received});
  }
  else if (reading->report.at <= _report.at)
  {
    // The last fight it told of stays known until it tells of another.
    std::optional<SettlementFight> before = reading->report.fight;
    *reading = SettlementReading{_report, _received};
    if (!_report.fight.has_value())
    {
      reading->report.fight = before;
    }
  }
  if (m_chronicle.has_value() && _report.fight.has_value())
  {
    m_chronicle->Hear(_report.settlement, *_report.fight, _received);
  }
  for (const ForceReport& force : _report.forces)
  {
    Receive(force, _report.at, _received);
  }
}

void PlaceView::Receive(const Identification& _identification, SimTime _received)
{
  const auto reading =
    PlaceFor(m_identifications, _identification.contact, [](const IdentificationReading& _held) { return _held.identification.contact; });
  if (reading == m_identifications.end() || reading->identification.contact != _identification.contact)
  {
    m_identifications.insert(reading, IdentificationReading{_identification, _received});
  }
  else if (reading->identification.seen <= _identification.seen)
  {
    *reading = IdentificationReading{_identification, _received};
  }
}

void PlaceView::Receive(const SurveyReport& _report, SimTime _received)
{
  const auto reading = PlaceFor(m_surveys, _report.body, [](const SurveyReading& _held) { return _held.report.body; });
  if (reading == m_surveys.end() || reading->report.body != _report.body)
  {
    if (m_chronicle.has_value())
    {
      m_chronicle->Add({ChronicleKind::Surveyed, 0, 0, _report.body, _report.surveyed, _received});
    }
    m_surveys.insert(reading, SurveyReading{_report, _received});
  }
  else if (reading->report.surveyed <= _report.surveyed)
  {
    *reading = SurveyReading{_report, _received};
  }
}

void PlaceView::Receive(const OpportunityReport& _report, SimTime _received)
{
  // The report that says the most: one that says less, sent before and arriving after, changes nothing.
  const auto reading =
    PlaceFor(m_opportunities, _report.opportunity, [](const OpportunityReading& _held) { return _held.report.opportunity; });
  if (reading == m_opportunities.end() || reading->report.opportunity != _report.opportunity)
  {
    m_opportunities.insert(reading, OpportunityReading{_report, _received});
  }
  else if (reading->report.Progress() < _report.Progress())
  {
    *reading = OpportunityReading{_report, _received};
  }
}

void PlaceView::Receive(const ResearchReport& _report, SimTime _received)
{
  // The latest of the research's reports: one sent earlier that arrives later changes nothing.
  if (!m_research.has_value() || m_research->report.asOf <= _report.asOf)
  {
    if (m_chronicle.has_value())
    {
      const OutpostReading* lab = FindOutpost(_report.outpost);
      m_chronicle->Compare(m_research.has_value() ? m_research->report : ResearchReport{}, _report,
                           lab != nullptr ? lab->report.body : BodyId{}, _received);
    }
    m_research = ResearchReading{_report, _received};
  }
}

void PlaceView::Receive(const RequestReport& _report, SimTime _received)
{
  // Each request is sent once, and a second report of it changes nothing, but for the one that says its
  // governor took it (D431), or home relieved it (D433).
  const auto reading = PlaceFor(m_requests, _report.request, [](const RequestReading& _held) { return _held.report.request; });
  if (reading == m_requests.end() || reading->report.request != _report.request)
  {
    m_requests.insert(reading, RequestReading{_report, _received, {}});
  }
  else if (IsAnsweredWithoutTheSeat(_report.about.answer) && !IsAnsweredWithoutTheSeat(reading->report.about.answer))
  {
    reading->report = _report;
    reading->told = _received;
  }
}

void RequestReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
  if (IsAnsweredWithoutTheSeat(report.about.answer))
  {
    told.Serialize(_archive);
  }
}

void PlaceView::SerializeRequests(NeuronCore::SaveArchive& _archive)
{
  if (SerializeItems(_archive, m_requests, REQUEST_READING_BYTES) && _archive.IsReading() &&
      !StrictlyRising(m_requests, [](const RequestReading& _reading) { return _reading.report.request; }))
  {
    _archive.Fail();
  }
}

const RequestReading* PlaceView::FindRequest(std::uint32_t _request) const noexcept
{
  const auto found = std::ranges::lower_bound(m_requests, _request, {}, [](const RequestReading& _held) { return _held.report.request; });
  return found != m_requests.end() && found->report.request == _request ? &*found : nullptr;
}

void PlaceView::Receive(const RaidSourceReport& _report, SimTime _received)
{
  // A later raid shows it again: what was seen last is kept, and when it was first heard of.
  const auto reading = PlaceFor(m_raidSources, _report.body, [](const RaidSourceReading& _held) { return _held.report.body; });
  if (reading == m_raidSources.end() || reading->report.body != _report.body)
  {
    if (m_chronicle.has_value())
    {
      m_chronicle->Add({ChronicleKind::Traced, 0, 0, _report.body, _report.lit, _received});
    }
    m_raidSources.insert(reading, RaidSourceReading{_report, _received});
  }
  else if (reading->report.lit < _report.lit)
  {
    reading->report = _report;
  }
}

void RaidSourceReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void PlaceView::SerializeRaidSources(NeuronCore::SaveArchive& _archive)
{
  if (SerializeItems(_archive, m_raidSources, RAID_SOURCE_READING_BYTES) && _archive.IsReading() &&
      !StrictlyRising(m_raidSources, [](const RaidSourceReading& _reading) { return _reading.report.body; }))
  {
    _archive.Fail();
  }
}

const RaidSourceReading* PlaceView::FindRaidSource(BodyId _body) const noexcept
{
  const auto found = std::ranges::lower_bound(m_raidSources, _body, {}, [](const RaidSourceReading& _held) { return _held.report.body; });
  return found != m_raidSources.end() && found->report.body == _body ? &*found : nullptr;
}

void PlaceView::Receive(const DiscoveryReport& _report, SimTime _received)
{
  // Each record is kept as it was first heard: a second report of it changes nothing.
  const auto reading = PlaceFor(m_discoveries, _report.record, [](const DiscoveryReading& _held) { return _held.report.record; });
  if (reading == m_discoveries.end() || reading->report.record != _report.record)
  {
    if (m_chronicle.has_value())
    {
      m_chronicle->Add({ChronicleKind::Found, static_cast<std::uint8_t>(_report.record), 0, _report.body, _report.observed, _received});
    }
    m_discoveries.insert(reading, DiscoveryReading{_report, _received});
  }
}

void DiscoveryReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void PlaceView::SerializeDiscoveries(NeuronCore::SaveArchive& _archive)
{
  if (SerializeItems(_archive, m_discoveries, DISCOVERY_READING_BYTES) && _archive.IsReading() &&
      !StrictlyRising(m_discoveries, [](const DiscoveryReading& _reading) { return _reading.report.record; }))
  {
    _archive.Fail();
  }
}

bool PlaceView::KeepChronicle()
{
  if (m_chronicle.has_value())
  {
    return false;
  }
  Chronicle& chronicle = m_chronicle.emplace();
  for (const SurveyReading& survey : m_surveys)
  {
    chronicle.Add({ChronicleKind::Surveyed, 0, 0, survey.report.body, survey.report.surveyed, survey.received});
  }
  for (const RaidSourceReading& source : m_raidSources)
  {
    chronicle.Add({ChronicleKind::Traced, 0, 0, source.report.body, source.report.lit, source.received});
  }
  for (const DiscoveryReading& discovery : m_discoveries)
  {
    chronicle.Add({ChronicleKind::Found, static_cast<std::uint8_t>(discovery.report.record), 0, discovery.report.body,
                   discovery.report.observed, discovery.received});
  }
  for (const SettlementReading& settlement : m_settlements)
  {
    if (settlement.report.fight.has_value())
    {
      chronicle.Hear(settlement.report.settlement, *settlement.report.fight, settlement.received);
    }
  }
  for (const LastTransmissionReading& last : m_lastTransmissions)
  {
    chronicle.Hear(last.transmission, last.received);
  }
  for (const OrderRecord& record : m_orders)
  {
    for (const Expectation& mark : record.expected)
    {
      if (mark.heard.has_value() && record.order.operation.FliesTogether())
      {
        OperationReport report;
        report.moment = mark.moment;
        report.at = std::min(mark.at, *mark.heard);
        report.body = record.order.operation.target;
        report.lost = mark.lost;
        report.battle = mark.battle;
        chronicle.Hear(report, *mark.heard);
      }
    }
  }
  chronicle.Order();
  return true;
}

void PlaceView::SerializeChronicle(NeuronCore::SaveArchive& _archive)
{
  bool kept = m_chronicle.has_value();
  _archive.Value(kept);
  if (_archive.IsReading())
  {
    m_chronicle.reset();
    if (kept && _archive.IsGood())
    {
      m_chronicle.emplace();
    }
  }
  if (m_chronicle.has_value())
  {
    m_chronicle->Serialize(_archive);
  }
}

const DiscoveryReading* PlaceView::FindDiscovery(DiscoveryRecord _record) const noexcept
{
  const auto found =
    std::ranges::lower_bound(m_discoveries, _record, {}, [](const DiscoveryReading& _held) { return _held.report.record; });
  return found != m_discoveries.end() && found->report.record == _record ? &*found : nullptr;
}

void ResearchReading::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  received.Serialize(_archive);
}

void PlaceView::SerializeResearch(NeuronCore::SaveArchive& _archive)
{
  bool present = m_research.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    m_research.reset();
    if (present && _archive.IsGood())
    {
      m_research.emplace();
    }
  }
  if (m_research.has_value())
  {
    m_research->Serialize(_archive);
  }
}

const OpportunityReading* PlaceView::FindOpportunity(std::uint32_t _opportunity) const noexcept
{
  const auto found =
    std::ranges::lower_bound(m_opportunities, _opportunity, {}, [](const OpportunityReading& _held) { return _held.report.opportunity; });
  return found != m_opportunities.end() && found->report.opportunity == _opportunity ? &*found : nullptr;
}

const SurveyReading* PlaceView::FindSurvey(BodyId _body) const noexcept
{
  const auto found = std::ranges::lower_bound(m_surveys, _body, {}, [](const SurveyReading& _held) { return _held.report.body; });
  return found != m_surveys.end() && found->report.body == _body ? &*found : nullptr;
}

void PlaceView::Receive(const SituationReport& _report, SimTime _received)
{
  const auto key = [](const SituationReading& _held) { return std::pair{_held.report.region, _held.report.situation.id}; };
  const std::pair wanted{_report.region, _report.situation.id};
  const auto reading = PlaceFor(m_situations, wanted, key);
  if (reading == m_situations.end() || key(*reading) != wanted)
  {
    if (m_chronicle.has_value())
    {
      m_chronicle->Compare(nullptr, _report, _received);
    }
    m_situations.insert(reading, SituationReading{_report, _received});
    return;
  }
  // A report says more than the one before it: answered after opened, ended after answered.
  const Situation& held = reading->report.situation;
  const Situation& heard = _report.situation;
  const auto progress = [](const Situation& _situation)
  { return (_situation.ended.has_value() ? 2 : 0) + (_situation.applied.has_value() ? 1 : 0); };
  if (progress(held) <= progress(heard))
  {
    if (m_chronicle.has_value())
    {
      m_chronicle->Compare(&reading->report, _report, _received);
    }
    *reading = SituationReading{_report, _received};
  }
}

void PlaceView::Receive(const Summary& _summary, SimTime _received)
{
  for (const TrackReport& track : _summary.tracks)
  {
    Receive(track, _received);
  }
  for (const PoolReport& pool : _summary.pools)
  {
    Receive(pool, _summary.asOf, _received);
  }
}

void PlaceView::Receive(const OperationReport& _report, SimTime _received)
{
  const auto record = std::ranges::lower_bound(m_orders, _report.order, {}, [](const OrderRecord& _held) { return _held.order.id; });
  if (record != m_orders.end() && record->order.id == _report.order)
  {
    // The word fills the first open mark of its moment; a moment that was not expected, such as the
    // return after an engagement, is added as it is heard. Word that it could not be done fills the
    // marks after it too: nothing more is coming, and that is not silence.
    if (m_chronicle.has_value())
    {
      m_chronicle->Hear(_report, _received);
    }
    std::vector<Expectation>& marks = record->expected;
    auto mark =
      std::ranges::find_if(marks, [&](const Expectation& _mark) { return _mark.moment == _report.moment && !_mark.heard.has_value(); });
    if (mark == marks.end())
    {
      mark = marks.insert(std::ranges::upper_bound(marks, _report.moment, {}, &Expectation::moment),
                          Expectation{_report.moment, _report.at, _received, std::nullopt, false, false, std::nullopt});
    }
    mark->heard = _received;
    mark->failed = _report.failed;
    mark->lost = _report.lost;
    mark->battle = _report.battle;
    if (_report.failed)
    {
      for (auto later = mark + 1; later != marks.end(); ++later)
      {
        if (!later->heard.has_value())
        {
          later->heard = _received;
          later->failed = true;
          later->lost = _report.lost;
        }
      }
    }
  }

  if (_report.force.has_value())
  {
    Receive(*_report.force, _report.at, _received);
  }
  for (const Identification& identification : _report.seen)
  {
    Receive(identification, _received);
  }
}

const SettlementReading* PlaceView::FindSettlement(BodyId _settlement) const noexcept
{
  const auto reading =
    std::ranges::lower_bound(m_settlements, _settlement, {}, [](const SettlementReading& _held) { return _held.report.settlement; });
  return reading != m_settlements.end() && reading->report.settlement == _settlement ? &*reading : nullptr;
}

const IdentificationReading* PlaceView::FindIdentification(ForceId _contact) const noexcept
{
  const auto reading = std::ranges::lower_bound(m_identifications, _contact, {},
                                                [](const IdentificationReading& _held) { return _held.identification.contact; });
  return reading != m_identifications.end() && reading->identification.contact == _contact ? &*reading : nullptr;
}

const OrderRecord* PlaceView::FindOrder(std::uint64_t _order) const noexcept
{
  const auto record = std::ranges::lower_bound(m_orders, _order, {}, [](const OrderRecord& _held) { return _held.order.id; });
  return record != m_orders.end() && record->order.id == _order ? &*record : nullptr;
}

PlaceView::PlanKnown PlaceView::PlanOf(PlaceId _colony) const
{
  PlanKnown known = KnownOf(OrderKind::SetPlan, _colony);
  // The governor's own change stands until a plan of the seat's lands after it (D431).
  const RequestReading* last = nullptr;
  for (const RequestReading& reading : m_requests)
  {
    if (reading.report.about.answer == RequestAnswer::Taken && reading.report.about.region == _colony &&
        (last == nullptr || reading.report.taken >= last->report.taken))
    {
      last = &reading;
    }
  }
  if (last != nullptr && std::ranges::none_of(m_orders,
                                              [&](const OrderRecord& _record)
                                              {
                                                return _record.order.kind == OrderKind::SetPlan && _record.order.recipient == _colony &&
                                                       _record.resultKnown.has_value() && !_record.lapsed &&
                                                       _record.drafted.lands >= last->report.taken;
                                              }))
  {
    known.confirmed = last->report.plan;
  }
  return known;
}

bool PlaceView::CarriesColonyCargo(std::uint32_t _ship, const StarSystem& _system, BodyId _home) const
{
  return std::ranges::any_of(m_orders,
                             [&](const OrderRecord& _record)
                             {
                               const Order& order = _record.order;
                               return order.kind == OrderKind::SendShip && order.errand == ShipErrand::Found && order.ship == _ship &&
                                      !_record.lapsed && !_record.sendRefusal.has_value() && order.site.index < _system.BodyCount() &&
                                      _home.index < _system.BodyCount() && !_system.SameGroup(_home, order.site);
                             });
}

PlaceView::PlanKnown PlaceView::SupplyRuleOf(PlaceId _region) const
{
  return KnownOf(OrderKind::SetSupplyRule, _region);
}

PlaceView::GuardsKnown PlaceView::GuardOrdersOf(PlaceId _region) const
{
  GuardsKnown known;
  for (const OrderRecord& record : m_orders)
  {
    if (record.order.kind != OrderKind::SetGuardOrders || record.order.recipient != _region)
    {
      continue;
    }
    if (!record.resultKnown.has_value())
    {
      known.sent = record.order.guards;
    }
    else if (!record.lapsed)
    {
      known.inForce = record.order.guards;
      known.sent.reset();
    }
  }
  return known;
}

PlaceView::PlanKnown PlaceView::KnownOf(OrderKind _kind, PlaceId _recipient) const
{
  // The records are in the order of their ids, which is the order the plans were sent and land in.
  PlanKnown known;
  for (const OrderRecord& record : m_orders)
  {
    if (record.order.kind != _kind || record.order.recipient != _recipient)
    {
      continue;
    }
    if (!record.resultKnown.has_value())
    {
      known.sent = record.order.plan;
    }
    else if (!record.lapsed)
    {
      known.confirmed = record.order.plan;
      known.sent.reset();
    }
  }
  return known;
}

const ForceReading* PlaceView::FindForce(ForceId _force) const noexcept
{
  const auto reading = std::ranges::lower_bound(m_forces, _force, {}, [](const ForceReading& _held) { return _held.report.force; });
  return reading != m_forces.end() && reading->report.force == _force ? &*reading : nullptr;
}

void PlaceView::Receive(const TrackReport& _report, SimTime _received)
{
  auto track = std::ranges::lower_bound(m_tracks, _report.contact, {}, &Track::contact);
  if (track == m_tracks.end() || track->contact != _report.contact)
  {
    track = m_tracks.insert(track, Track{_report.contact, {}});
  }

  std::vector<TrackReading>& readings = track->readings;
  const auto bySensor = [](const TrackReading& _reading) { return _reading.report.sensor; };
  auto reading = std::ranges::lower_bound(readings, _report.sensor, {}, bySensor);
  if (reading == readings.end() || reading->report.sensor != _report.sensor)
  {
    readings.insert(reading, TrackReading{_report, _received});
    return;
  }
  if (reading->report.lightLeft <= _report.lightLeft)
  {
    *reading = TrackReading{_report, _received};
  }
}

const Track* PlaceView::Find(ForceId _contact) const noexcept
{
  const auto track = std::ranges::lower_bound(m_tracks, _contact, {}, &Track::contact);
  return track != m_tracks.end() && track->contact == _contact ? &*track : nullptr;
}

TrackAssessment PlaceView::Assess(const Track& _track, SimTime _at, const StarSystem& _system) const
{
  return AssessTrack(_track.Current().report, _at, _system, m_cover);
}

void PlaceView::Serialize(NeuronCore::SaveArchive& _archive)
{
  std::uint64_t coverCount = m_cover.size();
  _archive.Count(coverCount, COVER_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_cover.assign(static_cast<std::size_t>(coverCount), SensorCover{});
  }
  for (SensorCover& sensor : m_cover)
  {
    _archive.Value(sensor.body.index);
    _archive.Value(sensor.reach.hardBurnMeters);
    _archive.Value(sensor.reach.lowBurnMeters);
    _archive.Value(sensor.reach.coastingMeters);
  }

  std::uint64_t trackCount = m_tracks.size();
  _archive.Count(trackCount, TRACK_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_tracks.assign(static_cast<std::size_t>(trackCount), Track{});
  }
  for (Track& track : m_tracks)
  {
    track.Serialize(_archive);
  }

  // A view this code saved holds its tracks in the order of their contacts, each with at least one
  // reading, in the order of their sensors and each about that contact.
  if (_archive.IsReading() && _archive.IsGood())
  {
    const bool ordered =
      std::ranges::adjacent_find(m_tracks, [](const Track& _a, const Track& _b) { return _a.contact >= _b.contact; }) == m_tracks.end();
    const bool wellFormed = std::ranges::all_of(
      m_tracks,
      [](const Track& _track)
      {
        const auto& readings = _track.readings;
        const auto outOfOrder = [](const TrackReading& _a, const TrackReading& _b) { return _a.report.sensor >= _b.report.sensor; };
        return !readings.empty() && std::ranges::adjacent_find(readings, outOfOrder) == readings.end() &&
               std::ranges::all_of(readings, [&_track](const TrackReading& _reading) { return _reading.report.contact == _track.contact; });
      });
    if (!ordered || !wellFormed)
    {
      _archive.Fail();
      return;
    }
  }

  if (!SerializeItems(_archive, m_orders, ORDER_RECORD_BYTES) || !SerializeItems(_archive, m_forces, FORCE_READING_BYTES) ||
      !SerializeItems(_archive, m_pools, POOL_READING_BYTES) ||
      !SerializeItems(_archive, m_lastTransmissions, LAST_TRANSMISSION_READING_BYTES) ||
      !SerializeItems(_archive, m_settlements, SETTLEMENT_READING_BYTES) ||
      !SerializeItems(_archive, m_identifications, IDENTIFICATION_READING_BYTES) ||
      !SerializeItems(_archive, m_situations, SITUATION_READING_BYTES) || !SerializeItems(_archive, m_outposts, OUTPOST_READING_BYTES) ||
      !SerializeItems(_archive, m_surveys, SURVEY_READING_BYTES) || !SerializeItems(_archive, m_opportunities, OPPORTUNITY_READING_BYTES))
  {
    return;
  }
  if (_archive.IsReading() && _archive.IsGood())
  {
    const bool ordered =
      StrictlyRising(m_orders, [](const OrderRecord& _record) { return _record.order.id; }) &&
      StrictlyRising(m_forces, [](const ForceReading& _reading) { return _reading.report.force; }) &&
      StrictlyRising(m_pools, [](const PoolReading& _reading) { return _reading.report.pool; }) &&
      StrictlyRising(m_settlements, [](const SettlementReading& _reading) { return _reading.report.settlement; }) &&
      StrictlyRising(m_identifications, [](const IdentificationReading& _reading) { return _reading.identification.contact; }) &&
      StrictlyRising(m_outposts, [](const OutpostReading& _reading) { return _reading.report.outpost; }) &&
      StrictlyRising(m_situations,
                     [](const SituationReading& _reading) { return std::pair{_reading.report.region, _reading.report.situation.id}; }) &&
      StrictlyRising(m_surveys, [](const SurveyReading& _reading) { return _reading.report.body; }) &&
      StrictlyRising(m_opportunities, [](const OpportunityReading& _reading) { return _reading.report.opportunity; });
    if (!ordered)
    {
      _archive.Fail();
    }
  }
}

} // namespace CommonLogic
