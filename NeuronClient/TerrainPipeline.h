#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <wrl/client.h>

#include "SwapChain.h"
#include "TerrainView.h"
#include "UploadRing.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronClient
{

class GraphicsDevice;

/// The ground of a small body seen on a slant (ADR-102). Its picture is drawn once, by Shader/TerrainBakePS.hlsl: first a
/// map of heights, then the light and the distance of the ground at every pixel of the area. It is drawn again only when the
/// camera, the seed, the sites or the area's size change; a move of the area on the screen draws nothing again. In every
/// frame Shader/TerrainPS.hlsl lays that picture down with the marks on it, which may change as they like.
///
/// Its textures are made at the first terrain drawn, and the picture's again when the area's size changes.
class TerrainPipeline
{
public:
  static constexpr std::uint32_t MAP_SIDE_TEXELS = 2048;

  TerrainPipeline() noexcept = default;
  ~TerrainPipeline() noexcept = default;

  TerrainPipeline(const TerrainPipeline&) = delete;
  TerrainPipeline& operator=(const TerrainPipeline&) = delete;
  TerrainPipeline(TerrainPipeline&&) = delete;
  TerrainPipeline& operator=(TerrainPipeline&&) = delete;

  [[nodiscard]] bool Create(GraphicsDevice& _device) noexcept;

  /// The upload memory a terrain of _siteCount sites and _markCount marks takes, which the frame must ask for.
  [[nodiscard]] static std::uint64_t ReserveBytes(std::size_t _siteCount, std::size_t _markCount) noexcept;

  /// Once a frame, before any terrain of it: reads back the timestamps this frame in flight wrote the last time round.
  void BeginFrame(std::uint32_t _frameIndex) noexcept;

  /// Draws a terrain into the open frame: _view's ground, level at _sites, with _marks laid on it, their rims
  /// _rimPixels to either side. It leaves the command list on states of its own, the frame's render target aside: whoever
  /// draws next sets what it needs again.
  void Record(const FrameTarget& _frame, const TerrainView& _view, const TerrainArea& _area, std::span<const std::array<float, 2>> _sites,
              std::span<const TerrainMark> _marks, float _rimPixels, UploadRing& _ring);

  /// The GPU's time for the first terrain of the most recent frame read back, in milliseconds; nothing where that frame drew
  /// none. A frame that drew the picture has the picture's time in the second value, and its own in the first.
  [[nodiscard]] std::optional<double> LastGpuMilliseconds() const noexcept
  {
    return m_lastGpuMilliseconds;
  }
  [[nodiscard]] std::optional<double> LastPictureGpuMilliseconds() const noexcept
  {
    return m_lastPictureGpuMilliseconds;
  }
  /// The GPU memory its textures take, in bytes, and how many times the picture has been drawn.
  [[nodiscard]] std::uint64_t TextureBytes() const noexcept
  {
    return m_heightsBytes + m_pictureBytes;
  }
  [[nodiscard]] std::uint32_t PicturesDrawn() const noexcept
  {
    return m_picturesDrawn;
  }

private:
  [[nodiscard]] bool CreateRootSignature() noexcept;
  [[nodiscard]] bool CreatePipelines() noexcept;
  [[nodiscard]] bool CreateHeaps() noexcept;
  void CreateTimestamps() noexcept;
  /// The map and the picture, the picture at the area's size.
  [[nodiscard]] bool EnsureTextures(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;
  void Timestamp(ID3D12GraphicsCommandList* _commandList, std::uint32_t _query) noexcept;

  GraphicsDevice* m_graphics = nullptr;
  ID3D12Device* m_device = nullptr;
  Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_heightsPipeline;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_picturePipeline;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_groundPipeline;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_shaderHeap; // two tables of the map and the picture: with no textures, and with them
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_targetHeap; // the map's, and the picture's
  Microsoft::WRL::ComPtr<ID3D12Resource> m_heights;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_picture;
  std::uint64_t m_heightsBytes = 0;
  std::uint64_t m_pictureBytes = 0;
  std::uint32_t m_widthPixels = 0;
  std::uint32_t m_heightPixels = 0;

  // What the picture was drawn from, while it holds one.
  std::optional<TerrainView> m_drawnView;
  std::vector<std::array<float, 2>> m_drawnSites;
  std::uint32_t m_picturesDrawn = 0;

  Microsoft::WRL::ComPtr<ID3D12QueryHeap> m_timestampHeap;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_timestampReadback;
  std::uint64_t m_timestampFrequency = 0;
  std::array<bool, SwapChain::FRAME_COUNT> m_timestampsWritten = {};
  std::array<bool, SwapChain::FRAME_COUNT> m_pictureTimed = {}; // that frame drew the picture
  std::optional<double> m_lastGpuMilliseconds;
  std::optional<double> m_lastPictureGpuMilliseconds;
};

} // namespace NeuronClient
