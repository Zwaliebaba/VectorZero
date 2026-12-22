#include "pch.h"

#include "Order.h"

#include "SaveArchive.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace CommonLogic
{

namespace
{

/// More than any number of a guard rule, so that one read from disk is refused and not wrapped.
constexpr std::uint32_t GUARD_NUMBER_OUT_OF_RANGE = 1'000;

} // namespace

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
  // An answer to a request takes the convoy's place, which it does not use (SB.6, ADR-059); a cargo's
  // propellant takes the convoy's place too, and its materials the pool's (ADR-060).
  const bool answerOrder = kind == OrderKind::AnswerRequest;
  const bool cargoOrder = kind == OrderKind::SendCargo;
  std::uint32_t convoyOnDisk = answerOrder ? static_cast<std::uint32_t>(answer) : cargoOrder ? cargoPropellantTenths : convoy;
  // A ship's thrust takes the pool's place as well (D425).
  const bool sendOrder = kind == OrderKind::SendShip;
  const bool guardOrder = kind == OrderKind::SetGuardOrders;
  std::uint32_t poolOnDisk = cargoOrder   ? cargoMaterialsTenths
                             : sendOrder  ? static_cast<std::uint32_t>(thrustMilliG)
                             : guardOrder ? static_cast<std::uint32_t>(guards.reliefKeeps - RELIEF_OFF)
                                          : pool;
  _archive.Value(convoyOnDisk);
  _archive.Value(hold);
  _archive.Value(poolOnDisk);
  // A plan takes the places of the fields it does not use, so that no byte moves (SB.5, ADR-056).
  const bool planOrder = kind == OrderKind::SetPlan || kind == OrderKind::SetSupplyRule;
  std::uint16_t towardOnDisk = planOrder ? plan.sendTo.index : toward.index;
  ModuleKind moduleOnDisk = planOrder ? plan.project : module;
  std::int32_t siteOnDisk = planOrder ? plan.projectLevel : outpostSite;
  std::uint32_t shipPlaceOnDisk = planOrder    ? static_cast<std::uint32_t>(plan.keepDays)
                                  : guardOrder ? static_cast<std::uint32_t>(guards.escorts)
                                               : shipPlace;
  _archive.Value(towardOnDisk);
  _archive.Value(outpost);
  _archive.Value(moduleOnDisk);
  _archive.Value(siteOnDisk);
  if (static_cast<std::uint8_t>(moduleOnDisk) >= MODULE_KIND_COUNT)
  {
    _archive.Fail();
  }
  // The ship orders (SA.3, ADR-034).
  _archive.Value(shipKind);
  _archive.Value(ship);
  _archive.Value(shipPlaceOnDisk);
  _archive.Value(errand);
  // The opportunity it answers (D120, ADR-033); for a research order, the item; for a ship sent, its
  // governor's temperament; for a plan, its dial. Those kinds answer no opportunity, so each takes its
  // place and no byte moves (ADR-031, SB.3, SB.5). A ship sent before the charter wrote 0 there, which
  // reads as steady.
  const bool researchOrder = kind == OrderKind::StartResearch || kind == OrderKind::CancelResearch;
  std::uint32_t subject = researchOrder ? static_cast<std::uint32_t>(research)
                          : sendOrder   ? static_cast<std::uint32_t>(temperament)
                          : planOrder   ? static_cast<std::uint32_t>(plan.dial)
                          : answerOrder ? request
                                        : opportunity;
  _archive.Value(subject);
  if (_archive.IsReading())
  {
    opportunity = researchOrder || sendOrder || planOrder || answerOrder ? 0 : subject;
    request = answerOrder ? subject : 0;
    convoy = answerOrder || cargoOrder ? 0 : convoyOnDisk;
    answer = answerOrder ? static_cast<RequestAnswer>(convoyOnDisk) : RequestAnswer::None;
    pool = cargoOrder || sendOrder || guardOrder ? 0 : poolOnDisk;
    thrustMilliG = sendOrder && poolOnDisk <= INT32_MAX ? static_cast<std::int32_t>(poolOnDisk) : OWN_THRUST;
    cargoMaterialsTenths = cargoOrder ? poolOnDisk : 0;
    cargoPropellantTenths = cargoOrder ? convoyOnDisk : 0;
    research = researchOrder ? static_cast<ResearchItem>(subject) : ResearchItem::SettlerShip;
    temperament = sendOrder ? static_cast<Temperament>(subject) : Temperament::Steady;
    toward = planOrder ? PlaceId{} : PlaceId{towardOnDisk};
    module = planOrder ? ModuleKind::Command : moduleOnDisk;
    outpostSite = planOrder ? NO_SITE : siteOnDisk;
    shipPlace = planOrder || guardOrder ? 0 : shipPlaceOnDisk;
    // Out of range either way, and refused below, where a number is more than a rule may hold.
    guards = guardOrder ? GuardOrders{static_cast<std::int32_t>(std::min(poolOnDisk, GUARD_NUMBER_OUT_OF_RANGE)) + RELIEF_OFF,
                                      static_cast<std::int32_t>(std::min(shipPlaceOnDisk, GUARD_NUMBER_OUT_OF_RANGE))}
                        : GuardOrders{};
    plan = planOrder ? GovernorPlan{static_cast<Dial>(subject), moduleOnDisk, siteOnDisk, static_cast<std::int32_t>(shipPlaceOnDisk),
                                    PlaceId{towardOnDisk}}
                     : GovernorPlan{};
  }
  if ((researchOrder && subject >= RESEARCH_ITEM_COUNT) || (guardOrder && !IsValidGuardOrders(guards)) ||
      (sendOrder && (subject >= TEMPERAMENT_COUNT || poolOnDisk > INT32_MAX || !IsSendThrust(thrustMilliG))) ||
      (planOrder && (subject >= DIAL_COUNT || shipPlaceOnDisk > INT32_MAX ||
                     !(kind == OrderKind::SetSupplyRule ? IsValidSupplyRule(plan) : IsValidPlan(plan)))) ||
      (answerOrder && (convoyOnDisk == 0 || convoyOnDisk > static_cast<std::uint32_t>(RequestAnswer::Granted))))
  {
    _archive.Fail();
  }
  if (static_cast<std::uint8_t>(shipKind) >= SHIP_KIND_COUNT ||
      static_cast<std::uint8_t>(errand) > static_cast<std::uint8_t>(ShipErrand::Inspect))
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
