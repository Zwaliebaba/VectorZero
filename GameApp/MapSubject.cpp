#include "pch.h"

#include "MapSubject.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>

namespace GameApp
{

bool FramingHolds(const Framing& _framing, std::span<const CommonLogic::Vec2> _points, double _aspect) noexcept
{
  const double halfWidth = _framing.widthMeters * 0.5;
  const double halfHeight = halfWidth / (_aspect > 0.0 ? _aspect : 1.0);
  return std::ranges::all_of(
    _points, [&](const CommonLogic::Vec2& _point)
    { return std::abs(_point.x - _framing.center.x) <= halfWidth && std::abs(_point.y - _framing.center.y) <= halfHeight; });
}

FramingKind NarrowestFramingHolding(std::span<const CommonLogic::Vec2> _points, const CommonLogic::StarSystem& _system, double _timeSeconds,
                                    double _aspect)
{
  for (const FramingKind kind : FRAMINGS_NARROWEST_FIRST)
  {
    if (FramingHolds(FrameFor(kind, _system, _timeSeconds, _aspect), _points, _aspect))
    {
      return kind;
    }
  }
  return FramingKind::WholeSystem;
}

std::optional<MapSubject> SubjectOfCard(const CommonLogic::BriefingCard& _card, const CommonLogic::PlaceView& _view,
                                        const CommonLogic::SeatBrief& _brief, const CommonLogic::StarSystem& _system)
{
  if (_card.contact.has_value())
  {
    return MapSubject::OfContact(*_card.contact);
  }
  if (_card.kind == CommonLogic::CardKind::Operation || _card.kind == CommonLogic::CardKind::Order)
  {
    if (const CommonLogic::OrderRecord* record = _view.FindOrder(_card.order); record != nullptr)
    {
      const auto force = std::ranges::find_if(_brief.forces, [&](const CommonLogic::BriefForce& _force)
                                              { return _force.command == record->order.recipient; });
      if (force != _brief.forces.end())
      {
        return MapSubject::OfForce(force->force);
      }
    }
  }
  if (_card.kind == CommonLogic::CardKind::LastTransmission && _card.lastTransmission < _view.LastTransmissions().size())
  {
    return MapSubject::OfBody(_view.LastTransmissions()[_card.lastTransmission].transmission.settlement);
  }
  const auto region =
    std::ranges::find_if(_brief.regions, [&](const CommonLogic::BriefRegion& _region) { return _region.region == _card.region; });
  if (region != _brief.regions.end() && region->governor.index < _system.BodyCount())
  {
    return MapSubject::OfGroup(_system.BodyAt(region->governor).group);
  }
  return std::nullopt;
}

} // namespace GameApp
