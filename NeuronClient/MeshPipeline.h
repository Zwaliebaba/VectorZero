#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <wrl/client.h>

#include "DrawList.h"
#include "ModelTable.h"
#include "SwapChain.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronClient
{

class GraphicsDevice;

/// The lit pipeline for triangles (ADR-072): the baked table's vertices and indices, uploaded once, drawn part by part
/// with a depth buffer of its own, under one directional light, a fill and the parts' lamps. It is made only when
/// something will draw solids; a renderer without it draws exactly as before.
///
/// A part of the glow material (C-21) is drawn by a second pipeline after the solids: as light added, tested against
/// the solids' depth and writing none, from both sides, so it is never a solid surface (Shader/MeshGlowPS.hlsl).
///
/// A pass draws over what the frame already holds and leaves no depth behind it. With multisampling it draws into a
/// target of four samples a pixel and lays the mean over the frame (Shader/MeshResolvePS.hlsl), so that only the
/// solids pay for the samples.
///
/// The GPU's time for a frame's first pass is measured with timestamps of its own and read back when the same frame
/// in flight comes round again, as the swap chain reads the frame's.
class MeshPipeline
{
public:
  static constexpr std::uint32_t SAMPLE_COUNT = 4;
  static constexpr DXGI_FORMAT DEPTH_FORMAT = DXGI_FORMAT_D32_FLOAT;

  MeshPipeline() noexcept = default;
  ~MeshPipeline() noexcept = default;

  MeshPipeline(const MeshPipeline&) = delete;
  MeshPipeline& operator=(const MeshPipeline&) = delete;
  MeshPipeline(MeshPipeline&&) = delete;
  MeshPipeline& operator=(MeshPipeline&&) = delete;

  /// Makes the pipeline for _table, which LoadGltfFolder accepted (GltfModel.h). With _multisample it draws at four samples a
  /// pixel, where the device can; where it cannot, it draws at one and Multisampled says so.
  [[nodiscard]] bool Create(GraphicsDevice& _device, const ModelTable& _table, bool _multisample);

  [[nodiscard]] bool Ready() const noexcept
  {
    return m_pipeline != nullptr;
  }
  [[nodiscard]] bool Multisampled() const noexcept
  {
    return m_multisample;
  }

  /// Once a frame, before any pass of it: reads back the timestamps this frame in flight wrote the last time round.
  /// The swap chain has by then waited for the GPU to finish that frame.
  void BeginFrame(std::uint32_t _frameIndex) noexcept;

  /// Draws _instances into the open frame, seen and lit by the scene at _sceneConstants, a MeshScene in upload
  /// memory. It leaves the command list on its own root signature, pipeline, topology and descriptor heap, and on the
  /// frame's render target with no depth: whoever draws next sets what it needs again.
  void Record(const FrameTarget& _frame, D3D12_GPU_VIRTUAL_ADDRESS _sceneConstants, std::span<const MeshInstance> _instances) noexcept;

  /// The GPU's time for the first mesh pass of the most recent frame whose timestamps have been read back, in
  /// milliseconds: the pass alone, with its resolve.
  [[nodiscard]] std::optional<double> LastGpuMilliseconds() const noexcept
  {
    return m_lastGpuMilliseconds;
  }

private:
  [[nodiscard]] bool CreateRootSignature() noexcept;
  [[nodiscard]] bool CreatePipelines() noexcept;
  [[nodiscard]] bool CreateGeometry(const ModelTable& _table) noexcept;
  [[nodiscard]] bool CreateHeaps() noexcept;
  void CreateTimestamps(GraphicsDevice& _device) noexcept;
  /// The depth target, and with multisampling the colour target, at the frame's size.
  [[nodiscard]] bool EnsureTargets(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;
  void UploadGeometry(ID3D12GraphicsCommandList* _commandList) noexcept;

  ID3D12Device* m_device = nullptr;
  bool m_multisample = false;
  Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipeline;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_glowPipeline; // the glow's, after the solids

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

  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_depthHeap;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_colorTargetHeap; // only with multisampling
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_colorHeap;       // only with multisampling: what the resolve reads
  Microsoft::WRL::ComPtr<ID3D12Resource> m_depth;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_color; // only with multisampling
  D3D12_RESOURCE_STATES m_colorState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
  std::uint32_t m_widthPixels = 0;
  std::uint32_t m_heightPixels = 0;

  Microsoft::WRL::ComPtr<ID3D12QueryHeap> m_timestampHeap;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_timestampReadback;
  std::uint64_t m_timestampFrequency = 0;
  std::array<bool, SwapChain::FRAME_COUNT> m_timestampsWritten = {};
  bool m_timedThisFrame = false;
  std::optional<double> m_lastGpuMilliseconds;
};

} // namespace NeuronClient
