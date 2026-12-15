#pragma once

#include "DrawList.h"
#include "FrameStats.h"
#include "ModelTable.h"
#include "ShieldGlow.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// What one measure of the spike's view found: the means and the most of the frames it counted, in the state it
/// was taken in. A GPU figure is missing where the queue could not time itself.
struct SpikeMeasure
{
  bool lit = false;
  bool turning = false;
  bool stationShown = true;
  bool shieldShown = false;
  bool multisampled = false;
  std::uint32_t frames = 0;
  double cpuMeanMilliseconds = 0.0;
  double cpuMostMilliseconds = 0.0;
  std::optional<double> frameGpuMeanMilliseconds;
  std::optional<double> frameGpuMostMilliseconds;
  std::optional<double> passGpuMeanMilliseconds; // the station's pass alone
  std::optional<double> passGpuMostMilliseconds;
};

/// The station of the spike, part by part (ADR-072): the home station with every module at its highest level, as
/// Tools/StationModels/README.md section 4 places the parts. From the keel up: Depot 6, Shipyard 3, Habitat 6,
/// Dock 5 with a ship at each arm, Command 5 with the seat's ship at its lock, Lab 3 and Array 4; and round it all,
/// with _shield, the Shield's glow (C-21). Everything is turned _turnRadians about the spire's axis. _lampShare, 0 to
/// 1, is how far the station has been brought up: the light climbs from Command to the keel and the mast. A part the
/// table lacks is left out.
[[nodiscard]] std::vector<NeuronClient::MeshInstance> BuildStation(const NeuronClient::ModelTable& _table, double _turnRadians,
                                                                   float _lampShare, bool _shield);

/// The developer view of the station's spike, behind --station (ADR-072): the full station of C-15's parts over
/// Cradle's disc, dark or lit, still or turning, with what its frames cost. It is the C-14 measuring bench and no screen of
/// the game.
///
/// It asks for every frame while something moves or is being measured, and for a few frames after, so that the
/// figures it shows are those of the picture it shows. Left alone it draws nothing, unless the Shield is drawn: then
/// fifteen frames a second, for its drift (D306).
class StationSpike
{
public:
  /// The station's height from the keel's foot to the mast's head, by the README's table of modules.
  static constexpr float STATION_METERS = 626.0f;
  /// How many frames a measure counts, after the frames it lets pass first.
  static constexpr std::uint32_t MEASURE_FRAMES = 120;
  static constexpr std::uint32_t MEASURE_WARM_FRAMES = 30;
  /// How many frames follow the last change: the GPU's times come back two frames late, and are then drawn.
  static constexpr std::uint32_t SETTLE_FRAMES = 4;

  /// Draws the view into _area. _last is what the frame before this one cost, _multisampled whether the solids are
  /// drawn at four samples a pixel, and _monotonicMilliseconds the steady clock. Says how soon the next frame is
  /// wanted (D306).
  [[nodiscard]] StationPace Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const NeuronClient::ModelTable& _table,
                                 const FrameStats& _last, bool _multisampled, std::int64_t _monotonicMilliseconds);

  /// The frame log's line for the frame just shown: the pass's GPU time and the state it was drawn in.
  [[nodiscard]] std::wstring LogLine(const FrameStats& _last) const;
  /// The frame log's line for a measure that ended in the frame just shown, once.
  [[nodiscard]] std::optional<std::wstring> TakeMeasureLine();

  [[nodiscard]] bool Lit() const noexcept
  {
    return m_lit;
  }
  [[nodiscard]] bool Turning() const noexcept
  {
    return m_turning;
  }
  [[nodiscard]] bool StationShown() const noexcept
  {
    return m_stationShown;
  }
  [[nodiscard]] bool ShieldShown() const noexcept
  {
    return m_shieldShown;
  }
  [[nodiscard]] bool Measuring() const noexcept
  {
    return m_measureLeft > 0;
  }
  /// The Shield was struck less than SHIELD_STRIKE_SECONDS ago.
  [[nodiscard]] bool Struck() const noexcept
  {
    return m_strike.has_value() && m_strike->seconds < SHIELD_STRIKE_SECONDS;
  }
  /// Whether any of the Shield's glow was inside the view in the frame just shown.
  [[nodiscard]] bool ShieldOnScreen() const noexcept
  {
    return m_shieldOnScreen;
  }
  [[nodiscard]] double TurnRadians() const noexcept
  {
    return m_turnRadians;
  }
  [[nodiscard]] float LampShare() const noexcept
  {
    return m_lampShare;
  }
  [[nodiscard]] const std::vector<SpikeMeasure>& Measures() const noexcept
  {
    return m_measures;
  }

private:
  void ReadInput(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);
  void DrawButtons(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);
  /// Does what a key or its button asks: each true flips its state, begins a measure, or strikes the Shield.
  void Act(bool _lit, bool _turn, bool _station, bool _measure, bool _shield, bool _strike) noexcept;
  void Advance(double _seconds);
  /// How many frames were shown in the second up to _monotonicMilliseconds, this one with them.
  [[nodiscard]] std::size_t CountFrame(std::int64_t _monotonicMilliseconds);
  void Count(const FrameStats& _last, bool _multisampled);
  void DrawBody(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area) const;
  void DrawStation(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const NeuronClient::ModelTable& _table);
  void DrawReadout(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const FrameStats& _last, bool _multisampled,
                   std::size_t _framesInASecond);
  void BeginMeasure() noexcept;


  struct Tally
  {
    double sum = 0.0;
    double most = 0.0;
    std::uint32_t count = 0;
  };

  bool m_lit = false;
  bool m_turning = false;
  bool m_stationShown = true;
  bool m_shieldShown = false;
  double m_turnRadians = 0.0;
  float m_lampShare = 0.0f;
  bool m_changed = true; // something changed in this frame: the first frame is a change
  bool m_moving = false; // the frame before this one moved, so the time since it counts
  std::uint32_t m_settleLeft = SETTLE_FRAMES;
  std::optional<std::int64_t> m_lastMilliseconds;
  std::optional<std::int64_t> m_firstMilliseconds; // the plasma's drift counts from the first frame
  std::int64_t m_nowMilliseconds = 0;
  bool m_strikeAsked = false;
  std::optional<std::int64_t> m_strikeMilliseconds;
  std::optional<ShieldStrike> m_strike; // the last strike, where it fell and how long ago
  std::size_t m_strikes = 0;
  bool m_shieldOnScreen = false;
  StationPace m_pace = StationPace::Display;
  std::vector<std::int64_t> m_frameMilliseconds; // the frames shown in the last second

  std::uint32_t m_measureWarmLeft = 0;
  std::uint32_t m_measureLeft = 0;
  Tally m_cpu;
  Tally m_frameGpu;
  Tally m_passGpu;
  std::vector<SpikeMeasure> m_measures;
  std::optional<std::wstring> m_measureLine;

  std::vector<NeuronClient::MeshInstance> m_instances;
  std::size_t m_triangles = 0;
};

} // namespace GameApp
