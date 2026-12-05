#include "pch.h"

#include "BriefingText.h"

#include "Desk.h"
#include "Ledger.h"
#include "Order.h"
#include "SeatReading.h"
#include "SeatText.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <span>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::Response;

/// The words of an answer (Interface.md 5.9 and 5.10).
struct AnswerWords
{
  std::wstring_view name;
  std::wstring_view line;
  std::wstring_view does; // {0} the place, {1} the region
  std::wstring_view risk;
  std::wstring_view verb;
};

[[nodiscard]] const AnswerWords& WordsOf(Response _response) noexcept
{
  static const AnswerWords WORDS[] = {
    // The words of 5.4's worked example, the owner's phone fix, where 5.9's table is longer.
    {L"Raise the alert", L"Ships stay in port; the guard stays home.",
     L"Ships stay in port and the guard stays home; {0} makes a quarter less until it is over.", L"You learn nothing more about them.",
     L"raise the alert"},
    {L"Scout them", L"One ship flies past and reports back.",
     L"One ship of the guard flies past them without stopping and reports who they are and how strong.",
     L"That ship is away for the round trip, and the guard is one smaller meanwhile.", L"send a ship to scout them"},
    {L"Meet them outside", L"The guard goes out to fight on the way in.",
     L"The guard goes out and fights them on their way in, if the odds are within your limit. Ships coming in behind it are protected.",
     L"The guard fights without its walls.", L"send the guard out to meet them"},
    {L"Hold out", L"Keep everyone in and wait for help.", L"{0} keeps its people and stores and waits for help.",
     L"If no help comes before the siege can end, raiders take half the store above the reserve, and {0} makes nothing for a week.",
     L"hold out"},
    {L"Evacuate and burn the stores", L"Leave in the last six hours; burn the stores.",
     L"In the siege's last six hours, the crew and any garrison leave and the stores are destroyed. The raiders get the bare site.",
     L"You lose the stores yourself, and {0} makes nothing for a week.", L"evacuate and burn the stores"},
    {L"Pay them to leave", L"Raiders take a payment and go.",
     L"Raiders only. {1} pays 20 materials the first time in a region, and double each time after, and they leave at once. The siege "
     L"ends.",
     L"The price doubles every time in this region, and it can come out of the reserve.", L"pay them to leave"},
    {L"Send help once the siege starts", L"The reserve leaves when a siege begins.",
     L"The reserve leaves when a siege begins, if the odds on arrival are within your limit.",
     L"A feint cannot draw it away, but it arrives after the raiders and fights without being dug in.", L"send help once the siege starts"},
    {L"Send help at once", L"The reserve leaves as soon as they are seen.",
     L"The reserve leaves as soon as the ships are seen, for whichever place would fall first.",
     L"If it gets there first it fights dug in, but a feint at one place can draw it away from the real target.", L"send help at once"},
    {L"Keep help at home", L"The reserve moves only on your order.", L"The reserve stays where it is unless you order it out.",
     L"{0} gets no help unless you send it yourself.", L"keep help at home"},
    {L"Keep going", L"The convoy arrives as planned.", L"The convoy arrives as planned.",
     L"If raiders are waiting where it is going, they meet it there.", L"keep the convoy going"},
    {L"Wait outside a day", L"Arrive up to a day late, once it is clear.",
     L"The convoy holds its braking burn and arrives up to a day late, once the approach is clear.",
     L"Its cargo is late; if the raiders stay longer than a day, it still meets them.", L"hold the convoy outside for a day"},
    {L"Turn back", L"Fly home with the cargo.", L"Only before the halfway point. The convoy flies home and its cargo goes back into store.",
     L"Nothing is delivered.", L"turn the convoy back"},
    {L"Ration", L"Halve use and output until the next delivery.",
     L"Use and output in {1} are halved, and its forces fly only at low thrust, until the next delivery lands.",
     L"Half of {1}'s output is lost for as long as it lasts.", L"ration"},
    {L"Rush a delivery", L"Another region sends its spare freighter fast.",
     L"The nearest region with stock sends its spare freighter fast. 20 of its 30 arrive; the rest burns on the way.",
     L"That region's spare freighter is away for the trip.", L"rush a delivery"},
    {L"Buy from the trader", L"30 propellant for 120 materials.",
     L"Only where the trader calls. 30 propellant for 120 materials, paid now, delivered at the trader's next call.",
     L"It is dear: a quarter of what you pay is lost for good.", L"buy from the trader"},
  };
  const auto index = static_cast<std::size_t>(_response);
  return WORDS[index < std::size(WORDS) ? index : 0];
}

[[nodiscard]] std::wstring Fill(std::wstring_view _pattern, std::wstring_view _place, std::wstring_view _region)
{
  return std::vformat(_pattern, std::make_wformat_args(_place, _region));
}

[[nodiscard]] const CommonLogic::SituationReading* ReadingAt(const SeatFeed& _feed, std::size_t _index) noexcept
{
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  return _index < readings.size() ? &readings[_index] : nullptr;
}

/// A card's first situation, if it has one.
[[nodiscard]] const CommonLogic::Situation* FirstSituation(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed) noexcept
{
  if (_card.situations.empty())
  {
    return nullptr;
  }
  const CommonLogic::SituationReading* reading = ReadingAt(_feed, _card.situations.front());
  return reading != nullptr ? &reading->report.situation : nullptr;
}

[[nodiscard]] std::wstring CardTitleOf(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed)
{
  const std::wstring region = RegionName(_feed, _card.region);
  switch (_card.kind)
  {
  case CommonLogic::CardKind::Raid:
    return std::format(L"Unknown ships heading for {}", region);
  case CommonLogic::CardKind::RaidOver:
    return std::format(L"Raid on {}: over", region);
  case CommonLogic::CardKind::LastTransmission:
  {
    const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
    return _card.lastTransmission < last.size()
             ? std::format(L"{}: last transmission", BodyName(*_feed.system, last[_card.lastTransmission].transmission.settlement))
             : std::wstring(L"Last transmission");
  }
  case CommonLogic::CardKind::Operation:
  {
    const CommonLogic::OrderRecord* record = _feed.view->FindOrder(_card.order);
    if (record == nullptr)
    {
      return std::format(L"Operation {}", _card.order);
    }
    return std::format(L"{}: {} {}", Capitalized(RecipientName(*_feed.brief, record->order.recipient)),
                       AimName(record->order.operation.aim), BodyName(*_feed.system, record->order.operation.target));
  }
  case CommonLogic::CardKind::Order:
  {
    const CommonLogic::OrderRecord* record = _feed.view->FindOrder(_card.order);
    if (record == nullptr)
    {
      return std::format(L"Order {}", _card.order);
    }
    const std::wstring to = RecipientName(*_feed.brief, record->order.recipient);
    switch (record->order.kind)
    {
    case CommonLogic::OrderKind::SetStandingAnswer:
      return std::format(L"Standing-order change for {}", to);
    case CommonLogic::OrderKind::SetAcceptedOdds:
      return std::format(L"Fight-limit change for {}", to);
    case CommonLogic::OrderKind::Answer:
      return std::format(L"{} sent to {}", AnswerName(record->order.response), to);
    default:
      return Capitalized(std::format(L"{} for {}", OrderKindName(record->order.kind), to));
    }
  }
  case CommonLogic::CardKind::Opportunity:
    return std::format(L"Operation {}, already filled in", _card.order);
  case CommonLogic::CardKind::Situation:
    break;
  }
  const CommonLogic::Situation* situation = FirstSituation(_card, _feed);
  if (situation == nullptr)
  {
    return L"A report";
  }
  const std::wstring title = SituationTitle(situation->about.kind, SubjectText(*_feed.system, situation->about), region);
  if (_card.group == CommonLogic::BriefingGroup::HandledForYou && _card.report.has_value())
  {
    const std::wstring place = SubjectText(*_feed.system, situation->about);
    switch (*_card.report)
    {
    case CommonLogic::RegionReportKind::DoctrineApplied:
      return std::format(L"Standing orders: {} at {}", AnswerName(situation->applied.value_or(Response::StandTo)), place);
    case CommonLogic::RegionReportKind::AnsweredByOrder:
      return std::format(L"Your order: {} at {}", AnswerName(situation->applied.value_or(Response::StandTo)), place);
    case CommonLogic::RegionReportKind::ShortWindow:
    case CommonLogic::RegionReportKind::TooLate:
      return title + L": standing orders have it";
    case CommonLogic::RegionReportKind::EndedUnanswered:
      return title + L": over";
    default:
      break;
    }
  }
  return title;
}

} // namespace

std::wstring_view AnswerName(Response _response) noexcept
{
  return WordsOf(_response).name;
}

std::wstring_view AnswerLine(Response _response) noexcept
{
  return WordsOf(_response).line;
}

std::wstring AnswerDoes(Response _response, std::wstring_view _place, std::wstring_view _region)
{
  return Fill(WordsOf(_response).does, _place, _region);
}

std::wstring AnswerRisk(Response _response, std::wstring_view _place, std::wstring_view _region)
{
  return Fill(WordsOf(_response).risk, _place, _region);
}

std::wstring_view AnswerVerb(Response _response) noexcept
{
  return WordsOf(_response).verb;
}

std::wstring_view LimitName(CommonLogic::AcceptedOdds _odds) noexcept
{
  switch (_odds)
  {
  case CommonLogic::AcceptedOdds::Evens:
    return L"even odds or better";
  case CommonLogic::AcceptedOdds::ThreeToTwo:
    return L"up to 3 to 2 against";
  case CommonLogic::AcceptedOdds::TwoToOne:
    return L"up to 2 to 1 against";
  case CommonLogic::AcceptedOdds::Any:
    return L"at any odds";
  }
  return {};
}

std::wstring SituationTitle(CommonLogic::SituationKind _kind, std::wstring_view _subject, std::wstring_view _region)
{
  switch (_kind)
  {
  case CommonLogic::SituationKind::UnknownContactInbound:
    return std::format(L"Unknown ships heading for {}", _subject);
  case CommonLogic::SituationKind::SettlementUnderAssault:
    return std::format(L"{} under siege", _subject);
  case CommonLogic::SituationKind::SettlementThreatened:
    return std::format(L"Help for {}", _subject);
  case CommonLogic::SituationKind::ConvoyThreatened:
    return Capitalized(std::format(L"{} in danger", _subject));
  case CommonLogic::SituationKind::SupplyLow:
    return std::format(L"{} running low on {}", _region, _subject);
  }
  return std::wstring(_subject);
}

std::wstring QuestionOf(CommonLogic::SituationKind _kind, std::wstring_view _subject, std::wstring_view _region)
{
  switch (_kind)
  {
  case CommonLogic::SituationKind::UnknownContactInbound:
    return std::format(L"How should {} meet them?", _region);
  case CommonLogic::SituationKind::SettlementUnderAssault:
    return std::format(L"What should {} do?", _subject);
  case CommonLogic::SituationKind::SettlementThreatened:
    return std::format(L"How should {} help {}?", _region, _subject);
  case CommonLogic::SituationKind::ConvoyThreatened:
    return std::format(L"What should {} do?", _subject);
  case CommonLogic::SituationKind::SupplyLow:
    return std::format(L"What should {} do about its {}?", _region, _subject);
  }
  return {};
}

std::optional<std::wstring> NowLine(const CommonLogic::AnswerComparison& _answer, const CommonLogic::CompareInputs& _inputs,
                                    std::wstring_view _place, bool _short)
{
  if (_answer.response == Response::Shadow && _inputs.guardPoints.value_or(1) <= 0)
  {
    return _short ? std::wstring(L"Now it would raise the alert: no guard there.")
                  : std::format(L"Now: {} has no guard, so this would act as Raise the alert.", _place);
  }
  if (_answer.wouldFight == false && _answer.ownPoints.has_value() && _inputs.enemyLowPoints.has_value() &&
      _inputs.enemyHighPoints.has_value())
  {
    if (_short)
    {
      return std::wstring(L"Now it would stay in: odds over your limit.");
    }
    return std::format(L"Now: {} against {} to {} is worse than your limit of {}, so the guard would stay in and raise the alert.",
                       *_answer.ownPoints, *_inputs.enemyLowPoints, *_inputs.enemyHighPoints, LimitName(_inputs.limit));
  }
  return std::nullopt;
}

CommonLogic::Briefing ReadSeatBriefing(const SeatFeed& _feed)
{
  if (!_feed.Ready())
  {
    return {};
  }
  std::vector<CommonLogic::DeskRegion> regions;
  regions.reserve(_feed.brief->regions.size());
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    regions.push_back({region.region, region.governor});
  }
  const std::vector<CommonLogic::InMotion> inMotion = CommonLogic::OperationsInMotion(*_feed.view);
  CommonLogic::DeskInputs inputs;
  inputs.now = _feed.now;
  inputs.seat = _feed.location;
  inputs.delayScaleHundredths = _feed.delayScaleHundredths;
  inputs.regions = regions;
  inputs.inMotion = inMotion;
  return CommonLogic::ReadBriefing(*_feed.view, *_feed.system, inputs);
}

std::optional<CommonLogic::Ledger> LedgerOf(const SeatFeed& _feed, std::size_t _situation)
{
  const CommonLogic::SituationReading* reading = ReadingAt(_feed, _situation);
  if (reading == nullptr)
  {
    return std::nullopt;
  }
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, reading->report.region);
  if (region == nullptr)
  {
    return std::nullopt;
  }
  CommonLogic::LedgerInputs inputs;
  inputs.now = _feed.now;
  inputs.link = _feed.LinkTo(*region);
  for (const CommonLogic::BriefSettlement& settlement : region->settlements)
  {
    if (settlement.body.index == reading->report.situation.about.subject)
    {
      inputs.settlementKind = settlement.kind;
    }
  }
  return CommonLogic::ReadLedger(*_feed.view, *reading, *_feed.system, inputs);
}

std::wstring RegionName(const SeatFeed& _feed, CommonLogic::PlaceId _region)
{
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, _region);
  return region != nullptr ? Capitalized(Widen(region->name)) : std::format(L"Region {}", _region.index);
}

std::wstring PlaceOf(const SeatFeed& _feed, std::size_t _situation)
{
  const CommonLogic::SituationReading* reading = ReadingAt(_feed, _situation);
  return reading != nullptr ? SubjectText(*_feed.system, reading->report.situation.about) : std::wstring();
}

std::wstring LightTo(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region)
{
  return DurationText(_feed.LinkTo(_region).Lands(*_feed.system, _feed.now) - _feed.now);
}

std::wstring WhereText(const SeatFeed& _feed)
{
  if (_feed.location.flight.has_value() && _feed.now < _feed.location.flight->arrival)
  {
    return std::format(L"on the way to {}, arriving {}", BodyName(*_feed.system, _feed.location.flight->to),
                       ClockText(_feed.location.flight->arrival, _feed.now));
  }
  const CommonLogic::BodyId at = _feed.location.flight.has_value() ? _feed.location.flight->to : _feed.location.body;
  return std::format(L"at {}", BodyName(*_feed.system, at));
}

CardText CardTextOf(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed)
{
  CardText text;
  text.title = CardTitleOf(_card, _feed);
  const CommonLogic::Situation* situation = FirstSituation(_card, _feed);
  const CommonLogic::BriefRegion* brief = FindRegion(*_feed.brief, _card.region);

  switch (_card.group)
  {
  case CommonLogic::BriefingGroup::NeedsYou:
    text.tag = L"Needs you";
    if (_card.decideBy.has_value())
    {
      text.chip = L"Decide by " + ClockText(*_card.decideBy, _feed.now);
    }
    break;
  case CommonLogic::BriefingGroup::YoursToChange:
    text.tag = L"Yours to change";
    if (_card.decideBy.has_value())
    {
      text.chip = L"Change by " + ClockText(*_card.decideBy, _feed.now);
    }
    break;
  case CommonLogic::BriefingGroup::InMotion:
    text.tag = _card.overdue ? L"Overdue" : L"In motion";
    text.overdue = _card.overdue;
    if (_card.due.has_value())
    {
      text.chip = L"Due " + ClockText(*_card.due, _feed.now);
    }
    break;
  case CommonLogic::BriefingGroup::HandledForYou:
    text.lastTransmission = _card.kind == CommonLogic::CardKind::LastTransmission;
    text.tag = text.lastTransmission ? L"Last transmission" : L"Handled for you";
    if (_card.ended.has_value())
    {
      text.chip = L"Ended " + ClockText(*_card.ended, _feed.now);
    }
    break;
  case CommonLogic::BriefingGroup::WorthALook:
    text.tag = L"Worth a look";
    break;
  }

  // One or two lines of body: what happened, in a sentence.
  if (_card.kind == CommonLogic::CardKind::Raid && situation != nullptr && brief != nullptr)
  {
    const KnownDoctrine known = KnownDoctrineOf(*brief, *_feed.view);
    const CommonLogic::CompareInputs inputs = CommonLogic::CompareInputsFor(*_feed.view, *situation, brief->governor, known.odds);
    std::wstring sentence;
    if (inputs.enemyLowPoints.has_value() && inputs.enemyHighPoints.has_value())
    {
      sentence = std::format(L"Strength {} to {}", *inputs.enemyLowPoints, *inputs.enemyHighPoints);
      if (situation->observation.has_value() && situation->observation->brightness == CommonLogic::Brightness::HardBurn)
      {
        sentence += L", burning hard";
      }
      sentence += L". ";
    }
    if (_card.actBy.has_value())
    {
      sentence += std::format(L"Standing orders {} at {}. ", AnswerVerb(known.doctrine.AnswerTo(situation->about.kind)),
                              ClockText(*_card.actBy, _feed.now));
    }
    const CommonLogic::ArrivalBound arrival = CommonLogic::ArrivalBoundOf(*_feed.view, *situation, *_feed.system);
    sentence += std::format(L"Could reach {} from {}.", SubjectText(*_feed.system, situation->about), ClockText(arrival.at, _feed.now));
    text.body = sentence;
  }
  else if (_card.kind == CommonLogic::CardKind::Operation)
  {
    const CommonLogic::OrderRecord* record = _feed.view->FindOrder(_card.order);
    const CommonLogic::Expectation* mark = record != nullptr ? record->NextExpected() : nullptr;
    if (mark != nullptr)
    {
      text.body = std::format(L"Next word: it {} — due here {}.", MomentName(mark->moment), ClockText(mark->due, _feed.now));
    }
    if (const std::optional<CommonLogic::Overdue> overdue = record != nullptr ? record->OverdueAt(_feed.now) : std::nullopt;
        overdue.has_value())
    {
      text.body = std::format(L"Overdue: no word since {}.", ClockText(overdue->noWordSince, _feed.now));
    }
  }
  else if (_card.kind == CommonLogic::CardKind::Order)
  {
    if (const CommonLogic::OrderRecord* record = _feed.view->FindOrder(_card.order); record != nullptr)
    {
      text.body = std::format(L"Arrives there {} · confirmed here {}.", ClockText(record->drafted.lands, _feed.now),
                              ClockText(record->drafted.acknowledged, _feed.now));
    }
  }
  else if (_card.kind == CommonLogic::CardKind::LastTransmission)
  {
    const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
    if (_card.lastTransmission < last.size())
    {
      const CommonLogic::LastTransmission& transmission = last[_card.lastTransmission].transmission;
      text.body = std::format(L"{} {} at {} there.", BodyName(*_feed.system, transmission.settlement),
                              transmission.plundered ? L"was plundered" : (transmission.scuttled ? L"was scuttled" : L"fell"),
                              ClockText(transmission.fell, _feed.now));
    }
  }
  else if (_card.kind == CommonLogic::CardKind::RaidOver && _card.ended.has_value())
  {
    text.body = std::format(L"Standing orders met it. It ended at {} there.", ClockText(*_card.ended, _feed.now));
  }
  else if (situation != nullptr && brief != nullptr)
  {
    const KnownDoctrine known = KnownDoctrineOf(*brief, *_feed.view);
    const std::wstring place = SubjectText(*_feed.system, situation->about);
    if (_card.group == CommonLogic::BriefingGroup::HandledForYou)
    {
      if (situation->applied.has_value())
      {
        text.body = std::format(L"{} at {}.", Capitalized(std::wstring(AnswerVerb(*situation->applied))), place);
      }
      else if (_card.report == CommonLogic::RegionReportKind::EndedUnanswered && situation->ended.has_value())
      {
        text.body = std::format(L"It ended at {} there before anything was needed.", ClockText(*situation->ended, _feed.now));
      }
      else if (situation->actBy.has_value())
      {
        text.body = std::format(L"No order from you could arrive before {} there.", ClockText(*situation->actBy, _feed.now));
      }
    }
    else if (_card.actBy.has_value())
    {
      text.body = std::format(L"Standing orders {} at {} at {}.", AnswerVerb(known.doctrine.AnswerTo(situation->about.kind)), place,
                              ClockText(*_card.actBy, _feed.now));
    }
  }
  return text;
}

Headline HeadlineOf(const CommonLogic::Briefing& _briefing, const SeatFeed& _feed, std::size_t _unopened)
{
  Headline headline;
  const auto first = [&_briefing](CommonLogic::BriefingGroup _group) -> const CommonLogic::BriefingCard*
  {
    const auto found = std::ranges::find(_briefing.cards, _group, &CommonLogic::BriefingCard::group);
    return found != _briefing.cards.end() ? &*found : nullptr;
  };
  const std::wstring others =
    _unopened == 0 ? std::wstring() : std::format(L" {} other thing{} handled for you.", _unopened, _unopened == 1 ? L"" : L"s");

  // 1 and 2: what needs the player, and by when.
  const std::size_t needs = _briefing.CountOf(CommonLogic::BriefingGroup::NeedsYou);
  if (const CommonLogic::BriefingCard* card = first(CommonLogic::BriefingGroup::NeedsYou); card != nullptr)
  {
    const std::wstring by = card->decideBy.has_value() ? ClockText(*card->decideBy, _feed.now) : std::wstring();
    if (needs == 1)
    {
      headline.title = card->kind == CommonLogic::CardKind::Raid
                         ? std::format(L"Raiders are heading for {}.", RegionName(_feed, card->region))
                         : std::format(L"{}.", CardTextOf(*card, _feed).title);
      if (!by.empty())
      {
        headline.title += std::format(L" Decide by {}.", by);
      }
    }
    else
    {
      headline.title = std::format(L"{} things need you.", needs);
      if (!by.empty())
      {
        headline.title += std::format(L" The first by {}.", by);
      }
    }
    headline.line = L"Standing orders act if you don't." + others;
    return headline;
  }

  // 3: a siege nothing can reach.
  for (const CommonLogic::BriefingCard& card : _briefing.cards)
  {
    const CommonLogic::Situation* situation = FirstSituation(card, _feed);
    if (card.group == CommonLogic::BriefingGroup::HandledForYou && card.kind == CommonLogic::CardKind::Situation && situation != nullptr &&
        situation->about.kind == CommonLogic::SituationKind::SettlementUnderAssault && !situation->ended.has_value() &&
        (card.report == CommonLogic::RegionReportKind::ShortWindow || card.report == CommonLogic::RegionReportKind::TooLate))
    {
      const std::wstring place = SubjectText(*_feed.system, situation->about);
      headline.title = std::format(L"{} is under siege, and nothing can reach it in time.", place);
      if (const std::optional<CommonLogic::Ledger> ledger = LedgerOf(_feed, card.situations.front()); ledger.has_value())
      {
        const auto falls = std::ranges::find(ledger->rows, CommonLogic::LedgerEvent::Falls, &CommonLogic::LedgerRow::event);
        if (falls != ledger->rows.end() && falls->there.has_value())
        {
          headline.line = std::format(L"It can fall from {} there. Its last word will reach you.", ClockText(*falls->there, _feed.now));
        }
      }
      return headline;
    }
  }

  // 4: what standing orders will meet, and until when the player can change that.
  if (const CommonLogic::BriefingCard* card = first(CommonLogic::BriefingGroup::YoursToChange); card != nullptr)
  {
    headline.title = card->kind == CommonLogic::CardKind::Raid
                       ? std::format(L"Raiders are heading for {}. Standing orders will meet them.", RegionName(_feed, card->region))
                       : std::format(L"{}. Standing orders will handle it.", CardTextOf(*card, _feed).title);
    if (card->decideBy.has_value())
    {
      headline.line = std::format(L"You can change that until {}.", ClockText(*card->decideBy, _feed.now));
    }
    return headline;
  }

  // 5: an operation gone silent.
  for (const CommonLogic::BriefingCard& card : _briefing.cards)
  {
    if (card.kind == CommonLogic::CardKind::Operation && card.overdue)
    {
      const CommonLogic::OrderRecord* record = _feed.view->FindOrder(card.order);
      const std::optional<CommonLogic::Overdue> overdue = record != nullptr ? record->OverdueAt(_feed.now) : std::nullopt;
      headline.title = std::format(L"No word from {} since {}.", CardTextOf(card, _feed).title,
                                   overdue.has_value() ? ClockText(overdue->noWordSince, _feed.now) : std::wstring(L"it left"));
      if (card.due.has_value())
      {
        headline.line = std::format(L"It was due {}. Silence can be news.", ClockText(*card.due, _feed.now));
      }
      return headline;
    }
  }

  // 8: nothing has reached the seat yet.
  headline.quiet = true;
  if (_briefing.cards.empty() && _feed.view->Situations().empty() && _feed.view->Tracks().empty())
  {
    headline.title = L"No news yet.";
    std::wstring light;
    for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
    {
      light += std::format(L"{}{} {}", light.empty() ? L"" : L", ", Capitalized(Widen(region.name)), LightTo(_feed, region));
    }
    headline.line = std::format(L"Reports take time to reach you: {}.", light);
    return headline;
  }

  // 6 and 7: all quiet.
  if (_briefing.nextNews.has_value())
  {
    headline.title = std::format(L"All quiet. Next news at {}.", ClockText(*_briefing.nextNews, _feed.now));
    headline.line = L"Nothing needs you.";
    if (const CommonLogic::BriefingCard* handled = first(CommonLogic::BriefingGroup::HandledForYou); handled != nullptr)
    {
      headline.line += std::format(L" Lately: {}.", CardTextOf(*handled, _feed).title);
    }
    return headline;
  }
  headline.title = L"All quiet.";
  headline.line = L"Nothing needs you, and nothing you set in motion is due to report. Standing orders have the rest.";
  return headline;
}

} // namespace GameApp
