#include "pch.h"

#include "RaidRail.h"

#include "AnswerComparison.h"
#include "Briefing.h"
#include "BodyCard.h"
#include "BriefingText.h"
#include "Catalogue.h"
#include "Ledger.h"
#include "Module.h"
#include "Order.h"
#include "PlaceView.h"
#include "PlainWords.h"
#include "RaidHours.h"
#include "SeatBrief.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Situation.h"
#include "StrikeReport.h"
#include "Track.h"
#include "Vec2.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::BriefingCard;
using CommonLogic::BriefingGroup;
using CommonLogic::CardKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

[[nodiscard]] const CommonLogic::Situation* SituationAt(const SeatFeed& _feed, std::size_t _index) noexcept
{
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  return _index < readings.size() ? &readings[_index].report.situation : nullptr;
}

[[nodiscard]] std::wstring Counted(std::int32_t _count, std::wstring_view _one, std::wstring_view _many)
{
  return std::format(L"{} {}", _count, _count == 1 ? _one : _many);
}

/// "2 of 3 raiders destroyed, 0 of 1 guard ships lost, the Shield down 1 level." or, where neither side fought, "About 4
/// raiders met 1 guard ship and the Shield. Nobody fired."
[[nodiscard]] std::wstring FightDetail(const CommonLogic::SettlementFight& _fight)
{
  if (!_fight.fought)
  {
    std::wstring own = _fight.guardPoints > 0 ? Counted(_fight.guardPoints, L"guard ship", L"guard ships") : std::wstring();
    if (_fight.wallPoints > 0)
    {
      own += (own.empty() ? L"" : L" and ") + std::wstring(L"the Shield");
    }
    return std::format(L"About {} met {}. Nobody fired.", Counted(_fight.raiderPoints, L"raider", L"raiders"), own);
  }
  // The losses first: a phone's card has one line for them.
  std::wstring text = std::format(L"{} of {} raiders destroyed", _fight.raiderPoints - _fight.raidersLeft, _fight.raiderPoints);
  if (_fight.guardPoints > 0)
  {
    text += std::format(L", {} of {} guard ships lost", _fight.guardPoints - _fight.guardLeft, _fight.guardPoints);
  }
  if (_fight.wallPoints > 0)
  {
    const std::int32_t down = _fight.wallPoints - _fight.wallsLeft;
    text += down == 0 ? std::wstring(L", the Shield unharmed") : L", the Shield down " + Counted(down, L"level", L"levels");
  }
  return text + L".";
}

/// The card's first situation, if it has one the view still holds.
[[nodiscard]] const CommonLogic::Situation* FirstOf(const BriefingCard& _card, const SeatFeed& _feed) noexcept
{
  return _card.situations.empty() ? nullptr : SituationAt(_feed, _card.situations.front());
}

/// The earliest the raid in _situation could reach its place: the one hour the decision and the
/// raider's tag on the map both state (M44, C-06).
[[nodiscard]] CommonLogic::SimTime CouldReachAt(const SeatFeed& _feed, const CommonLogic::Situation& _situation)
{
  return CommonLogic::ArrivalToldOf(*_feed.view, _situation, *_feed.system).at;
}

/// What a decision says, in one or two sentences, with its clock read from the run's start: the
/// contact's strength and burn, what standing orders will do and when, and when it could arrive.
[[nodiscard]] std::wstring DecisionDetail(const BriefingCard& _card, const SeatFeed& _feed, SimDuration _start)
{
  const CommonLogic::Situation* situation = FirstOf(_card, _feed);
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, _card.region);
  if (situation == nullptr || region == nullptr)
  {
    return {};
  }
  const KnownDoctrine known = KnownDoctrineOf(*region, *_feed.view);
  const std::wstring place = SubjectText(*_feed.system, situation->about, _feed.view);
  std::wstring sentence;
  if (_card.kind == CardKind::Raid)
  {
    const CommonLogic::CompareInputs inputs = CommonLogic::CompareInputsFor(*_feed.view, *situation, region->governor, known.odds);
    if (inputs.enemyLowPoints.has_value() && inputs.enemyHighPoints.has_value())
    {
      sentence = std::format(L"Strength {} to {}", *inputs.enemyLowPoints, *inputs.enemyHighPoints);
      if (situation->observation.has_value() && situation->observation->brightness == CommonLogic::Brightness::HardBurn)
      {
        sentence += L", burning hard";
      }
      sentence += L". ";
    }
  }
  if (_card.actBy.has_value())
  {
    sentence += std::format(L"Standing orders {} at {}. ", AnswerVerb(known.doctrine.AnswerTo(situation->about.kind)),
                            ClockText(*_card.actBy, _feed.now, _start));
  }
  if (CommonLogic::IsAboutSettlement(situation->about.kind) && situation->contact.has_value())
  {
    sentence += std::format(L"Could reach {} from {}.", place, ClockText(CouldReachAt(_feed, *situation), _feed.now, _start));
  }
  while (!sentence.empty() && sentence.back() == L' ')
  {
    sentence.pop_back();
  }
  return sentence;
}

/// What standing orders or the seat's order did, as news: "Raise the alert at Cradle."
[[nodiscard]] std::wstring HandledDetail(const BriefingCard& _card, const SeatFeed& _feed, SimDuration _start)
{
  if (_card.kind == CardKind::RaidOver)
  {
    return RaidOverBody(_card, _feed, _start);
  }
  if (_card.kind == CardKind::LastTransmission)
  {
    const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
    if (_card.lastTransmission < last.size())
    {
      const CommonLogic::LastTransmission& transmission = last[_card.lastTransmission].transmission;
      return std::format(L"{} {} at {} there.", BodyName(*_feed.system, transmission.settlement),
                         transmission.plundered ? L"was plundered" : (transmission.scuttled ? L"was scuttled" : L"fell"),
                         ClockText(transmission.fell, _feed.now, _start));
    }
    return {};
  }
  const CommonLogic::Situation* situation = FirstOf(_card, _feed);
  if (situation == nullptr)
  {
    return {};
  }
  const std::wstring place = SubjectText(*_feed.system, situation->about, _feed.view);
  if (_card.report == CommonLogic::RegionReportKind::NoSiegeHeard)
  {
    return L"Watch: no siege heard. Standing orders hold until one is.";
  }
  if (situation->applied.has_value())
  {
    return std::format(L"{} at {}.", Capitalized(std::wstring(AnswerVerb(*situation->applied))), place);
  }
  if (_card.report == CommonLogic::RegionReportKind::EndedUnanswered && situation->ended.has_value())
  {
    return std::format(L"It ended at {} there before anything was needed.", ClockText(*situation->ended, _feed.now, _start));
  }
  if (situation->actBy.has_value())
  {
    return std::format(L"No order from you could arrive before {} there.", ClockText(*situation->actBy, _feed.now, _start));
  }
  return {};
}

/// When the seat heard what a handled card stands for: its situation's last report, a raid's end, or
/// a last transmission.
[[nodiscard]] std::optional<SimTime> HeardAt(const BriefingCard& _card, const SeatFeed& _feed) noexcept
{
  if (_card.kind == CardKind::LastTransmission)
  {
    const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
    return _card.lastTransmission < last.size() ? std::optional(last[_card.lastTransmission].received) : std::nullopt;
  }
  std::optional<SimTime> heard;
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  for (const std::size_t index : _card.situations)
  {
    if (index < readings.size())
    {
      heard = std::max(heard.value_or(readings[index].received), readings[index].received);
    }
  }
  return heard;
}

/// When the light of what a decision stands for left where it was seen: the age the card carries.
[[nodiscard]] std::optional<SimTime> LightLeft(const BriefingCard& _card, const SeatFeed& _feed) noexcept
{
  const CommonLogic::Situation* situation = FirstOf(_card, _feed);
  if (situation != nullptr && situation->observation.has_value())
  {
    return situation->observation->lightLeft;
  }
  return std::nullopt;
}

/// The Briefing card of _feed that stands for the _situation-th situation, if one does.
[[nodiscard]] std::optional<BriefingCard> CardOf(const CommonLogic::Briefing& _briefing, std::uint32_t _situation)
{
  for (const BriefingCard& card : _briefing.cards)
  {
    if (std::ranges::find(card.situations, static_cast<std::size_t>(_situation)) != card.situations.end())
    {
      return card;
    }
  }
  return std::nullopt;
}

/// A count of materials: "1 material", "20 materials".
[[nodiscard]] std::wstring MaterialsText(std::int64_t _count)
{
  return std::format(L"{} material{}", _count, _count == 1 ? L"" : L"s");
}

/// The siege's card in "Next news" (C-06): the hour the raiders take the stores, stated once, and
/// what ends it, with the price the answer sheet compares buying them off at.
[[nodiscard]] std::wstring SiegeLine(SimTime _sack, std::optional<std::int64_t> _price, const SeatFeed& _feed, SimDuration _start)
{
  const std::wstring payment =
    _price.has_value() ? std::format(L"paying them off ({})", MaterialsText(*_price)) : std::wstring(L"paying them off");
  return std::format(L"Raiders take the stores at {}. Help that beats them, or {}, ends it.", ClockText(_sack, _feed.now, _start), payment);
}

/// The recovery's card in "Next news" (C-06): the hour output returns, stated once.
[[nodiscard]] std::wstring RecoveryLine(const Recovery& _recovery, const SeatFeed& _feed, SimDuration _start)
{
  return std::format(L"Output returns at {}. {}", ClockText(_recovery.returns, _feed.now, _start),
                     _recovery.scuttled ? L"The stores were burned." : L"The raiders took the stores above the reserve.");
}

/// The output an answer keeps, as the share it loses: "a quarter", "half", or a percentage.
[[nodiscard]] std::wstring OutputLost(std::int64_t _percentKept)
{
  const std::int64_t lost = 100 - _percentKept;
  return lost == 25 ? std::wstring(L"a quarter") : lost == 50 ? std::wstring(L"half") : std::format(L"{}%", lost);
}

/// An answer's words on the sheet (UIDesignSystem.md 6.7, Game/Words.md 11.3, C-09): its one line, or the rules' "Now"
/// line, and its Does and Risk, with the figures the comparison gives. Raise the alert says what
/// output it costs; Pay them to leave says its price, the one the siege's card states (C-06).
void FillChoice(AnswerChoice& _choice, const CommonLogic::AnswerComparison& _compared, const CommonLogic::CompareInputs& _inputs,
                std::wstring_view _place, std::wstring_view _region, bool _live)
{
  const CommonLogic::Response response = _choice.response;
  _choice.line = std::wstring(AnswerLine(response));
  _choice.does = AnswerDoes(response, _place, _region);
  _choice.risk = AnswerRisk(response, _place, _region);
  if (response == CommonLogic::Response::StandTo && _compared.outputPercent.has_value())
  {
    _choice.line = std::format(L"Ships stay in port; {} makes {} less.", _place, OutputLost(*_compared.outputPercent));
  }
  if (response == CommonLogic::Response::BuyThemOff && _compared.priceMaterials.has_value())
  {
    const std::wstring price = MaterialsText(*_compared.priceMaterials);
    _choice.line = std::format(L"Raiders take {} and go.", price);
    _choice.does = std::format(L"Raiders only. {} pays {} and they leave at once. The siege ends.", _region, price);
  }
  if (_live)
  {
    if (const std::optional<std::wstring> now = NowLine(_compared, _inputs, _place, true); now.has_value())
    {
      _choice.line = *now;
    }
  }
}

/// What the threatened place has, as the seat last heard it (UIDesignSystem.md 6.7 item 3, C-09): its
/// Shield, where its base has reported, and its guard. It says what stands there, never how a fight
/// would go.
[[nodiscard]] std::wstring HaveLine(const SeatFeed& _feed, CommonLogic::BodyId _place, std::optional<std::int32_t> _guardPoints)
{
  std::wstring line = L"At " + BodyName(*_feed.system, _place) + L": ";
  const auto outpost = std::ranges::find_if(_feed.view->Outposts(),
                                            [&](const CommonLogic::OutpostReading& _reading) { return _reading.report.body == _place; });
  if (outpost != _feed.view->Outposts().end())
  {
    const std::int32_t shield = outpost->report.state.Level(CommonLogic::ModuleKind::Defenses);
    line += shield > 0 ? std::format(L"Shield {} · ", shield) : std::wstring(L"no Shield · ");
  }
  const std::int32_t guard = _guardPoints.value_or(0);
  line += guard > 0 ? std::format(L"guard strength {}.", guard) : std::wstring(L"no guard ship.");
  return line;
}

/// The story's one planted line (C-11, D275, D277; Game/Story.md section 6): a signal the seat's
/// sensor received, so it says nothing the seat could not know.
constexpr std::wstring_view FIRST_EXPEDITION_LINE = L"It answers with the call sign of {}, a ship of the first expedition.";

/// Slower than this against the place it raided, a contact is holding there, not on its way (D413).
constexpr double HOLDING_SPEED_METERS_PER_SECOND = 10.0;

/// Nearer than this, a contact holding at the place is at it: docked there (D413).
constexpr double AT_PLACE_METERS = 1'000.0;

/// What the contact of a raid that is over does, as the seat's sensor last saw it, against _place,
/// where its raid was bound (D413): "at Cradle", "holding 32,543 km off Cradle", "leaving Cradle".
/// Empty when it is not in sight, or is closing on _place again: the contact's own words say that.
[[nodiscard]] std::wstring SpentLine(const SeatFeed& _feed, CommonLogic::ForceId _contact, CommonLogic::BodyId _place)
{
  const auto track = std::ranges::find(_feed.view->Tracks(), _contact, &CommonLogic::Track::contact);
  if (track == _feed.view->Tracks().end())
  {
    return {};
  }
  const CommonLogic::TrackAssessment assessment = _feed.view->Assess(*track, _feed.now, *_feed.system);
  if (assessment.state != CommonLogic::TrackState::Held)
  {
    return {};
  }
  // As the sensor saw it, against the place as it was when the light left: the place's own velocity
  // from its positions a second apart. A place on a close orbit turns its velocity fast, so the two
  // are taken at the one moment. Its drive, burning since, is what moves it on.
  const CommonLogic::TrackReport& report = track->Current().report;
  const double seen = report.lightLeft.InSeconds();
  const double age = std::max(0.0, _feed.now.InSeconds() - seen);
  const CommonLogic::Vec2 placeMeters = _feed.system->BodyPositionAt(_place, seen);
  const CommonLogic::Vec2 placeVelocity = _feed.system->BodyPositionAt(_place, seen + 1.0) - placeMeters;
  const CommonLogic::Vec2 offset = report.positionMeters - placeMeters;
  const CommonLogic::Vec2 velocity = report.velocityMetersPerSecond - placeVelocity;
  const CommonLogic::Vec2 acceleration = report.accelerationMetersPerSecondSquared;
  const std::wstring place = BodyName(*_feed.system, _place);

  // Braked to rest by now, where its braking showed it would stop, or seen still with its drive off:
  // it is holding there.
  if (assessment.stopTime.has_value() && assessment.stopMeters.has_value() && *assessment.stopTime <= _feed.now)
  {
    const double meters = Distance(*assessment.stopMeters, _feed.system->BodyPositionAt(_place, assessment.stopTime->InSeconds()));
    return meters < AT_PLACE_METERS ? L"at " + place : L"holding " + DistanceText(meters) + L" off " + place;
  }
  if (velocity.Length() < HOLDING_SPEED_METERS_PER_SECOND && acceleration.Length() == 0.0)
  {
    const double meters = offset.Length();
    return meters < AT_PLACE_METERS ? L"at " + place : L"holding " + DistanceText(meters) + L" off " + place;
  }
  // Moving: whether the gap between them is opening, on its course carried to now.
  const CommonLogic::Vec2 gap = offset + velocity * age + acceleration * (0.5 * age * age);
  const CommonLogic::Vec2 moving = velocity + acceleration * age;
  if (moving.x * gap.x + moving.y * gap.y > 0.0)
  {
    return L"leaving " + place;
  }
  return {};
}

} // namespace

std::optional<RaidTag> RaidWords(const SeatFeed& _feed, CommonLogic::ForceId _contact)
{
  if (!_feed.Ready())
  {
    return std::nullopt;
  }
  // The places the contact's raid was bound for, and whether any of its arrivals is still to come.
  const CommonLogic::Situation* inbound = nullptr;
  std::optional<CommonLogic::BodyId> besieging;
  const CommonLogic::Situation* latest = nullptr; // the raid's latest arrival, for where it is over
  bool raided = false;
  for (const CommonLogic::SituationReading& reading : _feed.view->Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (situation.about.kind != CommonLogic::SituationKind::UnknownContactInbound || situation.contact != _contact)
    {
      continue;
    }
    raided = true;
    if (latest == nullptr || situation.opened >= latest->opened)
    {
      latest = &situation;
    }
    const CommonLogic::BodyId place{static_cast<std::uint16_t>(situation.about.subject)};
    if (!situation.ended.has_value())
    {
      inbound = &situation;
    }
    else if (StandingSiegeAt(_feed, place).has_value())
    {
      // A siege standing where it arrived carries its raid on (D163).
      besieging = place;
    }
  }
  if (!raided)
  {
    return std::nullopt;
  }
  RaidTag tag;
  // Unknown ships until a sighting names them, or a siege does (D397). A raid that is over asks its card.
  bool named = besieging.has_value() || ContactNamed(*_feed.view, _contact);
  if (!named && inbound == nullptr)
  {
    const CommonLogic::Briefing briefing = ReadSeatBriefing(_feed);
    named = std::ranges::any_of(
      briefing.cards, [&](const BriefingCard& _card)
      { return _card.kind == CommonLogic::CardKind::RaidOver && _card.contact == _contact && RaidersNamed(_card, _feed); });
  }
  tag.name = named ? L"RAIDERS" : L"UNKNOWN SHIPS";
  // The first raid's contact answers with a call sign, and goes by it from then on, named or not (D414).
  if (const std::optional<std::wstring> callSign = CallSignOf(_feed, _contact); callSign.has_value())
  {
    tag.name = *callSign;
    std::ranges::transform(tag.name, tag.name.begin(),
                           [](wchar_t _letter) { return static_cast<wchar_t>(std::towupper(static_cast<std::wint_t>(_letter))); });
    tag.planted = std::vformat(FIRST_EXPEDITION_LINE, std::make_wformat_args(*callSign));
  }
  if (inbound != nullptr)
  {
    const CommonLogic::BodyId place{static_cast<std::uint16_t>(inbound->about.subject)};
    tag.line = std::format(L"inbound for {} · {}", BodyName(*_feed.system, place),
                           ClockText(CouldReachAt(_feed, *inbound), _feed.now, _feed.startSinceMonday));
  }
  else if (besieging.has_value())
  {
    tag.line = L"besieging " + BodyName(*_feed.system, *besieging);
  }
  else
  {
    tag.spent = true;
    tag.line = SpentLine(_feed, _contact, CommonLogic::BodyId{static_cast<std::uint16_t>(latest->about.subject)});
  }
  return tag;
}

std::vector<InboundRaid> InboundRaidsAt(const SeatFeed& _feed, CommonLogic::BodyId _settlement)
{
  std::vector<InboundRaid> raids;
  if (!_feed.Ready())
  {
    return raids;
  }
  for (const CommonLogic::SituationReading& reading : _feed.view->Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (situation.about.kind != CommonLogic::SituationKind::UnknownContactInbound || situation.about.subject != _settlement.index ||
        situation.ended.has_value() || !situation.contact.has_value())
    {
      continue;
    }
    const std::optional<RaidTag> tag = RaidWords(_feed, *situation.contact);
    const CommonLogic::Track* const track = _feed.view->Find(*situation.contact);
    const bool burning =
      track != nullptr && track->Current().report.inView && track->Current().report.brightness != CommonLogic::Brightness::Coasting;
    raids.push_back({situation.contact->index, tag.has_value() ? tag->name : std::wstring(L"UNKNOWN SHIPS"), situation.opened,
                     CouldReachAt(_feed, situation), burning});
  }
  std::ranges::stable_sort(raids, {}, &InboundRaid::reaches);
  return raids;
}

std::wstring FightTitle(bool _fought, bool _held, const std::wstring& _place)
{
  if (_held)
  {
    return _fought ? L"Raid on " + _place + L" beaten off" : L"Raiders turned back at " + _place;
  }
  return _fought ? L"Raiders won the fight at " + _place : L"The guard at " + _place + L" refused battle";
}

void AppendFightNews(std::vector<RailItem>& _items, const SeatFeed& _feed)
{
  for (const CommonLogic::SettlementReading& reading : _feed.view->Settlements())
  {
    if (!reading.report.fight.has_value())
    {
      continue;
    }
    const CommonLogic::SettlementFight& fight = *reading.report.fight;
    RailItem item;
    item.section = RailSection::News;
    item.title = FightTitle(fight.fought, fight.held, BodyName(*_feed.system, reading.report.settlement));
    item.detail = FightDetail(fight);
    // Word of it came with the light, however much later the settlement last spoke.
    item.at = fight.at;
    item.threat = !fight.held;
    item.headline = _feed.now - fight.at < HEADLINE_FOR;
    item.jump = {RailJump::Kind::Place, 0, reading.report.settlement};
    _items.push_back(std::move(item));
  }
}

std::wstring HomeBaseLine(const SeatFeed& _feed, CommonLogic::BodyId _home)
{
  if (const std::optional<StandingSiege> siege = StandingSiegeAt(_feed, _home); siege.has_value())
  {
    return L"home base · under siege since " + ClockText(siege->since, _feed.now, _feed.startSinceMonday);
  }
  if (const std::optional<Recovery> recovery = RecoveryAt(_feed, _home); recovery.has_value())
  {
    return L"home base · recovering until " + ClockText(recovery->returns, _feed.now, _feed.startSinceMonday);
  }
  return L"home base · live";
}

std::optional<std::int64_t> BuyOffPriceMaterials(const SeatFeed& _feed, CommonLogic::BodyId _settlement)
{
  if (!_feed.Ready())
  {
    return std::nullopt;
  }
  // The latest siege of _settlement still open, as its governor last reported it.
  const CommonLogic::SituationReport* siege = nullptr;
  for (const CommonLogic::SituationReading& reading : _feed.view->Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (situation.about.kind == CommonLogic::SituationKind::SettlementUnderAssault && situation.about.subject == _settlement.index &&
        !situation.ended.has_value() && (siege == nullptr || situation.opened >= siege->situation.opened))
    {
      siege = &reading.report;
    }
  }
  const CommonLogic::BriefRegion* region = siege != nullptr ? FindRegion(*_feed.brief, siege->region) : nullptr;
  if (region == nullptr)
  {
    return std::nullopt;
  }
  const KnownDoctrine known = KnownDoctrineOf(*region, *_feed.view);
  const CommonLogic::CompareInputs inputs = CommonLogic::CompareInputsFor(*_feed.view, siege->situation, region->governor, known.odds);
  const auto compared = CommonLogic::CompareAnswers(inputs);
  const auto buyOff = std::ranges::find(compared, CommonLogic::Response::BuyThemOff, &CommonLogic::AnswerComparison::response);
  return buyOff != compared.end() ? buyOff->priceMaterials : std::nullopt;
}

std::vector<RailItem> RaidRailItems(const SeatFeed& _feed, SimDuration _startSinceMonday)
{
  std::vector<RailItem> items;
  if (!_feed.Ready())
  {
    return items;
  }
  const CommonLogic::Briefing briefing = ReadSeatBriefing(_feed);
  items.reserve(briefing.cards.size());
  for (const BriefingCard& card : briefing.cards)
  {
    RailItem item;
    item.title = CardTextOf(card, _feed).title;
    switch (card.group)
    {
    case BriefingGroup::NeedsYou:
    case BriefingGroup::YoursToChange:
      if (card.situations.empty())
      {
        continue;
      }
      item.section = RailSection::Decision;
      item.threat = true;
      item.detail = DecisionDetail(card, _feed, _startSinceMonday);
      if (card.group == BriefingGroup::YoursToChange)
      {
        // Too short a window to wait for an answer: only a change of standing orders still lands.
        item.detail = L"Too soon for an answer. " + item.detail;
        item.changeBy = true;
      }
      item.decideBy = card.decideBy;
      item.lightLeft = LightLeft(card, _feed);
      item.jump = {RailJump::Kind::Answer, static_cast<std::uint32_t>(card.situations.front())};
      break;
    case BriefingGroup::InMotion:
    {
      const CommonLogic::OrderRecord* record = _feed.view->FindOrder(card.order);
      if (record == nullptr)
      {
        continue;
      }
      item.section = RailSection::InFlight;
      item.detail = std::format(L"Arrives there {}.", ClockText(record->drafted.lands, _feed.now, _startSinceMonday));
      item.at = card.due.value_or(record->drafted.acknowledged);
      if (record->order.operation.FliesTogether())
      {
        // A strike (D419): when it lands, rather than when its order did.
        const auto lands = std::ranges::find(record->expected, CommonLogic::OperationMoment::Arrives, &CommonLogic::Expectation::moment);
        if (lands != record->expected.end())
        {
          item.detail = std::format(L"Lands {}.", DayClockText(lands->at, _startSinceMonday));
        }
      }
      break;
    }
    case BriefingGroup::HandledForYou:
      item.section = RailSection::News;
      item.detail = HandledDetail(card, _feed, _startSinceMonday);
      item.at = HeardAt(card, _feed);
      break;
    case BriefingGroup::WorthALook:
      // Opportunities come to the rail with SA.4's stream and the trader (ADR-036).
      continue;
    }
    items.push_back(std::move(item));
  }

  // A siege the seat heard standing is a card in "Next news" from the time it was laid until the
  // sack, and the recovery after a fall one until output returns (D163, C-06). Neither is a decision;
  // each states its hour once, and opens the map, where the raid is told.
  const std::vector<StandingSiege> sieges = StandingSieges(_feed);
  const std::vector<Recovery> recoveries = Recoveries(_feed);
  items.reserve(items.size() + sieges.size() + recoveries.size());
  for (const StandingSiege& siege : sieges)
  {
    RailItem item;
    item.section = RailSection::ComingUp;
    item.title = BodyName(*_feed.system, siege.settlement) + L" under siege";
    item.threat = true;
    item.detail = SiegeLine(siege.sack, BuyOffPriceMaterials(_feed, siege.settlement), _feed, _startSinceMonday);
    item.at = siege.sack;
    item.jump = {RailJump::Kind::Map, 0};
    items.push_back(std::move(item));
  }
  for (const Recovery& recovery : recoveries)
  {
    RailItem item;
    item.section = RailSection::ComingUp;
    item.title = BodyName(*_feed.system, recovery.settlement) + L" recovering";
    item.detail = RecoveryLine(recovery, _feed, _startSinceMonday);
    item.at = recovery.returns;
    item.jump = {RailJump::Kind::Map, 0};
    items.push_back(std::move(item));
  }
  return items;
}

std::optional<AnswerOffer> AnswerOfferFor(const SeatFeed& _feed, const SeatOrders& _orders, std::uint32_t _situation,
                                          SimDuration _startSinceMonday)
{
  if (!_feed.Ready())
  {
    return std::nullopt;
  }
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  if (_situation >= readings.size())
  {
    return std::nullopt;
  }
  const CommonLogic::SituationReport& report = readings[_situation].report;
  const CommonLogic::Situation& situation = report.situation;
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, report.region);
  if (region == nullptr || situation.applied.has_value() || situation.ended.has_value())
  {
    return std::nullopt;
  }
  const std::optional<BriefingCard> card = CardOf(ReadSeatBriefing(_feed), _situation);
  if (!card.has_value() || (card->group != BriefingGroup::NeedsYou && card->group != BriefingGroup::YoursToChange))
  {
    return std::nullopt;
  }

  const KnownDoctrine known = KnownDoctrineOf(*region, *_feed.view);
  const CommonLogic::Response standing = known.doctrine.AnswerTo(situation.about.kind);
  const std::wstring place = SubjectText(*_feed.system, situation.about, _feed.view);
  const std::wstring regionName = RegionName(_feed, report.region);

  AnswerOffer offer;
  offer.situation = _situation;
  offer.kind = situation.about.kind;
  offer.title = CardTextOf(*card, _feed).title;
  // A raid's facts say what is coming; another situation's say only when standing orders act, which
  // the sheet's last line says too.
  offer.facts = card->kind == CardKind::Raid ? DecisionDetail(*card, _feed, _startSinceMonday) : std::wstring();
  offer.question = QuestionOf(situation.about.kind, place, regionName);
  offer.answerable = card->group == BriefingGroup::NeedsYou;
  offer.decideBy = card->decideBy;

  // The three answers, with the rules' "Now" line where an answer would act as another.
  const CommonLogic::CompareInputs inputs = CommonLogic::CompareInputsFor(*_feed.view, situation, region->governor, known.odds);
  if (CommonLogic::IsAboutSettlement(situation.about.kind))
  {
    offer.have = HaveLine(_feed, CommonLogic::BodyId{static_cast<std::uint16_t>(situation.about.subject)}, inputs.guardPoints);
  }
  const auto compared = CommonLogic::CompareAnswers(inputs);
  const auto responses = CommonLogic::ResponsesTo(situation.about.kind);
  for (std::size_t index = 0; index < responses.size(); ++index)
  {
    AnswerChoice& choice = offer.choices[index];
    choice.response = responses[index];
    choice.name = std::wstring(AnswerName(responses[index]));
    choice.line = std::wstring(AnswerLine(responses[index]));
    if (const auto found = std::ranges::find(compared, responses[index], &CommonLogic::AnswerComparison::response); found != compared.end())
    {
      FillChoice(choice, *found, inputs, place, regionName, true);
    }
    choice.standing = responses[index] == standing;
  }

  // If nothing is done, and when an answer sent now lands.
  const std::wstring actBy =
    situation.actBy.has_value() ? L" at " + ClockText(*situation.actBy, _feed.now, _startSinceMonday) : std::wstring();
  if (offer.answerable)
  {
    offer.ifNothing =
      std::format(L"If you don't decide by {}, standing orders will {} at {}{}.",
                  card->decideBy.has_value() ? ClockText(*card->decideBy, _feed.now, _startSinceMonday) : std::wstring(L"then"),
                  AnswerVerb(standing), place, actBy);
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Answer;
    request.recipient = report.region;
    request.premise = situation.about;
    request.response = standing;
    if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(request); moments.has_value())
    {
      offer.lands = std::format(L"Arrives there {}. You hear the result from {}.", ClockText(moments->lands, _feed.now, _startSinceMonday),
                                ClockText(moments->resultKnown, _feed.now, _startSinceMonday));
    }
  }
  else
  {
    offer.ifNothing = std::format(L"No answer can arrive in time: standing orders will {} at {}{}.", AnswerVerb(standing), place, actBy);
  }

  // The standing order for every situation of this kind in the region (D50's first session).
  offer.standingName = std::wstring(SituationHeading(situation.about.kind));
  CommonLogic::OrderRequest change;
  change.kind = CommonLogic::OrderKind::SetStandingAnswer;
  change.recipient = report.region;
  change.response = standing;
  if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(change); moments.has_value())
  {
    offer.standingLands = std::format(L"A change arrives at {} {}, and applies to this and every one after it.", regionName,
                                      ClockText(moments->lands, _feed.now, _startSinceMonday));
  }
  return offer;
}

namespace
{

/// The home region: the home outpost's, or the seat's first.
[[nodiscard]] const CommonLogic::BriefRegion* HomeRegion(const SeatFeed& _feed)
{
  if (!_feed.Ready())
  {
    return nullptr;
  }
  if (const std::span<const CommonLogic::OutpostReading> outposts = _feed.view->Outposts(); !outposts.empty())
  {
    return FindRegion(*_feed.brief, outposts.front().report.region);
  }
  return _feed.brief->regions.empty() ? nullptr : &_feed.brief->regions.front();
}

/// The standing answer alone to situations of _kind in the home region (SA.7): its three answers,
/// which one stands, and when a change would land.
[[nodiscard]] std::optional<AnswerOffer> StandingOfferFor(const SeatFeed& _feed, const SeatOrders& _orders,
                                                          CommonLogic::SituationKind _kind, SimDuration _startSinceMonday)
{
  const CommonLogic::BriefRegion* region = HomeRegion(_feed);
  if (region == nullptr)
  {
    return std::nullopt;
  }
  const KnownDoctrine known = KnownDoctrineOf(*region, *_feed.view);
  const CommonLogic::Response standing = known.doctrine.AnswerTo(_kind);
  const std::wstring regionName = RegionName(_feed, region->region);
  AnswerOffer offer;
  offer.kind = _kind;
  offer.standingOnly = true;
  offer.title = std::wstring(SituationHeading(_kind));
  offer.facts = std::format(L"Nothing like this has happened yet. When it does, {} does what the standing order says unless you answer "
                            L"in time, and an answer from here can take hours to arrive.",
                            regionName);
  // The answers in general, as the rules compare them with nothing yet seen: what each costs, but no
  // "Now" line, which reads a situation (C-09).
  CommonLogic::CompareInputs inputs;
  inputs.situation = _kind;
  inputs.limit = known.odds;
  const auto compared = CommonLogic::CompareAnswers(inputs);
  const std::wstring place = BodyName(*_feed.system, region->governor);
  const auto responses = CommonLogic::ResponsesTo(_kind);
  for (std::size_t index = 0; index < responses.size(); ++index)
  {
    AnswerChoice& choice = offer.choices[index];
    choice.response = responses[index];
    choice.name = std::wstring(AnswerName(responses[index]));
    FillChoice(choice, compared[index], inputs, place, regionName, false);
    choice.standing = responses[index] == standing;
  }
  offer.standingName = std::wstring(SituationHeading(_kind));
  CommonLogic::OrderRequest change;
  change.kind = CommonLogic::OrderKind::SetStandingAnswer;
  change.recipient = region->region;
  change.response = standing;
  if (const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(change); moments.has_value())
  {
    offer.standingLands = std::format(L"It arrives at {} {}, and applies to every one from then on.", regionName,
                                      ClockText(moments->lands, _feed.now, _startSinceMonday));
  }
  return offer;
}

} // namespace

void AddAnswerOrders(BaseOrders& _base, const SeatFeed& _feed, const SeatOrders& _orders, SimDuration _startSinceMonday)
{
  _base.standingOffer = [_feed, _orders, _startSinceMonday](CommonLogic::SituationKind _kind)
  { return StandingOfferFor(_feed, _orders, _kind, _startSinceMonday); };
  _base.setStanding = [_feed, _orders](CommonLogic::Response _response)
  {
    const CommonLogic::BriefRegion* region = HomeRegion(_feed);
    if (region == nullptr)
    {
      return false;
    }
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SetStandingAnswer;
    request.recipient = region->region;
    request.response = _response;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Player).has_value();
  };
  _base.answerOffer = [_feed, _orders, _startSinceMonday](std::uint32_t _situation)
  { return AnswerOfferFor(_feed, _orders, _situation, _startSinceMonday); };
  _base.answer = [_feed, _orders](std::uint32_t _situation, CommonLogic::Response _response)
  {
    const std::span<const CommonLogic::SituationReading> readings =
      _feed.Ready() ? _feed.view->Situations() : std::span<const CommonLogic::SituationReading>{};
    if (_situation >= readings.size())
    {
      return false;
    }
    // A raid card stands for every place one contact threatens in a region: each gets the answer,
    // with its own premise, so that each lapses on its own (D41).
    const std::optional<BriefingCard> card = CardOf(ReadSeatBriefing(_feed), _situation);
    std::vector<std::size_t> each = card.has_value() ? card->situations : std::vector<std::size_t>{_situation};
    bool sent = false;
    for (const std::size_t index : each)
    {
      if (index >= readings.size())
      {
        continue;
      }
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::Answer;
      request.recipient = readings[index].report.region;
      request.premise = readings[index].report.situation.about;
      request.response = _response;
      sent = _orders.Submit(request, CommonLogic::OrderOrigin::Report).has_value() || sent;
    }
    return sent;
  };
  _base.standing = [_feed, _orders](std::uint32_t _situation, CommonLogic::Response _response)
  {
    const std::span<const CommonLogic::SituationReading> readings =
      _feed.Ready() ? _feed.view->Situations() : std::span<const CommonLogic::SituationReading>{};
    if (_situation >= readings.size() || CommonLogic::SituationOf(_response) != readings[_situation].report.situation.about.kind)
    {
      return false;
    }
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SetStandingAnswer;
    request.recipient = readings[_situation].report.region;
    request.response = _response;
    return _orders.Submit(request, CommonLogic::OrderOrigin::Report).has_value();
  };
}

} // namespace GameApp
