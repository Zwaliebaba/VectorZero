#include "pch.h"

#include "Convoy.h"

#include "SaveArchive.h"

namespace GameLogic
{

void Convoy::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(empire.index);
  _archive.Value(from.index);
  _archive.Value(to.index);
  _archive.Value(fromPool);
  _archive.Value(toPool);
  _archive.Value(loadedTenths);
  _archive.Value(cargoTenths);
  _archive.Value(thrustMilliG);
  departure.Serialize(_archive);
  flightArrival.Serialize(_archive);
  arrival.Serialize(_archive);
  _archive.Value(state);
  if (state > ConvoyState::Raided)
  {
    _archive.Fail();
  }
  _archive.Value(stoodOff);
  _archive.Value(turnedBack);
  _archive.Value(consignment);
  bool spare = spareOf.has_value();
  _archive.Value(spare);
  if (_archive.IsReading())
  {
    spareOf.reset();
    if (spare && _archive.IsGood())
    {
      spareOf.emplace();
    }
  }
  if (spareOf.has_value())
  {
    _archive.Value(spareOf->index);
  }
  _archive.Value(held);
}

void ConvoyRoute::Serialize(NeuronCore::SaveArchive& _archive)
{
  pattern.Serialize(_archive);
  next.Serialize(_archive);
  _archive.Value(intervalDays);
}

} // namespace GameLogic
