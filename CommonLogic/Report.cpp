#include "pch.h"

#include "Report.h"

#include "SaveArchive.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>

namespace CommonLogic
{

namespace
{

// The least a force report and a pool report take on disk.
constexpr std::size_t FORCE_REPORT_BYTES = 2 + 4 + 2 + 1;
constexpr std::size_t POOL_REPORT_BYTES = 4 + 8 + 8;
constexpr std::size_t CONTACT_BYTES = 2;

// The byte after a force report's body: a flight follows, and from D415 a trip too (ADR-088).
constexpr std::uint8_t FORCE_REPORT_FLIGHT = 1;
constexpr std::uint8_t FORCE_REPORT_TRIP = 2;

// The byte after a survey's time: whose settlement stands there, and from D418 a guard follows (ADR-090).
// The byte of a settlement report's fought: 1 it fought, 2 the fight follows.
constexpr std::uint8_t FOUGHT_FLAG = 1;
constexpr std::uint8_t FIGHT_FLAG = 2;
constexpr std::uint8_t SURVEY_SETTLED_FLAG = 1;
constexpr std::uint8_t SURVEY_GUARD_FLAG = 2;
constexpr std::uint8_t SURVEY_DRONE_FLAG = 4; // what made it, where that was no survey ship (D432)
constexpr std::uint8_t SURVEY_BUOY_FLAG = 8;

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

template <typename T> void SerializeItems(NeuronCore::SaveArchive& _archive, std::vector<T>& _items, std::size_t _minimumBytesEach)
{
  std::uint64_t count = _items.size();
  _archive.Count(count, _minimumBytesEach);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    _items.assign(static_cast<std::size_t>(count), T{});
  }
  for (T& item : _items)
  {
    item.Serialize(_archive);
  }
}

} // namespace

void FlightPlan::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(to.index);
  departure.Serialize(_archive);
  _archive.Value(profile.thrustMilliG);
  bool burns = profile.burnEachEnd.has_value();
  _archive.Value(burns);
  if (_archive.IsReading())
  {
    profile.burnEachEnd.reset();
    if (burns && _archive.IsGood())
    {
      profile.burnEachEnd.emplace();
    }
  }
  if (profile.burnEachEnd.has_value())
  {
    profile.burnEachEnd->Serialize(_archive);
  }
}

void ForceReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(force.index);
  _archive.Value(strengthPoints);
  _archive.Value(body.index);
  auto follows = static_cast<std::uint8_t>((flight.has_value() ? FORCE_REPORT_FLIGHT : 0) | (trip.has_value() ? FORCE_REPORT_TRIP : 0));
  _archive.Value(follows);
  if (_archive.IsReading())
  {
    flight.reset();
    trip.reset();
    if ((follows & ~(FORCE_REPORT_FLIGHT | FORCE_REPORT_TRIP)) != 0)
    {
      _archive.Fail();
    }
    if (_archive.IsGood())
    {
      if ((follows & FORCE_REPORT_FLIGHT) != 0)
      {
        flight.emplace();
      }
      if ((follows & FORCE_REPORT_TRIP) != 0)
      {
        trip.emplace();
      }
    }
  }
  if (flight.has_value())
  {
    flight->Serialize(_archive);
  }
  if (trip.has_value())
  {
    trip->Serialize(_archive);
  }
}

void PoolReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(pool);
  _archive.Value(amountTenths);
  _archive.Value(ratePerDayTenths);
}

void Acknowledgement::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(order);
}

void LastTransmission::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(settlement.index);
  fell.Serialize(_archive);
  _archive.Value(attackerPoints);
  _archive.Value(materialsTakenTenths);
  _archive.Value(propellantTakenTenths);
  _archive.Value(garrisonLostPoints);
  _archive.Value(plundered);
  _archive.Value(scuttled);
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

void SerializeBuildRefusal(NeuronCore::SaveArchive& _archive, std::optional<BuildRefusal>& _refusal,
                           std::optional<ResearchRefusal>& _researchRefusal)
{
  bool refused = _refusal.has_value() || _researchRefusal.has_value();
  _archive.Value(refused);
  std::uint8_t reason = _researchRefusal.has_value()
                          ? static_cast<std::uint8_t>(RESEARCH_REFUSAL_BASE + static_cast<std::uint8_t>(*_researchRefusal))
                          : static_cast<std::uint8_t>(_refusal.value_or(BuildRefusal::NoSuchOutpost));
  _archive.Value(reason);
  const bool research = reason >= RESEARCH_REFUSAL_BASE;
  if (_archive.IsReading())
  {
    _refusal = refused && !research ? std::optional<BuildRefusal>{static_cast<BuildRefusal>(reason)} : std::nullopt;
    _researchRefusal =
      refused && research ? std::optional<ResearchRefusal>{static_cast<ResearchRefusal>(reason - RESEARCH_REFUSAL_BASE)} : std::nullopt;
  }
  if ((!research && reason > static_cast<std::uint8_t>(BuildRefusal::PartsShort)) ||
      (research && (!refused || reason - RESEARCH_REFUSAL_BASE > static_cast<std::uint8_t>(ResearchRefusal::GoodsShort))))
  {
    _archive.Fail();
  }
}

void OrderResult::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(order);
  _archive.Value(lapsed);
  SerializeBuildRefusal(_archive, refusal, researchRefusal);
  // A ship order refused when it landed, and why (SA.3, ADR-034).
  SerializeRefusal(_archive, shipRefusal, ShipRefusal::NotAtHome);
  SerializeRefusal(_archive, sendRefusal, SendRefusal::DriveNeeded);
}

void SettlementFight::Serialize(NeuronCore::SaveArchive& _archive)
{
  at.Serialize(_archive);
  for (std::int32_t* points : {&guardPoints, &guardLeft, &wallPoints, &wallsLeft, &raiderPoints, &raidersLeft})
  {
    _archive.Value(*points);
  }
  _archive.Value(fought);
  _archive.Value(held);
  const auto falls = [](std::int32_t _before, std::int32_t _after) { return _after >= 0 && _after <= _before; };
  if (!falls(guardPoints, guardLeft) || !falls(wallPoints, wallsLeft) || !falls(raiderPoints, raidersLeft))
  {
    _archive.Fail();
  }
}

void SettlementReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(settlement.index);
  at.Serialize(_archive);
  SerializeOptionalTime(_archive, siegeSince);
  std::uint64_t count = contacts.size();
  _archive.Count(count, CONTACT_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    contacts.assign(static_cast<std::size_t>(count), ForceId{});
  }
  for (ForceId& contact : contacts)
  {
    _archive.Value(contact.index);
  }
  _archive.Value(contactPoints);
  SerializeItems(_archive, forces, FORCE_REPORT_BYTES);
  auto flags = static_cast<std::uint8_t>((fought ? FOUGHT_FLAG : 0) | (fight.has_value() ? FIGHT_FLAG : 0));
  _archive.Value(flags);
  if (_archive.IsReading())
  {
    if (flags > (FOUGHT_FLAG | FIGHT_FLAG))
    {
      _archive.Fail();
    }
    fought = (flags & FOUGHT_FLAG) != 0;
    fight.reset();
    if ((flags & FIGHT_FLAG) != 0)
    {
      fight.emplace();
    }
  }
  if (fight.has_value())
  {
    fight->Serialize(_archive);
  }
}

void Identification::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(contact.index);
  _archive.Value(empire.index);
  _archive.Value(strengthPoints);
  seen.Serialize(_archive);
}

void SituationReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(region.index);
  situation.Serialize(_archive);
}

void SurveyReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(body.index);
  surveyed.Serialize(_archive);
  // Whether a guard follows rides on the settled byte's second bit, so a survey without one keeps the
  // bytes it always had (ADR-090).
  auto flags =
    static_cast<std::uint8_t>((settledBy.has_value() ? SURVEY_SETTLED_FLAG : 0) | (guardPoints.has_value() ? SURVEY_GUARD_FLAG : 0) |
                              (by == Surveyor::Drone ? SURVEY_DRONE_FLAG : 0) | (by == Surveyor::Buoy ? SURVEY_BUOY_FLAG : 0));
  _archive.Value(flags);
  constexpr std::uint8_t MADE_BY = SURVEY_DRONE_FLAG | SURVEY_BUOY_FLAG;
  if ((flags & ~(SURVEY_SETTLED_FLAG | SURVEY_GUARD_FLAG | MADE_BY)) != 0 || (flags & MADE_BY) == MADE_BY)
  {
    _archive.Fail();
  }
  std::uint8_t empire = settledBy.value_or(EmpireId{}).index;
  _archive.Value(empire);
  if (_archive.IsReading())
  {
    settledBy = (flags & SURVEY_SETTLED_FLAG) != 0 ? std::optional<EmpireId>{EmpireId{empire}} : std::nullopt;
    by = (flags & SURVEY_DRONE_FLAG) != 0 ? Surveyor::Drone : (flags & SURVEY_BUOY_FLAG) != 0 ? Surveyor::Buoy : Surveyor::Ship;
    guardPoints.reset();
    if ((flags & SURVEY_GUARD_FLAG) != 0 && _archive.IsGood())
    {
      guardPoints.emplace();
    }
  }
  if (guardPoints.has_value())
  {
    _archive.Value(*guardPoints);
    if (*guardPoints < 1)
    {
      _archive.Fail();
    }
  }
}

void RaidSourceReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(body.index);
  _archive.Value(contact.index);
  lit.Serialize(_archive);
  _archive.Value(parent.index);
  _archive.Value(orbit.radiusMeters);
  _archive.Value(orbit.periodSeconds);
  _archive.Value(orbit.phaseAtStartRadians);
  if (!std::isfinite(orbit.radiusMeters) || !std::isfinite(orbit.periodSeconds) || !std::isfinite(orbit.phaseAtStartRadians) ||
      orbit.radiusMeters <= 0.0 || orbit.periodSeconds == 0.0)
  {
    _archive.Fail();
  }
}

void DiscoveryReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(record);
  _archive.Value(body.index);
  observed.Serialize(_archive);
  if (record < DiscoveryRecord::Mount || record > DiscoveryRecord::Threshold)
  {
    _archive.Fail();
  }
}

void DetailReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(order);
  asOf.Serialize(_archive);
  SerializeItems(_archive, forces, FORCE_REPORT_BYTES);
  SerializeItems(_archive, pools, POOL_REPORT_BYTES);
}

} // namespace CommonLogic
