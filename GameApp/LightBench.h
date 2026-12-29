#pragma once

#include "BaseStation.h"
#include "DrawList.h"
#include "MeshLights.h"
#include "ModelTable.h"
#include "Ui.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

// The measure of the lamps' lights (ADR-078, D319), for the owner's devices: the full station at its highest levels with
// every lamp lit and the Dock full, in a fixed camera pose, drawn frame after frame while the GPU's times for the shadow
// maps and the lit pass, the frame's time and the shadow maps' memory are taken, and then with every map made again, as a
// change of station makes them. It is started from the developer page or by --measure-lights, and writes what it found
// as JSON into the run folder. This half has no Windows in it: Client.cpp feeds it the renderer's readings.
//
// The measure of the parts' textures (ADR-079, D320) is the same measure of parts that each carry three images, read from
// a folder that Tools/StationModels/MakeTextureMeasure.py writes, never GameData; started by --measure-textures <folder>.
// It adds the textures' GPU memory, the time to read the folder, the mipmaps' time and the copy to the GPU.

/// The frames the measure takes: to settle, then measured at rest, and then the changes of station, each watched long
/// enough for its timestamps to come back.
inline constexpr std::size_t LIGHT_BENCH_SETTLE_FRAMES = 30;
inline constexpr std::size_t LIGHT_BENCH_FRAMES = 600;
inline constexpr std::size_t LIGHT_BENCH_CHANGES = 10;
inline constexpr std::size_t LIGHT_BENCH_CHANGE_FRAMES = 8;
/// Then a drag (D321): the station turned a little each frame, as a finger turns it, so that the star's map is made again
/// every frame; its first frames are not taken, while the timestamps of the frames before it come back.
inline constexpr std::size_t LIGHT_BENCH_DRAG_FRAMES = 120;
inline constexpr std::size_t LIGHT_BENCH_DRAG_LAG_FRAMES = 3;
inline constexpr double LIGHT_BENCH_DRAG_RADIANS_PER_FRAME = 0.01;

/// The ships of a full Dock: one at each of the five arms' berths and Command's two (PlaceShips), every hull there is.
inline constexpr std::array<CommonLogic::ShipKind, 7> LIGHT_BENCH_SHIPS = {
  CommonLogic::ShipKind::Settler, CommonLogic::ShipKind::Trader, CommonLogic::ShipKind::Freighter, CommonLogic::ShipKind::Guard,
  CommonLogic::ShipKind::Survey,  CommonLogic::ShipKind::Survey, CommonLogic::ShipKind::Guard};

/// What the renderer read for the frame before: its wall time since the frame before it, and the rest as the renderer
/// gives them (Renderer.h).
struct LightBenchReading
{
  double wallMilliseconds = 0.0;
  std::optional<double> gpuMilliseconds;
  std::optional<double> shadowMilliseconds;
  std::optional<double> litMilliseconds;
  std::size_t lights = 0;
  std::size_t shadowViewsMade = 0;
  std::size_t shadowFaults = 0;
  std::uint32_t shadowSlices = 0;
  std::uint64_t shadowBytes = 0;
  // The parts' textures (MeshPipeline.h): how many, their GPU memory, the CPU's time to make their mipmaps, and the GPU's
  // to copy them with the vertices at the first pass.
  std::size_t textures = 0;
  std::uint64_t textureBytes = 0;
  double texturePrepareMilliseconds = 0.0;
  std::optional<double> uploadMilliseconds;
  // The star's map (D321): its GPU time on the frame, its view's texels and depth, and its memory, which shadowBytes holds too.
  std::optional<double> starMilliseconds;
  std::array<float, 2> starTexelMeters = {};
  float starDepthMeters = 0.0f;
  std::uint64_t starShadowBytes = 0;
};

/// The textured parts the measure of textures draws: the folder they were read from, its images, and the CPU's time to read
/// it, every PNG decoded and every tangent made.
struct LightBenchTextures
{
  std::string folder;
  std::size_t images = 0;
  double readMilliseconds = 0.0;
};

/// What the device is, for the record.
struct LightBenchDevice
{
  std::string adapter;
  std::uint32_t widthPixels = 0;
  std::uint32_t heightPixels = 0;
  bool multisampled = false;
  bool depthFirst = false; // the look the measure ran under, which a developer's switches change (ADR-072)
  bool litRooms = false;
  bool wear = false;
  std::uint32_t lightsPerPart = 0; // the most lamps that lit one part (ADR-078)
};

/// What a frame of the measure asks of the client.
struct LightBenchStep
{
  bool invalidateShadows = false; // make every shadow map again on this frame: a change of station
  bool finished = false;          // the measure is over; Json holds what it found
};

/// The middle and the 95th percentile of _samples, by the nearest rank; nothing for none.
struct LightBenchSpread
{
  double median = 0.0;
  double percentile95 = 0.0;
  std::size_t count = 0;
};
[[nodiscard]] std::optional<LightBenchSpread> SpreadOf(std::vector<double> _samples);

/// The full station the measure draws, in the station's own space: its parts at their highest levels, the Shield at its
/// highest, every lamp lit, the Dock full of LIGHT_BENCH_SHIPS and the seat's ship at the lock.
[[nodiscard]] std::vector<NeuronClient::MeshInstance> LightBenchInstances(const NeuronClient::ModelTable& _table);

/// The measure, frame by frame.
class LightBench
{
public:
  /// The measure of _table's lights, or with _textures the measure of its textures.
  explicit LightBench(const NeuronClient::ModelTable& _table, std::optional<LightBenchTextures> _textures = std::nullopt);

  [[nodiscard]] bool MeasuresTextures() const noexcept
  {
    return m_textures.has_value();
  }

  /// The next frame of the measure, given what the renderer read for the frame before: what the frame needs.
  [[nodiscard]] LightBenchStep Advance(const LightBenchReading& _last);

  /// Draws the measure's frame into _ui over _area: the station in its fixed pose, and how far the measure has come.
  void Draw(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area) const;

  /// The station's lights, as drawn.
  [[nodiscard]] const StationLights& Lights() const noexcept
  {
    return m_lit;
  }
  [[nodiscard]] const std::vector<NeuronClient::MeshInstance>& Instances() const noexcept
  {
    return m_instances;
  }

  /// The station's turn on the frame being drawn: none, but during the drag.
  [[nodiscard]] NeuronClient::MeshTransform Frame() const noexcept;

  /// What the measure found, as JSON; empty until it is over.
  [[nodiscard]] std::string Json(const LightBenchDevice& _device) const;

  [[nodiscard]] bool Finished() const noexcept
  {
    return m_frame >= TotalFrames();
  }

  /// The frames the whole measure takes.
  [[nodiscard]] static constexpr std::size_t TotalFrames() noexcept
  {
    return DragStart() + LIGHT_BENCH_DRAG_FRAMES;
  }
  /// The first frame of the drag.
  [[nodiscard]] static constexpr std::size_t DragStart() noexcept
  {
    return LIGHT_BENCH_SETTLE_FRAMES + LIGHT_BENCH_FRAMES + LIGHT_BENCH_CHANGES * LIGHT_BENCH_CHANGE_FRAMES;
  }

private:
  void Take(const LightBenchReading& _last);

  const NeuronClient::ModelTable* m_table = nullptr;
  std::optional<LightBenchTextures> m_textures;
  std::vector<NeuronClient::MeshInstance> m_instances;
  StationLights m_lit;
  std::size_t m_frame = 0;
  // At rest.
  std::vector<double> m_wall;
  std::vector<double> m_gpu;
  std::vector<double> m_shadow;
  std::vector<double> m_litPass;
  double m_firstMake = 0.0;
  // The changes of station: each one's shadow maps' time, the longest its frames read, and the views it made.
  std::vector<double> m_changes;
  std::size_t m_changeViews = 0;
  // The star's map: its time at rest, and on each frame of the drag with the frame's GPU time and its lit pass's.
  std::vector<double> m_starAtRest;
  std::vector<double> m_dragStar;
  std::vector<double> m_dragGpu;
  std::vector<double> m_dragLit;
  LightBenchReading m_latest;
};

} // namespace GameApp
