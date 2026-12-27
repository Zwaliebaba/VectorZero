#include "pch.h"

#include "RunRecorder.h"

#include "Colony.h"
#include "Convoy.h"
#include "FirstSession.h"
#include "Module.h"
#include "Outpost.h"
#include "Ship.h"
#include "ShipKind.h"
#include "Report.h"
#include "ResearchTree.h"
#include "Sensing.h"
#include "Settlement.h"
#include "Temperament.h"
#include "Track.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace GameLogic
{

namespace
{

[[nodiscard]] std::string BodyName(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body)
{
  return _body.index < _system.BodyCount() ? _system.BodyAt(_body).name : std::format("body {}", _body.index);
}

[[nodiscard]] std::string_view BrightnessWord(CommonLogic::Brightness _brightness) noexcept
{
  switch (_brightness)
  {
  case CommonLogic::Brightness::Coasting:
    return "coasting";
  case CommonLogic::Brightness::LowBurn:
    return "burning low";
  case CommonLogic::Brightness::HardBurn:
    return "burning hard";
  }
  return "?";
}

/// A record of the missing radio, by its key.
[[nodiscard]] std::string_view DiscoveryWord(CommonLogic::DiscoveryRecord _record) noexcept
{
  switch (_record)
  {
  case CommonLogic::DiscoveryRecord::Mount:
    return "the radio's mount";
  case CommonLogic::DiscoveryRecord::Signal:
    return "the radio's signal";
  case CommonLogic::DiscoveryRecord::Crate:
    return "the radio's crate";
  case CommonLogic::DiscoveryRecord::Pad:
    return "the radio's landing pad";
  case CommonLogic::DiscoveryRecord::Hull:
    return "the radio's dark hull";
  case CommonLogic::DiscoveryRecord::Tally:
    return "the raiders' tallies";
  case CommonLogic::DiscoveryRecord::Door:
    return "the door";
  case CommonLogic::DiscoveryRecord::Threshold:
    return "the door's threshold";
  case CommonLogic::DiscoveryRecord::Minute:
    return "the minute's silence";
  case CommonLogic::DiscoveryRecord::Drill:
    return "drill nine";
  case CommonLogic::DiscoveryRecord::Half:
    return "the trader's word";
  case CommonLogic::DiscoveryRecord::Shelter:
    return "the shelter";
  case CommonLogic::DiscoveryRecord::Notebook:
    return "the shelter's notebook";
  }
  return "?";
}

[[nodiscard]] std::string_view MomentWord(CommonLogic::OperationMoment _moment) noexcept
{
  switch (_moment)
  {
  case CommonLogic::OperationMoment::Leaves:
    return "leaves";
  case CommonLogic::OperationMoment::TurnsRound:
    return "turns round";
  case CommonLogic::OperationMoment::Arrives:
    return "arrives";
  case CommonLogic::OperationMoment::Acts:
    return "acts";
  case CommonLogic::OperationMoment::Returns:
    return "is back";
  }
  return "?";
}

/// Kinds of event that are part of the true course of events whether they sent a message or not.
[[nodiscard]] bool AlwaysRecorded(EventKind _kind) noexcept
{
  switch (_kind)
  {
  case EventKind::ForceArrives:
  case EventKind::SiegeFalls:
  case EventKind::Scuttle:
  case EventKind::ConvoyDeparts:
  case EventKind::ConvoyArrives:
  case EventKind::OperationStep:
  case EventKind::BuildDone:
  case EventKind::ModuleBuilt:
  case EventKind::ShipBuilt:
  case EventKind::ShipArrives:
  case EventKind::FoundingDone:
  case EventKind::InspectionDone:
  case EventKind::ResearchDone:
  case EventKind::PoolEmpty:
    return true;
  default:
    return false;
  }
}

/// Where an event happened, and what it was, from the universe as it is just after it fired.
[[nodiscard]] std::pair<std::string, std::string> Describe(const Universe& _universe, const Event& _event)
{
  const World& world = _universe.Truth();
  const CommonLogic::StarSystem& system = world.System();
  switch (_event.kind)
  {
  case EventKind::ForceArrives:
    if (_event.subject < world.ForceCount())
    {
      const Force& force = world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(_event.subject)});
      return {BodyName(system, force.body), std::format("force {} of {}, {} points", _event.subject,
                                                        world.IsRaider(force.empire) ? "the raiders" : "the empire", force.strengthPoints)};
    }
    break;
  case EventKind::SiegeFalls:
  case EventKind::Scuttle:
  case EventKind::OutputResumes:
    if (_event.subject < world.Settlements().size())
    {
      const Settlement& settlement = world.Settlements()[_event.subject];
      return {BodyName(system, settlement.body), std::format("settlement {}", _event.subject)};
    }
    break;
  case EventKind::ConvoyDeparts:
  case EventKind::ConvoyArrives:
    if (_event.subject < _universe.Convoys().size())
    {
      const Convoy& convoy = _universe.Convoys()[_event.subject];
      return {BodyName(system, _event.kind == EventKind::ConvoyDeparts ? convoy.from : convoy.to),
              std::format("convoy {}, {} to {}, cargo {} tenths", _event.subject, BodyName(system, convoy.from),
                          BodyName(system, convoy.to), convoy.cargoTenths)};
    }
    break;
  case EventKind::MessageDelivery:
    if (_event.subject < world.PlaceCount())
    {
      return {BodyName(system, world.PlaceAt(CommonLogic::PlaceId{static_cast<std::uint16_t>(_event.subject)}).body),
              std::format("message {} reached place {}", _event.value, _event.subject)};
    }
    break;
  case EventKind::ModuleBuilt:
    if (const std::optional<ModuleBuiltValue> built = ModuleBuiltValue::Decode(_event.value);
        _event.subject < _universe.Outposts().size() && built.has_value())
    {
      // The level of the module built: of a works, the one on its site (D392).
      const Outpost& outpost = _universe.Outposts()[_event.subject];
      const std::int32_t site = outpost.BuildSite(built->kind, built->site);
      const std::int32_t level = site == NO_SITE ? outpost.Level(built->kind) : outpost.State().LevelAt(site);
      return {BodyName(system, world.SettlementAt(outpost.SettlementOf()).body),
              std::format("outpost {}: {} {} built", _event.subject, CommonLogic::ModuleName(built->kind), level)};
    }
    break;
  case EventKind::ShipBuilt:
    if (_event.subject < _universe.Outposts().size() && _event.value >= 0 && _event.value < CommonLogic::SHIP_KIND_COUNT)
    {
      const Outpost& outpost = _universe.Outposts()[_event.subject];
      return {BodyName(system, world.SettlementAt(outpost.SettlementOf()).body),
              std::format("outpost {}: {} built", _event.subject, CommonLogic::ShipName(static_cast<CommonLogic::ShipKind>(_event.value)))};
    }
    if (_event.subject < _universe.Outposts().size() && _event.value < 0)
    {
      // A batch of parts carries its count, negated (C-66).
      const Outpost& outpost = _universe.Outposts()[_event.subject];
      return {BodyName(system, world.SettlementAt(outpost.SettlementOf()).body),
              std::format("outpost {}: {} parts made", _event.subject, -_event.value)};
    }
    break;
  case EventKind::ShipArrives:
  case EventKind::FoundingDone:
    if (_event.subject < _universe.Ships().size())
    {
      const Ship& ship = _universe.Ships()[_event.subject];
      const bool founded = ship.state == ShipState::Gone && ship.kind == CommonLogic::ShipKind::Settler;
      // A colony founded under the charter names its governor's temperament (SB.3).
      const auto colony =
        std::ranges::find_if(_universe.Colonies(), [&](const Colony& _colony)
                             { return world.SettlementAt(_universe.Outposts()[_colony.outpost].SettlementOf()).body == ship.body; });
      const std::string done = !founded ? std::string("could not found")
                               : colony != _universe.Colonies().end()
                                 ? std::format("founded a colony, under a {} governor", CommonLogic::TemperamentWord(colony->temperament))
                                 : std::string("founded a settlement");
      return {BodyName(system, ship.body), std::format("ship {}, {}, {}", _event.subject, CommonLogic::ShipName(ship.kind),
                                                       _event.kind == EventKind::ShipArrives ? "arrived" : done)};
    }
    break;
  case EventKind::BuoyLooks:
    if (_event.subject < _universe.Ships().size())
    {
      const Ship& ship = _universe.Ships()[_event.subject];
      return {BodyName(system, ship.body), std::format("ship {}, {}, {}", _event.subject, CommonLogic::ShipName(ship.kind),
                                                       ship.state == ShipState::Watching ? "looked" : "ended its watch")};
    }
    break;
  case EventKind::InspectionDone:
    if (_event.subject < _universe.Ships().size())
    {
      const Ship& ship = _universe.Ships()[_event.subject];
      return {BodyName(system, ship.body), std::format("ship {}, {}, {}", _event.subject, CommonLogic::ShipName(ship.kind),
                                                       ship.state == ShipState::Docked ? "inspected its site" : "was lost at its site")};
    }
    break;
  case EventKind::ResearchDone:
    if (_event.subject <= UINT8_MAX && _event.value >= 0 && _event.value < CommonLogic::RESEARCH_ITEM_COUNT)
    {
      const CommonLogic::EmpireId empire{static_cast<std::uint8_t>(_event.subject)};
      const auto item = static_cast<CommonLogic::ResearchItem>(_event.value);
      const std::optional<std::uint32_t> home = _universe.HomeOutpostOf(empire);
      return {home.has_value() ? BodyName(system, world.SettlementAt(_universe.Outposts()[*home].SettlementOf()).body) : std::string(),
              std::format("empire {}: {} researched", _event.subject, CommonLogic::ResearchName(item))};
    }
    break;
  default:
    break;
  }
  return {std::string(), std::format("subject {}, value {}", _event.subject, _event.value)};
}

} // namespace

RunRecorder::RunRecorder(std::int32_t _delayScaleHundredths, CommonLogic::SimDuration _startSinceMonday, std::uint64_t _firstMessage,
                         LandsAt _landsAt, std::vector<std::pair<CommonLogic::PlaceId, std::string>> _regionNames)
  : m_delayScaleHundredths(_delayScaleHundredths),
    m_startSinceMonday(_startSinceMonday),
    m_firstMessage(_firstMessage),
    m_landsAt(std::move(_landsAt)),
    m_regionNames(std::move(_regionNames))
{
  m_released.delayScaleHundredths = _delayScaleHundredths;
  m_unwritten.delayScaleHundredths = _delayScaleHundredths;
  m_released.startSinceMonday = _startSinceMonday;
  m_unwritten.startSinceMonday = _startSinceMonday;
}

void RunRecorder::EventBegins() noexcept
{
  m_inEvent = true;
  m_told.clear();
}

void RunRecorder::CheckMilestones(const Universe& _universe, CommonLogic::SimTime _now)
{
  if (!m_milestonesOf.has_value())
  {
    return;
  }
  const Watched watched = *m_milestonesOf;
  if (!m_firstSessionFound)
  {
    if (std::optional<CommonLogic::MilestoneRecord> reached = FirstSessionAt(_universe, watched.seat, watched.empire, _now);
        reached.has_value())
    {
      m_firstSessionFound = true;
      Reached(std::move(*reached));
    }
  }
  // The day the colony was founded, which G1B reads (SB.12, ADR-038): where, and its governor's
  // temperament, at the moment it was founded.
  if (!m_colonyFound)
  {
    const World& world = _universe.Truth();
    for (const Colony& colony : _universe.Colonies())
    {
      if (world.PlaceAt(colony.region).empire == watched.empire)
      {
        m_colonyFound = true;
        Reached({"colony-founded", colony.founded,
                 std::format("{}, under a {} governor", BodyName(world.System(), world.PlaceAt(colony.region).body),
                             CommonLogic::TemperamentWord(colony.temperament))});
        break;
      }
    }
  }
}

void RunRecorder::Reached(CommonLogic::MilestoneRecord _milestone)
{
  m_released.milestones.push_back(_milestone);
  m_unwritten.milestones.push_back(std::move(_milestone));
}

void RunRecorder::EventEnds(const Universe& _universe, const Event& _event)
{
  m_inEvent = false;
  CheckMilestones(_universe, _event.time);
  if (!m_told.empty() || AlwaysRecorded(_event.kind))
  {
    auto [where, detail] = Describe(_universe, _event);
    CommonLogic::TrueEventRecord record;
    record.at = _event.time;
    record.kind = EventWord(_event.kind);
    record.where = std::move(where);
    record.detail = std::move(detail);
    record.told = std::exchange(m_told, {});
    Emit(std::move(record));
  }
  for (CommonLogic::TrueEventRecord& line : std::exchange(m_after, {}))
  {
    Emit(std::move(line));
  }
}

void RunRecorder::GovernorReplaced(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, CommonLogic::Temperament _from,
                                   CommonLogic::Temperament _to, CommonLogic::ShipKind _ship, CommonLogic::SimTime _now)
{
  CommonLogic::TrueEventRecord record;
  record.at = _now;
  record.kind = "governor-replaced";
  record.where = BodyName(_system, _body);
  std::string ship(CommonLogic::ShipName(_ship));
  if (!ship.empty())
  {
    ship[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(ship[0])));
  }
  record.detail = std::format("a {} governor takes the colony from a {} one, landed by the {}", CommonLogic::TemperamentWord(_to),
                              CommonLogic::TemperamentWord(_from), ship);
  if (m_inEvent)
  {
    m_after.push_back(std::move(record));
    return;
  }
  Emit(std::move(record));
}

void RunRecorder::MessageSent(const CommonLogic::Message& _message, const CommonLogic::StarSystem& _system)
{
  if (m_inEvent)
  {
    m_told.push_back(_message.id);
    return;
  }
  // Sent outside any event: an order the seat sends, which is its own line.
  CommonLogic::TrueEventRecord record;
  record.at = _message.emitted;
  record.kind = std::holds_alternative<CommonLogic::Order>(_message.payload) ? "order-sent" : "sent";
  record.detail = DescribeMessage(_message.payload, _system, m_startSinceMonday);
  record.told = {_message.id};
  Emit(std::move(record));
}

void RunRecorder::Believed(const CommonLogic::Message& _message, CommonLogic::SimTime _received, const CommonLogic::StarSystem& _system)
{
  if (_message.id < m_firstMessage)
  {
    return; // sent before the recorder began, so no event of Events.log sent it
  }
  CommonLogic::BeliefRecord belief{_received, _message.id, DescribeMessage(_message.payload, _system, m_startSinceMonday)};
  m_released.beliefs.push_back(belief);
  m_unwritten.beliefs.push_back(std::move(belief));

  for (HeldChoice& held : m_held)
  {
    if (!held.waitingForBelief || _message.id < held.firstMessage || _message.id >= held.endMessage)
    {
      continue;
    }
    held.waitingForBelief = false;
    held.record.message = _message.id;
    if (held.actBy.has_value() && m_landsAt)
    {
      held.record.orderInTime = m_landsAt(held.region, _received) <= *held.actBy;
    }
  }
  Release();
}

void RunRecorder::DoctrineDecided(CommonLogic::PlaceId _region, const CommonLogic::Situation& _situation, CommonLogic::Response _response,
                                  bool _standingWasDefault, CommonLogic::SimTime _now, std::uint64_t _firstMessage,
                                  std::uint64_t _endMessage)
{
  if (_endMessage <= _firstMessage)
  {
    return; // no seat was told, so no seat can believe it
  }
  HeldChoice held;
  held.record.at = _now;
  held.record.region = RegionName(_region);
  held.record.situation = _situation.about.kind;
  held.record.situationId = _situation.id;
  held.record.choice = CommonLogic::ResponseWord(_response);
  held.record.origin = CommonLogic::ChoiceOrigin::Report;
  held.record.maker = CommonLogic::ChoiceMaker::Doctrine;
  if (_situation.actBy.has_value())
  {
    held.record.window = *_situation.actBy - _situation.opened;
    // With no delay the report is here as the situation opens, and an order lands at once.
    held.record.orderInTimeWithoutDelay = _situation.opened <= *_situation.actBy;
  }
  held.record.standingWasDefault = _standingWasDefault;
  held.record.delayScaleHundredths = m_delayScaleHundredths;
  held.waitingForBelief = true;
  held.firstMessage = _firstMessage;
  held.endMessage = _endMessage;
  held.region = _region;
  held.actBy = _situation.actBy;
  m_held.push_back(std::move(held));
}

void RunRecorder::ChosenInPerson(CommonLogic::ChoiceRecord _choice)
{
  _choice.maker = CommonLogic::ChoiceMaker::InPerson;
  _choice.delayScaleHundredths = m_delayScaleHundredths;
  HeldChoice held;
  held.record = std::move(_choice);
  m_held.push_back(std::move(held));
  Release();
}

void RunRecorder::OrderSent(CommonLogic::SentOrderRecord _order)
{
  _order.delayScaleHundredths = m_delayScaleHundredths;
  m_released.orders.push_back(_order);
  m_unwritten.orders.push_back(_order);
}

std::string RunRecorder::RegionName(CommonLogic::PlaceId _region) const
{
  const auto found = std::ranges::find(m_regionNames, _region, &std::pair<CommonLogic::PlaceId, std::string>::first);
  return found != m_regionNames.end() ? found->second : std::format("region {}", _region.index);
}

void RunRecorder::NameRegion(CommonLogic::PlaceId _region, std::string _name)
{
  if (std::ranges::find(m_regionNames, _region, &std::pair<CommonLogic::PlaceId, std::string>::first) == m_regionNames.end())
  {
    m_regionNames.emplace_back(_region, std::move(_name));
  }
}

void RunRecorder::ContinueAfter(std::uint64_t _lastId)
{
  if (m_taken)
  {
    return;
  }
  for (CommonLogic::TrueEventRecord& event : m_unwritten.events)
  {
    event.id += _lastId;
  }
  for (CommonLogic::TrueEventRecord& event : m_released.events)
  {
    event.id += _lastId;
  }
  m_nextEventId += _lastId;
}

CommonLogic::RunLogs RunRecorder::TakeUnwritten()
{
  m_taken = true;
  CommonLogic::RunLogs fresh;
  fresh.delayScaleHundredths = m_delayScaleHundredths;
  fresh.startSinceMonday = m_startSinceMonday;
  return std::exchange(m_unwritten, std::move(fresh));
}

void RunRecorder::Release()
{
  // In order of time; a choice waiting for its report holds back every choice after it.
  std::ranges::stable_sort(m_held, {}, [](const HeldChoice& _held) { return _held.record.at; });
  std::size_t released = 0;
  while (released < m_held.size() && !m_held[released].waitingForBelief)
  {
    m_released.choices.push_back(m_held[released].record);
    m_unwritten.choices.push_back(m_held[released].record);
    ++released;
  }
  m_held.erase(m_held.begin(), m_held.begin() + static_cast<std::ptrdiff_t>(released));
}

void RunRecorder::Emit(CommonLogic::TrueEventRecord _event)
{
  _event.id = m_nextEventId++;
  m_released.events.push_back(_event);
  m_unwritten.events.push_back(std::move(_event));
}

std::string DescribeMessage(const CommonLogic::MessagePayload& _payload, const CommonLogic::StarSystem& _system,
                            CommonLogic::SimDuration _startSinceMonday)
{
  const auto runTime = [_startSinceMonday](CommonLogic::SimTime _time) { return CommonLogic::FormatRunTime(_time, _startSinceMonday); };
  if (const auto* track = std::get_if<CommonLogic::TrackReport>(&_payload); track != nullptr)
  {
    return track->inView ? std::format("contact {} seen, {}, its light left {}", track->contact.index, BrightnessWord(track->brightness),
                                       runTime(track->lightLeft))
                         : std::format("contact {} lost to view, its light left {}", track->contact.index, runTime(track->lightLeft));
  }
  if (const auto* order = std::get_if<CommonLogic::Order>(&_payload); order != nullptr)
  {
    return std::format("order {} sent to place {}", order->id, order->recipient.index);
  }
  if (const auto* acknowledged = std::get_if<CommonLogic::Acknowledgement>(&_payload); acknowledged != nullptr)
  {
    return std::format("order {} has landed", acknowledged->order);
  }
  if (const auto* detail = std::get_if<CommonLogic::DetailReport>(&_payload); detail != nullptr)
  {
    return std::format("detail for order {} as of {}: {} forces, {} stores", detail->order, runTime(detail->asOf), detail->forces.size(),
                       detail->pools.size());
  }
  if (const auto* last = std::get_if<CommonLogic::LastTransmission>(&_payload); last != nullptr)
  {
    return std::format("{} {} at {}: {} points came, {} materials and {} propellant tenths taken", BodyName(_system, last->settlement),
                       last->plundered ? "was plundered" : (last->scuttled ? "was scuttled" : "fell"), runTime(last->fell),
                       last->attackerPoints, last->materialsTakenTenths, last->propellantTakenTenths);
  }
  if (const auto* result = std::get_if<CommonLogic::OrderResult>(&_payload); result != nullptr)
  {
    return std::format("order {} {}", result->order, result->lapsed ? "lapsed" : "is done");
  }
  if (const auto* settlement = std::get_if<CommonLogic::SettlementReport>(&_payload); settlement != nullptr)
  {
    std::string fight;
    if (settlement->fight.has_value())
    {
      const CommonLogic::SettlementFight& met = *settlement->fight;
      fight = std::format("; guard {} to {}, walls {} to {}, raiders {} to {}, {}", met.guardPoints, met.guardLeft, met.wallPoints,
                          met.wallsLeft, met.raiderPoints, met.raidersLeft, met.held ? "held" : "not held");
    }
    return std::format(
      "{} as of {}: {}, {} contacts counted at {} points{}{}", BodyName(_system, settlement->settlement), runTime(settlement->at),
      settlement->siegeSince.has_value() ? "besieged since " + runTime(*settlement->siegeSince) : std::string("not besieged"),
      settlement->contacts.size(), settlement->contactPoints, settlement->fought ? ", fought" : "", fight);
  }
  if (const auto* identification = std::get_if<CommonLogic::Identification>(&_payload); identification != nullptr)
  {
    return std::format("contact {} is of empire {}, {} points", identification->contact.index, identification->empire.index,
                       identification->strengthPoints);
  }
  if (const auto* report = std::get_if<CommonLogic::SituationReport>(&_payload); report != nullptr)
  {
    const CommonLogic::Situation& situation = report->situation;
    std::string text = std::format("region {} situation {}: {} about {}", report->region.index, situation.id,
                                   CommonLogic::SituationWord(situation.about.kind), situation.about.subject);
    if (situation.applied.has_value())
    {
      text += std::format(", {} {}", situation.byOrder ? "ordered" : "doctrine applied", CommonLogic::ResponseWord(*situation.applied));
    }
    if (situation.actBy.has_value())
    {
      text += ", act by " + runTime(*situation.actBy);
    }
    if (situation.ended.has_value())
    {
      text += ", ended " + runTime(*situation.ended);
    }
    return text;
  }
  if (const auto* summary = std::get_if<CommonLogic::Summary>(&_payload); summary != nullptr)
  {
    return std::format("summary as of {}: {} tracks, {} stores", runTime(summary->asOf), summary->tracks.size(), summary->pools.size());
  }
  if (const auto* survey = std::get_if<CommonLogic::SurveyReport>(&_payload); survey != nullptr)
  {
    return std::format("{} surveyed at {}{}{}", BodyName(_system, survey->body), runTime(survey->surveyed),
                       survey->settledBy.has_value() ? std::format(", settled by empire {}", survey->settledBy->index) : std::string(),
                       survey->guardPoints.has_value()
                         ? std::format(", guard {}{}", *survey->guardPoints, survey->by == CommonLogic::Surveyor::Ship ? ", ship lost" : "")
                         : std::string());
  }
  if (const auto* source = std::get_if<CommonLogic::RaidSourceReport>(&_payload); source != nullptr)
  {
    return std::format("contact {} lit its drive at {} at {}", source->contact.index, BodyName(_system, source->body),
                       runTime(source->lit));
  }
  if (const auto* discovery = std::get_if<CommonLogic::DiscoveryReport>(&_payload); discovery != nullptr)
  {
    return std::format("{} found at {} at {}", DiscoveryWord(discovery->record), BodyName(_system, discovery->body),
                       runTime(discovery->observed));
  }
  if (const auto* opportunity = std::get_if<CommonLogic::OpportunityReport>(&_payload); opportunity != nullptr)
  {
    return std::format("opportunity {}: kind {}, state {}{}", opportunity->opportunity, static_cast<int>(opportunity->offer.kind),
                       static_cast<int>(opportunity->offer.state),
                       opportunity->trade.has_value() ? (opportunity->trade->traded ? ", traded" : ", nothing traded") : "");
  }
  if (const auto* research = std::get_if<CommonLogic::ResearchReport>(&_payload); research != nullptr)
  {
    std::string queue;
    for (const CommonLogic::QueuedResearchReport& queued : research->queue)
    {
      queue += std::format("{}{}{}", queue.empty() ? "" : ", ", CommonLogic::ResearchName(queued.item),
                           queued.done.has_value() ? " under way" : " waiting");
    }
    return std::format("research of empire {} as of {}: {}", research->empire.index, runTime(research->asOf),
                       queue.empty() ? std::string("nothing queued") : queue);
  }
  if (const auto* request = std::get_if<CommonLogic::RequestReport>(&_payload); request != nullptr)
  {
    return std::format("request {}: kind {} from region {}{}", request->request, static_cast<int>(request->about.kind),
                       request->about.region.index,
                       request->about.answer == CommonLogic::RequestAnswer::Taken      ? ", taken by its governor"
                       : request->about.answer == CommonLogic::RequestAnswer::Relieved ? ", relieved from home"
                                                                                       : "");
  }
  if (const auto* operation = std::get_if<CommonLogic::OperationReport>(&_payload); operation != nullptr)
  {
    return std::format("operation {} {} at {}{}{}", operation->order, MomentWord(operation->moment), BodyName(_system, operation->body),
                       operation->fought ? ", fought" : "",
                       operation->lost     ? ", lost"
                       : operation->failed ? ", could not"
                                           : "");
  }
  return "a message";
}

std::string_view EventWord(EventKind _kind) noexcept
{
  switch (_kind)
  {
  case EventKind::PoolDelivery:
    return "store-delivery";
  case EventKind::PoolRate:
    return "store-rate";
  case EventKind::PoolLow:
    return "store-low";
  case EventKind::PoolEmpty:
    return "store-empty";
  case EventKind::SensorSweep:
    return "sweep";
  case EventKind::MessageDelivery:
    return "delivery";
  case EventKind::OrderDone:
    return "order-done";
  case EventKind::ForceArrives:
    return "arrives";
  case EventKind::SiegeFalls:
    return "siege-falls";
  case EventKind::OutputResumes:
    return "output-resumes";
  case EventKind::ActBy:
    return "act-by";
  case EventKind::ResponseApplies:
    return "response-applies";
  case EventKind::Reassess:
    return "reassess";
  case EventKind::ShadowMeets:
    return "shadow-meets";
  case EventKind::ShadowReturns:
    return "shadow-returns";
  case EventKind::Scuttle:
    return "scuttle";
  case EventKind::ConvoyDeparts:
    return "convoy-departs";
  case EventKind::ConvoyArrives:
    return "convoy-arrives";
  case EventKind::RouteDue:
    return "route-due";
  case EventKind::Summary:
    return "summary";
  case EventKind::TraderCalls:
    return "trader-calls";
  case EventKind::OperationStep:
    return "operation-step";
  case EventKind::BuildDone:
    return "build-done";
  case EventKind::ModuleBuilt:
    return "module-built";
  case EventKind::ShipBuilt:
    return "ship-built";
  case EventKind::ShipArrives:
    return "ship-arrives";
  case EventKind::FoundingDone:
    return "founding-done";
  case EventKind::GovernorLooks:
    return "governor-looks";
  case EventKind::RequestHeard:
    return "request-heard";
  case EventKind::ResearchDone:
    return "research-done";
  case EventKind::OpportunityArises:
    return "opportunity-arises";
  case EventKind::OpportunityOffered:
    return "opportunity-offered";
  case EventKind::OpportunityExpires:
    return "opportunity-expires";
  case EventKind::OpportunityAnswerLands:
    return "opportunity-answer-lands";
  case EventKind::GroundStep:
    return "ground-step";
  case EventKind::GroundMoveEnds:
    return "ground-move-ends";
  case EventKind::RunEnds:
    return "run-ends";
  case EventKind::RaidLaunch:
    return "raid-launch";
  case EventKind::RaiderBaseStands:
    return "raider-base-stands";
  case EventKind::InspectionDone:
    return "inspection-done";
  case EventKind::RequestTaken:
    return "request-taken";
  case EventKind::BuoyLooks:
    return "buoy-looks";
  case EventKind::ReliefHears:
    return "relief-hears";
  }
  return "?";
}

} // namespace GameLogic
