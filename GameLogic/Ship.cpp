#include "pch.h"

#include "Ship.h"

#include "SaveArchive.h"

#include <cstddef>
#include <utility>

namespace GameLogic
{

namespace
{

/// The presence of _value, then _value itself when it is present.
template <typename T, typename Fn> void SerializeOptional(NeuronCore::SaveArchive& _archive, std::optional<T>& _value, Fn&& _serializeValue)
{
  bool present = _value.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _value.reset();
    if (present && _archive.IsGood())
    {
      _value.emplace();
    }
  }
  if (_value.has_value())
  {
    std::forward<Fn>(_serializeValue)(*_value);
  }
}

void SerializeCost(NeuronCore::SaveArchive& _archive, CommonLogic::ModuleCost& _cost)
{
  _archive.Value(_cost.materialsTenths);
  _archive.Value(_cost.propellantTenths);
  if (_archive.IsReading() && (_cost.materialsTenths < 0 || _cost.propellantTenths < 0))
  {
    _archive.Fail();
  }
}

} // namespace

void Ship::Serialize(NeuronCore::SaveArchive& _archive, const CommonLogic::StarSystem& _system)
{
  _archive.Value(kind);
  _archive.Value(empire.index);
  _archive.Value(outpost);
  _archive.Value(body.index);

  // A flight is saved as what planned it, and planned again on loading: the plan is a function of
  // these, within one build (ADR-005).
  std::optional<CommonLogic::Flight> planned = flight;
  SerializeOptional(_archive, planned,
                    [&](CommonLogic::Flight& _flight)
                    {
                      _archive.Value(_flight.to.index);
                      _flight.departure.Serialize(_archive);
                      _archive.Value(_flight.profile.thrustMilliG);
                    });
  if (_archive.IsReading() && _archive.IsGood())
  {
    flight.reset();
    if (planned.has_value())
    {
      if (body.index >= _system.BodyCount() || planned->to.index >= _system.BodyCount())
      {
        _archive.Fail();
        return;
      }
      flight = CommonLogic::PlanFlight(_system, body, planned->to, planned->departure, {planned->profile.thrustMilliG, std::nullopt});
      if (!flight.has_value())
      {
        _archive.Fail();
        return;
      }
    }
  }

  _archive.Value(state);
  _archive.Value(errand);
  SerializeOptional(_archive, foundingDone, [&](CommonLogic::SimTime& _time) { _time.Serialize(_archive); });
  SerializeOptional(_archive, force, [&](CommonLogic::ForceId& _force) { _archive.Value(_force.index); });
  _archive.Value(origin.index);
  SerializeCost(_archive, goods.brings);
  SerializeCost(_archive, goods.takes);
  _archive.Value(traded);

  if (_archive.IsReading() && (static_cast<std::uint8_t>(kind) >= CommonLogic::SHIP_KIND_COUNT || state > ShipState::Inspecting ||
                               errand > CommonLogic::ShipErrand::Inspect))
  {
    _archive.Fail();
  }
}

void ShipOrder::Serialize(NeuronCore::SaveArchive& _archive)
{
  // A batch of parts rides on the kind byte's top bit, its count after it (C-66), as the report has
  // it; a ship's order is written byte for byte as before.
  std::uint8_t kindByte =
    static_cast<std::uint8_t>(static_cast<std::uint8_t>(kind) | (IsBatch() ? CommonLogic::PARTS_BATCH_FLAG : std::uint8_t{0}));
  _archive.Value(kindByte);
  kind = static_cast<CommonLogic::ShipKind>(kindByte & static_cast<std::uint8_t>(~CommonLogic::PARTS_BATCH_FLAG));
  const bool batch = (kindByte & CommonLogic::PARTS_BATCH_FLAG) != 0;
  if (batch)
  {
    _archive.Value(parts);
  }
  else if (_archive.IsReading())
  {
    parts = 0;
  }
  SerializeOptional(_archive, completion, [&](EventHandle& _handle) { _handle.Serialize(_archive); });
  if (_archive.IsReading() && (!CommonLogic::IsBuiltAtShipyard(kind) || (batch && (parts < 1 || kind != CommonLogic::ShipKind::Survey))))
  {
    _archive.Fail();
  }
}

void Shipyard::Serialize(NeuronCore::SaveArchive& _archive)
{
  // A ship order is at least its kind and the presence of its completion.
  constexpr std::size_t SHIP_ORDER_BYTES = 1 + 1;
  std::uint64_t count = queue.size();
  _archive.Count(count, SHIP_ORDER_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    queue.assign(static_cast<std::size_t>(count), ShipOrder{});
  }
  for (ShipOrder& order : queue)
  {
    order.Serialize(_archive);
  }
}

void SurveyRecord::Serialize(NeuronCore::SaveArchive& _archive)
{
  report.Serialize(_archive);
  _archive.Value(ship);
  SerializeOptional(_archive, heard, [&](CommonLogic::SimTime& _time) { _time.Serialize(_archive); });
}

} // namespace GameLogic
