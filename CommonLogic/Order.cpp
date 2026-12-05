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
  _archive.Value(response);
  _archive.Value(odds);
  _archive.Value(premise.kind);
  _archive.Value(premise.subject);
  operation.Serialize(_archive);
  _archive.Value(site.index);
  _archive.Value(convoy);
  _archive.Value(hold);
  _archive.Value(pool);
  _archive.Value(toward.index);
  if (static_cast<std::uint8_t>(response) >= RESPONSE_COUNT || odds > AcceptedOdds::Any ||
      static_cast<std::uint8_t>(premise.kind) >= SITUATION_KIND_COUNT)
  {
    _archive.Fail();
  }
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
