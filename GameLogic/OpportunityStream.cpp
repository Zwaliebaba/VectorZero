#include "pch.h"

#include "OpportunityStream.h"

#include "LightDelay.h"
#include "Pool.h"
#include "SaveArchive.h"
#include "Ship.h"
#include "Universe.h"

#include <algorithm>
#include <cstddef>

namespace GameLogic
{

namespace
{

using CommonLogic::OpportunityKind;
using CommonLogic::OpportunityOffer;
using CommonLogic::OpportunityRefusal;
using CommonLogic::OpportunityState;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

/// An opportunity's least size in a save: its kind, its state, its origin, three times and the
/// presence byte of its answer.
constexpr std::size_t OPPORTUNITY_BYTES = 1 + 1 + 2 + 3 * 8 + 1 + 1;

/// The draw of a kind: a tenth of the stream, 0 to 9, against the shares of OPPORTUNITY_KINDS.
constexpr std::uint32_t SHARE_TENTHS = 10;

/// Whether an opportunity in _state has been answered at the seat.
[[nodiscard]] constexpr bool IsAnswered(OpportunityState _state) noexcept
{
  return _state == OpportunityState::Taking || _state == OpportunityState::Taken || _state == OpportunityState::Declined ||
         _state == OpportunityState::Lapsed;
}

void SerializeTime(NeuronCore::SaveArchive& _archive, SimTime& _time)
{
  _time.Serialize(_archive);
}

} // namespace

bool OpportunityStream::Start(Universe& _universe, CommonLogic::SeatId _seat, CommonLogic::PlaceId _region, CommonLogic::BodyId _origin,
                              SimTime _firstSessionEnds)
{
  if (m_running || _firstSessionEnds < _universe.m_now)
  {
    return false;
  }
  m_running = true;
  m_seat = _seat;
  m_region = _region;
  m_origin = _origin;
  m_firstSessionEnds = _firstSessionEnds;
  ScheduleArising(_universe, 0);
  return true;
}

void OpportunityStream::ScheduleArising(Universe& _universe, std::uint32_t _index)
{
  // The first arises inside the first session, a fixed time after the stream starts, with no jitter
  // drawn (D262).
  if (_index == 0)
  {
    const SimTime first = _universe.m_now + SimDuration::Minutes(CommonLogic::OPPORTUNITY_FIRST_ARISES_MINUTES);
    static_cast<void>(_universe.m_queue.Schedule(_universe.m_now, first, EventKind::OpportunityArises, _index, first.InMilliseconds()));
    return;
  }

  // Each after it keeps a slot whole intervals after the first session, shifted by a jitter of whole
  // minutes, drawn evenly from either side (3.1). Where the first arose inside the first session, the
  // second keeps the first slot. A stream started before D262, whose first arose in the first slot
  // itself, keeps the slots it had, so a carried save's stream goes on as it was.
  const bool firstInSession = !m_opportunities.empty() && m_opportunities.front().arose < m_firstSessionEnds;
  const std::int64_t slotIndex = static_cast<std::int64_t>(_index) + (firstInSession ? 0 : 1);
  const auto span = static_cast<std::uint32_t>(2 * CommonLogic::OPPORTUNITY_JITTER_MINUTES + 1);
  const std::int64_t jitterMinutes = static_cast<std::int64_t>(m_random.Below(span)) - CommonLogic::OPPORTUNITY_JITTER_MINUTES;
  const SimTime slot = m_firstSessionEnds + SimDuration::Minutes(CommonLogic::OPPORTUNITY_EVERY_MINUTES * slotIndex);
  SimTime arises = slot + SimDuration::Minutes(jitterMinutes);
  if (arises < _universe.m_now)
  {
    arises = _universe.m_now;
  }
  static_cast<void>(_universe.m_queue.Schedule(_universe.m_now, arises, EventKind::OpportunityArises, _index, arises.InMilliseconds()));
}

void OpportunityStream::Arise(Universe& _universe, std::uint32_t _index)
{
  if (!m_running || _index != m_opportunities.size())
  {
    return;
  }

  OpportunityOffer opportunity;
  opportunity.kind = CommonLogic::KindOfShare(m_random.Below(SHARE_TENTHS));
  opportunity.origin = m_origin;
  opportunity.arose = _universe.m_now;

  // What arose elsewhere is known at the seat when its light gets there (D81).
  const World& world = _universe.m_world;
  const CommonLogic::PlaceId seatPlace = world.SeatPlace(m_seat);
  const CommonLogic::Vec2 emitter = world.System().BodyPositionAt(m_origin, _universe.m_now.InSeconds());
  opportunity.offered = CommonLogic::ArrivalAtReceiver(
                          emitter, _universe.m_now, [&](double _timeSeconds) { return world.PlacePositionAt(seatPlace, _timeSeconds); },
                          _universe.m_delayScaleHundredths)
                          .arrival;
  opportunity.expires = opportunity.offered + SimDuration::Hours(CommonLogic::TuningOf(opportunity.kind).expiryHours);
  m_opportunities.push_back(opportunity);
  static_cast<void>(_universe.m_queue.Schedule(_universe.m_now, opportunity.offered, EventKind::OpportunityOffered, _index, 0));

  ScheduleArising(_universe, _index + 1);
}

void OpportunityStream::Offer(Universe& _universe, std::uint32_t _index)
{
  if (_index >= m_opportunities.size() || m_opportunities[_index].state != OpportunityState::OnItsWay)
  {
    return;
  }
  OpportunityOffer& opportunity = m_opportunities[_index];
  opportunity.state = OpportunityState::Open;
  static_cast<void>(_universe.m_queue.Schedule(_universe.m_now, opportunity.expires, EventKind::OpportunityExpires, _index, 0));
  Report(_universe, _index, false);
}

void OpportunityStream::Expire(Universe& _universe, std::uint32_t _index)
{
  if (_index < m_opportunities.size() && m_opportunities[_index].state == OpportunityState::Open)
  {
    m_opportunities[_index].state = OpportunityState::Expired;
    Report(_universe, _index, false);
  }
}

std::optional<OpportunityRefusal> OpportunityStream::Answer(Universe& _universe, CommonLogic::SeatId _seat, std::uint32_t _index,
                                                            bool _take)
{
  if (_index >= m_opportunities.size())
  {
    return OpportunityRefusal::NoSuchOpportunity;
  }
  if (_seat != m_seat || _seat.index >= _universe.m_world.SeatCount())
  {
    return OpportunityRefusal::NoSuchSeat;
  }
  OpportunityOffer& opportunity = m_opportunities[_index];
  if (opportunity.state != OpportunityState::Open || _universe.m_now >= opportunity.expires)
  {
    return OpportunityRefusal::NotOpen;
  }

  opportunity.answered = _universe.m_now;
  if (!_take)
  {
    opportunity.state = OpportunityState::Declined;
    Report(_universe, _index, false);
    return std::nullopt;
  }

  // The answer travels from the seat to the region that carries it out: seconds inside a group,
  // nothing at all when the seat is at the region's own body.
  const World& world = _universe.m_world;
  const CommonLogic::Vec2 emitter = world.PlacePositionAt(world.SeatPlace(m_seat), _universe.m_now.InSeconds());
  const SimTime lands = CommonLogic::ArrivalAtReceiver(
                          emitter, _universe.m_now, [&](double _timeSeconds) { return world.PlacePositionAt(m_region, _timeSeconds); },
                          _universe.m_delayScaleHundredths)
                          .arrival;
  opportunity.state = OpportunityState::Taking;
  static_cast<void>(_universe.m_queue.Schedule(_universe.m_now, lands, EventKind::OpportunityAnswerLands, _index, 0));
  Report(_universe, _index, false);
  return std::nullopt;
}

void OpportunityStream::Land(Universe& _universe, std::uint32_t _index)
{
  if (_index >= m_opportunities.size() || m_opportunities[_index].state != OpportunityState::Taking)
  {
    return;
  }
  CarryOut(_universe, _index);
  // What came of it is the region's to tell: the seat hears when the light gets there.
  Report(_universe, _index, true);
}

void OpportunityStream::Traded(Universe& _universe, std::uint32_t _ship, bool _traded, const TraderGoods& _goods)
{
  const auto called = std::ranges::find(m_opportunities, std::optional<std::uint32_t>{_ship}, &OpportunityOffer::trader);
  if (called == m_opportunities.end())
  {
    return;
  }
  // The trade is news at the seat when the ship docks, as the light from the base tells it (D140).
  CommonLogic::TradeOutcome trade;
  trade.docked = _universe.m_now;
  trade.traded = _traded;
  trade.gotMaterialsTenths = _goods.brings.materialsTenths;
  trade.gotPropellantTenths = _goods.brings.propellantTenths;
  trade.gaveMaterialsTenths = _goods.takes.materialsTenths;
  trade.gavePropellantTenths = _goods.takes.propellantTenths;
  const auto index = static_cast<std::uint32_t>(called - m_opportunities.begin());
  const World& world = _universe.m_world;
  const CommonLogic::Vec2 from = world.System().BodyPositionAt(_universe.m_ships.at(_ship).body, _universe.m_now.InSeconds());
  _universe.m_world.Tell(m_region, from, m_seat, CommonLogic::OpportunityReport{index, m_region, *called, trade}, _universe.m_now,
                         _universe.m_delayScaleHundredths, _universe.m_queue);
}

void OpportunityStream::Report(Universe& _universe, std::uint32_t _index, bool _fromRegion) const
{
  // Offered, answered and expired are known at the seat as they happen; what the region did, when
  // its light reaches the seat (ADR-033).
  World& world = _universe.m_world;
  const CommonLogic::PlaceId from = _fromRegion ? m_region : world.SeatPlace(m_seat);
  world.Tell(from, world.PlacePositionAt(from, _universe.m_now.InSeconds()), m_seat,
             CommonLogic::OpportunityReport{_index, m_region, m_opportunities.at(_index), std::nullopt}, _universe.m_now,
             _universe.m_delayScaleHundredths, _universe.m_queue);
}

void OpportunityStream::CarryOut(Universe& _universe, std::uint32_t _index)
{
  OpportunityOffer& opportunity = m_opportunities[_index];
  const CommonLogic::OpportunityTuning& tuning = CommonLogic::TuningOf(opportunity.kind);

  // A trader's goods change hands when its ship docks, hours from now, and are paid for then, from
  // what the stores hold above their reserves; if they cannot pay then, nothing changes hands (D125,
  // ADR-033). Nothing is paid when the answer lands, so a trader's offer never lapses for want of
  // goods; it lapses only when no ship can be sent.
  if (opportunity.kind == OpportunityKind::TraderOffersPropellant || opportunity.kind == OpportunityKind::TraderOffersMaterials)
  {
    opportunity.trader = CallTrader(_universe, opportunity);
    opportunity.state = opportunity.trader.has_value() ? OpportunityState::Taken : OpportunityState::Lapsed;
    return;
  }

  // Anything else is paid now, from what the stores hold above their reserves (D45); a region that
  // cannot pay lets it lapse.
  const std::optional<std::uint32_t> materials = _universe.StoreOf(m_region, CommonLogic::Resource::Materials);
  const std::optional<std::uint32_t> propellant = _universe.StoreOf(m_region, CommonLogic::Resource::Propellant);
  const std::int64_t costMaterials = tuning.costMaterials * CommonLogic::TENTHS_PER_UNIT;
  const std::int64_t costPropellant = tuning.costPropellant * CommonLogic::TENTHS_PER_UNIT;
  const bool paysMaterials = costMaterials == 0 || (materials.has_value() && _universe.CanPayAboveReserve(*materials, costMaterials));
  const bool paysPropellant = costPropellant == 0 || (propellant.has_value() && _universe.CanPayAboveReserve(*propellant, costPropellant));
  if (!paysMaterials || !paysPropellant)
  {
    opportunity.state = OpportunityState::Lapsed;
    return;
  }
  if (costMaterials > 0 && materials.has_value())
  {
    _universe.Pay(*materials, costMaterials);
  }
  if (costPropellant > 0 && propellant.has_value())
  {
    _universe.Pay(*propellant, costPropellant);
  }
  opportunity.state = OpportunityState::Taken;

  switch (opportunity.kind)
  {
  case OpportunityKind::SurveyFind:
    TakeHoursOffResearch(_universe, tuning.researchHours);
    return;
  case OpportunityKind::Derelict:
    // What is salvaged goes into the stores, up to their limits.
    if (materials.has_value() && tuning.gainMaterials > 0)
    {
      _universe.Deliver(*materials, tuning.gainMaterials * CommonLogic::TENTHS_PER_UNIT);
    }
    if (propellant.has_value() && tuning.gainPropellant > 0)
    {
      _universe.Deliver(*propellant, tuning.gainPropellant * CommonLogic::TENTHS_PER_UNIT);
    }
    return;
  case OpportunityKind::BodyWorthClaiming:
    // The claim is the opportunity itself, taken: its origin is the body, kept for stage B.
  case OpportunityKind::TraderOffersPropellant:
  case OpportunityKind::TraderOffersMaterials:
    // A trader's offer was answered above, and never reaches here.
    return;
  }
}

void OpportunityStream::TakeHoursOffResearch(Universe& _universe, std::int64_t _hours) const
{
  // The find is taken whether or not anything is under way; with no Lab or nothing under way, its
  // hours are lost, and nothing is banked for the next item (ADR-033).
  static_cast<void>(_universe.HastenResearch(_universe.m_world.PlaceAt(m_region).empire, SimDuration::Hours(_hours)));
}

std::optional<std::uint32_t> OpportunityStream::CallTrader(Universe& _universe, const OpportunityOffer& _offer) const
{
  // The trader calls at the home base, Cradle (D125), from the home bound group, so that it docks
  // within hours (D139): from the group's first body that is not the base's own, Veil in Valen. It
  // brings the offer's gain and takes its cost, in tenths.
  const std::optional<std::uint32_t> home = _universe.HomeOutpostOf(_universe.m_world.PlaceAt(m_region).empire);
  if (!home.has_value())
  {
    return std::nullopt;
  }
  const CommonLogic::StarSystem& system = _universe.System();
  const CommonLogic::BodyId base = _universe.m_world.SettlementAt(_universe.m_outposts[*home].SettlementOf()).body;
  std::optional<CommonLogic::BodyId> from;
  for (std::size_t index = 0; index < system.BodyCount() && !from.has_value(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    if (body != base && system.SameGroup(body, base))
    {
      from = body;
    }
  }
  if (!from.has_value())
  {
    return std::nullopt;
  }
  const CommonLogic::OpportunityTuning& tuning = CommonLogic::TuningOf(_offer.kind);
  TraderGoods goods;
  goods.brings = {tuning.gainMaterials * CommonLogic::TENTHS_PER_UNIT, tuning.gainPropellant * CommonLogic::TENTHS_PER_UNIT};
  goods.takes = {tuning.costMaterials * CommonLogic::TENTHS_PER_UNIT, tuning.costPropellant * CommonLogic::TENTHS_PER_UNIT};
  return _universe.DispatchTrader(*home, *from, goods);
}

void OpportunityStream::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(m_running);
  if (!m_running || !_archive.IsGood())
  {
    return;
  }
  _archive.Value(m_seat.index);
  _archive.Value(m_region.index);
  _archive.Value(m_origin.index);
  SerializeTime(_archive, m_firstSessionEnds);
  m_random.Serialize(_archive);

  std::uint64_t count = m_opportunities.size();
  _archive.Count(count, OPPORTUNITY_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_opportunities.assign(static_cast<std::size_t>(count), OpportunityOffer{});
  }
  for (OpportunityOffer& opportunity : m_opportunities)
  {
    opportunity.Serialize(_archive);
    if (!_archive.IsGood())
    {
      return;
    }
  }
}

OpportunityStream::PendingEvents OpportunityStream::NoEventsYet() const
{
  PendingEvents pending;
  pending.offers.assign(m_opportunities.size(), 0);
  pending.expiries.assign(m_opportunities.size(), 0);
  pending.landings.assign(m_opportunities.size(), 0);
  return pending;
}

bool OpportunityStream::Count(const Event& _event, PendingEvents& _pending) const
{
  if (!m_running)
  {
    return false;
  }
  switch (_event.kind)
  {
  case EventKind::OpportunityArises:
    return _event.subject == m_opportunities.size() && _event.value == _event.time.InMilliseconds() && ++_pending.arisings == 1;
  case EventKind::OpportunityOffered:
    if (_event.subject >= m_opportunities.size() || m_opportunities[_event.subject].state != OpportunityState::OnItsWay ||
        m_opportunities[_event.subject].offered != _event.time)
    {
      return false;
    }
    return ++_pending.offers[_event.subject] == 1;
  case EventKind::OpportunityExpires:
    // An expiry may outlive the opportunity's being open; only an open one needs its own.
    if (_event.subject >= m_opportunities.size())
    {
      return false;
    }
    if (m_opportunities[_event.subject].expires == _event.time)
    {
      ++_pending.expiries[_event.subject];
    }
    return _pending.expiries[_event.subject] <= 1;
  case EventKind::OpportunityAnswerLands:
    if (_event.subject >= m_opportunities.size() || m_opportunities[_event.subject].state != OpportunityState::Taking)
    {
      return false;
    }
    return ++_pending.landings[_event.subject] == 1;
  default:
    return false;
  }
}

bool OpportunityStream::IsConsistent(SimTime _now, std::size_t _bodies, const PendingEvents& _pending) const
{
  if (!m_running)
  {
    return m_opportunities.empty() && _pending.arisings == 0;
  }
  if (m_origin.index >= _bodies || _pending.arisings != 1)
  {
    return false;
  }
  for (std::size_t index = 0; index < m_opportunities.size(); ++index)
  {
    const OpportunityOffer& opportunity = m_opportunities[index];
    const SimDuration expiry = SimDuration::Hours(CommonLogic::TuningOf(opportunity.kind).expiryHours);
    if (opportunity.origin.index >= _bodies || opportunity.arose > _now || opportunity.offered < opportunity.arose ||
        opportunity.expires != opportunity.offered + expiry || opportunity.answered.has_value() != IsAnswered(opportunity.state) ||
        (opportunity.answered.has_value() && (*opportunity.answered < opportunity.offered || *opportunity.answered > _now)))
    {
      return false;
    }
    switch (opportunity.state)
    {
    case OpportunityState::OnItsWay:
      if (_pending.offers[index] != 1)
      {
        return false;
      }
      break;
    case OpportunityState::Open:
      if (_pending.expiries[index] != 1 || opportunity.offered > _now)
      {
        return false;
      }
      break;
    case OpportunityState::Taking:
      if (_pending.landings[index] != 1)
      {
        return false;
      }
      break;
    case OpportunityState::Taken:
    case OpportunityState::Declined:
    case OpportunityState::Expired:
    case OpportunityState::Lapsed:
      break;
    }
  }
  return true;
}

} // namespace GameLogic
