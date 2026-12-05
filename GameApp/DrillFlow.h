#pragma once

#include "Drill.h"
#include "DrillSession.h"
#include "RunHost.h"
#include "Ui.h"
#include "WallClock.h"

#include <cstdint>
#include <filesystem>
#include <optional>

namespace GameApp
{

/// What a drill keeps of the real run's clock while it runs (ADR-023, Interface.md 11.1): the sim
/// time the real run had when the drill began. When the drill ends, the real clock is anchored
/// again at that sim time, now, at the speed it had, so no real time passed in the run while it ran.
class DrillPause
{
public:
  /// Notes the real run's sim time at _wallMilliseconds. A pause already held is kept.
  void Begin(const ClockAnchor& _real, std::int64_t _wallMilliseconds) noexcept;

  /// Anchors _real again at the sim time noted, at _wallMilliseconds. Nothing when none is held.
  void End(ClockAnchor& _real, std::int64_t _wallMilliseconds) noexcept;

  [[nodiscard]] bool Held() const noexcept
  {
    return m_sim.has_value();
  }

private:
  std::optional<CommonLogic::SimTime> m_sim;
};

/// What the client shows of the drill now.
enum class DrillShown : std::uint8_t
{
  None,    // the real run's screens
  Offer,   // the drill's first card (Interface.md 11.1)
  Running, // the drill's run on the real screens, under the band
  Finished // the drill's last card
};

/// The drill as the client runs it, from its offer to its last card (Interface.md 11, ADR-023):
/// the offer and its state in the run folder, the drill's session, and the pause of the real
/// run's clock. While a drill is running or its last card is up, the real run is paused: the client
/// neither catches it up, saves it nor counts its visits.
class DrillFlow
{
public:
  /// Reads the drill's state from _runFolder and offers the drill if it is due. _firstLaunch is a
  /// launch with no saved run. The state is written back when it changes; an empty _runFolder
  /// writes nothing.
  void Start(bool _firstLaunch, const std::filesystem::path& _runFolder);

  [[nodiscard]] DrillShown Shown() const noexcept;

  /// Whether the real run is paused: a drill is running or its last card is up.
  [[nodiscard]] bool RealRunPaused() const noexcept
  {
    return m_pause.Held();
  }

  /// "Begin the drill", "Run the drill again" or "⋯ › Run the drill again": pauses the real run and
  /// begins a drill through _real. False, and the real run going on, when it could not.
  bool Begin(const RunHost& _real, ClockAnchor& _anchor, std::int64_t _wallMilliseconds);

  /// "Skip for now".
  void Skip();

  /// "Take the seat", or leaving a drill before its end: ends the drill and resumes the real run.
  void Leave(ClockAnchor& _anchor, std::int64_t _wallMilliseconds);

  /// Moves the drill on from what the player did on this frame; at its end, its last card is up and
  /// the state is Done. True when it moved on.
  bool Update(const CommonLogic::DrillEvents& _events);

  /// Where the coach mark pointed this frame, and a touch at _point on the next: on a step the player
  /// acts on, a touch inside its target means they have begun, and the step's coach mark goes, so
  /// that its card covers nothing they need (Interface.md 11.1). It comes back with the next step.
  void Aim(const std::optional<NeuronClient::Rect>& _target) noexcept
  {
    m_aim = _target;
  }
  void Touched(NeuronClient::Point _point) noexcept;
  [[nodiscard]] bool Acting() const noexcept
  {
    return m_acting;
  }

  [[nodiscard]] const DrillSession& Session() const noexcept
  {
    return m_session;
  }

  /// The step the running drill is on; none when no drill runs or it has ended.
  [[nodiscard]] std::optional<CommonLogic::DrillStep> Step() const noexcept
  {
    const std::optional<CommonLogic::Drill>& drill = m_session.Model();
    return drill.has_value() ? drill->Step() : std::nullopt;
  }

  [[nodiscard]] DrillState State() const noexcept
  {
    return m_offer.has_value() ? m_offer->State() : DrillState::Unseen;
  }

private:
  void Write();

  std::filesystem::path m_runFolder;
  std::optional<DrillOffer> m_offer;
  DrillState m_written = DrillState::Unseen;
  DrillSession m_session;
  DrillPause m_pause;
  bool m_finished = false;
  std::optional<NeuronClient::Rect> m_aim;
  bool m_acting = false;
};

/// What the player chose on a drill card.
enum class DrillChoice : std::uint8_t
{
  None,
  Primary,  // "Begin the drill" or "Take the seat"
  Secondary // "Skip for now" or "Run the drill again"
};

/// The drill's first card in _area, centred: its title, its text, and its two buttons.
DrillChoice ShowDrillOffer(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);

/// The drill's last card, as the first.
DrillChoice ShowDrillEnd(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);

/// The coach mark of the step _flow's drill is on, pointing at _target: what the seat screens drew
/// for that step in this frame (SeatScreensResult::drillTargets). A step moved on by "Next" points
/// at _band when there is no target. A step the player acts on has no coach mark while its target is
/// not on screen, or once they have begun to act (DrillFlow::Acting): they are acting on the real
/// screen, and a veil or a card would take the touches it needs.
/// What the player did on it.
CommonLogic::DrillEvents ShowDrillCoach(NeuronClient::Ui& _ui, const DrillFlow& _flow, const CommonLogic::StarSystem& _system,
                                        const std::optional<NeuronClient::Rect>& _target, const NeuronClient::Rect& _band);

/// The band, with a quiet "Leave the drill" at its right end. True when that was activated.
bool ShowDrillBandWithLeave(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);

} // namespace GameApp
