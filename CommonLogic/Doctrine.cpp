#include "pch.h"

#include "Doctrine.h"

#include "SaveArchive.h"

#include <cstdint>

namespace CommonLogic
{

void Doctrine::Serialize(NeuronCore::SaveArchive& _archive)
{
  for (std::size_t index = 0; index < standing.size(); ++index)
  {
    std::optional<Response>& answer = standing[index];
    bool present = answer.has_value();
    _archive.Value(present);
    auto value = answer.value_or(Response::StandTo);
    if (present)
    {
      _archive.Value(value);
    }
    if (_archive.IsReading())
    {
      answer.reset();
      if (present && _archive.IsGood())
      {
        // A standing answer is one of its own situation's responses.
        if (static_cast<std::uint8_t>(value) >= RESPONSE_COUNT || static_cast<std::size_t>(SituationOf(value)) != index)
        {
          _archive.Fail();
          return;
        }
        answer = value;
      }
    }
  }
}

} // namespace CommonLogic
