#pragma once

#include "Framing.h"
#include "Ids.h"

#include <cstdint>
#include <optional>

namespace GameApp
{

/// How long the map's camera takes to glide onto a body, or back out (D100). A guess: long enough to
/// read as a move into the place, short enough not to stand between the player and the base.
inline constexpr std::int64_t ZOOM_MILLISECONDS = 450;

/// Where the system screen is in D100's zoom.
enum class ZoomStage : std::uint8_t
{
  Map,       // the system map, at the view the player left it at
  ZoomingIn, // the camera glides from the map's view onto a body
  Planet,    // the planet screen of a body with a base of the player's
  Body,      // the map, close on a body without a base, with its body sheet open (D164)
  ZoomingOut // the camera glides from the body back to the map's view
};

/// D100's zoom between the system map and a body, worked out without a window so that tests can hold
/// it (ADR-037). Its clock is the wall clock in milliseconds, never sim time: a zoom takes as long
/// whatever speed the run is at, and a paused run still zooms.
///
/// Map → ZoomingIn → Planet or Body → ZoomingOut → Map. A body with a base of the player's ends in
/// its planet screen, any other in its body sheet over the map. A zoom under way takes no other.
class SystemZoom
{
public:
  /// Starts on _body's planet screen, with no glide: the game opens on the home base (D91).
  void Open(CommonLogic::BodyId _body) noexcept;

  /// Starts the glide onto _body at _wallMilliseconds, from the map, or from another body's sheet or
  /// planet screen, where the glide starts from that body. False while a zoom is under way, or when
  /// the zoom is already on _body.
  bool ZoomInto(CommonLogic::BodyId _body, bool _hasBase, std::int64_t _wallMilliseconds) noexcept;

  /// Starts the glide back out to the map at _wallMilliseconds, from a planet screen or a body sheet.
  /// False anywhere else.
  bool ZoomOut(std::int64_t _wallMilliseconds) noexcept;

  /// Ends a glide whose time is up at _wallMilliseconds.
  void Tick(std::int64_t _wallMilliseconds) noexcept;

  [[nodiscard]] ZoomStage Stage() const noexcept
  {
    return m_stage;
  }
  /// The body the zoom is on, or going to or coming from; nothing on the map.
  [[nodiscard]] std::optional<CommonLogic::BodyId> Subject() const noexcept
  {
    return m_subject;
  }
  [[nodiscard]] bool Gliding() const noexcept
  {
    return m_stage == ZoomStage::ZoomingIn || m_stage == ZoomStage::ZoomingOut;
  }
  /// Whether the map is what is on screen: everywhere but on a planet screen.
  [[nodiscard]] bool ShowsMap() const noexcept
  {
    return m_stage != ZoomStage::Planet;
  }

  /// How close the camera is to the body at _wallMilliseconds, eased: 0 at the map's view and 1 on
  /// the body. 1 on a planet screen or a body sheet, 0 on the map.
  [[nodiscard]] double Closeness(std::int64_t _wallMilliseconds) const noexcept;

  /// How many wall milliseconds are left of the glide at _wallMilliseconds; nothing when none is under
  /// way.
  [[nodiscard]] std::optional<std::int64_t> RemainingMilliseconds(std::int64_t _wallMilliseconds) const noexcept;

private:
  ZoomStage m_stage = ZoomStage::Map;
  std::optional<CommonLogic::BodyId> m_subject;
  bool m_hasBase = false;
  std::int64_t m_startedWallMilliseconds = 0;
};

/// The view part way between _from and _to at _closeness, from 0 at _from to 1 at _to: the width
/// changes by the same factor in each equal step, so that the zoom reads as steady at every scale,
/// and the centre comes to _to's as the width does. Between two views of one width the centre moves
/// straight.
[[nodiscard]] Framing ViewBetween(const Framing& _from, const Framing& _to, double _closeness) noexcept;

} // namespace GameApp
