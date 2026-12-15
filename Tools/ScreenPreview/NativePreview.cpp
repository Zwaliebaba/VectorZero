#include "NativePreview.h"

#include "Ui.h"

#include <wincodec.h>

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

namespace
{
void Check(HRESULT _result)
{
  if (FAILED(_result))
  {
    throw std::runtime_error("Native preview: Windows rendering/capture failed (HRESULT " + std::to_string(_result) + ")");
  }
}

class MappedReadback
{
public:
  MappedReadback(ID3D12Resource* _resource, std::uint64_t _bytes)
    : m_resource(_resource)
  {
    const D3D12_RANGE read = {0, static_cast<SIZE_T>(_bytes)};
    Check(m_resource->Map(0, &read, &m_data));
  }
  ~MappedReadback() noexcept
  {
    const D3D12_RANGE noWrite = {0, 0};
    m_resource->Unmap(0, &noWrite);
  }
  MappedReadback(const MappedReadback&) = delete;
  MappedReadback& operator=(const MappedReadback&) = delete;
  BYTE* Data() const noexcept
  {
    return static_cast<BYTE*>(m_data);
  }

private:
  ID3D12Resource* m_resource;
  void* m_data = nullptr;
};

D3D12_RESOURCE_BARRIER Transition(ID3D12Resource* _resource, D3D12_RESOURCE_STATES _before, D3D12_RESOURCE_STATES _after)
{
  D3D12_RESOURCE_BARRIER barrier = {};
  barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  barrier.Transition.pResource = _resource;
  barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  barrier.Transition.StateBefore = _before;
  barrier.Transition.StateAfter = _after;
  return barrier;
}
} // namespace

void NativePreview::Create(std::uint32_t _width, std::uint32_t _height)
{
  if (!m_device.Create(true) || !m_renderer.Create(m_device) || !m_text.Create())
  {
    throw std::runtime_error("Native preview: cannot create D3D12 WARP/DirectWrite");
  }
  m_width = _width;
  m_height = _height;
  ID3D12Device* device = m_device.Device();
  D3D12_HEAP_PROPERTIES heap = {};
  heap.Type = D3D12_HEAP_TYPE_DEFAULT;
  D3D12_RESOURCE_DESC target = {};
  target.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  target.Width = _width;
  target.Height = _height;
  target.DepthOrArraySize = 1;
  target.MipLevels = 1;
  // Typeless, so that it can be viewed both as it is and through the 3D passes' sRGB view (C-25).
  target.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
  target.SampleDesc.Count = 1;
  target.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
  Check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &target, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr,
                                        IID_PPV_ARGS(&m_target)));
  device->GetCopyableFootprints(&target, 0, 1, 0, &m_footprint, nullptr, nullptr, &m_bytes);
  heap.Type = D3D12_HEAP_TYPE_READBACK;
  D3D12_RESOURCE_DESC buffer = {};
  buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  buffer.Width = m_bytes;
  buffer.Height = 1;
  buffer.DepthOrArraySize = 1;
  buffer.MipLevels = 1;
  buffer.SampleDesc.Count = 1;
  buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  Check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                        IID_PPV_ARGS(&m_readback)));
  D3D12_DESCRIPTOR_HEAP_DESC rtv = {};
  rtv.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
  rtv.NumDescriptors = 2;
  Check(device->CreateDescriptorHeap(&rtv, IID_PPV_ARGS(&m_rtv)));
  D3D12_RENDER_TARGET_VIEW_DESC display = {};
  display.Format = NeuronClient::SwapChain::BACK_BUFFER_FORMAT;
  display.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
  device->CreateRenderTargetView(m_target.Get(), &display, m_rtv->GetCPUDescriptorHandleForHeapStart());
  // The 3D passes' sRGB view of the same target, as the swap chain's (C-25).
  D3D12_RENDER_TARGET_VIEW_DESC linear = {};
  linear.Format = NeuronClient::SwapChain::LINEAR_TARGET_FORMAT;
  linear.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
  D3D12_CPU_DESCRIPTOR_HANDLE linearHandle = m_rtv->GetCPUDescriptorHandleForHeapStart();
  linearHandle.ptr += device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  device->CreateRenderTargetView(m_target.Get(), &linear, linearHandle);
  Check(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_allocator)));
  Check(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_allocator.Get(), nullptr, IID_PPV_ARGS(&m_commands)));
  Check(m_commands->Close());
}

void NativePreview::NextFrame()
{
  m_text.NextFrame();
}

NeuronClient::Size NativePreview::Measure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _width)
{
  return m_text.Measure(_text, _style, _width);
}

void NativePreview::Capture(const NeuronClient::DrawList& _draw, const std::filesystem::path& _path)
{
  m_device.WaitForIdle();
  Check(m_allocator->Reset());
  Check(m_commands->Reset(m_allocator.Get(), nullptr));
  const auto handle = m_rtv->GetCPUDescriptorHandleForHeapStart();
  const auto background = NeuronClient::DEFAULT_THEME.background;
  const float clear[] = {background.red, background.green, background.blue, background.alpha};
  m_commands->OMSetRenderTargets(1, &handle, FALSE, nullptr);
  m_commands->ClearRenderTargetView(handle, clear, 0, nullptr);
  D3D12_CPU_DESCRIPTOR_HANDLE linearHandle = handle;
  linearHandle.ptr += m_device.Device()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  if (!m_renderer.Record({m_commands.Get(), handle, linearHandle, 0, m_width, m_height}, _draw, m_text))
  {
    throw std::runtime_error("Native preview: renderer did not record the frame");
  }
  const auto toCopy = Transition(m_target.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
  m_commands->ResourceBarrier(1, &toCopy);
  D3D12_TEXTURE_COPY_LOCATION from = {};
  from.pResource = m_target.Get();
  from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  D3D12_TEXTURE_COPY_LOCATION to = {};
  to.pResource = m_readback.Get();
  to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  to.PlacedFootprint = m_footprint;
  m_commands->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
  const auto toRender = Transition(m_target.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
  m_commands->ResourceBarrier(1, &toRender);
  Check(m_commands->Close());
  ID3D12CommandList* const commands[] = {m_commands.Get()};
  m_device.Queue()->ExecuteCommandLists(1, commands);
  m_device.WaitForIdle();
  if (m_device.IsLost())
  {
    throw std::runtime_error("Native preview: WARP device lost");
  }

  Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
  Check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)));
  Microsoft::WRL::ComPtr<IWICStream> stream;
  Check(factory->CreateStream(&stream));
  Check(stream->InitializeFromFilename(_path.c_str(), GENERIC_WRITE));
  Microsoft::WRL::ComPtr<IWICBitmapEncoder> encoder;
  Check(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder));
  Check(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache));
  Microsoft::WRL::ComPtr<IWICBitmapFrameEncode> frame;
  Check(encoder->CreateNewFrame(&frame, nullptr));
  Check(frame->Initialize(nullptr));
  Check(frame->SetSize(m_width, m_height));
  WICPixelFormatGUID format = GUID_WICPixelFormat32bppRGBA;
  Check(frame->SetPixelFormat(&format));
  const MappedReadback pixels(m_readback.Get(), m_bytes);
  // SetPixelFormat may substitute BGRA for RGBA. Convert explicitly to the format the encoder
  // accepted; interpreting the D3D12 RGBA bytes as BGRA silently swaps the entire palette.
  Microsoft::WRL::ComPtr<IWICBitmap> source;
  Check(factory->CreateBitmapFromMemory(m_width, m_height, GUID_WICPixelFormat32bppRGBA, m_footprint.Footprint.RowPitch,
                                        static_cast<UINT>(m_bytes), pixels.Data(), &source));
  Microsoft::WRL::ComPtr<IWICFormatConverter> converted;
  Check(factory->CreateFormatConverter(&converted));
  Check(converted->Initialize(source.Get(), format, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom));
  Check(frame->WriteSource(converted.Get(), nullptr));
  Check(frame->Commit());
  Check(encoder->Commit());
  frame.Reset();
  encoder.Reset();
  stream.Reset();

  // Verify the lossless export against the GPU readback, not against a substitute renderer.
  Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
  Check(factory->CreateDecoderFromFilename(_path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder));
  Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> decoded;
  Check(decoder->GetFrame(0, &decoded));
  Microsoft::WRL::ComPtr<IWICFormatConverter> rgba;
  Check(factory->CreateFormatConverter(&rgba));
  Check(rgba->Initialize(decoded.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom));
  const std::array<std::pair<UINT, UINT>, 3> samples = {{{0, 0}, {m_width / 2, m_height / 2}, {m_width - 1, m_height - 1}}};
  for (const auto& [x, y] : samples)
  {
    const WICRect rectangle = {static_cast<INT>(x), static_cast<INT>(y), 1, 1};
    std::array<BYTE, 4> pixel = {};
    Check(rgba->CopyPixels(&rectangle, 4, 4, pixel.data()));
    const auto offset = static_cast<std::size_t>(y) * m_footprint.Footprint.RowPitch + static_cast<std::size_t>(x) * 4;
    if (!std::equal(pixel.begin(), pixel.end(), pixels.Data() + offset))
    {
      throw std::runtime_error("Native PNG pixels differ from the D3D12 readback");
    }
  }
}
