#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <array>
#include <cstdint>

namespace NeuronClient
{

class GraphicsDevice;

/// What became of a frame.
enum class FrameResult : std::uint8_t
{
  Presented,
  Skipped,   // the frame could not be recorded; the device is still usable
  DeviceLost // the device was removed or reset; nothing made from it can be used again
};

/// A flip-model swap chain on one window, with two frames in flight and no multisampling
/// (MvpPlan 3.9; ADR-002). Stage 0 only clears it to a colour; the shapes and text pipelines draw
/// into the same back buffers later.
class SwapChain
{
public:
  static constexpr std::uint32_t FRAME_COUNT = 2;
  static constexpr DXGI_FORMAT BACK_BUFFER_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM;

  struct Color
  {
    float red;
    float green;
    float blue;
    float alpha;
  };

  SwapChain() noexcept = default;
  ~SwapChain() noexcept;

  SwapChain(const SwapChain&) = delete;
  SwapChain& operator=(const SwapChain&) = delete;
  SwapChain(SwapChain&&) = delete;
  SwapChain& operator=(SwapChain&&) = delete;

  [[nodiscard]] bool Create(GraphicsDevice& _device, HWND _window, std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;

  /// Resizes the back buffers. Waits for the GPU to finish with them first.
  [[nodiscard]] bool Resize(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept;

  /// Clears the next back buffer to one colour and presents it, synchronised to the display.
  [[nodiscard]] FrameResult ClearAndPresent(const Color& _color) noexcept;

private:
  [[nodiscard]] bool CreateTargets() noexcept;
  void ReleaseTargets() noexcept;

  GraphicsDevice* m_device = nullptr;
  Microsoft::WRL::ComPtr<IDXGISwapChain3> m_swapChain;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_targetHeap;
  Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;
  std::array<Microsoft::WRL::ComPtr<ID3D12CommandAllocator>, FRAME_COUNT> m_allocators;
  std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, FRAME_COUNT> m_backBuffers;
  std::array<std::uint64_t, FRAME_COUNT> m_frameFenceValues = {};
  std::uint32_t m_targetDescriptorSize = 0;
};

} // namespace NeuronClient
