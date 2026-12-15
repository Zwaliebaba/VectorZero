#include "pch.h"

#include "SwapChain.h"

#include "GraphicsDevice.h"

#include <chrono>
#include <cstddef>
#include <cstring>

namespace NeuronClient
{

namespace
{

D3D12_RESOURCE_BARRIER TransitionBarrier(ID3D12Resource* _resource, D3D12_RESOURCE_STATES _before, D3D12_RESOURCE_STATES _after) noexcept
{
  // Written by hand: d3dx12.h comes in a package nobody has added (AGENTS.md R14).
  D3D12_RESOURCE_BARRIER barrier = {};
  barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
  barrier.Transition.pResource = _resource;
  barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  barrier.Transition.StateBefore = _before;
  barrier.Transition.StateAfter = _after;
  return barrier;
}

bool IsDeviceLostResult(HRESULT _result) noexcept
{
  return _result == DXGI_ERROR_DEVICE_REMOVED || _result == DXGI_ERROR_DEVICE_RESET;
}

} // namespace

SwapChain::~SwapChain() noexcept
{
  // The back buffers may still be in use by the last frame; release them only once it is done.
  if (m_device != nullptr && m_swapChain != nullptr && !m_device->IsLost())
  {
    m_device->WaitForIdle();
  }
}

bool SwapChain::Create(GraphicsDevice& _device, HWND _window, std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept
{
  m_device = &_device;
  ID3D12Device* device = _device.Device();

  DXGI_SWAP_CHAIN_DESC1 desc = {};
  desc.Width = _widthPixels;
  desc.Height = _heightPixels;
  desc.Format = BACK_BUFFER_FORMAT;
  desc.SampleDesc.Count = 1;
  desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  desc.BufferCount = FRAME_COUNT;
  desc.Scaling = DXGI_SCALING_STRETCH;
  desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

  Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;
  if (FAILED(_device.Factory()->CreateSwapChainForHwnd(_device.Queue(), _window, &desc, nullptr, nullptr, &swapChain)))
  {
    return false;
  }

  // Full screen is a borderless window toggled by the window itself, never DXGI's exclusive mode.
  _device.Factory()->MakeWindowAssociation(_window, DXGI_MWA_NO_ALT_ENTER);

  if (FAILED(swapChain.As(&m_swapChain)))
  {
    return false;
  }

  D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
  heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
  heapDesc.NumDescriptors = FRAME_COUNT * 2; // each back buffer's own view, then its sRGB view (C-25)
  heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
  if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_targetHeap))))
  {
    return false;
  }
  m_targetDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

  for (auto& allocator : m_allocators)
  {
    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))))
    {
      return false;
    }
  }

  if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_allocators[0].Get(), nullptr, IID_PPV_ARGS(&m_commandList))))
  {
    return false;
  }
  m_commandList->Close();

  m_widthPixels = _widthPixels;
  m_heightPixels = _heightPixels;
  return CreateTimestamps() && CreateTargets();
}

bool SwapChain::Resize(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept
{
  if (m_swapChain == nullptr || _widthPixels == 0 || _heightPixels == 0)
  {
    return true;
  }

  m_device->WaitForIdle();
  ReleaseTargets();

  const HRESULT result = m_swapChain->ResizeBuffers(FRAME_COUNT, _widthPixels, _heightPixels, BACK_BUFFER_FORMAT, 0);
  if (FAILED(result))
  {
    return false;
  }
  m_widthPixels = _widthPixels;
  m_heightPixels = _heightPixels;
  return CreateTargets();
}

FrameResult SwapChain::BeginFrame(const Color& _clearColor, FrameTarget& _outTarget) noexcept
{
  const CpuScope cpuEvent("SwapChain.BeginFrame");
  // A frame that was opened and never ended has its event closed while its recording is still open.
  m_frameEvent.reset();
  const UINT frameIndex = m_swapChain->GetCurrentBackBufferIndex();

  // Do not reuse this frame's allocator until the GPU is done with what was last recorded into it.
  const auto waitStarted = std::chrono::steady_clock::now();
  m_device->WaitForValue(m_frameFenceValues[frameIndex]);
  m_lastWaitMilliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - waitStarted).count();
  ReadTimestamps(frameIndex);

  ID3D12CommandAllocator* allocator = m_allocators[frameIndex].Get();
  ID3D12Resource* backBuffer = m_backBuffers[frameIndex].Get();
  if (FAILED(allocator->Reset()) || FAILED(m_commandList->Reset(allocator, nullptr)))
  {
    return m_device->IsLost() ? FrameResult::DeviceLost : FrameResult::Skipped;
  }
  m_frameEvent.emplace(m_commandList.Get(), "Frame");

  if (m_timestampHeap != nullptr)
  {
    m_commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, frameIndex * 2);
  }

  D3D12_CPU_DESCRIPTOR_HANDLE target = m_targetHeap->GetCPUDescriptorHandleForHeapStart();
  target.ptr += static_cast<SIZE_T>(frameIndex) * m_targetDescriptorSize;
  {
    const GpuScope clearEvent(m_commandList.Get(), "Clear");
    const D3D12_RESOURCE_BARRIER toTarget = TransitionBarrier(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    m_commandList->ResourceBarrier(1, &toTarget);
    const std::array<float, 4> clearColor = {_clearColor.red, _clearColor.green, _clearColor.blue, _clearColor.alpha};
    m_commandList->ClearRenderTargetView(target, clearColor.data(), 0, nullptr);
  }
  m_commandList->OMSetRenderTargets(1, &target, FALSE, nullptr);

  _outTarget.commandList = m_commandList.Get();
  _outTarget.renderTarget = target;
  _outTarget.linearTarget = target;
  _outTarget.linearTarget.ptr += static_cast<SIZE_T>(FRAME_COUNT) * m_targetDescriptorSize;
  _outTarget.frameIndex = frameIndex;
  _outTarget.widthPixels = m_widthPixels;
  _outTarget.heightPixels = m_heightPixels;
  m_openFrame = frameIndex;
  m_frameOpen = true;
  return FrameResult::Presented;
}

FrameResult SwapChain::EndFrame() noexcept
{
  if (!m_frameOpen)
  {
    return FrameResult::Skipped;
  }
  const CpuScope cpuEvent("SwapChain.EndFrame");
  m_frameOpen = false;
  const std::uint32_t frameIndex = m_openFrame;
  ID3D12Resource* backBuffer = m_backBuffers[frameIndex].Get();

  {
    const GpuScope presentEvent(m_commandList.Get(), "To Present");
    const D3D12_RESOURCE_BARRIER toPresent =
      TransitionBarrier(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    m_commandList->ResourceBarrier(1, &toPresent);
  }

  if (m_timestampHeap != nullptr)
  {
    const UINT first = frameIndex * 2;
    m_commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, first + 1);
    m_commandList->ResolveQueryData(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, first, 2, m_timestampReadback.Get(),
                                    static_cast<UINT64>(first) * sizeof(std::uint64_t));
  }

  // The frame's event ends inside its own recording: a command list's events balance before Close.
  m_frameEvent.reset();
  if (FAILED(m_commandList->Close()))
  {
    return m_device->IsLost() ? FrameResult::DeviceLost : FrameResult::Skipped;
  }

  ID3D12CommandList* const lists[] = {m_commandList.Get()};
  {
    const QueueScope queueEvent(m_device->Queue(), "ExecuteCommandLists");
    m_device->Queue()->ExecuteCommandLists(1, lists);
  }

  HRESULT presentResult = S_OK;
  {
    // Present blocks here when the display is behind: the CPU event is where that wait shows.
    const CpuScope presentCpuEvent("SwapChain.Present");
    const QueueScope presentQueueEvent(m_device->Queue(), "Present");
    const auto presentStarted = std::chrono::steady_clock::now();
    presentResult = m_swapChain->Present(1, 0);
    m_lastWaitMilliseconds += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - presentStarted).count();
  }
  m_frameFenceValues[frameIndex] = m_device->Signal();
  m_timestampsWritten[frameIndex] = m_timestampHeap != nullptr;

  if (IsDeviceLostResult(presentResult) || m_device->IsLost())
  {
    return FrameResult::DeviceLost;
  }
  return FrameResult::Presented;
}

bool SwapChain::CreateTimestamps() noexcept
{
  ID3D12Device* device = m_device->Device();
  if (FAILED(m_device->Queue()->GetTimestampFrequency(&m_timestampFrequency)) || m_timestampFrequency == 0)
  {
    // Not every queue can time itself. The frame still draws; it is only not measured.
    return true;
  }

  D3D12_QUERY_HEAP_DESC heapDesc = {};
  heapDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
  heapDesc.Count = FRAME_COUNT * 2;
  if (FAILED(device->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(&m_timestampHeap))))
  {
    m_timestampHeap.Reset();
    return true;
  }

  const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_READBACK};
  D3D12_RESOURCE_DESC buffer = {};
  buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  buffer.Width = sizeof(std::uint64_t) * FRAME_COUNT * 2;
  buffer.Height = 1;
  buffer.DepthOrArraySize = 1;
  buffer.MipLevels = 1;
  buffer.SampleDesc.Count = 1;
  buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                             IID_PPV_ARGS(&m_timestampReadback))))
  {
    m_timestampHeap.Reset();
  }
  return true;
}

void SwapChain::ReadTimestamps(std::uint32_t _frameIndex) noexcept
{
  // Called once the fence says the GPU is done with this frame, so its two timestamps are resolved.
  if (!m_timestampsWritten[_frameIndex] || m_timestampReadback == nullptr)
  {
    return;
  }
  m_timestampsWritten[_frameIndex] = false;

  const SIZE_T first = static_cast<SIZE_T>(_frameIndex) * 2 * sizeof(std::uint64_t);
  const D3D12_RANGE readRange = {first, first + 2 * sizeof(std::uint64_t)};
  void* mapped = nullptr;
  if (FAILED(m_timestampReadback->Map(0, &readRange, &mapped)))
  {
    return;
  }
  std::array<std::uint64_t, 2> ticks = {};
  std::memcpy(ticks.data(), static_cast<const std::byte*>(mapped) + first, sizeof(ticks));
  const D3D12_RANGE nothingWritten = {0, 0};
  m_timestampReadback->Unmap(0, &nothingWritten);

  if (ticks[1] >= ticks[0])
  {
    m_lastGpuMilliseconds = static_cast<double>(ticks[1] - ticks[0]) * 1000.0 / static_cast<double>(m_timestampFrequency);
  }
}

bool SwapChain::CreateTargets() noexcept
{
  ID3D12Device* device = m_device->Device();
  D3D12_CPU_DESCRIPTOR_HANDLE target = m_targetHeap->GetCPUDescriptorHandleForHeapStart();

  for (UINT index = 0; index < FRAME_COUNT; ++index)
  {
    if (FAILED(m_swapChain->GetBuffer(index, IID_PPV_ARGS(&m_backBuffers[index]))))
    {
      return false;
    }
    device->CreateRenderTargetView(m_backBuffers[index].Get(), nullptr, target);
    // The same buffer through an sRGB view, FRAME_COUNT descriptors on (C-25).
    D3D12_RENDER_TARGET_VIEW_DESC linear = {};
    linear.Format = LINEAR_TARGET_FORMAT;
    linear.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    D3D12_CPU_DESCRIPTOR_HANDLE linearTarget = target;
    linearTarget.ptr += static_cast<SIZE_T>(FRAME_COUNT) * m_targetDescriptorSize;
    device->CreateRenderTargetView(m_backBuffers[index].Get(), &linear, linearTarget);
    target.ptr += m_targetDescriptorSize;
    m_frameFenceValues[index] = 0;
    m_timestampsWritten[index] = false;
  }
  return true;
}

void SwapChain::ReleaseTargets() noexcept
{
  for (auto& backBuffer : m_backBuffers)
  {
    backBuffer.Reset();
  }
}

} // namespace NeuronClient
