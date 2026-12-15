#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include "Color.h"
#include "PixMarkers.h"

#include <array>
#include <cstdint>
#include <optional>

namespace NeuronClient
{

class GraphicsDevice;

/// The frame being recorded: what a renderer needs to draw into it.
struct FrameTarget
{
  ID3D12GraphicsCommandList* commandList = nullptr;
  D3D12_CPU_DESCRIPTOR_HANDLE renderTarget = {}; // the back buffer as it is: the interface writes display values to it
  D3D12_CPU_DESCRIPTOR_HANDLE linearTarget = {}; // the same buffer through an sRGB view: the 3D passes write light to it (C-25)
  std::uint32_t frameIndex = 0;                  // which of the frames in flight; its resources are free to reuse
  std::uint32_t widthPixels = 0;
  std::uint32_t heightPixels = 0;
};

/// What became of a frame.
enum class FrameResult : std::uint8_t
{
  Presented,
  Skipped,   // the frame could not be recorded; the device is still usable
  DeviceLost // the device was removed or reset; nothing made from it can be used again
};

/// A flip-model swap chain on one window, with two frames in flight and no multisampling
/// (MvpPlan 3.9; ADR-002). A frame is BeginFrame, which waits until the GPU is done with the frame
/// that last used the same resources, clears the back buffer and opens the command list, then
/// whatever the renderers record, then EndFrame, which presents. The time the GPU spent on each
/// frame is measured with timestamps and read back two frames later.
class SwapChain
{
public:
  static constexpr std::uint32_t FRAME_COUNT = 2;
  static constexpr DXGI_FORMAT BACK_BUFFER_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM;
  /// The view of the back buffer the 3D passes draw through (C-25, ADR-072): it encodes the light they give it to sRGB as
  /// it is written, and blends in light. A flip-model swap chain's own format may not be sRGB; a view of it may.
  static constexpr DXGI_FORMAT LINEAR_TARGET_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

  SwapChain() noexcept = default;
  ~SwapChain() noexcept;

  SwapChain(const SwapChain&) = delete;
  SwapChain& operator=(const SwapChain&) = delete;
  SwapChain(SwapChain&&) = delete;
  SwapChain& operator=(SwapChain&&) = delete;

  [[nodiscard]] bool Create(GraphicsDevice& _device, HWND _window, std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;

  /// Resizes the back buffers. Waits for the GPU to finish with them first.
  [[nodiscard]] bool Resize(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;

  /// Opens the next frame and clears it to _clearColor. On anything but Presented, nothing is open
  /// and EndFrame must not be called.
  [[nodiscard]] FrameResult BeginFrame(const Color& _clearColor, FrameTarget& _outTarget) noexcept;

  /// Closes the frame BeginFrame opened, submits it and presents it, synchronised to the display.
  [[nodiscard]] FrameResult EndFrame() noexcept;

  /// The GPU time of the most recent frame whose timestamps have been read back, in milliseconds.
  [[nodiscard]] std::optional<double> LastGpuMilliseconds() const noexcept
  {
    return m_lastGpuMilliseconds;
  }

  /// The time the last frame's CPU spent waiting, in milliseconds: for the GPU in BeginFrame and for the
  /// display in EndFrame's Present. A frame's CPU time is its wall time less this.
  [[nodiscard]] double LastWaitMilliseconds() const noexcept
  {
    return m_lastWaitMilliseconds;
  }

private:
  [[nodiscard]] bool CreateTargets() noexcept;
  [[nodiscard]] bool CreateTimestamps() noexcept;
  void ReadTimestamps(std::uint32_t _frameIndex) noexcept;
  void ReleaseTargets() noexcept;

  GraphicsDevice* m_device = nullptr;
  Microsoft::WRL::ComPtr<IDXGISwapChain3> m_swapChain;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_targetHeap;
  Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;
  std::array<Microsoft::WRL::ComPtr<ID3D12CommandAllocator>, FRAME_COUNT> m_allocators;
  std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, FRAME_COUNT> m_backBuffers;
  std::array<std::uint64_t, FRAME_COUNT> m_frameFenceValues = {};
  std::array<bool, FRAME_COUNT> m_timestampsWritten = {};
  Microsoft::WRL::ComPtr<ID3D12QueryHeap> m_timestampHeap;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_timestampReadback;
  std::uint64_t m_timestampFrequency = 0;
  std::optional<double> m_lastGpuMilliseconds;
  double m_lastWaitMilliseconds = 0.0;
  std::uint32_t m_targetDescriptorSize = 0;
  std::uint32_t m_widthPixels = 0;
  std::uint32_t m_heightPixels = 0;
  std::uint32_t m_openFrame = 0;
  bool m_frameOpen = false;
  std::optional<GpuScope> m_frameEvent; // the GPU event around the open frame's command list (ADR-046)
};

} // namespace NeuronClient
