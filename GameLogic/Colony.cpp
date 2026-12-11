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
  _archive.Value(plan.dial);
  _archive.Value(plan.project);
  _archive.Value(plan.projectLevel);
  _archive.Value(plan.keepDays);
  _archive.Value(plan.sendTo.index);
  if (static_cast<std::uint8_t>(temperament) >= CommonLogic::TEMPERAMENT_COUNT || !CommonLogic::IsValidPlan(plan))
  {
    _archive.Fail();
  }
}

void Passage::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(ship);
  _archive.Value(temperament);
  _archive.Value(body.index);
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
