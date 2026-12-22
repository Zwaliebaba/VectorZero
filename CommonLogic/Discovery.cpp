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
  const DiscoveryReading* signal = _view.FindDiscovery(DiscoveryRecord::Signal);
  if (signal != nullptr && signal->report.body == _body && _view.FindDiscovery(DiscoveryRecord::Crate) == nullptr)
  {
    return DiscoveryRecord::Crate;
  }
  return std::nullopt;
}

bool CanInspectFrom(const ShipReport& _ship, BodyId _body) noexcept
{
  return _ship.kind == ShipKind::Survey && _ship.status == ShipStatus::Docked && _ship.body == _body;
}

} // namespace CommonLogic
