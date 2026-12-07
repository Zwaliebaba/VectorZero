#include "pch.h"

#include "OpportunityOffer.h"

#include "SaveArchive.h"

#include <cstdint>
#include <optional>

namespace CommonLogic
{

void OpportunityOffer::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(kind);
  _archive.Value(state);
  _archive.Value(origin.index);
  arose.Serialize(_archive);
  offered.Serialize(_archive);
  expires.Serialize(_archive);
  bool hasAnswered = answered.has_value();
  _archive.Value(hasAnswered);
  SimTime when = answered.value_or(SimTime{});
  if (hasAnswered)
  {
    when.Serialize(_archive);
  }
  // The trader's ship a taken offer called (D140, ADR-033).
  bool hasTrader = trader.has_value();
  _archive.Value(hasTrader);
  std::uint32_t ship = trader.value_or(0);
  if (hasTrader)
  {
    _archive.Value(ship);
  }
  if (_archive.IsReading())
  {
    if (!_archive.IsGood() || static_cast<std::uint8_t>(kind) >= OPPORTUNITY_KIND_COUNT ||
        static_cast<std::uint8_t>(state) >= OPPORTUNITY_STATE_COUNT)
    {
      _archive.Fail();
      return;
    }
    answered = hasAnswered ? std::optional<SimTime>{when} : std::nullopt;
    trader = hasTrader ? std::optional<std::uint32_t>{ship} : std::nullopt;
  }
}

void TradeOutcome::Serialize(NeuronCore::SaveArchive& _archive)
{
  docked.Serialize(_archive);
  _archive.Value(traded);
  _archive.Value(gotMaterialsTenths);
  _archive.Value(gotPropellantTenths);
  _archive.Value(gaveMaterialsTenths);
  _archive.Value(gavePropellantTenths);
}

std::int32_t OpportunityReport::Progress() const noexcept
{
  if (trade.has_value())
  {
    return 4;
  }
  switch (offer.state)
  {
  case OpportunityState::OnItsWay:
    return 0;
  case OpportunityState::Open:
    return 1;
  case OpportunityState::Taking:
  case OpportunityState::Declined:
  case OpportunityState::Expired:
    return 2;
  case OpportunityState::Taken:
  case OpportunityState::Lapsed:
    return 3;
  }
  return 0;
}

void OpportunityReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(opportunity);
  _archive.Value(region.index);
  offer.Serialize(_archive);
  bool traded = trade.has_value();
  _archive.Value(traded);
  TradeOutcome outcome = trade.value_or(TradeOutcome{});
  if (traded)
  {
    outcome.Serialize(_archive);
  }
  if (_archive.IsReading())
  {
    trade = traded ? std::optional<TradeOutcome>{outcome} : std::nullopt;
  }
}

} // namespace CommonLogic
