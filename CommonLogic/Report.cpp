#include "pch.h"

#include "Report.h"

#include "SaveArchive.h"

namespace CommonLogic
{

namespace
{

// The least a force report and a pool report take on disk.
constexpr std::size_t FORCE_REPORT_BYTES = 2 + 4 + 2 + 1;
constexpr std::size_t POOL_REPORT_BYTES = 4 + 8 + 8;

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

void FlightPlan::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(to.index);
  departure.Serialize(_archive);
  _archive.Value(profile.thrustMilliG);
  bool burns = profile.burnEachEnd.has_value();
  _archive.Value(burns);
  if (_archive.IsReading())
  {
    profile.burnEachEnd.reset();
    if (burns && _archive.IsGood())
    {
      profile.burnEachEnd.emplace();
    }
  }
  if (profile.burnEachEnd.has_value())
  {
    profile.burnEachEnd->Serialize(_archive);
  }
}

void ForceReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(force.index);
  _archive.Value(strengthPoints);
  _archive.Value(body.index);
  bool flies = flight.has_value();
  _archive.Value(flies);
  if (_archive.IsReading())
  {
    flight.reset();
    if (flies && _archive.IsGood())
    {
      flight.emplace();
    }
  }
  if (flight.has_value())
  {
    flight->Serialize(_archive);
  }
}

void PoolReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(pool);
  _archive.Value(amountTenths);
  _archive.Value(ratePerDayTenths);
}

void Acknowledgement::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(order);
}

void LastTransmission::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(settlement.index);
  fell.Serialize(_archive);
  _archive.Value(attackerPoints);
  _archive.Value(materialsTakenTenths);
  _archive.Value(propellantTakenTenths);
  _archive.Value(garrisonLostPoints);
  _archive.Value(plundered);
}

void DetailReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(order);
  asOf.Serialize(_archive);
  SerializeItems(_archive, forces, FORCE_REPORT_BYTES);
  SerializeItems(_archive, pools, POOL_REPORT_BYTES);
}

} // namespace CommonLogic
