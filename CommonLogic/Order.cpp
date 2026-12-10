#include "pch.h"

#include "Order.h"

#include "SaveArchive.h"

#include <cmath>
#include <initializer_list>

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
  _archive.Value(outpost);
  _archive.Value(module);
  _archive.Value(outpostSite);
  if (static_cast<std::uint8_t>(module) >= MODULE_KIND_COUNT)
  {
    _archive.Fail();
  }
  // The ship orders (SA.3, ADR-034).
  _archive.Value(shipKind);
  _archive.Value(ship);
  _archive.Value(shipPlace);
  _archive.Value(errand);
  // The opportunity it answers (D120, ADR-033); for a research order, the item; for a ship sent, its
  // governor's temperament. Those kinds answer no opportunity, so each takes its place and no byte
  // moves (ADR-031, SB.3). A ship sent before the charter wrote 0 there, which reads as steady.
  const bool researchOrder = kind == OrderKind::StartResearch || kind == OrderKind::CancelResearch;
  const bool sendOrder = kind == OrderKind::SendShip;
  std::uint32_t subject = researchOrder ? static_cast<std::uint32_t>(research)
                          : sendOrder   ? static_cast<std::uint32_t>(temperament)
                                        : opportunity;
  _archive.Value(subject);
  if (_archive.IsReading())
  {
    opportunity = researchOrder || sendOrder ? 0 : subject;
    research = researchOrder ? static_cast<ResearchItem>(subject) : ResearchItem::SettlerShip;
    temperament = sendOrder ? static_cast<Temperament>(subject) : Temperament::Steady;
  }
  if ((researchOrder && subject >= RESEARCH_ITEM_COUNT) || (sendOrder && subject >= TEMPERAMENT_COUNT))
  {
    _archive.Fail();
  }
  if (static_cast<std::uint8_t>(shipKind) >= SHIP_KIND_COUNT ||
      static_cast<std::uint8_t>(errand) > static_cast<std::uint8_t>(ShipErrand::Leave))
  {
    _archive.Fail();
  }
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
  bool present = path.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    path = present ? std::optional<OrderPath>{OrderPath{}} : std::nullopt;
  }
  if (path.has_value())
  {
    for (Vec2* point : {&path->sentFromMeters, &path->landsAtMeters, &path->confirmationAtMeters})
    {
      _archive.Value(point->x);
      _archive.Value(point->y);
      if (!std::isfinite(point->x) || !std::isfinite(point->y))
      {
        _archive.Fail();
      }
    }
  }
}

} // namespace CommonLogic
