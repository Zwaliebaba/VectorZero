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
    default:
      _archive.Fail();
      return;
    }
  }
  std::visit([&_archive](auto& _payload) { _payload.Serialize(_archive); }, payload);
}

} // namespace CommonLogic
