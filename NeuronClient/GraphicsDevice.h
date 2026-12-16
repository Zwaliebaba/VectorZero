#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <cstdint>
#include <string>

namespace NeuronClient
{

/// The Direct3D 12 device, its one direct command queue, and the fence that tracks the queue. The
/// adapter is the high-performance one DXGI reports first. In a Debug build the D3D12 debug layer
/// is switched on when it is installed (the Windows "Graphics Tools" optional feature); its absence
/// is not an error.
class GraphicsDevice
{
public:
  GraphicsDevice() noexcept = default;
  ~GraphicsDevice() noexcept;

  GraphicsDevice(const GraphicsDevice&) = delete;
  GraphicsDevice& operator=(const GraphicsDevice&) = delete;
  GraphicsDevice(GraphicsDevice&&) = delete;
  GraphicsDevice& operator=(GraphicsDevice&&) = delete;

  /// WARP is opt-in for native rendering checks; the game always selects hardware by default.
  [[nodiscard]] bool Create(bool _software = false) noexcept;

  /// Puts a fence signal at the end of the queue and returns its value.
  [[nodiscard]] std::uint64_t Signal() noexcept;

  /// Blocks until the GPU has passed the signal with this value.
  void WaitForValue(std::uint64_t _fenceValue) noexcept;

  /// Blocks until the GPU has finished everything submitted so far.
  void WaitForIdle() noexcept;

  /// True when the device has been removed or reset: the driver crashed, was updated, or the GPU
  /// went away. Nothing made from this device can be used again.
  [[nodiscard]] bool IsLost() const noexcept;

  /// The adapter's name, as DXGI gives it, for a measure's record; empty when it cannot be had.
  [[nodiscard]] std::wstring AdapterName() const;

  [[nodiscard]] ID3D12Device* Device() const noexcept
  {
    return m_device.Get();
  }
  [[nodiscard]] ID3D12CommandQueue* Queue() const noexcept
  {
    return m_queue.Get();
  }
  [[nodiscard]] IDXGIFactory6* Factory() const noexcept
  {
    return m_factory.Get();
  }

private:
  Microsoft::WRL::ComPtr<IDXGIFactory6> m_factory;
  Microsoft::WRL::ComPtr<ID3D12Device> m_device;
  Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_queue;
  Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
  HANDLE m_fenceEvent = nullptr;
  std::uint64_t m_lastSignaledValue = 0;
};

} // namespace NeuronClient
