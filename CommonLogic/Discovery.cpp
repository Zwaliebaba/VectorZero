#include "pch.h"

#include "Discovery.h"

namespace CommonLogic
{

std::optional<DiscoveryRecord> SiteToInspect(const PlaceView& _view, BodyId _body, BodyId _home) noexcept
{
  if (_body == _home)
  {
    return _view.FindDiscovery(DiscoveryRecord::Mount) == nullptr ? std::optional<DiscoveryRecord>{DiscoveryRecord::Mount} : std::nullopt;
  }
  // Whether _shown was heard from _body, and _inside, which an inspection there finds, is still to hear.
  const auto opens = [&](DiscoveryRecord _shown, DiscoveryRecord _inside)
  {
    const DiscoveryReading* const shown = _view.FindDiscovery(_shown);
    return shown != nullptr && shown->report.body == _body && _view.FindDiscovery(_inside) == nullptr;
  };
  if (opens(DiscoveryRecord::Signal, DiscoveryRecord::Crate))
  {
    return DiscoveryRecord::Crate;
  }
  if (opens(DiscoveryRecord::Pad, DiscoveryRecord::Hull))
  {
    return DiscoveryRecord::Hull;
  }
  if (opens(DiscoveryRecord::Door, DiscoveryRecord::Threshold))
  {
    return DiscoveryRecord::Threshold;
  }
  return opens(DiscoveryRecord::Shelter, DiscoveryRecord::Notebook) ? std::optional<DiscoveryRecord>{DiscoveryRecord::Notebook}
                                                                    : std::nullopt;
}

bool CanInspectFrom(const ShipReport& _ship, BodyId _body) noexcept
{
  return _ship.kind == ShipKind::Survey && _ship.status == ShipStatus::Docked && _ship.body == _body;
}

} // namespace CommonLogic
