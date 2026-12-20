#include "pch.h"

#include "Situation.h"

#include "SaveArchive.h"

#include <cstdint>
#include <optional>

namespace CommonLogic
{

namespace
{

template <typename T, typename Each> void SerializeOptional(NeuronCore::SaveArchive& _archive, std::optional<T>& _value, const Each& _each)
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
    _each(*_value);
  }
}

} // namespace

void Situation::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(id);
  _archive.Value(about.kind);
  if (static_cast<std::uint8_t>(about.kind) >= SITUATION_KIND_COUNT)
  {
    _archive.Fail();
  }
  _archive.Value(about.subject);
  SerializeOptional(_archive, contact, [&](ForceId& _contact) { _archive.Value(_contact.index); });
  SerializeOptional(_archive, observation,
                    [&](Observation& _seen)
                    {
                      _seen.lightLeft.Serialize(_archive);
                      _archive.Value(_seen.positionMeters.x);
                      _archive.Value(_seen.positionMeters.y);
                      _archive.Value(_seen.brightness);
                      if (static_cast<std::uint8_t>(_seen.brightness) > static_cast<std::uint8_t>(Brightness::HardBurn))
                      {
                        _archive.Fail();
                      }
                      _archive.Value(_seen.braking);
                    });
  opened.Serialize(_archive);
  SerializeOptional(_archive, actBy, [&](SimTime& _time) { _time.Serialize(_archive); });
  SerializeOptional(_archive, applied,
                    [&](Response& _response)
                    {
                      _archive.Value(_response);
                      if (static_cast<std::uint8_t>(_response) >= RESPONSE_COUNT || SituationOf(_response) != about.kind)
                      {
                        _archive.Fail();
                      }
                    });
  _archive.Value(byOrder);
  // Whether it ended, and why, in the one byte that said only whether (A-15, ADR-084): 0 open, and
  // one more than its SituationEnd once ended. A save from before the reason was kept holds 1 there,
  // Unrecorded, so it still reads, and writes back the same byte.
  std::uint8_t ending = ended.has_value() ? static_cast<std::uint8_t>(static_cast<std::uint8_t>(endedBecause) + 1) : std::uint8_t{0};
  _archive.Value(ending);
  if (_archive.IsReading())
  {
    ended.reset();
    endedBecause = SituationEnd::Unrecorded;
    if (ending > SITUATION_END_COUNT)
    {
      _archive.Fail();
    }
    else if (ending > 0 && _archive.IsGood())
    {
      endedBecause = static_cast<SituationEnd>(ending - 1);
      ended.emplace();
    }
  }
  if (ended.has_value())
  {
    ended->Serialize(_archive);
  }
  SerializeOptional(_archive, convoy,
                    [&](ConvoyPassage& _passage)
                    {
                      _archive.Value(_passage.from.index);
                      _archive.Value(_passage.to.index);
                      _passage.departure.Serialize(_archive);
                    });
  SerializeOptional(_archive, buyOffPriceTenths,
                    [&](std::int64_t& _priceTenths)
                    {
                      _archive.Value(_priceTenths);
                      if (_priceTenths < 0)
                      {
                        _archive.Fail();
                      }
                    });
}

} // namespace CommonLogic
