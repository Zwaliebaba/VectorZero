#include "pch.h"

#include "Supply.h"

#include "SaveArchive.h"

#include <algorithm>

namespace GameLogic
{

void SupplyRule::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(region.index);
  _archive.Value(keepDays);
  _archive.Value(sendTo.index);
  // A rule is one of the choices, or lifted (D260).
  if (keepDays != CommonLogic::SUPPLY_RULE_LIFTED_DAYS &&
      std::ranges::find(CommonLogic::SUPPLY_KEEP_DAYS_CHOICES, keepDays) == CommonLogic::SUPPLY_KEEP_DAYS_CHOICES.end())
  {
    _archive.Fail();
  }
}

void Haul::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(ship);
  _archive.Value(firstConvoy);
  _archive.Value(convoyCount);
  if (convoyCount < 1 || convoyCount > 2)
  {
    _archive.Fail();
  }
}

} // namespace GameLogic
