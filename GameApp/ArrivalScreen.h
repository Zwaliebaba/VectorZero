#pragma once

#include "Arrival.h"
#include "BaseModel.h"
#include "BaseStation.h"
#include "ModelTable.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <cstdint>
#include <optional>

namespace GameApp
{

/// What the arrival asks of the client after a frame.
struct ArrivalResult
{
  bool begun = false; // the station was brought up in this frame: the run begins now (D298)
  bool over = false;  // nothing of the arrival is left to draw: the base screen alone from now
  // The next frame is due this many milliseconds on: at the display's pace while anything moves (ADR-072, D306), at the
  // free look's while it holds or eases back, and nothing while the arrival rests at the lock waiting for the player.
  std::optional<std::int64_t> redrawAfterMilliseconds;
};

/// Where the arrival put things on its last frame, for tests and for whoever must point at them.
struct ArrivalLayout
{
  std::optional<NeuronClient::Rect> premise;    // the premise's text, while it stands
  std::optional<NeuronClient::Rect> skip;       // "Skip", while the black, the approach and the climb run
  std::optional<NeuronClient::Rect> bringUp;    // "Bring the station up", while the ship waits at the lock
  std::optional<NeuronClient::Rect> charter;    // the charter's plate over it, while the control is drawn
  std::optional<NeuronClient::Point> ship;      // where the ship's centre is drawn
  std::optional<NeuronClient::Rect> shipBox;    // the box the ship's hull is drawn in, while all of it is in front of the camera
  std::optional<NeuronClient::Rect> stationBox; // the box the station is drawn in, likewise
  std::optional<NeuronClient::Point> wreck;     // where the wreck's centre is drawn, while it is in front of the camera
};

/// The arrival (D298, Design/Game/Station.md section 5; ADR-073): before a new run begins, the player's small ship comes in
/// to the dark station and docks at Command, and the one control brings the station up. It reads a BaseSnapshot of the
/// base at the run's start, for the station's shape, and the baked table; it holds no run and sends nothing, so nothing
/// of it reaches the save, the logs or the wire. The client tells the run to begin when a frame says it was brought up.
class ArrivalScreen
{
public:
  /// The arrival begins at _startMilliseconds, on the monotonic clock.
  explicit ArrivalScreen(std::int64_t _startMilliseconds) noexcept
    : m_arrival(_startMilliseconds)
  {
  }

  /// Before its first frame: the arrival begins at _startMilliseconds instead, so that the time a launch takes before it
  /// can draw is not taken from the black and the first line (D370).
  void StartAt(std::int64_t _startMilliseconds) noexcept
  {
    m_arrival = Arrival(_startMilliseconds);
  }

  /// The baked table of the station's parts and the ship's (ADR-072). Until it is given, nothing of either is drawn. The
  /// table must outlive the screen.
  void SetStation(const NeuronClient::ModelTable* _table) noexcept
  {
    m_table = _table;
  }

  /// Whether the arrival fills the frame at _nowMilliseconds; once the light is up the base screen is drawn, and
  /// ShowOver lays the end of the dip through black over it.
  [[nodiscard]] bool Covers(std::int64_t _nowMilliseconds) const noexcept
  {
    return m_arrival.Phase(_nowMilliseconds) != ArrivalPhase::Done;
  }

  /// A frame of the arrival over _area at _nowMilliseconds: the station of _base, dark until it is brought up.
  ArrivalResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, std::int64_t _nowMilliseconds);
  /// Over the base screen's first frames, the dip through black lifting off it.
  ArrivalResult ShowOver(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::int64_t _nowMilliseconds);

  [[nodiscard]] ArrivalPhase Phase(std::int64_t _nowMilliseconds) const noexcept
  {
    return m_arrival.Phase(_nowMilliseconds);
  }
  [[nodiscard]] const ArrivalLayout& Layout() const noexcept
  {
    return m_layout;
  }
  /// What the player hears on the last frame: the ear at its camera and the ship's engine (ADR-082).
  [[nodiscard]] const ArrivalHearing& Hearing() const noexcept
  {
    return m_hearing;
  }
  /// How far the player has turned the view from the ship's own, about the vertical and down.
  [[nodiscard]] double LookYawRadians() const noexcept
  {
    return m_yaw.Radians();
  }
  [[nodiscard]] double LookPitchRadians() const noexcept;

private:
  /// Reads the free look from a drag across the frame, and the keys: Escape skips, Enter brings the station up.
  void ReadInput(const NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::int64_t _nowMilliseconds, ArrivalResult& _result);

  Arrival m_arrival;
  const NeuronClient::ModelTable* m_table = nullptr;
  StationTurn m_yaw;   // the free look about the vertical, eased back after a drag as the station's turn is
  StationTurn m_pitch; // and down from the level
  bool m_looking = false;
  std::size_t m_shot = 0; // the shot the last frame showed: a cut brings the free look home
  ArrivalLayout m_layout;
  ArrivalHearing m_hearing;
};

/// The base the arrival comes to: D94's start, built from the rules both halves share (CommonLogic's starting levels and
/// CommandSites), at the body the seat is docked at. It reads nothing of the run, which has not begun.
[[nodiscard]] BaseSnapshot ArrivalBase(const SeatFeed& _feed);

/// Whether a launch opens on the arrival (D298): a new run, with a server to run it beside. A run restored from its save
/// opens on the lit station.
[[nodiscard]] constexpr bool OpensOnArrival(bool _restored, bool _hasServer) noexcept
{
  return !_restored && _hasServer;
}

} // namespace GameApp
