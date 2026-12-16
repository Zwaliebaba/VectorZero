#include "pch.h"

#include "GraphicsDevice.h"

#include "PixMarkers.h"

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")

namespace NeuronClient
{

namespace
{

// The oldest hardware the game asks for. Snapdragon X-class and every AVX2-era desktop GPU meet it.
constexpr D3D_FEATURE_LEVEL MINIMUM_FEATURE_LEVEL = D3D_FEATURE_LEVEL_11_0;

} // namespace

GraphicsDevice::~GraphicsDevice() noexcept
{
  if (m_queue != nullptr && m_fence != nullptr && !IsLost())
  {
    WaitForIdle();
  }
  if (m_fenceEvent != nullptr)
  {
    CloseHandle(m_fenceEvent);
    m_fenceEvent = nullptr;
  }
}

bool GraphicsDevice::Create(bool _software) noexcept
{
  UINT factoryFlags = 0;

#if defined(_DEBUG)
  Microsoft::WRL::ComPtr<ID3D12Debug> debug;
  if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug))))
  {
    debug->EnableDebugLayer();
    factoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
  }
#endif

  if (FAILED(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&m_factory))))
  {
    return false;
  }

  Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
  if (_software)
  {
    if (FAILED(m_factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter))) ||
        FAILED(D3D12CreateDevice(adapter.Get(), MINIMUM_FEATURE_LEVEL, IID_PPV_ARGS(&m_device))))
    {
      return false;
    }
  }
  for (UINT index = 0; !_software && m_factory->EnumAdapterByGpuPreference(index, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                                           IID_PPV_ARGS(&adapter)) != DXGI_ERROR_NOT_FOUND;
       ++index)
  {
    DXGI_ADAPTER_DESC1 desc = {};
    adapter->GetDesc1(&desc);
    if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0)
    {
      adapter.Reset();
      continue;
    }
    if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), MINIMUM_FEATURE_LEVEL, IID_PPV_ARGS(&m_device))))
    {
      break;
    }
    adapter.Reset();
  }

  if (m_device == nullptr)
  {
    return false;
  }

  D3D12_COMMAND_QUEUE_DESC queueDesc = {};
  queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
  queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
  if (FAILED(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_queue))))
  {
    return false;
  }

  if (FAILED(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence))))
  {
    return false;
  }

  m_fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  return m_fenceEvent != nullptr;
}

std::uint64_t GraphicsDevice::Signal() noexcept
{
  ++m_lastSignaledValue;
  m_queue->Signal(m_fence.Get(), m_lastSignaledValue);
  return m_lastSignaledValue;
}

void GraphicsDevice::WaitForValue(std::uint64_t _fenceValue) noexcept
{
  if (m_fence->GetCompletedValue() >= _fenceValue)
  {
    return;
  }
  if (SUCCEEDED(m_fence->SetEventOnCompletion(_fenceValue, m_fenceEvent)))
  {
    // Marked only when the CPU does wait: time spent here is the GPU still busy with an earlier frame.
    const CpuScope event("GraphicsDevice.WaitForFence");
    WaitForSingleObject(m_fenceEvent, INFINITE);
  }
}

void GraphicsDevice::WaitForIdle() noexcept
{
  WaitForValue(Signal());
}

bool GraphicsDevice::IsLost() const noexcept
{
  return m_device != nullptr && m_device->GetDeviceRemovedReason() != S_OK;
}

std::wstring GraphicsDevice::AdapterName() const
{
  if (m_device == nullptr || m_factory == nullptr)
  {
    return {};
  }
  Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
  if (FAILED(m_factory->EnumAdapterByLuid(m_device->GetAdapterLuid(), IID_PPV_ARGS(&adapter))))
  {
    return {};
  }
  DXGI_ADAPTER_DESC1 desc = {};
  if (FAILED(adapter->GetDesc1(&desc)))
  {
    return {};
  }
  return std::wstring(desc.Description);
}

} // namespace NeuronClient
