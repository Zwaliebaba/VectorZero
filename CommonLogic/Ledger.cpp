#include "pch.h"

#include "Ledger.h"

#include "LightDelay.h"
#include "Track.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace CommonLogic
{

namespace
{

/// What an order can still change, and so what a row carries a "leave by" for.
[[nodiscard]] bool OrderChanges(LedgerEvent _event) noexcept
{
  return _event == LedgerEvent::Answered || _event == LedgerEvent::AssaultAnswered || _event == LedgerEvent::Falls;
}

/// When the answer to _situation was applied there: at act-by by doctrine, or when the seat's answer
/// to it landed.
[[nodiscard]] SimTime AnsweredAt(const PlaceView& _view, PlaceId _region, const Situation& _situation)
{
  if (_situation.byOrder)
  {
    for (const OrderRecord& record : _view.Orders())
    {
      if (record.order.kind == OrderKind::Answer && record.order.recipient == _region && record.order.premise == _situation.about &&
          !record.lapsed && record.drafted.lands >= _situation.opened)
      {
        return record.drafted.lands;
      }
    }
  }
  return _situation.actBy.value_or(_situation.opened);
}

/// The last situation of _kind about _settlement that _region reported, opened no earlier than
/// _since.
[[nodiscard]] const Situation* LatestAbout(const PlaceView& _view, PlaceId _region, SituationKind _kind, BodyId _settlement, SimTime _since)
{
  const Situation* latest = nullptr;
  for (const SituationReading& reading : _view.Situations())
  {
    const Situation& situation = reading.report.situation;
    if (reading.report.region == _region && situation.about == SituationSubject{_kind, _settlement.index} && situation.opened >= _since)
    {
      latest = &situation;
    }
  }
  return latest;
}

/// The last transmission of _settlement heard since _since.
[[nodiscard]] const LastTransmission* FellSince(const PlaceView& _view, BodyId _settlement, SimTime _since)
{
  const LastTransmission* fell = nullptr;
  for (const LastTransmissionReading& reading : _view.LastTransmissions())
  {
    if (reading.transmission.settlement == _settlement && reading.transmission.fell >= _since)
    {
      fell = &reading.transmission;
    }
  }
  return fell;
}

} // namespace

Vec2 SeatLocation::PositionAt(const StarSystem& _system, double _timeSeconds) const
{
  return ForcePositionAt(_system, body, flight, _timeSeconds);
}

SimTime SeatLink::Lands(const StarSystem& _system, SimTime _sent) const
{
  const auto governorAt = [&](double _timeSeconds) { return _system.BodyPositionAt(governor, _timeSeconds); };
  return ArrivalAtReceiver(seat.PositionAt(_system, _sent.InSeconds()), _sent, governorAt, delayScaleHundredths).arrival;
}

SimTime SeatLink::LeaveBy(const StarSystem& _system, SimTime _landBy) const
{
  const auto seatAt = [&](double _timeSeconds) { return seat.PositionAt(_system, _timeSeconds); };
  return RetardedPosition(_system.BodyPositionAt(governor, _landBy.InSeconds()), _landBy, seatAt, delayScaleHundredths).emitted;
}

SimTime SeatLink::Heard(const StarSystem& _system, BodyId _where, SimTime _at) const
{
  const auto governorAt = [&](double _timeSeconds) { return _system.BodyPositionAt(governor, _timeSeconds); };
  const auto seatAt = [&](double _timeSeconds) { return seat.PositionAt(_system, _timeSeconds); };
  const SimTime relayed =
    _where == governor ? _at
                       : ArrivalAtReceiver(_system.BodyPositionAt(_where, _at.InSeconds()), _at, governorAt, delayScaleHundredths).arrival;
  return ArrivalAtReceiver(governorAt(relayed.InSeconds()), relayed, seatAt, delayScaleHundredths).arrival;
}

OrderMoments SeatLink::Answer(const StarSystem& _system, SimTime _sent) const
{
  const auto seatAt = [&](double _timeSeconds) { return seat.PositionAt(_system, _timeSeconds); };
  const auto governorAt = [&](double _timeSeconds) { return _system.BodyPositionAt(governor, _timeSeconds); };
  OrderMoments moments;
  moments.lands = Lands(_system, _sent);
  moments.acknowledged = ArrivalAtReceiver(governorAt(moments.lands.InSeconds()), moments.lands, seatAt, delayScaleHundredths).arrival;
  moments.done = moments.lands + CarryOutDuration(OrderKind::Answer);
  moments.resultKnown = ArrivalAtReceiver(governorAt(moments.done.InSeconds()), moments.done, seatAt, delayScaleHundredths).arrival;
  return moments;
}

std::optional<SimDuration> Ledger::Margin() const
{
  if (!reaches.has_value())
  {
    return std::nullopt;
  }
  const std::optional<SimTime>& there = rows[*reaches].there;
  if (!there.has_value())
  {
    return std::nullopt;
  }
  return *there - order.lands;
}

ArrivalBound ArrivalBoundOf(const PlaceView& _view, const Situation& _situation, const StarSystem& _system)
{
  const BodyId settlement{static_cast<std::uint16_t>(_situation.about.subject)};
  if (const SettlementReading* reading = _view.FindSettlement(settlement); reading != nullptr && reading->report.siegeSince.has_value())
  {
    const std::vector<ForceId>& there = reading->report.contacts;
    if (!_situation.contact.has_value() || std::ranges::binary_search(there, *_situation.contact))
    {
      return {*reading->report.siegeSince, true};
    }
  }
  if (_situation.contact.has_value())
  {
    if (const Track* track = _view.Find(*_situation.contact); track != nullptr)
    {
      return {EarliestArrival(track->Current().report, _system, settlement), false};
    }
  }
  else
  {
    std::optional<SimTime> soonest;
    for (const SituationReading& reading : _view.Situations())
    {
      const Situation& inbound = reading.report.situation;
      if (inbound.about == SituationSubject{SituationKind::UnknownContactInbound, _situation.about.subject} &&
          inbound.contact.has_value() && !inbound.ended.has_value())
      {
        const SimTime at = ArrivalBoundOf(_view, inbound, _system).at;
        soonest = soonest.has_value() ? std::min(*soonest, at) : at;
      }
    }
    if (soonest.has_value())
    {
      return {*soonest, false};
    }
  }
  return {_situation.opened + ShortestWarning(_system, settlement, _view.Cover(), _situation.opened), false};
}

ArrivalBound ArrivalToldOf(const PlaceView& _view, const Situation& _situation, const StarSystem& _system)
{
  ArrivalBound arrival = ArrivalBoundOf(_view, _situation, _system);
  const Track* const track = _situation.contact.has_value() ? _view.Find(*_situation.contact) : nullptr;
  if (!arrival.known && track != nullptr)
  {
    arrival.at = EarliestLanding(track->Current().report, _system, BodyId{static_cast<std::uint16_t>(_situation.about.subject)});
  }
  return arrival;
}

SimTime EstimatedActBy(const Situation& _situation, SimTime _arrival) noexcept
{
  if (_situation.about.kind == SituationKind::UnknownContactInbound)
  {
    return std::max(_situation.opened, _arrival - SimDuration::Hours(INBOUND_ACT_BY_HOURS));
  }
  return _arrival;
}

bool NoSiegeHeard(const Situation& _situation, const ArrivalBound& _arrival, const SeatLink& _link, const StarSystem& _system, SimTime _now)
{
  if (_situation.actBy.has_value() || _situation.applied.has_value() || _situation.ended.has_value() ||
      !IsAboutSettlement(_situation.about.kind) || _situation.about.kind == SituationKind::UnknownContactInbound || _arrival.known ||
      _arrival.at > _now)
  {
    return false;
  }
  // A siege that began at the bound is heard here a light delay later; until then no news is no news.
  const BodyId settlement{static_cast<std::uint16_t>(_situation.about.subject)};
  return _link.Heard(_system, settlement, _arrival.at) <= _now;
}

Ledger ReadLedger(const PlaceView& _view, const SituationReading& _reading, const StarSystem& _system, const LedgerInputs& _inputs)
{
  const PlaceId region = _reading.report.region;
  const Situation& situation = _reading.report.situation;
  const SeatLink& link = _inputs.link;
  const BodyId governor = link.governor;
  const BodyId settlement{static_cast<std::uint16_t>(situation.about.subject)};
  const bool aboutSettlement = IsAboutSettlement(situation.about.kind);

  Ledger ledger;
  ledger.region = region;
  ledger.situation = situation.id;
  ledger.order = link.Answer(_system, _inputs.now);

  // A row of what happened at _where at _there, or can first happen, heard or not yet heard.
  const auto add = [&](LedgerEvent _event, SimTime _there, BodyId _where, bool _known, bool _earliest) -> LedgerRow&
  {
    LedgerRow row;
    row.event = _event;
    row.there = _there;
    row.here = link.Heard(_system, _where, _there);
    row.earliest = _earliest;
    row.mark = _known ? LedgerMark::Known : (_there <= _inputs.now ? LedgerMark::NotYetHeard : LedgerMark::Ahead);
    ledger.rows.push_back(row);
    return ledger.rows.back();
  };

  // What the report says: it opened, from the reading the governor raised it from, and it was
  // answered or ended; or doctrine answers it at act-by.
  if (situation.about.kind == SituationKind::UnknownContactInbound && situation.observation.has_value())
  {
    const Observation& seen = *situation.observation;
    LedgerRow& opened = add(LedgerEvent::Opened, seen.lightLeft, settlement, true, false);
    opened.rangeMeters = Distance(seen.positionMeters, _system.BodyPositionAt(settlement, seen.lightLeft.InSeconds()));
    opened.brightness = seen.brightness;
  }
  else
  {
    static_cast<void>(add(LedgerEvent::Opened, situation.opened, governor, true, false));
  }

  const ArrivalBound arrival = aboutSettlement ? ArrivalBoundOf(_view, situation, _system) : ArrivalBound{situation.opened, false};
  if (situation.applied.has_value())
  {
    LedgerRow& answered = add(LedgerEvent::Answered, AnsweredAt(_view, region, situation), governor, true, false);
    answered.response = situation.applied;
    answered.byOrder = situation.byOrder;
  }
  else if (situation.ended.has_value())
  {
    static_cast<void>(add(LedgerEvent::Ended, *situation.ended, governor, true, false));
  }
  else if (situation.actBy.has_value())
  {
    static_cast<void>(add(LedgerEvent::Answered, *situation.actBy, governor, false, false));
  }
  else if (aboutSettlement)
  {
    // The governor has given no act-by yet: the soonest the arrival allows.
    LedgerRow& answered = add(LedgerEvent::Answered, EstimatedActBy(situation, arrival.at), governor, false, true);
    if (NoSiegeHeard(situation, arrival, link, _system, _inputs.now))
    {
      answered.mark = LedgerMark::NoSiegeHeard;
    }
  }

  // What follows at the settlement: the contact arrives, doctrine answers the assault, and the
  // settlement can fall. Once the situation has ended, only what has been heard.
  if (aboutSettlement)
  {
    const bool open = !situation.ended.has_value();
    if (arrival.known || open)
    {
      static_cast<void>(add(LedgerEvent::Arrived, arrival.at, settlement, arrival.known, !arrival.known));
    }

    if (situation.about.kind != SituationKind::SettlementUnderAssault)
    {
      const Situation* assault = LatestAbout(_view, region, SituationKind::SettlementUnderAssault, settlement, situation.opened);
      if (assault != nullptr && assault->applied.has_value())
      {
        LedgerRow& answered = add(LedgerEvent::AssaultAnswered, AnsweredAt(_view, region, *assault), governor, true, false);
        answered.response = assault->applied;
        answered.byOrder = assault->byOrder;
      }
      else if (open && assault != nullptr && assault->actBy.has_value() && !assault->ended.has_value())
      {
        static_cast<void>(add(LedgerEvent::AssaultAnswered, *assault->actBy, governor, false, false));
      }
      else if (open && assault == nullptr)
      {
        static_cast<void>(
          add(LedgerEvent::AssaultAnswered, arrival.at + SimDuration::Hours(ASSAULT_ACT_BY_HOURS), governor, false, !arrival.known));
      }
    }

    if (const LastTransmission* fell = FellSince(_view, settlement, situation.opened); fell != nullptr)
    {
      static_cast<void>(add(LedgerEvent::Falls, fell->fell, settlement, true, false));
    }
    else if (open)
    {
      static_cast<void>(add(LedgerEvent::Falls, arrival.at + SiegeClock(_inputs.settlementKind), settlement, false, true));
    }
  }

  std::ranges::stable_sort(ledger.rows, [](const LedgerRow& _a, const LedgerRow& _b)
                           { return _a.there < _b.there || (_a.there == _b.there && _a.event < _b.event); });

  // An answer sent now: where it lands among the rows, and its result right after it.
  LedgerRow lands;
  lands.event = LedgerEvent::OrderLands;
  lands.there = ledger.order.lands;
  lands.here = _inputs.now;
  LedgerRow result;
  result.event = LedgerEvent::ResultKnown;
  result.here = ledger.order.resultKnown;
  const auto after = std::ranges::find_if(ledger.rows, [&](const LedgerRow& _row) { return _row.there > ledger.order.lands; });
  const auto placed = ledger.rows.insert(after, {lands, result});
  const std::size_t landsAt = static_cast<std::size_t>(placed - ledger.rows.begin());

  for (std::size_t index = 0; index < ledger.rows.size(); ++index)
  {
    LedgerRow& row = ledger.rows[index];
    if (!OrderChanges(row.event) || !row.there.has_value())
    {
      continue;
    }
    row.leaveBy = link.LeaveBy(_system, *row.there);
    if (!ledger.reaches.has_value() && index > landsAt && row.mark != LedgerMark::Known)
    {
      ledger.reaches = index;
    }
  }
  return ledger;
}

} // namespace CommonLogic
