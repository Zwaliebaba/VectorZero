#include "pch.h"

#include "DiscoverySites.h"

#include "SaveArchive.h"
#include "Tuning.h"
#include "Universe.h"
#include "World.h"

#include <algorithm>

namespace GameLogic
{

namespace
{

using CommonLogic::BodyId;
using CommonLogic::DiscoveryRecord;
using CommonLogic::SendRefusal;
using CommonLogic::SimTime;

// An inspection on disk: its ship and its end.
constexpr std::size_t INSPECTION_BYTES = 4 + 8;

static_assert(CommonLogic::DISCOVERY_RECORD_COUNT == 8, "A record more needs more flags, here and in the save.");
constexpr std::size_t SITE_COUNT = 4;

// The first five records are flags of the section's first byte; the rest, of the door's own.
constexpr std::uint8_t FIRST_RECORDS = 0x1F;
constexpr int FIRST_RECORD_COUNT = 5;
constexpr std::uint8_t LATER_RECORDS = 0x07;

// The bit of the flags on disk that says the pad's body follows the rack's.
constexpr std::uint8_t PAD_KEPT = 0x80;
// The bit that says the door's body and the later records' flags follow those.
constexpr std::uint8_t DOOR_KEPT = 0x20;

[[nodiscard]] constexpr std::uint8_t BitOf(DiscoveryRecord _record) noexcept
{
  return static_cast<std::uint8_t>(1U << (static_cast<std::uint8_t>(_record) - 1));
}

} // namespace

bool DiscoverySites::IsObserved(DiscoveryRecord _record) const noexcept
{
  return (m_observed & BitOf(_record)) != 0;
}

std::optional<DiscoveryRecord> DiscoverySites::RecordAt(BodyId _body) const noexcept
{
  if (m_kept && _body == m_wreck)
  {
    return DiscoveryRecord::Mount;
  }
  if (m_kept && _body == m_rack)
  {
    return DiscoveryRecord::Crate;
  }
  if (m_pad.has_value() && _body == *m_pad)
  {
    return DiscoveryRecord::Hull;
  }
  if (m_door.has_value() && _body == *m_door)
  {
    return DiscoveryRecord::Threshold;
  }
  return std::nullopt;
}

std::optional<DiscoveryRecord> DiscoverySites::FirstRecordAt(BodyId _body) const noexcept
{
  if (m_kept && _body == m_rack)
  {
    return DiscoveryRecord::Signal;
  }
  if (m_pad.has_value() && _body == *m_pad)
  {
    return DiscoveryRecord::Pad;
  }
  if (m_door.has_value() && _body == *m_door)
  {
    return DiscoveryRecord::Door;
  }
  return std::nullopt;
}

bool DiscoverySites::IsOpen(DiscoveryRecord _record) const noexcept
{
  return (_record != DiscoveryRecord::Crate || IsObserved(DiscoveryRecord::Signal)) &&
         (_record != DiscoveryRecord::Hull || IsObserved(DiscoveryRecord::Pad)) &&
         (_record != DiscoveryRecord::Threshold || IsObserved(DiscoveryRecord::Door));
}

bool DiscoverySites::Knows(const Universe& _universe, CommonLogic::EmpireId _empire, BodyId _body)
{
  const World& world = _universe.Truth();
  const std::span<const Ship> ships = _universe.Ships();
  const std::optional<SettlementId> settled = world.SettlementAtBody(_body);
  return (settled.has_value() && world.SettlementAt(*settled).empire == _empire) ||
         std::ranges::any_of(_universe.Surveys(), [&](const SurveyRecord& _survey)
                             { return _survey.report.body == _body && ships[_survey.ship].empire == _empire; });
}

bool DiscoverySites::Keep(Universe& _universe, CommonLogic::EmpireId _empire, BodyId _wreck, BodyId _rack)
{
  const std::size_t bodies = _universe.Truth().System().BodyCount();
  if (m_kept || _wreck == _rack || _wreck.index >= bodies || _rack.index >= bodies)
  {
    return false;
  }
  m_kept = true;
  m_empire = _empire;
  m_wreck = _wreck;
  m_rack = _rack;

  // A run taken up from before the sites: what it has surveyed or settled already has heard the signal.
  if (Knows(_universe, _empire, _rack))
  {
    Observe(_universe, DiscoveryRecord::Signal, _rack);
  }
  return true;
}

bool DiscoverySites::KeepPad(Universe& _universe, BodyId _pad)
{
  if (!m_kept || m_pad.has_value() || _pad == m_wreck || _pad == m_rack || _pad == m_door ||
      _pad.index >= _universe.Truth().System().BodyCount())
  {
    return false;
  }
  m_pad = _pad;
  if (Knows(_universe, m_empire, _pad))
  {
    Observe(_universe, DiscoveryRecord::Pad, _pad);
  }
  return true;
}

bool DiscoverySites::KeepDoor(Universe& _universe, BodyId _door, std::optional<BodyId> _fallen)
{
  if (!m_kept || m_door.has_value() || _door == m_wreck || _door == m_rack || _door == m_pad ||
      _door.index >= _universe.Truth().System().BodyCount())
  {
    return false;
  }
  m_door = _door;
  if (Knows(_universe, m_empire, _door))
  {
    Observe(_universe, DiscoveryRecord::Door, _door);
  }
  if (_fallen.has_value())
  {
    BaseFell(_universe, *_fallen);
  }
  return true;
}

void DiscoverySites::BaseFell(Universe& _universe, BodyId _body)
{
  if (m_door.has_value() && !IsObserved(DiscoveryRecord::Tally))
  {
    Observe(_universe, DiscoveryRecord::Tally, _body);
  }
}

std::optional<SendRefusal> DiscoverySites::RefusalFor(const Universe& _universe, CommonLogic::EmpireId _empire, BodyId _here,
                                                      BodyId _to) const
{
  const std::optional<DiscoveryRecord> record = RecordAt(_to);
  if (_empire != m_empire || _here != _to || !record.has_value() || !IsOpen(*record))
  {
    return SendRefusal::NoSite;
  }
  // Which site an inspection is of is where its ship is: a ship inspecting stays at its body.
  const std::span<const Ship> ships = _universe.Ships();
  if (IsObserved(*record) ||
      std::ranges::any_of(m_inspections, [&](const Inspection& _inspection) { return ships[_inspection.ship].body == _to; }))
  {
    return SendRefusal::Inspected;
  }
  return std::nullopt;
}

SimTime DiscoverySites::Begin(Universe& _universe, std::uint32_t _ship)
{
  Ship& ship = _universe.m_ships.at(_ship);
  const CommonLogic::PlaceId region = _universe.RegionOf(_universe.m_outposts.at(ship.outpost));
  _universe.Exchange(region, {0, CommonLogic::INSPECTION_PROPELLANT_TENTHS}, {});
  const SimTime ends = _universe.m_now + CommonLogic::SimDuration::Minutes(CommonLogic::INSPECTION_MINUTES);
  ship.state = ShipState::Inspecting;
  ship.errand = CommonLogic::ShipErrand::Inspect;
  m_inspections.push_back({_ship, ends});
  static_cast<void>(_universe.m_queue.Schedule(_universe.m_now, ends, EventKind::InspectionDone, _ship, ends.InMilliseconds()));
  _universe.ReportOutposts(region); // its base's report shows it at work (ADR-034)
  return ends;
}

void DiscoverySites::Done(Universe& _universe, std::uint32_t _ship, SimTime _ends)
{
  const auto inspection = std::ranges::find_if(m_inspections, [&](const Inspection& _inspection)
                                               { return _inspection.ship == _ship && _inspection.ends == _ends; });
  if (inspection == m_inspections.end())
  {
    return;
  }
  m_inspections.erase(inspection);
  Ship& ship = _universe.m_ships.at(_ship);
  if (ship.state != ShipState::Inspecting)
  {
    return;
  }
  ship.state = ShipState::Docked;
  ship.errand = CommonLogic::ShipErrand::Move;
  if (const std::optional<DiscoveryRecord> record = RecordAt(ship.body); record.has_value() && !IsObserved(*record))
  {
    Observe(_universe, *record, ship.body);
  }
}

void DiscoverySites::Reached(Universe& _universe, CommonLogic::EmpireId _empire, BodyId _body)
{
  if (const std::optional<DiscoveryRecord> record = FirstRecordAt(_body); _empire == m_empire && record.has_value() && !IsObserved(*record))
  {
    Observe(_universe, *record, _body);
  }
}

std::optional<SimTime> DiscoverySites::EndsFor(std::uint32_t _ship) const noexcept
{
  const auto inspection = std::ranges::find(m_inspections, _ship, &Inspection::ship);
  return inspection == m_inspections.end() ? std::nullopt : std::optional<SimTime>{inspection->ends};
}

void DiscoverySites::Observe(Universe& _universe, DiscoveryRecord _record, BodyId _body)
{
  m_observed |= BitOf(_record);
  // The report leaves the body now, and reaches each seat when the light does, as a survey's (S3.2).
  World& world = _universe.m_world;
  const SimTime now = _universe.m_now;
  const CommonLogic::Vec2 from = world.System().BodyPositionAt(_body, now.InSeconds());
  for (std::size_t index = 0; index < world.SeatCount(); ++index)
  {
    const CommonLogic::SeatId seat{static_cast<std::uint16_t>(index)};
    if (world.PlaceAt(world.SeatPlace(seat)).empire == m_empire)
    {
      world.Tell(std::nullopt, from, seat, CommonLogic::DiscoveryReport{_record, _body, now}, now, _universe.m_delayScaleHundredths,
                 _universe.m_queue);
    }
  }
}

bool DiscoverySites::Count(const Event& _event, PendingEvents& _pending) const
{
  const auto inspection = std::ranges::find_if(
    m_inspections, [&](const Inspection& _inspection)
    { return _inspection.ship == _event.subject && _inspection.ends == _event.time && _inspection.ends.InMilliseconds() == _event.value; });
  if (inspection == m_inspections.end())
  {
    return false;
  }
  const std::uint32_t bit = 1U << static_cast<std::uint32_t>(inspection - m_inspections.begin());
  const bool counted = (_pending.done & bit) != 0;
  _pending.done |= bit;
  return !counted;
}

bool DiscoverySites::IsConsistent(const Universe& _universe, const PendingEvents& _pending) const
{
  const std::span<const Ship> ships = _universe.Ships();
  // A ship inspects only for an inspection under way.
  for (std::uint32_t index = 0; index < ships.size(); ++index)
  {
    const bool inspecting = ships[index].state == ShipState::Inspecting;
    if (inspecting != (ships[index].errand == CommonLogic::ShipErrand::Inspect && ships[index].state != ShipState::Gone) ||
        (inspecting && !EndsFor(index).has_value()))
    {
      return false;
    }
  }
  if (!m_kept)
  {
    return m_observed == 0 && m_inspections.empty() && !m_pad.has_value() && !m_door.has_value();
  }
  const std::size_t bodies = _universe.Truth().System().BodyCount();
  if (m_wreck == m_rack || m_wreck.index >= bodies || m_rack.index >= bodies || m_inspections.size() > SITE_COUNT ||
      _pending.done != (1U << m_inspections.size()) - 1 || (IsObserved(DiscoveryRecord::Crate) && !IsOpen(DiscoveryRecord::Crate)) ||
      (IsObserved(DiscoveryRecord::Hull) && !IsOpen(DiscoveryRecord::Hull)) || (IsObserved(DiscoveryRecord::Pad) && !m_pad.has_value()) ||
      (m_pad.has_value() && (*m_pad == m_wreck || *m_pad == m_rack || m_pad->index >= bodies)) ||
      (IsObserved(DiscoveryRecord::Threshold) && !IsOpen(DiscoveryRecord::Threshold)) ||
      ((m_observed & ~FIRST_RECORDS) != 0 && !m_door.has_value()) ||
      (m_door.has_value() && (*m_door == m_wreck || *m_door == m_rack || m_door == m_pad || m_door->index >= bodies)))
  {
    return false;
  }
  // Each is of a survey ship of the empire, at work or lost at it, at a site it may inspect; one to a site.
  for (std::size_t index = 0; index < m_inspections.size(); ++index)
  {
    const Inspection& inspection = m_inspections[index];
    if (inspection.ship >= ships.size())
    {
      return false;
    }
    const Ship& ship = ships[inspection.ship];
    const std::optional<DiscoveryRecord> record = RecordAt(ship.body);
    if (ship.kind != CommonLogic::ShipKind::Survey || ship.empire != m_empire ||
        (ship.state != ShipState::Inspecting && ship.state != ShipState::Gone) || !record.has_value() || IsObserved(*record) ||
        !IsOpen(*record) ||
        std::ranges::any_of(m_inspections.begin(), m_inspections.begin() + static_cast<std::ptrdiff_t>(index),
                            [&](const Inspection& _earlier) { return ships[_earlier.ship].body == ship.body; }))
    {
      return false;
    }
  }
  return true;
}

void DiscoverySites::Serialize(NeuronCore::SaveArchive& _archive)
{
  auto flags = static_cast<std::uint8_t>(m_observed & FIRST_RECORDS);
  auto later = static_cast<std::uint8_t>(m_observed >> FIRST_RECORD_COUNT);
  if (m_pad.has_value())
  {
    flags |= PAD_KEPT;
  }
  if (m_door.has_value())
  {
    flags |= DOOR_KEPT;
  }
  _archive.Value(flags);
  _archive.Value(m_empire.index);
  _archive.Value(m_wreck.index);
  _archive.Value(m_rack.index);
  if (_archive.IsReading())
  {
    m_observed = static_cast<std::uint8_t>(flags & FIRST_RECORDS);
    m_pad = (flags & PAD_KEPT) != 0 ? std::optional<BodyId>{BodyId{}} : std::nullopt;
    m_door = (flags & DOOR_KEPT) != 0 ? std::optional<BodyId>{BodyId{}} : std::nullopt;
  }
  if (m_pad.has_value())
  {
    _archive.Value(m_pad->index);
  }
  if (m_door.has_value())
  {
    _archive.Value(m_door->index);
    _archive.Value(later);
  }
  std::uint64_t count = m_inspections.size();
  _archive.Count(count, INSPECTION_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood() || (flags & ~(FIRST_RECORDS | PAD_KEPT | DOOR_KEPT)) != 0 || later > LATER_RECORDS || count > SITE_COUNT)
    {
      _archive.Fail();
      return;
    }
    m_kept = true;
    m_observed |= static_cast<std::uint8_t>(later << FIRST_RECORD_COUNT);
    m_inspections.assign(static_cast<std::size_t>(count), Inspection{});
  }
  for (Inspection& inspection : m_inspections)
  {
    _archive.Value(inspection.ship);
    inspection.ends.Serialize(_archive);
  }
}

} // namespace GameLogic
