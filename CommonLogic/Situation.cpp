#include "pch.h"

#include "Situation.h"

#include "SaveArchive.h"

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
  SerializeOptional(_archive, ended, [&](SimTime& _time) { _time.Serialize(_archive); });
}

} // namespace CommonLogic
