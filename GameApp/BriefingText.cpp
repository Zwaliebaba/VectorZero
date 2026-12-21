#include "pch.h"

#include "BriefingText.h"

#include "Desk.h"
#include "Ledger.h"
#include "BaseModel.h"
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

/// How a raid that is over ended, read from the situations its card folds (the owner's answer of 14
/// December 2026): its siege, if one was laid; help sent to the siege's place; and the answer to the
/// unknown ships at the place they struck. The view keeps no record of a fight, so nothing here
/// claims one.
struct RaidEnding
{
  const CommonLogic::Situation* siege = nullptr;   // the raid's siege that ended last
  const CommonLogic::Situation* help = nullptr;    // help sent to the siege's place
  const CommonLogic::Situation* inbound = nullptr; // the unknown ships at the siege's place, or else the first place
  bool boughtOff = false;
};

[[nodiscard]] RaidEnding EndingOf(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed)
{
  RaidEnding ending;
  std::vector<const CommonLogic::Situation*> members;
  for (const std::size_t index : _card.situations)
  {
    if (const CommonLogic::SituationReading* reading = ReadingAt(_feed, index); reading != nullptr)
    {
      members.push_back(&reading->report.situation);
    }
  }
  for (const CommonLogic::Situation* situation : members)
  {
    if (situation->about.kind == CommonLogic::SituationKind::SettlementUnderAssault &&
        (ending.siege == nullptr || situation->ended > ending.siege->ended))
    {
      ending.siege = situation;
    }
  }
  for (const CommonLogic::Situation* situation : members)
  {
    const bool atSiege = ending.siege != nullptr && situation->about.subject == ending.siege->about.subject;
    if (situation->about.kind == CommonLogic::SituationKind::UnknownContactInbound &&
        (ending.inbound == nullptr || (atSiege && ending.inbound->about.subject != ending.siege->about.subject)))
    {
      ending.inbound = situation;
    }
    if (situation->about.kind == CommonLogic::SituationKind::SettlementThreatened && atSiege &&
        (situation->applied == Response::RelieveAtOnce || situation->applied == Response::RelieveWhenTheClockStarts))
    {
      ending.help = situation;
    }
  }
  ending.boughtOff = ending.siege != nullptr && ending.siege->applied == Response::BuyThemOff;
  return ending;
}

/// Who chose an answer: the seat's order, or standing orders.
[[nodiscard]] std::wstring_view ChosenBy(const CommonLogic::Situation& _situation) noexcept
{
  return _situation.byOrder ? L"your order" : L"standing orders";
}

/// The inbound situation a raid's card names as its last (A-15), if it names one.
[[nodiscard]] const CommonLogic::Situation* LastInboundOf(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed) noexcept
{
  const CommonLogic::SituationReading* reading = _card.lastInbound.has_value() ? ReadingAt(_feed, *_card.lastInbound) : nullptr;
  return reading != nullptr ? &reading->report.situation : nullptr;
}

} // namespace

bool ContactNamed(const CommonLogic::PlaceView& _view, CommonLogic::ForceId _contact) noexcept
{
  const CommonLogic::IdentificationReading* known = _view.FindIdentification(_contact);
  return known != nullptr && known->identification.empire != CommonLogic::TRADER_EMPIRE;
}

std::optional<CommonLogic::ForceId> FirstRaidContact(const SeatFeed& _feed)
{
  std::optional<CommonLogic::ForceId> first;
  std::optional<CommonLogic::SimTime> opened;
  for (const CommonLogic::SituationReading& reading : _feed.view->Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (situation.about.kind == CommonLogic::SituationKind::UnknownContactInbound && (!opened.has_value() || situation.opened < *opened))
    {
      first = situation.contact;
      opened = situation.opened;
    }
  }
  return first;
}

std::optional<std::wstring> CallSignOf(const SeatFeed& _feed, CommonLogic::ForceId _contact)
{
  if (FirstRaidContact(_feed) != _contact)
  {
    return std::nullopt;
  }
  return std::wstring(CALL_SIGN);
}

bool RaidersNamed(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed)
{
  if (_card.sacked || _card.lost || EndingOf(_card, _feed).siege != nullptr)
  {
    return true;
  }
  return _card.contact.has_value() && ContactNamed(*_feed.view, *_card.contact);
}

namespace
{

[[nodiscard]] std::wstring CardTitleOf(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed)
{
  const std::wstring region = RegionName(_feed, _card.region);
  switch (_card.kind)
  {
  case CommonLogic::CardKind::Raid:
  {
    // The first raid's contact goes by the name it answers to (D414).
    const std::optional<std::wstring> callSign = _card.contact.has_value() ? CallSignOf(_feed, *_card.contact) : std::nullopt;
    return std::format(L"{} heading for {}", callSign.value_or(L"Unknown ships"), region);
  }
  case CommonLogic::CardKind::RaidOver:
  {
    const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
    if (_card.lost && _card.lastTransmission < last.size())
    {
      return std::format(L"Raid on {}: over \u2014 {} lost", region,
                         BodyName(*_feed.system, last[_card.lastTransmission].transmission.settlement));
    }
    // Ships nobody has named are unknown ships, not raiders, until a siege or a sighting names them (D397);
    // the first raid's contact keeps the name it answers to throughout (D414).
    const std::optional<std::wstring> callSign = _card.contact.has_value() ? CallSignOf(_feed, *_card.contact) : std::nullopt;
    const std::wstring raid = callSign.has_value()         ? std::format(L"{} at {}", *callSign, region)
                              : RaidersNamed(_card, _feed) ? std::format(L"Raid on {}", region)
                                                           : std::format(L"Unknown ships at {}", region);
    const bool held = !_card.sacked && !EndingOf(_card, _feed).boughtOff;
    if (held && _card.endedBecause == CommonLogic::SituationEnd::Lost)
    {
      return raid + L": lost from view";
    }
    if (held && _card.endedBecause == CommonLogic::SituationEnd::TurnedAway)
    {
      return raid + L": over \u2014 turned away";
    }
    return std::format(L"{}: over{}", raid,
                       _card.sacked ? L" \u2014 sacked" : (EndingOf(_card, _feed).boughtOff ? L" \u2014 bought off" : L""));
  }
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
  std::wstring title = SituationTitle(situation->about.kind, SubjectText(*_feed.system, situation->about, _feed.view), region);
  if (_card.group == CommonLogic::BriefingGroup::HandledForYou && _card.report.has_value())
  {
    const std::wstring place = SubjectText(*_feed.system, situation->about, _feed.view);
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

std::wstring SackText(const CommonLogic::LastTransmission& _sack, const CommonLogic::StarSystem& _system, CommonLogic::SimTime _now,
                      std::optional<CommonLogic::SimDuration> _startSinceMonday)
{
  const std::wstring when = _startSinceMonday.has_value() ? ClockText(_sack.fell, _now, *_startSinceMonday) : ClockText(_sack.fell, _now);
  std::wstring took;
  if (_sack.materialsTakenTenths > 0)
  {
    took = UnitsText(_sack.materialsTakenTenths) + L" materials";
  }
  if (_sack.propellantTakenTenths > 0)
  {
    took += (took.empty() ? L"" : L" and ") + UnitsText(_sack.propellantTakenTenths) + L" propellant";
  }
  return std::format(L"{} was sacked at {}: the raiders took {}, and left.", BodyName(_system, _sack.settlement), when,
                     took.empty() ? std::wstring(L"nothing") : took);
}

std::wstring RaidOverBody(const CommonLogic::BriefingCard& _card, const SeatFeed& _feed,
                          std::optional<CommonLogic::SimDuration> _startSinceMonday)
{
  const auto when = [&](CommonLogic::SimTime _time)
  { return _startSinceMonday.has_value() ? ClockText(_time, _feed.now, *_startSinceMonday) : ClockText(_time, _feed.now); };
  const auto place = [&](const CommonLogic::Situation& _situation) { return SubjectText(*_feed.system, _situation.about, _feed.view); };
  const auto answered = [&](const CommonLogic::Situation* _situation)
  {
    return _situation != nullptr && _situation->applied.has_value()
             ? std::format(L" {} at {}, by {}.", Capitalized(std::wstring(AnswerVerb(*_situation->applied))), place(*_situation),
                           ChosenBy(*_situation))
             : std::wstring();
  };
  const std::wstring ended = _card.ended.has_value() ? std::format(L" It ended at {} there.", when(*_card.ended)) : std::wstring();
  const RaidEnding ending = EndingOf(_card, _feed);

  // A sack at home, or a settlement fallen or scuttled: its last transmission tells the end.
  const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
  if ((_card.sacked || _card.lost) && _card.lastTransmission < last.size())
  {
    const CommonLogic::LastTransmission& transmission = last[_card.lastTransmission].transmission;
    const std::wstring told = _card.sacked ? SackText(transmission, *_feed.system, _feed.now, _startSinceMonday)
                                           : std::format(L"{} {} at {} there.", BodyName(*_feed.system, transmission.settlement),
                                                         transmission.scuttled ? L"was scuttled" : L"fell", when(transmission.fell));
    return told + answered(ending.siege);
  }
  if (ending.boughtOff)
  {
    return std::format(L"Bought off at {}, by {}.", place(*ending.siege), ChosenBy(*ending.siege)) + ended;
  }
  if (ending.siege != nullptr && ending.help != nullptr)
  {
    return std::format(L"The siege of {} was lifted; help went, by {}.", place(*ending.siege), ChosenBy(*ending.help)) + ended;
  }
  if (ending.siege != nullptr)
  {
    return std::format(L"The siege of {} was lifted.", place(*ending.siege)) + answered(ending.siege) + ended;
  }

  // A-15: no siege, and the seat knows why the raid's last inbound situation ended. The answer is told
  // as done, at the place the raiders made for.
  const CommonLogic::Situation* lastInbound = LastInboundOf(_card, _feed);
  if (lastInbound != nullptr && lastInbound->ended.has_value())
  {
    const std::wstring where = place(*lastInbound);
    const std::optional<std::wstring> callSign = _card.contact.has_value() ? CallSignOf(_feed, *_card.contact) : std::nullopt;
    const std::wstring who = callSign.value_or(RaidersNamed(_card, _feed) ? L"The raiders" : L"The unknown ships");
    const std::wstring_view were = callSign.has_value() ? L"was" : L"were"; // one ship by its name (D414)
    std::wstring done;
    if (lastInbound->applied.has_value())
    {
      switch (*lastInbound->applied)
      {
      case Response::StandTo:
        done = std::format(L" {} raised the alert, by {}.", where, ChosenBy(*lastInbound));
        break;
      case Response::Shadow:
        done = std::format(L" {} sent a ship to scout them, by {}.", where, ChosenBy(*lastInbound));
        break;
      case Response::CoverTheApproach:
        done = std::format(L" {} sent its guard out to meet them, by {}.", where, ChosenBy(*lastInbound));
        break;
      default:
        done = answered(lastInbound);
        break;
      }
    }
    switch (_card.endedBecause)
    {
    case CommonLogic::SituationEnd::Arrived:
      if (_card.placeWord.has_value())
      {
        return std::format(L"{} reached {} at {}{}; no siege was laid.", who, where, when(*_card.placeWord),
                           _card.fought ? L" and fought there" : L" and left") +
               done;
      }
      break;
    case CommonLogic::SituationEnd::TurnedAway:
      return std::format(L"{} turned away at {}, before {}.", who, when(*lastInbound->ended), where) + done;
    case CommonLogic::SituationEnd::Lost:
      return std::format(L"{} {} lost from view at {}, bound for {}.", who, were, when(*lastInbound->ended), where) + done;
    default:
      break;
    }
  }
  return L"No siege had been heard." + answered(ending.inbound) + ended;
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
  // No guard reported at the place is none, as the comparison counts it (C-09): neither scouting nor
  // meeting them outside can be done without one.
  if ((_answer.response == Response::Shadow || _answer.response == Response::CoverTheApproach) && _inputs.guardPoints.value_or(0) <= 0)
  {
    return _short ? std::wstring(L"Now it would raise the alert: no guard there.")
                  : std::format(L"Now: {} has no guard, so this would act as Raise the alert.", _place);
  }
  // Only "Meet them outside" goes out to fight, so only it can turn into staying in (5.9); the
  // guard it counts is not dug in.
  if (_answer.response == Response::CoverTheApproach && _answer.wouldFight == false && _answer.ownPoints.has_value() &&
      _inputs.enemyLowPoints.has_value() && _inputs.enemyHighPoints.has_value())
  {
    if (_short)
    {
      return std::wstring(L"Now it would stay in: odds over your limit.");
    }
    return std::format(L"Now: {} against {} to {} is worse than your limit of {}, so the guard would stay in and raise the alert.",
                       *_answer.ownPoints, *_inputs.enemyLowPoints, *_inputs.enemyHighPoints, FightLimitPhrase(_inputs.limit));
  }
  return std::nullopt;
}

std::wstring RegionName(const SeatFeed& _feed, CommonLogic::PlaceId _region)
{
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, _region);
  return region != nullptr ? Capitalized(Widen(region->name)) : std::format(L"Region {}", _region.index);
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
    sentence +=
      std::format(L"Could reach {} from {}.", SubjectText(*_feed.system, situation->about, _feed.view), ClockText(arrival.at, _feed.now));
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
  else if (_card.kind == CommonLogic::CardKind::RaidOver)
  {
    text.body = RaidOverBody(_card, _feed, std::nullopt);
  }
  else if (situation != nullptr && brief != nullptr)
  {
    const KnownDoctrine known = KnownDoctrineOf(*brief, *_feed.view);
    const std::wstring place = SubjectText(*_feed.system, situation->about, _feed.view);
    if (_card.group == CommonLogic::BriefingGroup::HandledForYou && _card.report == CommonLogic::RegionReportKind::NoSiegeHeard)
    {
      // Its contact could have arrived and no siege has been heard: standing orders hold, and the seat watches.
      text.body = L"Watch: no siege heard. Standing orders hold until one is.";
    }
    else if (_card.group == CommonLogic::BriefingGroup::HandledForYou)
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

} // namespace GameApp
