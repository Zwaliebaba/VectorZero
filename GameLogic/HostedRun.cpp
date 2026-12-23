#include "pch.h"

#include "HostedRun.h"

#include "Catalogue.h"
#include "Flight.h"
#include "GovernorRequest.h"
#include "Pool.h"
#include "RaidPlan.h"
#include "RequestDraft.h"
#include "RunLog.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "ShipKind.h"
#include "TemperamentPreset.h"
#include "World.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace GameLogic
{

namespace
{

/// The run of section 12 with the raids _raids asks for, drawn from _raidSeed, and its convoys: a
/// generated fortnight has them when ConvoysDue says so, and a run of one raid always.
[[nodiscard]] std::unique_ptr<RulersDesk> BuildDesk(std::int32_t _delayScaleHundredths, std::uint64_t _raidSeed, HostedRun::Raids _raids)
{
  auto desk = std::make_unique<RulersDesk>(MakeRulersDesk(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths));
  if (_raids != HostedRun::Raids::Fortnight || ConvoysDue(_raidSeed))
  {
    AddConvoys(*desk);
  }
  RaidPlan plan = GenerateRaidPlan(*desk, _raidSeed);
  if (_raids != HostedRun::Raids::Fortnight && plan.raids.size() > 1)
  {
    plan.raids.resize(1);
  }
  if (_raids == HostedRun::Raids::Drill)
  {
    // The raid is drawn against the convoys, as the one-raid run's is, so it is the same raid; the
    // drill's run is then built without them (ADR-023).
    desk = std::make_unique<RulersDesk>(MakeRulersDesk(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths));
  }
  static_cast<void>(ApplyRaidPlan(*desk, plan));
  return desk;
}

[[nodiscard]] std::string_view AimWord(CommonLogic::Aim _aim) noexcept
{
  switch (_aim)
  {
  case CommonLogic::Aim::Reinforce:
    return "reinforce";
  case CommonLogic::Aim::Strike:
    return "strike";
  case CommonLogic::Aim::Scout:
    return "scout";
  case CommonLogic::Aim::Found:
    return "found";
  case CommonLogic::Aim::Escort:
    return "escort";
  case CommonLogic::Aim::MoveTheSeat:
    return "move-the-seat";
  }
  return "?";
}

[[nodiscard]] std::string_view ResourceName(CommonLogic::Resource _resource) noexcept
{
  return _resource == CommonLogic::Resource::Materials ? "materials" : "propellant";
}

/// Tenths as a number with one decimal: "-12.5".
[[nodiscard]] std::string Tenths(std::int64_t _tenths)
{
  const std::int64_t magnitude = _tenths < 0 ? -_tenths : _tenths;
  return std::format("{}{}.{}", _tenths < 0 ? "-" : "", magnitude / 10, magnitude % 10);
}

} // namespace

HostedRun::HostedRun(Scenario _scenario)
{
  if (_scenario == Scenario::FirstWeek)
  {
    m_week = std::make_unique<FirstWeek>(MakeFirstWeek(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    m_brief = BriefOf(*m_week);
  }
  else
  {
    m_desk = BuildDesk(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, HOSTED_RUN_SEED, Raids::Fortnight);
    m_brief = BriefOf(*m_desk);
  }
  Attach();
}

bool HostedRun::Begin(std::int32_t _delayScaleHundredths, std::uint64_t _raidSeed, Raids _raids)
{
  if (_delayScaleHundredths < 0)
  {
    return false;
  }
  std::unique_ptr<RulersDesk> desk;
  try
  {
    desk = BuildDesk(_delayScaleHundredths, _raidSeed, _raids);
  }
  catch (const std::exception&)
  {
    // A raid of this seed cannot be flown (ApplyRaidPlan): the run in play goes on.
    return false;
  }
  m_brief = BriefOf(*desk);
  m_desk = std::move(desk);
  m_week.reset();
  Attach();
  return true;
}

bool HostedRun::BeginFirstWeek(std::int32_t _delayScaleHundredths)
{
  if (_delayScaleHundredths < 0)
  {
    return false;
  }
  std::unique_ptr<FirstWeek> week;
  try
  {
    week = std::make_unique<FirstWeek>(MakeFirstWeek(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths));
  }
  catch (const std::exception&)
  {
    return false;
  }
  m_brief = BriefOf(*week);
  m_week = std::move(week);
  m_desk.reset();
  Attach();
  return true;
}

void HostedRun::CatchUp(CommonLogic::SimTime _now)
{
  if (_now > Held().Now())
  {
    static_cast<void>(Held().AdvanceTo(_now));
  }
  // Stage B's Valen is told as stage A's until stage B starts (D248, ADR-063).
  m_brief.system = SeatSystemAt(Held().Truth().SystemOf(), Held().Now());
  LearnColonies();
}

void HostedRun::LearnColonies()
{
  // The desk's regions are all in its brief from the start; only the first week founds colonies.
  if (m_desk)
  {
    return;
  }
  const CommonLogic::PlaceView& view = View();
  const CommonLogic::StarSystem& system = Held().System();
  // The first outpost the seat hears of is its home base's, as the client reads it (SB.3), and no colony.
  const std::span<const CommonLogic::OutpostReading> outposts = view.Outposts();
  for (const CommonLogic::OutpostReading& reading : outposts.subspan(std::min<std::size_t>(1, outposts.size())))
  {
    const CommonLogic::PlaceId region = reading.report.region;
    const CommonLogic::BodyId body = reading.report.body;
    if (region == outposts.front().report.region ||
        std::ranges::find(m_brief.regions, region, &CommonLogic::BriefRegion::region) != m_brief.regions.end() ||
        body.index >= system.BodyCount())
    {
      continue;
    }
    // The temperament the seat chartered: its own last order that sent a settler to found there.
    CommonLogic::Temperament temperament = CommonLogic::Temperament::Steady;
    std::optional<CommonLogic::SimTime> chartered;
    for (const CommonLogic::OrderRecord& record : view.Orders())
    {
      const CommonLogic::Order& order = record.order;
      if (order.kind == CommonLogic::OrderKind::SendShip && order.errand == CommonLogic::ShipErrand::Found && order.site == body &&
          (!chartered.has_value() || order.sent >= *chartered))
      {
        chartered = order.sent;
        temperament = order.temperament;
      }
    }
    const CommonLogic::TemperamentPreset preset = CommonLogic::PresetOf(temperament);
    CommonLogic::BriefRegion colony;
    colony.region = region;
    colony.name = system.BodyAt(body).name;
    colony.governor = body;
    colony.settlements.push_back({body, CommonLogic::SettlementKind::Outpost});
    colony.doctrine = preset.doctrine;
    colony.odds = preset.odds;
    if (m_recorder != nullptr)
    {
      m_recorder->NameRegion(region, colony.name);
    }
    m_brief.regions.push_back(std::move(colony));
  }
}

CommonLogic::SeatLocation HostedRun::SeatNow() const
{
  return SeatLocationOf(Held(), Seat());
}

CommonLogic::SeatLocation SeatLocationOf(const RulersDesk& _desk)
{
  return SeatLocationOf(_desk.universe, _desk.seat);
}

CommonLogic::SeatLocation SeatLocationOf(const Universe& _universe, CommonLogic::SeatId _seat)
{
  const World& world = _universe.Truth();
  const Place& seat = world.PlaceAt(world.SeatPlace(_seat));
  if (!seat.aboard.has_value())
  {
    return {seat.body, std::nullopt};
  }
  const Force& ship = world.ForceAt(*seat.aboard);
  return {ship.body, ship.flight};
}

std::optional<CommonLogic::OrderMoments> HostedRun::Draft(const CommonLogic::OrderRequest& _request) const
{
  return Held().Draft(Seat(), _request);
}

std::optional<CommonLogic::OperationPreview> HostedRun::Preview(const CommonLogic::OrderRequest& _request) const
{
  return Held().PreviewOperation(Seat(), _request);
}

namespace
{

/// A request's kind as Choices.csv names it.
[[nodiscard]] std::string_view RequestKindWord(CommonLogic::RequestKind _kind) noexcept
{
  switch (_kind)
  {
  case CommonLogic::RequestKind::Reinforcements:
    return "reinforcements";
  case CommonLogic::RequestKind::Project:
    return "project";
  case CommonLogic::RequestKind::Goods:
    return "goods";
  case CommonLogic::RequestKind::Found:
    return "found";
  }
  return "request";
}

/// Whether _sent is the order _drafted: the fields a request's draft fills (DraftedOrderFor).
[[nodiscard]] bool SameDraft(const CommonLogic::OrderRequest& _sent, const CommonLogic::OrderRequest& _drafted) noexcept
{
  return _sent.kind == _drafted.kind && _sent.recipient == _drafted.recipient && _sent.ship == _drafted.ship &&
         _sent.site == _drafted.site && _sent.errand == _drafted.errand && _sent.plan == _drafted.plan &&
         _sent.cargoMaterialsTenths == _drafted.cargoMaterialsTenths && _sent.cargoPropellantTenths == _drafted.cargoPropellantTenths;
}

/// The orders _view's requests that no answer of the seat's names draft now, as the seat's rail drafts
/// them (ADR-061).
[[nodiscard]] std::vector<std::pair<std::uint32_t, CommonLogic::OrderRequest>>
UnansweredDrafts(const CommonLogic::PlaceView& _view, const CommonLogic::StarSystem& _system, CommonLogic::SimTime _now)
{
  std::vector<std::pair<std::uint32_t, CommonLogic::OrderRequest>> drafts;
  for (const CommonLogic::RequestReading& reading : _view.Requests())
  {
    const std::uint32_t request = reading.report.request;
    if (CommonLogic::StandingOf(_view, reading.report, _now) != CommonLogic::RequestStanding::Asks)
    {
      continue;
    }
    if (const std::optional<CommonLogic::OrderRequest> drafted = CommonLogic::DraftedOrderFor(reading.report, _view, _system, _now);
        drafted.has_value())
    {
      drafts.emplace_back(request, *drafted);
    }
  }
  return drafts;
}

} // namespace

std::optional<std::uint64_t> HostedRun::Submit(const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin _origin)
{
  const bool answer = _request.kind == CommonLogic::OrderKind::AnswerRequest;
  // What the requests draft before this order changes the view: the order that answers one is sent
  // just before its answer (SB.12).
  std::vector<std::pair<std::uint32_t, CommonLogic::OrderRequest>> drafts =
    answer ? std::vector<std::pair<std::uint32_t, CommonLogic::OrderRequest>>{} : UnansweredDrafts(View(), Held().System(), Now());
  const std::optional<CommonLogic::OrderMoments> drafted = Draft(_request);
  const std::optional<CommonLogic::ChoiceRecord> choice = InPersonChoice(_request, drafted, _origin);
  const CommonLogic::SimTime sentAt = Now();
  const std::optional<std::uint64_t> sent = Held().Submit(Seat(), _request);
  if (sent.has_value() && choice.has_value())
  {
    m_recorder->ChosenInPerson(*choice);
  }
  // The orders GameApp::DecisionsSent counts, each with what prompted it (C-01).
  if (sent.has_value() && _request.kind != CommonLogic::OrderKind::AskForDetail)
  {
    m_recorder->OrderSent({.at = sentAt, .kind = _request.kind, .origin = _origin, .order = *sent});
  }
  if (sent.has_value())
  {
    m_lastOrder = answer ? std::nullopt : std::optional<CommonLogic::OrderRequest>{_request};
    m_draftsBeforeLast = std::move(drafts);
    // A standing answer sent may be what completes D50's first session (SA.10).
    m_recorder->CheckMilestones(Held(), Held().Now());
  }
  return sent;
}

void HostedRun::Attach()
{
  std::vector<std::pair<CommonLogic::PlaceId, std::string>> names;
  names.reserve(m_brief.regions.size());
  for (const CommonLogic::BriefRegion& region : m_brief.regions)
  {
    names.emplace_back(region.region, region.name);
  }
  // The desk is on the heap and outlives the recorder, which it holds; the run itself may move.
  std::vector<std::pair<CommonLogic::PlaceId, CommonLogic::BodyId>> governors;
  governors.reserve(m_brief.regions.size());
  for (const CommonLogic::BriefRegion& region : m_brief.regions)
  {
    governors.emplace_back(region.region, region.governor);
  }
  const Universe* const universe = &Held();
  const CommonLogic::SeatId seat = Seat();
  RunRecorder::LandsAt lands = [universe, seat, governors](CommonLogic::PlaceId _region, CommonLogic::SimTime _sent)
  {
    const auto governor = std::ranges::find(governors, _region, &std::pair<CommonLogic::PlaceId, CommonLogic::BodyId>::first);
    if (governor == governors.end())
    {
      return _sent;
    }
    const CommonLogic::SeatLink link{SeatLocationOf(*universe, seat), governor->second, universe->DelayScaleHundredths()};
    return link.Lands(universe->System(), _sent);
  };
  m_recorder = std::make_unique<RunRecorder>(DelayScaleHundredths(), CommonLogic::RunStartSinceMonday(m_brief.system),
                                             Held().Truth().MessagesSent(), std::move(lands), std::move(names));
  Held().SetRecorder(m_recorder.get());
  m_lastOrder.reset();
  m_draftsBeforeLast.clear();
  // G0's moments are the first week's (SA.10, ADR-038).
  if (!m_desk)
  {
    m_recorder->WatchMilestones(seat, m_brief.empire);
  }
  m_logsContinued = false;
}

std::optional<CommonLogic::ChoiceRecord> HostedRun::InPersonChoice(const CommonLogic::OrderRequest& _request,
                                                                   const std::optional<CommonLogic::OrderMoments>& _drafted,
                                                                   CommonLogic::OrderOrigin _origin) const
{
  CommonLogic::ChoiceRecord choice;
  choice.at = Now();
  choice.region = m_recorder->RegionName(_request.recipient);
  const World& world = Held().Truth();
  switch (_request.kind)
  {
  case CommonLogic::OrderKind::Answer:
  {
    choice.origin = CommonLogic::ChoiceOrigin::Report;
    choice.situation = _request.premise.kind;
    choice.choice = CommonLogic::ResponseWord(_request.response);
    for (const CommonLogic::SituationReading& reading : View().Situations())
    {
      const CommonLogic::Situation& situation = reading.report.situation;
      if (reading.report.region != _request.recipient || !(situation.about == _request.premise))
      {
        continue;
      }
      choice.situationId = situation.id;
      if (situation.actBy.has_value())
      {
        choice.window = *situation.actBy - situation.opened;
        choice.orderInTimeWithoutDelay = Now() <= *situation.actBy;
        if (_drafted.has_value())
        {
          choice.orderInTime = _drafted->lands <= *situation.actBy;
        }
      }
    }
    break;
  }
  case CommonLogic::OrderKind::SetStandingAnswer:
    // Set from a situation's card it began there, and from a hint's sheet with the hint (C-01).
    choice.origin = CommonLogic::ChoiceOriginOf(_origin);
    choice.situation = CommonLogic::SituationOf(_request.response);
    choice.choice = CommonLogic::ResponseWord(_request.response);
    break;
  case CommonLogic::OrderKind::Operation:
  {
    // A founding a request's card sends began there (C-01).
    choice.origin = CommonLogic::ChoiceOriginOf(_origin);
    choice.choice = std::format("operation-{}", AimWord(_request.operation.aim));
    // An operation goes to a force's commander: the row names the force.
    if (const auto found = std::ranges::find(m_brief.forces, _request.recipient, &CommonLogic::BriefForce::command);
        found != m_brief.forces.end())
    {
      choice.region = found->name;
    }
    choice.thrustMilliG = _request.operation.thrustMilliG;
    for (const std::int32_t thrust : CommonLogic::OPERATION_THRUSTS_MILLI_G)
    {
      if (thrust != _request.operation.thrustMilliG)
      {
        choice.alternativeThrustsMilliG.push_back(thrust);
      }
    }
    break;
  }
  case CommonLogic::OrderKind::AnswerRequest:
  {
    // A request answered (SB.12, ADR-038): sent as its draft, altered, refused or granted. The row names
    // the colony by its body, which the seat's brief does not list.
    const CommonLogic::RequestReading* reading = View().FindRequest(_request.request);
    if (reading == nullptr)
    {
      return std::nullopt;
    }
    choice.origin = CommonLogic::ChoiceOrigin::Report;
    const CommonLogic::StarSystem& system = Held().System();
    if (reading->report.body.index < system.BodyCount())
    {
      choice.region = system.BodyAt(reading->report.body).name;
    }
    std::string_view word = "sent";
    switch (_request.answer)
    {
    case CommonLogic::RequestAnswer::Sent:
    {
      const auto draft =
        std::ranges::find(m_draftsBeforeLast, _request.request, &std::pair<std::uint32_t, CommonLogic::OrderRequest>::first);
      word = m_lastOrder.has_value() && draft != m_draftsBeforeLast.end() && SameDraft(*m_lastOrder, draft->second) ? "sent" : "altered";
      break;
    }
    case CommonLogic::RequestAnswer::Refused:
      word = "refused";
      break;
    case CommonLogic::RequestAnswer::Granted:
      word = "granted";
      break;
    case CommonLogic::RequestAnswer::None:
    case CommonLogic::RequestAnswer::Taken:    // the governor's own act (D431): the seat made no choice
    case CommonLogic::RequestAnswer::Relieved: // and home's standing order (D433)
      return std::nullopt;
    }
    choice.choice = std::format("request-{}-{}", RequestKindWord(reading->report.about.kind), word);
    break;
  }
  default:
    return std::nullopt;
  }
  if (choice.situation.has_value() && _request.recipient.index < world.PlaceCount())
  {
    choice.standingWasDefault =
      !world.PlaceAt(_request.recipient).doctrine.standing[static_cast<std::uint8_t>(*choice.situation)].has_value();
  }
  return choice;
}

namespace
{

/// The id of the last event in an Events.log, or 0 when there is none: the second field of its
/// last line, "#123".
/// Whether _path, a Milestones.csv, already has a row for _milestone.
[[nodiscard]] bool MilestoneWritten(const std::filesystem::path& _path, std::string_view _milestone)
{
  std::ifstream file(_path, std::ios::binary);
  std::string line;
  while (std::getline(file, line))
  {
    if (line.starts_with(_milestone) && line.size() > _milestone.size() && line[_milestone.size()] == ',')
    {
      return true;
    }
  }
  return false;
}

[[nodiscard]] std::uint64_t LastEventId(const std::filesystem::path& _path)
{
  std::ifstream file(_path, std::ios::binary);
  if (!file)
  {
    return 0;
  }
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  const std::size_t at = text.rfind("\t#");
  if (at == std::string::npos)
  {
    return 0;
  }
  std::uint64_t id = 0;
  for (std::size_t index = at + 2; index < text.size() && text[index] >= '0' && text[index] <= '9'; ++index)
  {
    id = id * 10 + static_cast<std::uint64_t>(text[index] - '0');
  }
  return id;
}

/// Appends _records to _path, one line each by _format with its times read from _startSinceMonday,
/// after _header when the file is new.
template <typename Records, typename Format>
[[nodiscard]] bool AppendLog(const std::filesystem::path& _path, std::string_view _header, const Records& _records, Format _format,
                             CommonLogic::SimDuration _startSinceMonday)
{
  std::error_code error;
  const bool exists = std::filesystem::exists(_path, error);
  if (exists && _records.empty())
  {
    return true;
  }
  std::string text;
  if (!exists)
  {
    text += _header;
    text += "\r\n";
  }
  for (const auto& record : _records)
  {
    text += _format(record, _startSinceMonday);
    text += "\r\n";
  }
  std::ofstream file(_path, std::ios::binary | std::ios::app);
  if (!file)
  {
    return false;
  }
  file.write(text.data(), static_cast<std::streamsize>(text.size()));
  return static_cast<bool>(file);
}

} // namespace

bool HostedRun::WriteLogs(const std::filesystem::path& _runFolder)
{
  if (!m_logsContinued)
  {
    m_recorder->ContinueAfter(LastEventId(_runFolder / EVENTS_FILE_NAME));
    m_logsContinued = true;
  }
  const CommonLogic::RunLogs logs = m_recorder->TakeUnwritten();
  const std::int32_t scale = DelayScaleHundredths();
  const bool choices =
    AppendLog(_runFolder / CHOICES_FILE_NAME, CommonLogic::ChoicesHeader(), logs.choices, CommonLogic::FormatChoice, logs.startSinceMonday);
  const bool events = AppendLog(_runFolder / EVENTS_FILE_NAME, CommonLogic::EventsHeader(scale), logs.events, CommonLogic::FormatTrueEvent,
                                logs.startSinceMonday);
  const bool beliefs = AppendLog(_runFolder / BELIEFS_FILE_NAME, CommonLogic::BeliefsHeader(scale), logs.beliefs, CommonLogic::FormatBelief,
                                 logs.startSinceMonday);
  const bool orders = AppendLog(_runFolder / CommonLogic::ORDERS_FILE_NAME, CommonLogic::OrdersHeader(), logs.orders,
                                CommonLogic::FormatSentOrder, logs.startSinceMonday);
  // A restored run finds its moments again: each is written once, the first time (SA.10).
  const std::filesystem::path milestonesPath = _runFolder / CommonLogic::MILESTONES_FILE_NAME;
  std::vector<CommonLogic::MilestoneRecord> milestones;
  for (const CommonLogic::MilestoneRecord& milestone : logs.milestones)
  {
    if (!MilestoneWritten(milestonesPath, milestone.milestone))
    {
      milestones.push_back(milestone);
    }
  }
  const bool reached =
    AppendLog(milestonesPath, CommonLogic::MilestonesHeader(), milestones, CommonLogic::FormatMilestone, logs.startSinceMonday);
  return choices && events && beliefs && orders && reached;
}

std::vector<std::byte> HostedRun::SaveBytes() const
{
  return Held().Save().Bytes();
}

bool HostedRun::Restore(std::vector<std::byte> _bytes, std::int32_t _delayScaleHundredths)
{
  std::optional<Universe> universe = LoadUniverse(std::move(_bytes), _delayScaleHundredths);
  if (!universe.has_value())
  {
    return false;
  }
  // A save of one scenario never becomes a run of the other (ADR-035): its star system says which.
  const CommonLogic::SystemKind system = universe->Truth().SystemOf();
  if (m_desk ? system != CommonLogic::SystemKind::Arden : !CommonLogic::IsValen(system))
  {
    return false;
  }
  // The ids of section 12's desk, and of the first week, are given out in the same order every time
  // each is built, so a fresh one names what the loaded universe holds
  // (HostedRunTests::TheDeskHandsOutItsIdsInAFixedOrder, TheFirstWeekHandsOutItsIdsInAFixedOrder).
  if (m_desk)
  {
    auto desk = std::make_unique<RulersDesk>(MakeRulersDesk(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths));
    desk->universe = std::move(*universe);
    m_brief = BriefOf(*desk);
    m_desk = std::move(desk);
  }
  else
  {
    // Made in the save's own layout: a stage-A save keeps Valen without Splint, whose raiders' base
    // is the body Splint is in a new run (ADR-063).
    auto week = std::make_unique<FirstWeek>(MakeFirstWeek(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths, system));
    week->universe = std::move(*universe);
    // A's save carries no raid on the colony: it gains B's (SB.10), and saves it from then on.
    if (week->universe.LoadedFormat() == STAGE_A_UNIVERSE_FORMAT)
    {
      static_cast<void>(CarryIntoStageB(*week, HOSTED_RUN_SEED));
    }
    // A save from before the raiders' bases were kept, or raided on, gains that, and saves it from then on.
    static_cast<void>(CarryIntoLaterBases(*week));
    // A save from before the sites of the missing radio were kept gains them too.
    static_cast<void>(CarryIntoDiscoveries(*week));
    static_cast<void>(CarryIntoChronicle(*week));
    // A request heard before governors took them is taken from now on too.
    week->universe.AwaitAnswers();
    m_brief = BriefOf(*week);
    m_week = std::move(week);
  }
  LearnColonies();
  Attach();
  return true;
}

void HostedRun::NoteMilestone(CommonLogic::MilestoneRecord _milestone)
{
  m_recorder->Reached(std::move(_milestone));
}

std::optional<CommonLogic::SystemKind> SavedSystem(std::vector<std::byte> _bytes)
{
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  const std::optional<Universe> universe = Universe::Load(archive);
  if (!universe.has_value())
  {
    return std::nullopt;
  }
  return universe->Truth().SystemOf();
}

std::optional<Universe> LoadUniverse(std::vector<std::byte> _bytes, std::int32_t _delayScaleHundredths)
{
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  std::optional<Universe> universe = Universe::Load(archive);
  if (!universe.has_value() || universe->DelayScaleHundredths() != _delayScaleHundredths)
  {
    return std::nullopt;
  }
  return universe;
}

bool HostedRun::RevealTruth(const std::filesystem::path& _runFolder) const
{
  std::ofstream file(_runFolder / TRUTH_FILE_NAME, std::ios::binary | std::ios::app);
  if (!file)
  {
    return false;
  }
  const std::string text = FormatTruth(Held());
  file.write(text.data(), static_cast<std::streamsize>(text.size()));
  return static_cast<bool>(file);
}

std::string FormatTruth(const Universe& _universe)
{
  const World& world = _universe.Truth();
  const CommonLogic::StarSystem& system = world.System();
  const auto name = [&](CommonLogic::BodyId _body) { return system.BodyAt(_body).name; };

  const CommonLogic::SimDuration start = CommonLogic::RunStartSinceMonday(world.SystemOf());
  const auto runTime = [start](CommonLogic::SimTime _time) { return CommonLogic::FormatRunTime(_time, start); };
  std::string text = std::format("# Truth at {}, delay scale {}\r\n", runTime(_universe.Now()), _universe.DelayScaleHundredths());
  for (std::size_t index = 0; index < world.ForceCount(); ++index)
  {
    const Force& force = world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(index)});
    text += std::format("force\t#{}\t{}\t{} points\t", index,
                        world.IsRaider(force.empire) ? "raiders" : "empire " + std::to_string(force.empire.index), force.strengthPoints);
    if (force.flight.has_value())
    {
      const CommonLogic::Flight& flight = *force.flight;
      text += std::format("flying {} to {} at {} milli-g, left {}, arrives {}", name(flight.from), name(flight.to),
                          flight.profile.thrustMilliG, runTime(flight.departure), runTime(flight.arrival));
    }
    else
    {
      text += std::format("docked at {}", name(force.body));
    }
    text += "\r\n";
  }
  for (const Settlement& settlement : world.Settlements())
  {
    text += std::format("settlement\t{}\tregion #{}\t", name(settlement.body), settlement.region.index);
    text += settlement.siegeSince.has_value() ? "besieged since " + runTime(*settlement.siegeSince) : std::string("not besieged");
    if (settlement.OutputStoppedAt(_universe.Now()) && settlement.outputStoppedUntil.has_value())
    {
      text += ", output stopped until " + runTime(*settlement.outputStoppedUntil);
    }
    text += "\r\n";
  }
  for (std::uint32_t pool = 0; pool < _universe.PoolCount(); ++pool)
  {
    text += std::format("store\t#{}\t{}\t{}\t{} a day\r\n", pool, ResourceName(_universe.PoolResource(pool)),
                        Tenths(_universe.PoolAmountTenths(pool)), Tenths(_universe.PoolRatePerDayTenths(pool)));
  }
  text += "\r\n";
  return text;
}

CommonLogic::SeatBrief BriefOf(const RulersDesk& _desk)
{
  const Universe& universe = _desk.universe;
  const World& world = universe.Truth();
  CommonLogic::SeatBrief brief;
  brief.seat = _desk.seat;
  brief.empire = PLAYER_EMPIRE;

  const auto region = [&](CommonLogic::PlaceId _region, std::string _name)
  {
    const Place& place = world.PlaceAt(_region);
    CommonLogic::BriefRegion made;
    made.region = _region;
    made.name = std::move(_name);
    made.governor = place.body;
    for (const Settlement& settlement : world.Settlements())
    {
      if (settlement.region == _region)
      {
        made.settlements.push_back({settlement.body, settlement.kind});
      }
    }
    for (const std::uint32_t pool : place.pools)
    {
      made.pools.push_back({pool, universe.PoolResource(pool)});
    }
    made.doctrine = place.doctrine;
    made.odds = place.odds;
    brief.regions.push_back(std::move(made));
  };
  region(_desk.home, "Home");
  region(_desk.vesper, "Vesper");
  region(_desk.pale, "the Pale");

  brief.forces = {
    {_desk.homeSquadron, _desk.homeSquadronCommand, "the Home Squadron"}, {_desk.escort, _desk.escortCommand, "the escort"},
    {_desk.courtShip, _desk.courtShipCommand, "the court ship"},          {_desk.vesperGuard, _desk.vesperGuardCommand, "the Vesper Guard"},
    {_desk.paleGuard, _desk.paleGuardCommand, "the Pale Guard"},          {_desk.relief, _desk.reliefCommand, "R-1"},
  };
  brief.aboard = world.PlaceAt(world.SeatPlace(_desk.seat)).aboard;
  return brief;
}

CommonLogic::SeatBrief BriefOf(const FirstWeek& _week)
{
  const Universe& universe = _week.universe;
  const World& world = universe.Truth();
  CommonLogic::SeatBrief brief;
  brief.seat = _week.seat;
  brief.empire = PLAYER_EMPIRE;
  brief.system = SeatSystemAt(world.SystemOf(), universe.Now());

  const Place& place = world.PlaceAt(_week.start.region);
  CommonLogic::BriefRegion region;
  region.region = _week.start.region;
  region.name = "Cradle";
  region.governor = place.body;
  for (const Settlement& settlement : world.Settlements())
  {
    if (settlement.region == _week.start.region)
    {
      region.settlements.push_back({settlement.body, settlement.kind});
    }
  }
  for (const std::uint32_t pool : place.pools)
  {
    region.pools.push_back({pool, universe.PoolResource(pool)});
  }
  region.doctrine = place.doctrine;
  region.odds = place.odds;
  brief.regions.push_back(std::move(region));
  brief.aboard = world.PlaceAt(world.SeatPlace(_week.seat)).aboard;
  return brief;
}

} // namespace GameLogic
