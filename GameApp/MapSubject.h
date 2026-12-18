#pragma once

#include "Briefing.h"
#include "Framing.h"
#include "Ids.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace GameApp
{

/// What a screen can ask the map to show (Game/System-Map.md 2.19, M25): the contact of a raid card, a force,
/// a body, the seat, or a region's bound group. The map chooses its mark, where it has one, and
/// frames it.
struct MapSubject
{
  enum class Kind : std::uint8_t
  {
    Contact, // a contact, by its force id
    Force,   // one of the seat's own forces
    Body,    // a body, by its index
    Group,   // a bound group, by its index: it has no mark of its own, only its bodies
    Seat,    // where you are
    Ship     // one of the seat's ships that flies as no force, by its ship id (SB.8)
  };

  Kind kind = Kind::Contact;
  std::uint32_t index = 0;

  [[nodiscard]] static MapSubject OfContact(CommonLogic::ForceId _contact) noexcept
  {
    return {Kind::Contact, _contact.index};
  }
  [[nodiscard]] static MapSubject OfForce(CommonLogic::ForceId _force) noexcept
  {
    return {Kind::Force, _force.index};
  }
  [[nodiscard]] static MapSubject OfBody(CommonLogic::BodyId _body) noexcept
  {
    return {Kind::Body, _body.index};
  }
  [[nodiscard]] static MapSubject OfGroup(CommonLogic::GroupId _group) noexcept
  {
    return {Kind::Group, _group.index};
  }
  [[nodiscard]] static MapSubject OfSeat() noexcept
  {
    return {Kind::Seat, 0};
  }
  [[nodiscard]] static MapSubject OfShip(std::uint32_t _ship) noexcept
  {
    return {Kind::Ship, _ship};
  }

  [[nodiscard]] friend constexpr bool operator==(const MapSubject&, const MapSubject&) noexcept = default;
};

/// The three fixed framings, narrowest first.
inline constexpr std::array<FramingKind, 3> FRAMINGS_NARROWEST_FIRST = {FramingKind::Neighborhood, FramingKind::TwoRegions,
                                                                        FramingKind::WholeSystem};

/// Whether every one of _points lies in the view of _framing, on a map of _aspect, its width over its
/// height, scaled by the sine of the tilt (Archive/Interface.md 8.1). The view's own margin is part of it.
[[nodiscard]] bool FramingHolds(const Framing& _framing, std::span<const CommonLogic::Vec2> _points, double _aspect) noexcept;

/// The narrowest of the three fixed framings at _timeSeconds whose view holds every one of _points,
/// or the whole system's when none does (Archive/Interface.md 8.1).
[[nodiscard]] FramingKind NarrowestFramingHolding(std::span<const CommonLogic::Vec2> _points, const CommonLogic::StarSystem& _system,
                                                  double _timeSeconds, double _aspect);

/// What the map shows for a card of the Briefing (Game/System-Map.md 2.19, M25): the contact of a raid card;
/// the force an operation or order was sent to; the settlement a last transmission came from; and
/// otherwise the region's group. Nothing when the card names none of these.
[[nodiscard]] std::optional<MapSubject> SubjectOfCard(const CommonLogic::BriefingCard& _card, const CommonLogic::PlaceView& _view,
                                                      const CommonLogic::SeatBrief& _brief, const CommonLogic::StarSystem& _system);

} // namespace GameApp
