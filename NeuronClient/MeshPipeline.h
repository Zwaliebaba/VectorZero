#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <wrl/client.h>

#include "DrawList.h"
#include "MeshLights.h"
#include "MeshStarShadow.h"
#include "ModelTable.h"
#include "SwapChain.h"
#include "TextureMips.h"
#include "UploadRing.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronClient
{

class GraphicsDevice;

/// The lit pipeline for triangles (ADR-072): the baked table's vertices and indices, uploaded once, drawn part by part
/// with a depth buffer of its own, under one directional light, a fill, the parts' lamps and the lamps' lights. It is made
/// only when something will draw solids; a renderer without it draws exactly as before.
///
/// The lamps' lights (ADR-078) each have a shadow map: six faces for a point light, one for a spot, slices of one array of
/// 16-bit depth that grows as the lights need it. A map is made only when what it holds changes, by its key
/// (MeshShadowCache): a change of the station or of a lamp, never a move of the camera, and every frame for a light that
/// moves. A light whose map has no room is not drawn and is counted as a fault.
///
/// The star casts shadows too (D321): one orthographic map of 2,048 x 2,048 texels of 16-bit depth from the star over the
/// station and the ships at it, in the station's own space, made when the star's direction in that space changes, a drag
/// that turns the station, or when what it falls on does, a change of layout or a ship that moves (MeshStarShadowKey). Every
/// solid casts into it, a lamp's faces among them; the glow does not. The lit pass multiplies the star's light by it, with
/// a penumbra as wide as the star's disc makes it and never narrower than the lamps' 3 x 3 filter (MeshStarVisibility).
///
/// A part of the glow material (C-21) is drawn by a second pipeline after the solids: as light added, tested against
/// the solids' depth and writing none, from both sides, so it is never a solid surface (Shader/MeshGlowPS.hlsl).
///
/// A pass draws over what the frame already holds and leaves no depth behind it. With multisampling it draws into a
/// target of four samples a pixel and lays the mean over the frame (Shader/MeshResolvePS.hlsl), so that only the
/// solids pay for the samples.
///
/// The GPU's time for a frame's first pass is measured with timestamps of its own, its lamps' shadow maps, the star's and its lit pass apart,
/// and read back when the same frame in flight comes round again, as the swap chain reads the frame's.
///
/// A part's images (ADR-079) are made into textures once, with their mipmaps, at Create, and copied to the GPU with the
/// vertices at the first pass. Each part has a table of eighteen views, base colour, emission and normal map for each of
/// its six materials; a part with no image has the neutral ones, white, black and flat, and its look says no material
/// takes them, so that it draws exactly as it did before images. The samplers are static, one for each pair of wraps,
/// and the look says which each image is read through: ten a pixel stage with the shadows', within tier 1's sixteen.
/// What Create cost on the CPU, for the startup timeline (ADR-081): the root signatures and pipeline states; the textures'
/// mipmaps; the geometry and the textures made in GPU memory with the upload memory they are copied from, filled; and the
/// heaps, the star's map and the timestamps.
struct MeshCreateCost
{
  double pipelineMilliseconds = 0.0;
  double mipMilliseconds = 0.0;
  double uploadMilliseconds = 0.0;
  double otherMilliseconds = 0.0;
};

class MeshPipeline
{
public:
  static constexpr std::uint32_t SAMPLE_COUNT = 4;
  static constexpr DXGI_FORMAT DEPTH_FORMAT = DXGI_FORMAT_D32_FLOAT;
  static constexpr DXGI_FORMAT SHADOW_FORMAT = DXGI_FORMAT_D16_UNORM;

  MeshPipeline() noexcept = default;
  ~MeshPipeline() noexcept = default;

  MeshPipeline(const MeshPipeline&) = delete;
  MeshPipeline& operator=(const MeshPipeline&) = delete;
  MeshPipeline(MeshPipeline&&) = delete;
  MeshPipeline& operator=(MeshPipeline&&) = delete;

  /// Makes the pipeline for _table, which LoadGltfFolder accepted (GltfModel.h). With _multisample it draws at four samples a
  /// pixel, where the device can; where it cannot, it draws at one and Multisampled says so. With _mips, the textures take
  /// the chains made there (MakeTableMips), and make only those it lacks.
  [[nodiscard]] bool Create(GraphicsDevice& _device, const ModelTable& _table, bool _multisample, const TableMips* _mips = nullptr);

  [[nodiscard]] bool Ready() const noexcept
  {
    return m_pipeline != nullptr;
  }
  [[nodiscard]] bool Multisampled() const noexcept
  {
    return m_multisample;
  }
  /// Whether the solids' depth is drawn before they are lit, so that a pixel is lit once, by its nearest surface, and
  /// not once for every surface drawn before a nearer one (ADR-072). Asked before Create, which makes the two pipelines
  /// it takes; off until it is asked for.
  void SetDepthFirst(bool _depthFirst) noexcept
  {
    m_depthFirst = _depthFirst;
  }
  /// Lights each part by no more than its _most strongest lamps, for the measure of what the rest cost (ADR-078).
  void SetLightsPerPart(std::uint32_t _most) noexcept
  {
    m_lightsPerPart = _most;
  }
  [[nodiscard]] std::uint32_t LightsPerPart() const noexcept
  {
    return m_lightsPerPart;
  }
  [[nodiscard]] bool DepthFirst() const noexcept
  {
    return m_depthPipeline != nullptr;
  }

  /// The upload memory a pass of _lightCount lights and _lightIndexCount light indices takes, which the frame must ask for.
  [[nodiscard]] static std::uint64_t ReserveBytes(std::size_t _lightCount, std::size_t _lightIndexCount) noexcept;

  /// Once a frame, before any pass of it: reads back the timestamps this frame in flight wrote the last time round.
  /// The swap chain has by then waited for the GPU to finish that frame.
  void BeginFrame(std::uint32_t _frameIndex) noexcept;

  /// Draws _instances into the open frame, seen and lit by the scene at _sceneConstants, a MeshScene in upload memory, and
  /// by _lights, each instance by the run of _lightIndices it names. It makes the shadow maps the lights need first, and
  /// takes the lights, their indices and their views from _ring. The instances and lights are in the station's own space,
  /// which _stationFrame puts in the world; the maps are made and kept in that space (ADR-078). It leaves the command list on its own root signature,
  /// pipeline, topology, descriptor heap and a viewport of the frame, and on the frame's render target with no depth:
  /// whoever draws next sets what it needs again.
  /// _starToward is the scene's, in the world, from which the star's map is made in the station's space.
  void Record(const FrameTarget& _frame, D3D12_GPU_VIRTUAL_ADDRESS _sceneConstants, const std::array<float, 4>& _starToward,
              std::span<const MeshInstance> _instances, std::span<const MeshLight> _lights, std::span<const std::uint32_t> _lightIndices,
              const MeshTransform& _stationFrame, UploadRing& _ring);

  /// Every shadow map is made again at the next pass, as a change of station would: the measure of that cost (ADR-078).
  void InvalidateShadows() noexcept
  {
    m_shadowCache.Invalidate();
  }
  /// The star's map is made again at the next pass (D321).
  void InvalidateStarShadow() noexcept
  {
    m_starKey.reset();
  }

  /// The GPU's time for the first mesh pass of the most recent frame whose timestamps have been read back, in
  /// milliseconds: the pass alone, its shadow maps, its resolve and all.
  [[nodiscard]] std::optional<double> LastGpuMilliseconds() const noexcept
  {
    return m_lastGpuMilliseconds;
  }
  /// Of the same, the shadow maps it made alone, and its lit pass with the resolve alone.
  [[nodiscard]] std::optional<double> LastShadowGpuMilliseconds() const noexcept
  {
    return m_lastShadowGpuMilliseconds;
  }
  [[nodiscard]] std::optional<double> LastLitGpuMilliseconds() const noexcept
  {
    return m_lastLitGpuMilliseconds;
  }
  /// Of the same, the star's map alone, which is nothing on a frame that did not make it; and whether it made it.
  [[nodiscard]] std::optional<double> LastStarShadowGpuMilliseconds() const noexcept
  {
    return m_lastStarShadowGpuMilliseconds;
  }
  [[nodiscard]] bool LastStarShadowMade() const noexcept
  {
    return m_lastStarShadowMade;
  }
  /// The star's map's view, as last made: its texels' size and its depth's range.
  [[nodiscard]] const MeshStarView& StarView() const noexcept
  {
    return m_starView;
  }

  /// The last pass's lights, the shadow views it made, and its lights that had no map and were not drawn.
  [[nodiscard]] std::size_t LastLightCount() const noexcept
  {
    return m_lastLightCount;
  }
  [[nodiscard]] std::size_t LastShadowViewsMade() const noexcept
  {
    return m_lastShadowViewsMade;
  }
  [[nodiscard]] std::size_t LastShadowFaults() const noexcept
  {
    return m_lastShadowFaults;
  }
  /// The slices the shadow array holds, and the GPU memory the shadows take, the array's and the star's map's, in bytes.
  [[nodiscard]] std::uint32_t ShadowSlices() const noexcept
  {
    return m_shadowCache.Slices();
  }
  [[nodiscard]] std::uint64_t ShadowBytes() const noexcept
  {
    return m_shadowBytes + m_starShadowBytes;
  }
  [[nodiscard]] std::uint64_t StarShadowBytes() const noexcept
  {
    return m_starShadowBytes;
  }

  /// The parts' textures (ADR-079): how many, the GPU memory they take with their mipmaps, in bytes, the neutral ones among
  /// them; the CPU's time at Create to make their mipmaps and lay them in upload memory; and the GPU's time to copy them and
  /// the vertices, once read back from the first pass.
  [[nodiscard]] std::size_t TextureCount() const noexcept
  {
    return m_textures.size();
  }
  [[nodiscard]] std::uint64_t TextureBytes() const noexcept
  {
    return m_textureBytes;
  }
  [[nodiscard]] double TexturePrepareMilliseconds() const noexcept
  {
    return m_texturePrepareMilliseconds;
  }
  [[nodiscard]] std::optional<double> UploadGpuMilliseconds() const noexcept
  {
    return m_uploadGpuMilliseconds;
  }
  /// What the last Create cost on the CPU.
  [[nodiscard]] const MeshCreateCost& CreateCost() const noexcept
  {
    return m_createCost;
  }

private:
  [[nodiscard]] bool CreateRootSignatures() noexcept;
  [[nodiscard]] bool CreatePipelines() noexcept;
  [[nodiscard]] bool CreateGeometry(const ModelTable& _table) noexcept;
  [[nodiscard]] bool CreateHeaps() noexcept;
  /// The textures of _table's images with their mipmaps, the neutral three, every part's views and looks.
  [[nodiscard]] bool CreateTextures(const ModelTable& _table, const TableMips* _mips);
  void CreateTimestamps(GraphicsDevice& _device) noexcept;
  /// The depth target, and with multisampling the colour target, at the frame's size.
  [[nodiscard]] bool EnsureTargets(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;
  /// The shadow array, with _slices slices: made again, empty, when it has another number. Waits for the GPU first.
  [[nodiscard]] bool EnsureShadowArray(std::uint32_t _slices);
  /// Copies the vertices, the indices and the textures to the GPU's own memory, once. True when it did, this frame.
  bool UploadGeometry(ID3D12GraphicsCommandList* _commandList) noexcept;
  /// Places every light's map, making those whose key is new, and fills m_lights' slices and m_views.
  void RecordShadows(ID3D12GraphicsCommandList* _commandList, std::span<const MeshInstance> _instances);
  void TransitionShadows(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _state) noexcept;
  /// The star's map and its views; made at Create, once.
  [[nodiscard]] bool CreateStarShadow() noexcept;
  /// Makes the star's map from _towardStar, in the station's space, where its key is new.
  void RecordStarShadow(ID3D12GraphicsCommandList* _commandList, std::span<const MeshInstance> _instances,
                        const std::array<float, 3>& _towardStar);

  GraphicsDevice* m_graphics = nullptr;
  ID3D12Device* m_device = nullptr;
  bool m_multisample = false;
  bool m_depthFirst = false;
  std::uint32_t m_lightsPerPart = MESH_LIGHTS_PER_PART;
  Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
  Microsoft::WRL::ComPtr<ID3D12RootSignature> m_shadowRootSignature;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipeline;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_depthPipeline;      // with depth first: the solids' depth, no pixel shader
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_shadedOncePipeline; // with depth first: m_pipeline where the depth is equal
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_glowPipeline;       // the glow's, after the solids
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_shadowPipeline;     // the lamps' lights' maps

  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_resolvePipeline; // only with multisampling

  // The table's vertices and indices: in one upload buffer until the first pass has copied them to the GPU's own.
  std::vector<ModelPart> m_parts;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_staging;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_vertices;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_indices;
  D3D12_VERTEX_BUFFER_VIEW m_vertexView = {};
  D3D12_INDEX_BUFFER_VIEW m_indexView = {};
  bool m_geometryUploaded = false;
  std::uint32_t m_framesSinceUpload = 0;

  /// Where a part's eighteen views start in the heap, three a material, and for each which of m_textures it names: the
  /// neutral white, black and flat until a material's slot has an image.
  struct PartTextures
  {
    UINT views = 0;
    std::array<UINT, MODEL_SURFACE_COUNT * MODEL_SLOT_COUNT> texture = {0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2};
  };
  /// One copy of a texture's mipmap from upload memory.
  struct TextureCopy
  {
    ID3D12Resource* texture = nullptr;
    UINT subresource = 0;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
  };
  std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> m_textures; // the neutral three first
  std::vector<PartTextures> m_partTextures;                       // by part
  std::array<UINT, 2> m_platingTextures = {0, 2};                 // the plating's colour and normals, or the neutral ones
  std::vector<TextureCopy> m_textureCopies;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_textureStaging;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_looks; // every part's materials' looks (PartLook), for the pixel shader
  UINT m_shaderHeapSize = 0;
  std::uint64_t m_textureBytes = 0;
  double m_texturePrepareMilliseconds = 0.0;
  std::optional<double> m_uploadGpuMilliseconds;
  MeshCreateCost m_createCost;

  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_depthHeap;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_colorTargetHeap; // only with multisampling
  // What the shaders read: the multisampled colour target, for the resolve, and the shadow array.
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_shaderHeap;
  UINT m_shaderDescriptorBytes = 0;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_depth;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_color; // only with multisampling
  D3D12_RESOURCE_STATES m_colorState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
  std::uint32_t m_widthPixels = 0;
  std::uint32_t m_heightPixels = 0;

  // The lamps' lights' shadow maps (ADR-078).
  MeshShadowCache m_shadowCache;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_shadows;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_shadowTargetHeap; // a depth view a slice, MESH_SHADOW_SLICE_LIMIT of them
  UINT m_shadowTargetBytes = 0;
  D3D12_RESOURCE_STATES m_shadowState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
  std::uint64_t m_shadowBytes = 0;
  std::vector<MeshLight> m_lights;         // this pass's, with their maps' slices and views
  std::vector<ClipTransform> m_views;      // this pass's lights' views, in the order of m_lights, in the station's space
  std::vector<MeshLight> m_worldLights;    // the same lights in the world, as the lit pass reads them
  std::vector<ClipTransform> m_worldViews; // the same views, from the world
  std::vector<std::uint64_t> m_keys;
  std::size_t m_lastLightCount = 0;
  std::size_t m_lastShadowViewsMade = 0;
  std::size_t m_lastShadowFaults = 0;

  // The star's map (D321).
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_starShadowPipeline;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_starShadow;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_starTargetHeap;
  D3D12_RESOURCE_STATES m_starState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
  std::uint64_t m_starShadowBytes = 0;
  std::optional<std::uint64_t> m_starKey;
  MeshStarView m_starView;
  bool m_lastStarShadowMade = false;

  Microsoft::WRL::ComPtr<ID3D12QueryHeap> m_timestampHeap;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_timestampReadback;
  std::uint64_t m_timestampFrequency = 0;
  std::array<bool, SwapChain::FRAME_COUNT> m_timestampsWritten = {};
  std::array<bool, SwapChain::FRAME_COUNT> m_uploadTimed = {}; // that frame's pass copied the geometry and textures
  bool m_timedThisFrame = false;
  std::optional<double> m_lastGpuMilliseconds;
  std::optional<double> m_lastShadowGpuMilliseconds;
  std::optional<double> m_lastLitGpuMilliseconds;
  std::optional<double> m_lastStarShadowGpuMilliseconds;
};

} // namespace NeuronClient
