#include "pch.h"

#include "Order.h"

#include "SaveArchive.h"

namespace CommonLogic
{

void Order::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(id);
  _archive.Value(kind);
  if (static_cast<std::uint8_t>(kind) >= ORDER_KIND_COUNT)
  {
    _archive.Fail();
  }
  _archive.Value(seat.index);
  _archive.Value(recipient.index);
  sent.Serialize(_archive);
}

void OrderMoments::Serialize(NeuronCore::SaveArchive& _archive)
{
  lands.Serialize(_archive);
  acknowledged.Serialize(_archive);
  done.Serialize(_archive);
  resultKnown.Serialize(_archive);
  _archive.Value(estimated);
}

} // namespace CommonLogic
