#include "pch.h"

#include "Message.h"

#include "SaveArchive.h"

namespace CommonLogic
{

namespace
{

void SerializeVec2(NeuronCore::SaveArchive& _archive, Vec2& _value)
{
  _archive.Value(_value.x);
  _archive.Value(_value.y);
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

void TrackReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(contact.index);
  _archive.Value(sensor.index);
  _archive.Value(inView);
  lightLeft.Serialize(_archive);
  SerializeVec2(_archive, positionMeters);
  SerializeVec2(_archive, velocityMetersPerSecond);
  SerializeVec2(_archive, accelerationMetersPerSecondSquared);
  _archive.Value(brightness);
  if (static_cast<std::uint8_t>(brightness) > static_cast<std::uint8_t>(Brightness::HardBurn))
  {
    _archive.Fail();
  }
  _archive.Value(braking);
  _archive.Value(strengthLowPoints);
  _archive.Value(strengthHighPoints);
}

void Summary::Serialize(NeuronCore::SaveArchive& _archive)
{
  // A track report is at least two ids, a flag, a time, six coordinates, brightness, braking and two
  // strengths; a pool report its pool, its amount and its rate.
  constexpr std::size_t TRACK_REPORT_BYTES = 2 + 2 + 1 + 8 + 6 * 8 + 1 + 1 + 4 + 4;
  constexpr std::size_t POOL_REPORT_BYTES = 4 + 8 + 8;
  asOf.Serialize(_archive);
  SerializeItems(_archive, tracks, TRACK_REPORT_BYTES);
  SerializeItems(_archive, pools, POOL_REPORT_BYTES);
}

void Message::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(id);

  bool hasSender = sender.has_value();
  _archive.Value(hasSender);
  if (_archive.IsReading())
  {
    sender.reset();
    if (hasSender && _archive.IsGood())
    {
      sender.emplace();
    }
  }
  if (sender.has_value())
  {
    _archive.Value(sender->index);
  }
  _archive.Value(recipient.index);

  emitted.Serialize(_archive);
  SerializeVec2(_archive, emittedMeters);
  arrival.Serialize(_archive);

  auto kind = static_cast<std::uint8_t>(payload.index());
  _archive.Value(kind);
  if (_archive.IsReading())
  {
    switch (static_cast<MessageKind>(kind))
    {
    case MessageKind::TrackChange:
      payload.emplace<TrackReport>();
      break;
    case MessageKind::Order:
      payload.emplace<Order>();
      break;
    case MessageKind::Acknowledgement:
      payload.emplace<Acknowledgement>();
      break;
    case MessageKind::DetailReport:
      payload.emplace<DetailReport>();
      break;
    case MessageKind::LastTransmission:
      payload.emplace<LastTransmission>();
      break;
    case MessageKind::OrderResult:
      payload.emplace<OrderResult>();
      break;
    case MessageKind::SettlementReport:
      payload.emplace<SettlementReport>();
      break;
    case MessageKind::Identification:
      payload.emplace<Identification>();
      break;
    case MessageKind::SituationReport:
      payload.emplace<SituationReport>();
      break;
    case MessageKind::Summary:
      payload.emplace<Summary>();
      break;
    case MessageKind::OperationReport:
      payload.emplace<OperationReport>();
      break;
    case MessageKind::OutpostReport:
      payload.emplace<OutpostReport>();
      break;
    case MessageKind::SurveyReport:
      payload.emplace<SurveyReport>();
      break;
    case MessageKind::OpportunityReport:
      payload.emplace<OpportunityReport>();
      break;
    case MessageKind::ResearchReport:
      payload.emplace<ResearchReport>();
      break;
    case MessageKind::RequestReport:
      payload.emplace<RequestReport>();
      break;
    case MessageKind::RaidSourceReport:
      payload.emplace<RaidSourceReport>();
      break;
    case MessageKind::DiscoveryReport:
      payload.emplace<DiscoveryReport>();
      break;
    default:
      _archive.Fail();
      return;
    }
  }
  std::visit([&_archive](auto& _payload) { _payload.Serialize(_archive); }, payload);
}

} // namespace CommonLogic
