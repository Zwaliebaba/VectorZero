#pragma once

#include "GraphicsDevice.h"
#include "Renderer.h"
#include "TextSystem.h"

#include <filesystem>

// Development-only offscreen capture of the shipping D3D12 and DirectWrite pipelines. WARP makes
// Windows CI independent of a monitor and a hardware GPU; it is not an ARM64 device qualification.
class NativePreview
{
public:
  void Create(std::uint32_t _width, std::uint32_t _height);
  void NextFrame();
  NeuronClient::Size Measure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _width);
  void Capture(const NeuronClient::DrawList& _draw, const std::filesystem::path& _path);

private:
  NeuronClient::GraphicsDevice m_device;
  NeuronClient::Renderer m_renderer;
  NeuronClient::TextSystem m_text;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_target;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_readback;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtv;
  Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_allocator;
  Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commands;
  D3D12_PLACED_SUBRESOURCE_FOOTPRINT m_footprint = {};
  std::uint64_t m_bytes = 0;
  std::uint32_t m_width = 0;
  std::uint32_t m_height = 0;
};
