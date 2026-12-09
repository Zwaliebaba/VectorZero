#pragma once

#include "WindowsHeaders.h"

#include <d3d12.h>
#include <wrl/client.h>

#include "SwapChain.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace NeuronClient
{

/// Where an allocation from the upload ring is: the CPU writes through cpu, and the GPU reads at gpu
/// (a buffer address) or from resource at offset (a copy source).
struct UploadAllocation
{
  std::byte* cpu = nullptr;
  D3D12_GPU_VIRTUAL_ADDRESS gpu = 0;
  ID3D12Resource* resource = nullptr;
  std::uint64_t offset = 0;
};

/// The per-frame upload memory of MvpPlan 3.9: one persistently mapped upload buffer for each frame
/// in flight, filled from the start every frame. A frame says at BeginFrame how many bytes it will
/// need, which is the one moment a buffer may be replaced by a larger one: the swap chain has
/// already waited for the GPU to finish the last frame that used it. A frame never asks for more
/// than it said, so nothing is ever overwritten while the GPU reads it.
class UploadRing
{
public:
  static constexpr std::uint32_t FRAME_COUNT = SwapChain::FRAME_COUNT;
  static constexpr std::uint64_t INITIAL_BYTES = 1ULL << 20;

  UploadRing() noexcept = default;
  ~UploadRing() noexcept = default;

  UploadRing(const UploadRing&) = delete;
  UploadRing& operator=(const UploadRing&) = delete;
  UploadRing(UploadRing&&) = delete;
  UploadRing& operator=(UploadRing&&) = delete;

  [[nodiscard]] bool Create(ID3D12Device* _device) noexcept;

  /// Starts filling the buffer of frame _frameIndex, which must hold at least _bytesNeeded. Returns
  /// false when a larger buffer was needed and could not be made.
  [[nodiscard]] bool BeginFrame(std::uint32_t _frameIndex, std::uint64_t _bytesNeeded) noexcept;

  /// _bytes from the current frame's buffer, aligned to _alignment (a power of two), or nothing when
  /// the frame asked for more than it said at BeginFrame.
  [[nodiscard]] std::optional<UploadAllocation> Allocate(std::uint64_t _bytes, std::uint64_t _alignment) noexcept;

  /// How many bytes a frame must ask for to allocate _bytes at _alignment, whatever came before.
  [[nodiscard]] static constexpr std::uint64_t Reserve(std::uint64_t _bytes, std::uint64_t _alignment) noexcept
  {
    return _bytes + _alignment - 1;
  }

  /// How many bytes of the current frame's buffer have been allocated, alignment included.
  [[nodiscard]] std::uint64_t UsedBytes() const noexcept
  {
    return m_used;
  }

private:
  struct Buffer
  {
    Microsoft::WRL::ComPtr<ID3D12Resource> resource;
    std::byte* cpu = nullptr;
    std::uint64_t bytes = 0;
  };

  [[nodiscard]] bool Make(Buffer& _buffer, std::uint64_t _bytes) noexcept;

  ID3D12Device* m_device = nullptr;
  std::array<Buffer, FRAME_COUNT> m_buffers;
  Buffer* m_current = nullptr;
  std::uint64_t m_used = 0;
};

} // namespace NeuronClient
