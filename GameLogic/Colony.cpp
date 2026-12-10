#include "pch.h"

#include "Colony.h"

#include "SaveArchive.h"

namespace GameLogic
{

void Colony::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(region.index);
  _archive.Value(outpost);
  _archive.Value(temperament);
  founded.Serialize(_archive);
  if (static_cast<std::uint8_t>(temperament) >= CommonLogic::TEMPERAMENT_COUNT)
  {
    _archive.Fail();
  }
}

void Charter::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(ship);
  _archive.Value(temperament);
  if (static_cast<std::uint8_t>(temperament) >= CommonLogic::TEMPERAMENT_COUNT)
  {
    _archive.Fail();
  }
}

} // namespace GameLogic
