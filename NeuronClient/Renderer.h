#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <wrl/client.h>

#include "DrawList.h"
#include "MeshPipeline.h"
#include "ModelTable.h"
#include "SwapChain.h"
#include "TerrainPipeline.h"
#include "UploadRing.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronClient
{

class GraphicsDevice;
class TextSystem;

/// Draws a DrawList into a frame with the two pipelines of MvpPlan 3.9: instanced quads for shapes,
/// smoothed by signed distances, and glyph quads from an R8 atlas. Both share one root signature —
/// four root constants (the viewport), a root shader-resource view for the instances, and a table
/// with the atlas and the sky's clouds — and premultiplied-alpha blending. Batches are drawn in the order of the list.
class Renderer
{
public:
  Renderer() noexcept = default;
  ~Renderer() noexcept = default;

  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;
  Renderer(Renderer&&) = delete;
  Renderer& operator=(Renderer&&) = delete;

  [[nodiscard]] bool Create(GraphicsDevice& _device) noexcept;

  /// Makes the pipeline that draws solids from _table (ADR-072), with four samples a pixel when _multisample and the
  /// device can. Until it is called the renderer has no depth buffer and draws a list's mesh passes as nothing.
  [[nodiscard]] bool CreateMeshes(GraphicsDevice& _device, const ModelTable& _table, bool _multisample, const TableMips* _mips = nullptr);

  /// Whether every mesh pass is drawn with its lit rooms (MeshScene, Shader/MeshPS.hlsl): off until it is asked for.
  void SetLitRooms(bool _lit) noexcept
  {
    m_litRooms = _lit;
  }
  [[nodiscard]] bool LitRooms() const noexcept
  {
    return m_litRooms;
  }

  /// Whether the hulls of every mesh pass are drawn worn (MeshScene, Shader/MeshPS.hlsl, D458): off until it is asked for.
  void SetWear(bool _worn) noexcept
  {
    m_wear = _worn;
  }
  [[nodiscard]] bool Wear() const noexcept
  {
    return m_wear;
  }

  /// Whether ground seen from close has its ranges and craters where its view asks for them (NearBodyView::relief,
  /// Shader/PlanetPS.hlsl, D463): on until it is turned off.
  void SetRelief(bool _relief) noexcept
  {
    m_relief = _relief;
  }
  [[nodiscard]] bool Relief() const noexcept
  {
    return m_relief;
  }

  /// Whether the ground on a slant is drawn (DrawList::DrawTerrain, ADR-102): on until it is turned off, for the measure of
  /// its cost.
  void SetTerrain(bool _drawn) noexcept
  {
    m_drawsTerrain = _drawn;
  }
  [[nodiscard]] bool DrawsTerrain() const noexcept
  {
    return m_drawsTerrain;
  }
  /// The GPU's time for the terrain of the most recent frame read back, in milliseconds, and for the picture it is laid down
  /// from, on a frame that drew that; its textures' GPU memory, in bytes; and how many times its picture has been drawn.
  [[nodiscard]] std::optional<double> LastTerrainGpuMilliseconds() const noexcept
  {
    return m_terrain.LastGpuMilliseconds();
  }
  [[nodiscard]] std::optional<double> LastTerrainPictureGpuMilliseconds() const noexcept
  {
    return m_terrain.LastPictureGpuMilliseconds();
  }
  [[nodiscard]] std::uint64_t TerrainBytes() const noexcept
  {
    return m_terrain.TextureBytes();
  }
  [[nodiscard]] std::uint32_t TerrainPicturesDrawn() const noexcept
  {
    return m_terrain.PicturesDrawn();
  }

  /// Whether the solids' depth is drawn before they are lit (MeshPipeline::SetDepthFirst): asked before CreateMeshes,
  /// and off until it is asked for.
  void SetDepthFirst(bool _depthFirst) noexcept
  {
    m_meshes.SetDepthFirst(_depthFirst);
  }
  [[nodiscard]] bool MeshesDepthFirst() const noexcept
  {
    return m_meshes.DepthFirst();
  }

  /// The most lamps that light one part (MeshPipeline::SetLightsPerPart).
  void SetLightsPerPart(std::uint32_t _most) noexcept
  {
    m_meshes.SetLightsPerPart(_most);
  }
  [[nodiscard]] std::uint32_t LightsPerPart() const noexcept
  {
    return m_meshes.LightsPerPart();
  }

  /// Records _draw into the open frame. False when the frame's upload memory could not be had, in
  /// which case nothing was recorded.
  [[nodiscard]] bool Record(const FrameTarget& _frame, const DrawList& _draw, TextSystem& _text);

  /// How many glyph quads the last frame drew.
  [[nodiscard]] std::size_t LastGlyphCount() const noexcept
  {
    return m_glyphs.size();
  }

  /// Whether mesh passes are drawn at four samples a pixel.
  [[nodiscard]] bool MeshesMultisampled() const noexcept
  {
    return m_meshes.Multisampled();
  }

  /// The GPU's time for the first mesh pass of the most recent frame read back, in milliseconds; nothing until one was.
  [[nodiscard]] std::optional<double> LastMeshGpuMilliseconds() const noexcept
  {
    return m_meshes.LastGpuMilliseconds();
  }

  /// The GPU's time for the first sky of the most recent frame read back, in milliseconds (D446); nothing where that frame
  /// drew none. The drawing of its clouds, on the first frame with a sky, is not in it.
  [[nodiscard]] std::optional<double> LastSkyGpuMilliseconds() const noexcept
  {
    return m_lastSkyGpuMilliseconds;
  }

  /// Of the mesh pass, the lamps' lights' shadow maps it made alone, and its lit pass alone (ADR-078).
  [[nodiscard]] std::optional<double> LastShadowGpuMilliseconds() const noexcept
  {
    return m_meshes.LastShadowGpuMilliseconds();
  }
  [[nodiscard]] std::optional<double> LastLitGpuMilliseconds() const noexcept
  {
    return m_meshes.LastLitGpuMilliseconds();
  }

  /// The lamps' lights of the last mesh pass, the shadow views it made, and its lights with no map, which were not drawn.
  [[nodiscard]] std::size_t LastLightCount() const noexcept
  {
    return m_meshes.LastLightCount();
  }
  [[nodiscard]] std::size_t LastShadowViewsMade() const noexcept
  {
    return m_meshes.LastShadowViewsMade();
  }
  [[nodiscard]] std::size_t LastShadowFaults() const noexcept
  {
    return m_meshes.LastShadowFaults();
  }
  /// The slices of the shadow maps' array and the GPU memory it takes, in bytes.
  [[nodiscard]] std::uint32_t ShadowSlices() const noexcept
  {
    return m_meshes.ShadowSlices();
  }
  [[nodiscard]] std::uint64_t ShadowBytes() const noexcept
  {
    return m_meshes.ShadowBytes();
  }
  /// The parts' textures (ADR-079): their count, their GPU memory, the CPU's time to make them ready, and the GPU's to copy
  /// them at the first pass.
  [[nodiscard]] std::size_t TextureCount() const noexcept
  {
    return m_meshes.TextureCount();
  }
  [[nodiscard]] std::uint64_t TextureBytes() const noexcept
  {
    return m_meshes.TextureBytes();
  }
  [[nodiscard]] double TexturePrepareMilliseconds() const noexcept
  {
    return m_meshes.TexturePrepareMilliseconds();
  }
  /// What the last CreateMeshes cost on the CPU (ADR-081).
  [[nodiscard]] const MeshCreateCost& MeshCost() const noexcept
  {
    return m_meshes.CreateCost();
  }
  [[nodiscard]] std::optional<double> UploadGpuMilliseconds() const noexcept
  {
    return m_meshes.UploadGpuMilliseconds();
  }
  /// Every shadow map is made again at the next mesh pass, as a change of station would (ADR-078).
  void InvalidateShadows() noexcept
  {
    m_meshes.InvalidateShadows();
  }
  /// The star's shadow (D321): its map's GPU time on the last frame read back, whether the last pass made it, its view,
  /// and its memory; and a call to make it again at the next pass.
  [[nodiscard]] std::optional<double> LastStarShadowGpuMilliseconds() const noexcept
  {
    return m_meshes.LastStarShadowGpuMilliseconds();
  }
  [[nodiscard]] bool LastStarShadowMade() const noexcept
  {
    return m_meshes.LastStarShadowMade();
  }
  [[nodiscard]] const MeshStarView& StarView() const noexcept
  {
    return m_meshes.StarView();
  }
  [[nodiscard]] std::uint64_t StarShadowBytes() const noexcept
  {
    return m_meshes.StarShadowBytes();
  }
  void InvalidateStarShadow() noexcept
  {
    m_meshes.InvalidateStarShadow();
  }

  /// How many bytes of upload memory the last frame used.
  [[nodiscard]] std::uint64_t LastUploadBytes() const noexcept
  {
    return m_ring.UsedBytes();
  }

private:
  [[nodiscard]] bool CreateRootSignature() noexcept;
  /// What a pipeline draws into: the back buffer's own view, for the interface's display values; its sRGB view, for a 3D
  /// pass that gives light, which the view encodes and blends as light (C-25); or the sky's clouds or the
  /// ground's heights, written as they are with no blending (D446, D463).
  enum class PipelineTarget : std::uint8_t
  {
    Display,
    Linear,
    Clouds,
    Ground
  };
  /// Premultiplied-alpha blending, or with _additive the colour added to the target's and its alpha kept.
  [[nodiscard]] bool CreatePipeline(const void* _vertexShader, std::size_t _vertexBytes, const void* _pixelShader, std::size_t _pixelBytes,
                                    Microsoft::WRL::ComPtr<ID3D12PipelineState>& _outPipeline, bool _additive = false,
                                    PipelineTarget _target = PipelineTarget::Display) noexcept;
  [[nodiscard]] bool CreateAtlas() noexcept;
  void TransitionAtlas(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _state) noexcept;
  /// The cube texture the sky's clouds are kept in, and its views (D446).
  [[nodiscard]] bool CreateClouds() noexcept;
  /// Draws the clouds into it, once. It leaves the command list on states of its own, the frame's target among them.
  void DrawClouds(ID3D12GraphicsCommandList* _commandList, std::uint64_t _face) noexcept;
  /// The image the heights of a ground with relief are kept in, and its views (D463).
  [[nodiscard]] bool CreateGround() noexcept;
  /// Draws them into it from the shape instance at _whole, whose radius is the ground's packed palette and seed. It leaves the
  /// command list on states of its own, the frame's target among them.
  void DrawGround(ID3D12GraphicsCommandList* _commandList, std::uint64_t _whole) noexcept;
  /// The sky's GPU timestamps, as the mesh pipeline's: a queue that cannot time itself still draws.
  void CreateSkyTimestamps(GraphicsDevice& _device) noexcept;
  void ReadSkyTimestamps(std::uint32_t _frameIndex) noexcept;
  [[nodiscard]] bool UploadGlyphs(ID3D12GraphicsCommandList* _commandList, const TextSystem& _text) noexcept;

  ID3D12Device* m_device = nullptr;
  Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_shapePipeline;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_planetPipeline;   // the shapes' vertex shader with PlanetPS.hlsl
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_starPipeline;     // the shapes' vertex shader with StarPS.hlsl
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_coronaPipeline;   // the same, blending additively
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_backdropPipeline; // the shapes' vertex shader with BackdropPS.hlsl (ADR-045)
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_cloudsPipeline;   // the same with NebulaPS.hlsl, into the clouds' cube (D446)
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_groundPipeline;   // the planets' shaders, into the ground's heights (D463)
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_textPipeline;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_atlas;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_atlasHeap;
  D3D12_RESOURCE_STATES m_atlasState = D3D12_RESOURCE_STATE_COPY_DEST;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_clouds; // six faces, the sky's light and its dust's depth
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_cloudsTargetHeap;
  bool m_cloudsDrawn = false;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_ground; // the heights and the frost of one body's ground
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_groundTargetHeap;
  std::optional<float> m_groundDrawn; // the packed palette and seed of the ground it holds
  Microsoft::WRL::ComPtr<ID3D12QueryHeap> m_skyTimestampHeap;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_skyTimestampReadback;
  std::uint64_t m_timestampFrequency = 0;
  std::array<bool, SwapChain::FRAME_COUNT> m_skyTimestampsWritten = {};
  std::optional<double> m_lastSkyGpuMilliseconds;
  UploadRing m_ring;
  MeshPipeline m_meshes;     // made by CreateMeshes alone (ADR-072)
  TerrainPipeline m_terrain; // the ground on a slant (ADR-102)
  bool m_drawsTerrain = true;
  bool m_litRooms = false;
  bool m_wear = false;
  bool m_relief = true;
  std::vector<GlyphInstance> m_glyphs;
  std::vector<std::size_t> m_firstGlyph;
};

} // namespace NeuronClient
