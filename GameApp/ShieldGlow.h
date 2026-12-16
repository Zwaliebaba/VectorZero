#pragma once

#include "DrawList.h"
#include "MeshView.h"
#include "ModelTable.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

// The Shield seen as the glow of the thin plasma its field holds (D305, C-21), and the pace a view of the station
// is drawn at while it is seen (D306). The light itself is Shader/MeshGlowPS.hlsl's; this is what the game sends it.

/// How soon a view of the station asks for its next frame (ADR-072, D306).
enum class StationPace : std::uint8_t
{
  Rest,        // nothing moves: no frame until something changes
  ShieldDrift, // only the Shield's glow drifts: SHIELD_DRIFT_FRAMES_PER_SECOND
  Display      // something is dragged, turns, climbs, is struck or measured: every frame the display gives
};

/// The pace of the Shield's drift (D306): enough for a drift that takes two minutes to go round.
inline constexpr double SHIELD_DRIFT_FRAMES_PER_SECOND = 15.0;
/// How long a strike's light lasts, as MeshGlowPS.hlsl's STRIKE_SECONDS.
inline constexpr double SHIELD_STRIKE_SECONDS = 1.0;
/// The plasma's drift is sent wrapped at this many seconds: a whole number of MeshGlowPS.hlsl's filament lives of
/// 20 s, so the wrap falls where a generation fades out and nothing jumps.
inline constexpr double SHIELD_DRIFT_WRAP_SECONDS = 20'000.0;
/// The colour of [O III] at 500.7 nm, the line a thin oxygen plasma glows in at low density (ADR-072): its hue in
/// sRGB, brought into the gamut by adding white. Display values, as the theme's are (Ui.h).
inline constexpr std::array<float, 3> SHIELD_GLOW_COLOR = {0.0f, 1.0f, 0.835f};
/// How far a Shield's coils keep from the Dock's sections, above and below: its docked ships reach out past them. As
/// Tools/StationModels/Assembly.py's DOCK_CLEARANCE.
inline constexpr float SHIELD_DOCK_CLEARANCE_METERS = 15.0f;
/// The Shield's highest level (D131).

inline constexpr int SHIELD_TOP_LEVEL = 5;

/// D306: a view of the station is drawn at the display's pace while anything in it moves; at the drift's pace while
/// only a built Shield's glow moves and some of it is on screen; and not at all when nothing moves.
[[nodiscard]] StationPace PaceOf(bool _moving, bool _shieldBuilt, bool _shieldOnScreen) noexcept;

/// How long after this frame the next is wanted: none at rest, a fifteenth of a second for the drift, and zero for
/// the display's pace.
[[nodiscard]] std::optional<double> SecondsToNextFrame(StationPace _pace) noexcept;

/// Whether any of _part's box, placed by _world, is inside the view _clip sees. It can say yes for a box whose
/// corners all lie outside but round a corner of the view; it never says no for a box that is partly inside.
[[nodiscard]] bool PartInView(const NeuronClient::ClipTransform& _clip, const NeuronClient::MeshTransform& _world,
                              const NeuronClient::ModelPart& _part) noexcept;

/// How bright the shell is at rest, by the Shield's level: a stronger field holds more plasma. At level 5, face on
/// through both walls, it is about 2.5 of the frame's 255 steps; at its rim, where the path is longest, five times that.

[[nodiscard]] float ShieldGlowAtRest(int _level) noexcept;

/// The Shield's field as its part is made (D318): the capsule's lowest and highest points and its radius, read from the
/// ShieldField part's bounds, for a station of the 600 m it is made for. The values here are the seed's.
struct ShieldShape
{
  float lowMeters = -25.0f;
  float highMeters = 625.0f;
  float radiusMeters = 140.0f;
};
/// _table's ShieldField as a ShieldShape; the seed's without a table or a field.
[[nodiscard]] ShieldShape ShieldShapeOf(const NeuronClient::ModelTable* _table) noexcept;

/// The heights of a Shield's _level coils (D193: the currents that make its field), on a station _stationMeters
/// tall: evenly along the capsule's straight length, each in the middle of an equal share of it, stepping over the
/// Dock's band, _dockLow to _dockHigh, where its ships stand out past the coils. As Tools/StationModels/Assembly.py's
/// CoilHeights.
[[nodiscard]] std::vector<float> ShieldCoilHeights(const ShieldShape& _shape, float _stationMeters, int _level,
                                                   std::optional<std::array<float, 2>> _dockBand);

/// How wide a Shield is drawn, as a share of the 280 m it is made: its share of the 600 m station it is made for, from
/// a half to the whole. A short station's field is smaller, and still clears its keel.
[[nodiscard]] float ShieldAcrossShare(float _stationMeters) noexcept;
/// The radius of a Shield's capsule round a station _stationMeters tall.
[[nodiscard]] float ShieldRadiusMeters(const ShieldShape& _shape, float _stationMeters) noexcept;
/// The point on a Shield's capsule round a station _stationMeters tall, _aroundRadians round the axis from +X toward
/// +Z, and _heightShare of the way up its straight length: where a strike lands.
[[nodiscard]] std::array<float, 3> ShieldPointAt(const ShieldShape& _shape, float _stationMeters, double _aroundRadians,
                                                 float _heightShare) noexcept;

/// A Shield of _level round a station _stationMeters tall whose keel's foot is at the origin: the glow's capsule,
/// stretched to the station, and its coils, which are not; both drawn ShieldAcrossShare as wide
/// (Tools/StationModels/README.md, section 4). A part the table lacks is left out.
[[nodiscard]] std::vector<NeuronClient::MeshInstance> PlaceShield(const NeuronClient::ModelTable& _table, float _stationMeters, int _level,
                                                                  std::optional<std::array<float, 2>> _dockBand);

/// The rim of the coil of a Shield of _level nearest the height _nearMeters, on a station _stationMeters tall whose keel's
/// foot is at the origin: the point of the coil, as PlaceShield draws it, farthest out along X on _side's side (+1 or
/// -1), where the coil's edge stands side on to the camera. The Shield's callout ends there (D313). Nothing when the
/// Shield has no coil or the table no coil part.
[[nodiscard]] std::optional<std::array<float, 3>> ShieldCoilRim(const NeuronClient::ModelTable& _table, float _stationMeters, int _level,
                                                                std::optional<std::array<float, 2>> _dockBand, float _nearMeters,
                                                                float _side);

/// Where a Shield was struck, in the world, and how long ago.
struct ShieldStrike
{
  std::array<float, 3> at = {};
  double seconds = 0.0;
};

/// The scene's glow, for a Shield of _level round a station _stationMeters tall whose keel's foot is at the origin, seen
/// from _eye, its plasma drifted _driftSeconds and, if it was, struck. A strike older than SHIELD_STRIKE_SECONDS is
/// sent as none.
void SetShieldGlow(NeuronClient::MeshScene& _scene, const ShieldShape& _shape, const std::array<double, 3>& _eye, float _stationMeters,
                   int _level, double _driftSeconds, const std::optional<ShieldStrike>& _strike) noexcept;

} // namespace GameApp
