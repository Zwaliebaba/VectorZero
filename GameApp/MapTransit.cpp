#include "pch.h"

#include "MapTransit.h"

#include "SeatText.h"
#include "PlainWords.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <utility>

namespace GameApp
{

namespace
{

[[nodiscard]] std::wstring CommandName(const CommonLogic::Order& _order)
{
  using CommonLogic::OrderKind;
  switch (_order.kind)
  {
  case OrderKind::AskForDetail:
    return L"Request detail";
  case OrderKind::SetStandingAnswer:
    return L"Change standing order: " + std::wstring(AnswerName(_order.response));
  case OrderKind::SetAcceptedOdds:
    return L"Change fight limit";
  case OrderKind::Answer:
    return std::wstring(AnswerName(_order.response));
  case OrderKind::Operation:
    return L"Send operation";
  case OrderKind::HoldConvoy:
    return _order.hold ? L"Hold convoy" : L"Release convoy";
  case OrderKind::SendFreighter:
    return L"Send freighter";
  case OrderKind::BuildStrength:
    return L"Build strength";
  case OrderKind::BuildSensor:
    return L"Build sensor";
  case OrderKind::PointArray:
    return L"Point array";
  case OrderKind::Build:
    return L"Build module";
  case OrderKind::CancelBuild:
    return L"Cancel build";
  case OrderKind::BuildShip:
    return L"Build ship";
  case OrderKind::CancelShip:
    return L"Cancel ship";
  case OrderKind::SendShip:
    return L"Send ship";
  case OrderKind::TakeOpportunity:
    return L"Take offer";
  case OrderKind::DeclineOpportunity:
    return L"Decline offer";
  case OrderKind::StartResearch:
    return L"Start research";
  case OrderKind::CancelResearch:
    return L"Cancel research";
  case OrderKind::SetPlan:
    return L"Set plan";
  case OrderKind::SetSupplyRule:
    return L"Set supply rule";
  case OrderKind::AnswerRequest:
    return L"Answer request";
  case OrderKind::SendCargo:
    return L"Send cargo";
  case OrderKind::MoveWorks:
    return L"Move works";
  case OrderKind::MoveFoot:
    return L"Move the foot";
  case OrderKind::SetGuardOrders:
    return L"Set guard orders";
  case OrderKind::SetRun:
    return L"Set a run";
  case OrderKind::Prospect:
    return L"Prospect a field";
  case OrderKind::BuildParts:
    return L"Make parts";
  }
  return L"Command";
}

[[nodiscard]] std::wstring RecipientName(CommonLogic::PlaceId _recipient, const CommonLogic::SeatBrief& _brief)
{
  for (const CommonLogic::BriefRegion& region : _brief.regions)
  {
    if (region.region == _recipient)
    {
      return Widen(region.name);
    }
  }
  for (const CommonLogic::BriefForce& force : _brief.forces)
  {
    if (force.command == _recipient)
    {
      return Widen(force.name);
    }
  }
  return L"Recipient";
}

} // namespace

std::vector<MapTransmission> ReadMapTransmissions(const CommonLogic::PlaceView& _view, const CommonLogic::SeatBrief& _brief,
                                                  CommonLogic::SimTime _now)
{
  std::vector<MapTransmission> result;
  const auto records = _view.Orders();
  for (std::size_t index = 0; index < records.size(); ++index)
  {
    const CommonLogic::OrderRecord& record = records[index];
    if (record.order.sent > _now || record.acknowledged.has_value() || record.resultKnown.has_value() || record.lapsed)
    {
      continue;
    }
    MapTransmission transmission;
    transmission.record = static_cast<std::uint32_t>(index);
    transmission.order = record.order.id;
    transmission.title = CommandName(record.order);
    transmission.recipient = RecipientName(record.order.recipient, _brief);
    transmission.sent = record.order.sent;
    transmission.arrival = record.drafted.lands;
    transmission.confirmation = record.drafted.acknowledged;
    transmission.estimated = record.drafted.estimated;
    transmission.path = record.drafted.path;
    const double duration = (transmission.arrival - transmission.sent).InSeconds();
    transmission.progress = duration > 0.0 ? std::clamp((_now - transmission.sent).InSeconds() / duration, 0.0, 1.0) : 1.0;
    transmission.phase = _now < transmission.arrival ? TransmissionPhase::InTransit : TransmissionPhase::AwaitingConfirmation;
    if (transmission.path.has_value())
    {
      const auto& path = *transmission.path;
      transmission.positionMeters = path.sentFromMeters + (path.landsAtMeters - path.sentFromMeters) * transmission.progress;
    }
    result.push_back(std::move(transmission));
  }
  return result;
}

std::vector<MapJourney> ReadMapJourneys(const CommonLogic::PlaceView& _view, const CommonLogic::SeatBrief& _brief,
                                        const CommonLogic::StarSystem& _system, CommonLogic::SimTime _now)
{
  std::vector<MapJourney> result;
  for (const CommonLogic::ForceReading& reading : _view.OwnForces())
  {
    const auto named = std::ranges::find(_brief.forces, reading.report.force, &CommonLogic::BriefForce::force);
    const auto command = named != _brief.forces.end() ? std::optional{named->command} : std::nullopt;
    const OwnForcePlace place = PlaceOwnForce(reading, command, _view.Orders(), _system, _now);
    if (!place.flight.has_value() || _now < place.flight->departure)
    {
      continue;
    }
    MapJourney journey;
    journey.force = reading.report.force;
    journey.name = named != _brief.forces.end() ? Widen(named->name) : std::format(L"Force {}", journey.force.index);
    journey.flight = *place.flight;
    journey.destination = Widen(_system.BodyAt(journey.flight.to).name);
    journey.ends = EndsOf(journey.flight, _system, _now.InSeconds());
    journey.positionMeters = place.positionMeters;
    journey.reportedMeters = CommonLogic::FlightPositionAt(_system, journey.flight, reading.asOf.InSeconds());
    journey.asOf = reading.asOf;
    journey.estimated = place.presumed || _now > reading.asOf;
    const double elapsed = (_now - journey.flight.departure).InSeconds();
    journey.progress = journey.flight.distanceMeters > 0.0
                         ? std::clamp(journey.flight.DistanceCoveredMetersAt(elapsed) / journey.flight.distanceMeters, 0.0, 1.0)
                         : 1.0;
    result.push_back(std::move(journey));
  }
  return result;
}

} // namespace GameApp
