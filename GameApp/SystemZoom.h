#pragma once

#include "StarSystem.h"

#include <cstdint>
#include <optional>

namespace GameApp
{

/// How long the handoff between the system map and an outpost's station takes, on the screen's clock (D100, C-20): the
/// map's own glide onto the body's disc, HANDOFF_MAP_MILLISECONDS, then the station's camera coming on from that view to
/// its rest, and the reverse going out. Provisional: tuned on the owner's run.
inline constexpr std::int64_t HANDOFF_MILLISECONDS = 700;
inline constexpr std::int64_t HANDOFF_MAP_MILLISECONDS = 250;

/// Where a handoff is (C-20, ADR-050): the map's own glide, from its pose at 0 to the body's disc at 1, and the station's
/// camera's share of its approach's time, on the outpost left or the one entered.
struct HandoffLegs
{
  double map = 0.0;
  std::optional<double> leaving;  // on the station of the outpost left, body to body: 1 at its rest
  std::optional<double> arriving; // on the station of the outpost entered: 1 at its rest
};

/// The legs at _progress of the handoff's time toward the outpost (SystemZoom::Progress). Without _bodyToBody the map
/// takes HANDOFF_MAP_MILLISECONDS and the station the rest; body to body, the station left, the map and the station
/// entered take a third each. The map's leg leaves the map's pose from rest, and its log-scale, which changes by
/// _mapLogSpan over it, meets each station's log-distance where they hand over at that station's own speed there,
/// _leaveSpeed and _arriveSpeed (ApproachStartSpeed), so the glide does not stop at the switch.
[[nodiscard]] HandoffLegs HandoffLegsAt(double _progress, bool _bodyToBody, double _mapLogSpan, double _leaveSpeed,
                                        double _arriveSpeed) noexcept;

/// Where the system screen is in the handoff between the map and an outpost (Game/System-Map.md 2.19, M28).
enum class ZoomStage : std::uint8_t
{
  Map,      // the system map, at the pose the player left it at
  Entering, // the camera glides from the map's pose, or another outpost, onto an outpost
  Outpost,  // the planet screen of a body with a base of the player's
  Leaving   // the camera glides from the outpost back to the map's pose
};

/// The handoff between the system map and an outpost (M28), worked out without a window so that
/// tests can hold it (ADR-037). It is the state machine only: the poses are the camera's (M2). Its
/// clock is monotonic, in milliseconds, never sim time: a glide takes as long whatever speed the run
/// is at, and a paused run still glides (M33).
///
/// | From        | Event                           | To                                     |
/// |-------------|---------------------------------|----------------------------------------|
/// | Map         | Enter(b)                        | Entering(b)                            |
/// | Entering(b) | its end time                    | Outpost(b)                             |
/// | Entering(b) | Leave                           | Leaving(b), from the current closeness |
/// | Outpost(b)  | Enter(b′)                       | Entering(b′), body to body             |
/// | Outpost(b)  | Leave                           | Leaving(b)                             |
/// | Leaving(b)  | its end time                    | Map                                    |
/// | Leaving(b)  | Enter(b)                        | Entering(b), from the current closeness |
/// | any         | the outpost is lost             | Map, with no glide                     |
///
/// One glide at a time (M30): a reverse request retargets from the current closeness, and every
/// other request while a glide runs is dropped.
class SystemZoom
{
public:
  /// Starts on _body's planet screen, with no glide: the game opens on the home base while the empire is
  /// one bound group (D91).
  void Open(CommonLogic::BodyId _body) noexcept;

  /// Asks to enter _body at _milliseconds. False when the request is dropped.
  bool Enter(CommonLogic::BodyId _body, std::int64_t _milliseconds) noexcept;
  /// Asks to leave for the map at _milliseconds. False when the request is dropped.
  bool Leave(std::int64_t _milliseconds) noexcept;
  /// The outpost is no longer reported: back to the map at once.
  void Lose() noexcept;

  /// Ends a glide whose time is up at _milliseconds.
  void Tick(std::int64_t _milliseconds) noexcept;

  [[nodiscard]] ZoomStage Stage() const noexcept
  {
    return m_stage;
  }
  /// The outpost the handoff is on, or going to or coming from; nothing on the map.
  [[nodiscard]] std::optional<CommonLogic::BodyId> Subject() const noexcept
  {
    return m_subject;
  }
  /// While entering one outpost from another: the one it left.
  [[nodiscard]] std::optional<CommonLogic::BodyId> From() const noexcept
  {
    return m_from;
  }
  [[nodiscard]] bool Gliding() const noexcept
  {
    return m_stage == ZoomStage::Entering || m_stage == ZoomStage::Leaving;
  }
  /// Whether the map is what is on screen: everywhere but on an outpost's planet screen.
  [[nodiscard]] bool ShowsMap() const noexcept
  {
    return m_stage != ZoomStage::Outpost;
  }

  /// How close the camera is to the outpost at _milliseconds, eased: 0 at the map's pose and 1 on
  /// the outpost. The frame that reaches the end time reads exactly 1, or exactly 0 (M29).
  [[nodiscard]] double Closeness(std::int64_t _milliseconds) const noexcept;
  /// The share of the handoff's time toward the outpost at _milliseconds, not eased: 0 on the map and 1 on the outpost,
  /// rising while entering and falling while leaving. HandoffLegsAt eases each leg.
  [[nodiscard]] double Progress(std::int64_t _milliseconds) const noexcept;

  /// How many milliseconds are left of the glide at _milliseconds; nothing when none is under way.
  [[nodiscard]] std::optional<std::int64_t> RemainingMilliseconds(std::int64_t _milliseconds) const noexcept;

private:
  /// The share of the glide's time gone at _milliseconds, 0 to 1.
  [[nodiscard]] double Share(std::int64_t _milliseconds) const noexcept;
  /// Turns the glide round at _milliseconds, so that it goes back from where it has reached.
  void Reverse(ZoomStage _to, std::int64_t _milliseconds) noexcept;

  ZoomStage m_stage = ZoomStage::Map;
  std::optional<CommonLogic::BodyId> m_subject;
  std::optional<CommonLogic::BodyId> m_from;
  std::int64_t m_startedMilliseconds = 0;
};

} // namespace GameApp
