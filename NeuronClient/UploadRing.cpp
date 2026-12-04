#include "pch.h"

#include "UploadRing.h"

namespace NeuronClient
{

bool UploadRing::Create(ID3D12Device* _device) noexcept
{
  m_device = _device;
  for (Buffer& buffer : m_buffers)
  {
    if (!Make(buffer, INITIAL_BYTES))
    {
      return false;
    }
  }
  return true;
}

bool UploadRing::BeginFrame(std::uint32_t _frameIndex, std::uint64_t _bytesNeeded) noexcept
{
  m_current = nullptr;
  m_used = 0;
  if (_frameIndex >= FRAME_COUNT)
  {
    return false;
  }

  Buffer& buffer = m_buffers[_frameIndex];
  if (buffer.bytes < _bytesNeeded)
  {
    // Grow by doubling, so that a frame which keeps growing does not make a buffer every time.
    std::uint64_t bytes = buffer.bytes;
    while (bytes < _bytesNeeded)
    {
      bytes *= 2;
    }
    if (!Make(buffer, bytes))
    {
      return false;
    }
  }
  m_current = &buffer;
  return true;
}

std::optional<UploadAllocation> UploadRing::Allocate(std::uint64_t _bytes, std::uint64_t _alignment) noexcept
{
  if (m_current == nullptr)
  {
    return std::nullopt;
  }
  const std::uint64_t offset = (m_used + _alignment - 1) & ~(_alignment - 1);
  if (offset + _bytes > m_current->bytes)
  {
    return std::nullopt;
  }
  m_used = offset + _bytes;

  UploadAllocation allocation;
  allocation.cpu = m_current->cpu + offset;
  allocation.gpu = m_current->resource->GetGPUVirtualAddress() + offset;
  allocation.resource = m_current->resource.Get();
  allocation.offset = offset;
  return allocation;
}

bool UploadRing::Make(Buffer& _buffer, std::uint64_t _bytes) noexcept
{
  _buffer.resource.Reset();
  _buffer.cpu = nullptr;
  _buffer.bytes = 0;

  const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_UPLOAD};
  D3D12_RESOURCE_DESC desc = {};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  desc.Width = _bytes;
  desc.Height = 1;
  desc.DepthOrArraySize = 1;
  desc.MipLevels = 1;
  desc.SampleDesc.Count = 1;
  desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                               IID_PPV_ARGS(&_buffer.resource))))
  {
    return false;
  }

  // Mapped for as long as it lives: an upload heap may stay mapped while the GPU reads it.
  const D3D12_RANGE nothingRead = {0, 0};
  void* mapped = nullptr;
  if (FAILED(_buffer.resource->Map(0, &nothingRead, &mapped)))
  {
    _buffer.resource.Reset();
    return false;
  }
  _buffer.cpu = static_cast<std::byte*>(mapped);
  _buffer.bytes = _bytes;
  return true;
}

} // namespace NeuronClient
