#include "pch.h"

#include "TerrainPipeline.h"

#include "CompiledShader/MeshResolveVS.h"
#include "CompiledShader/TerrainBakePS.h"
#include "CompiledShader/TerrainPS.h"
#include "GraphicsDevice.h"
#include "PixMarkers.h"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstring>

namespace NeuronClient
{

namespace
{

constexpr UINT ROOT_CONSTANTS = 0;
constexpr UINT ROOT_RECORDS = 1; // t0: the sites for the picture, the marks for the frame
constexpr UINT ROOT_TEXTURES = 2;

// The table's two views: the map of heights (t1), and the picture (t2).
constexpr UINT TABLE_HEIGHTS = 0;
constexpr UINT TABLE_PICTURE = 1;
constexpr UINT TABLE_VIEWS = 2;
constexpr UINT TABLES = 2;

constexpr DXGI_FORMAT HEIGHTS_FORMAT = DXGI_FORMAT_R32_UINT;
constexpr DXGI_FORMAT PICTURE_FORMAT = DXGI_FORMAT_R32G32_UINT;

constexpr UINT PASS_HEIGHTS = 0;
constexpr UINT PASS_PICTURE = 1;
constexpr UINT PASS_GROUND = 2;

// A terrain is timed before its picture, after it, and after the ground.
constexpr UINT QUERIES_PER_FRAME = 3;
constexpr std::uint64_t RECORD_ALIGNMENT = 256;

/// The two shaders' constants (b0). Its layout is theirs.
struct TerrainConstants
{
  std::array<float, 3> eye = {};
  float bodyRadius = 1.0f;
  std::array<float, 3> right = {};
  float axisX = 0.0f;
  std::array<float, 3> up = {};
  float axisY = 0.0f;
  std::array<float, 3> forward = {};
  float focalPixels = 1.0f;
  TerrainMap map;
  std::array<float, 3> sun = {};
  std::uint32_t seed = 0;
  std::uint32_t pass = 0;
  std::uint32_t siteCount = 0;
  std::uint32_t markCount = 0;
  float rimPixels = 0.0f;
  std::array<std::int32_t, 2> shift = {};
  std::array<std::uint32_t, 2> areaPixels = {};
};
constexpr UINT CONSTANT_COUNT = static_cast<UINT>(sizeof(TerrainConstants) / sizeof(std::uint32_t));
static_assert(sizeof(TerrainConstants) == 128, "TerrainConstants is read by TerrainBakePS.hlsl and TerrainPS.hlsl as eight rows of four");

[[nodiscard]] D3D12_RESOURCE_BARRIER Transition(ID3D12Resource* _resource, D3D12_RESOURCE_STATES _before,
                                                D3D12_RESOURCE_STATES _after) noexcept
{
  D3D12_RESOURCE_BARRIER barrier = {};
  barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  barrier.Transition.pResource = _resource;
  barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  barrier.Transition.StateBefore = _before;
  barrier.Transition.StateAfter = _after;
  return barrier;
}

/// _records in the frame's upload memory, or one of zeros where there are none, since the shaders' buffer must be some
/// memory.
template <typename T> [[nodiscard]] std::optional<D3D12_GPU_VIRTUAL_ADDRESS> Upload(UploadRing& _ring, std::span<const T> _records) noexcept
{
  const T none = {};
  const std::span<const T> records = _records.empty() ? std::span<const T>(&none, 1) : _records;
  const std::optional<UploadAllocation> allocation = _ring.Allocate(records.size_bytes(), RECORD_ALIGNMENT);
  if (!allocation.has_value())
  {
    return std::nullopt;
  }
  std::memcpy(allocation->cpu, records.data(), records.size_bytes());
  return allocation->gpu;
}

} // namespace

bool TerrainPipeline::Create(GraphicsDevice& _device) noexcept
{
  m_graphics = &_device;
  m_device = _device.Device();
  CreateTimestamps();
  return CreateRootSignature() && CreatePipelines() && CreateHeaps();
}

std::uint64_t TerrainPipeline::ReserveBytes(std::size_t _siteCount, std::size_t _markCount) noexcept
{
  return UploadRing::Reserve(sizeof(std::array<float, 2>) * std::max<std::size_t>(_siteCount, 1), RECORD_ALIGNMENT) +
         UploadRing::Reserve(sizeof(TerrainMark) * std::max<std::size_t>(_markCount, 1), RECORD_ALIGNMENT);
}

void TerrainPipeline::BeginFrame(std::uint32_t _frameIndex) noexcept
{
  // The frame's index comes round once the GPU has finished with it, so its timestamps are resolved.
  m_lastGpuMilliseconds.reset();
  m_lastPictureGpuMilliseconds.reset();
  if (!m_timestampsWritten[_frameIndex])
  {
    return;
  }
  m_timestampsWritten[_frameIndex] = false;
  const SIZE_T first = static_cast<SIZE_T>(_frameIndex) * QUERIES_PER_FRAME * sizeof(std::uint64_t);
  const D3D12_RANGE readRange = {first, first + QUERIES_PER_FRAME * sizeof(std::uint64_t)};
  void* mapped = nullptr;
  if (FAILED(m_timestampReadback->Map(0, &readRange, &mapped)))
  {
    return;
  }
  std::array<std::uint64_t, QUERIES_PER_FRAME> ticks = {};
  std::memcpy(ticks.data(), static_cast<const std::byte*>(mapped) + first, sizeof(ticks));
  const D3D12_RANGE nothingWritten = {0, 0};
  m_timestampReadback->Unmap(0, &nothingWritten);
  const auto milliseconds = [&](std::uint64_t _from, std::uint64_t _to)
  { return static_cast<double>(_to - _from) * 1000.0 / static_cast<double>(m_timestampFrequency); };
  if (ticks[2] >= ticks[1])
  {
    m_lastGpuMilliseconds = milliseconds(ticks[1], ticks[2]);
  }
  if (m_pictureTimed[_frameIndex] && ticks[1] >= ticks[0])
  {
    m_lastPictureGpuMilliseconds = milliseconds(ticks[0], ticks[1]);
  }
}

void TerrainPipeline::Timestamp(ID3D12GraphicsCommandList* _commandList, std::uint32_t _query) noexcept
{
  _commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, _query);
}

void TerrainPipeline::Record(const FrameTarget& _frame, const TerrainView& _view, const TerrainArea& _area,
                             std::span<const std::array<float, 2>> _sites, std::span<const TerrainMark> _marks, float _rimPixels,
                             UploadRing& _ring)
{
  if (m_groundPipeline == nullptr || !EnsureTextures(_area.widthPixels, _area.heightPixels))
  {
    return;
  }
  ID3D12GraphicsCommandList* const commandList = _frame.commandList;
  const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> marks = Upload(_ring, _marks);
  if (!marks.has_value())
  {
    return;
  }
  // Only the frame's first terrain is timed.
  const bool timed = m_timestampHeap != nullptr && !m_timestampsWritten[_frame.frameIndex];
  const UINT firstQuery = _frame.frameIndex * QUERIES_PER_FRAME;

  TerrainConstants constants = {.eye = _view.eye,
                                .bodyRadius = _view.bodyRadius,
                                .right = _view.right,
                                .axisX = _view.axisPixels[0],
                                .up = _view.up,
                                .axisY = _view.axisPixels[1],
                                .forward = _view.forward,
                                .focalPixels = _view.focalPixels,
                                .map = TerrainMapFor(_view, _area.widthPixels, _area.heightPixels),
                                .sun = _view.sunToward,
                                .seed = _view.seed,
                                .siteCount = static_cast<std::uint32_t>(_sites.size()),
                                .markCount = static_cast<std::uint32_t>(_marks.size()),
                                .rimPixels = _rimPixels,
                                .areaPixels = {_area.widthPixels, _area.heightPixels}};
  ID3D12DescriptorHeap* const heaps[] = {m_shaderHeap.Get()};
  const D3D12_GPU_DESCRIPTOR_HANDLE noTextures = m_shaderHeap->GetGPUDescriptorHandleForHeapStart();
  D3D12_GPU_DESCRIPTOR_HANDLE textures = noTextures;
  textures.ptr += static_cast<UINT64>(TABLE_VIEWS) * m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  commandList->SetGraphicsRootSignature(m_rootSignature.Get());
  commandList->SetDescriptorHeaps(1, heaps);
  commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  const auto draw = [&](ID3D12PipelineState* _pipeline, UINT _pass, D3D12_GPU_DESCRIPTOR_HANDLE _textures,
                        D3D12_CPU_DESCRIPTOR_HANDLE _target, const D3D12_VIEWPORT& _viewport, const D3D12_RECT& _scissor)
  {
    constants.pass = _pass;
    commandList->OMSetRenderTargets(1, &_target, FALSE, nullptr);
    commandList->SetPipelineState(_pipeline);
    commandList->SetGraphicsRoot32BitConstants(ROOT_CONSTANTS, CONSTANT_COUNT, &constants, 0);
    commandList->SetGraphicsRootDescriptorTable(ROOT_TEXTURES, _textures);
    commandList->RSSetViewports(1, &_viewport);
    commandList->RSSetScissorRects(1, &_scissor);
    commandList->DrawInstanced(3, 1, 0, 0);
  };

  if (timed)
  {
    Timestamp(commandList, firstQuery);
  }
  const bool drawn = m_drawnView == _view && std::ranges::equal(m_drawnSites, _sites);
  if (!drawn)
  {
    const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> sites = Upload(_ring, _sites);
    if (!sites.has_value())
    {
      return;
    }
    const GpuScope event(commandList, "Draw Terrain Picture");
    commandList->SetGraphicsRootShaderResourceView(ROOT_RECORDS, *sites);
    const D3D12_RESOURCE_BARRIER toTarget[] = {
      Transition(m_heights.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET),
      Transition(m_picture.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET)};
    commandList->ResourceBarrier(static_cast<UINT>(std::size(toTarget)), toTarget);
    const D3D12_CPU_DESCRIPTOR_HANDLE heightsTarget = m_targetHeap->GetCPUDescriptorHandleForHeapStart();
    D3D12_CPU_DESCRIPTOR_HANDLE pictureTarget = heightsTarget;
    pictureTarget.ptr += m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    constexpr float SIDE = static_cast<float>(MAP_SIDE_TEXELS);
    draw(m_heightsPipeline.Get(), PASS_HEIGHTS, noTextures, heightsTarget, {0.0f, 0.0f, SIDE, SIDE, 0.0f, 1.0f},
         {0, 0, static_cast<LONG>(MAP_SIDE_TEXELS), static_cast<LONG>(MAP_SIDE_TEXELS)});
    const D3D12_RESOURCE_BARRIER heightsRead =
      Transition(m_heights.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commandList->ResourceBarrier(1, &heightsRead);
    draw(m_picturePipeline.Get(), PASS_PICTURE, textures, pictureTarget,
         {0.0f, 0.0f, static_cast<float>(_area.widthPixels), static_cast<float>(_area.heightPixels), 0.0f, 1.0f},
         {0, 0, static_cast<LONG>(_area.widthPixels), static_cast<LONG>(_area.heightPixels)});
    const D3D12_RESOURCE_BARRIER pictureRead =
      Transition(m_picture.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commandList->ResourceBarrier(1, &pictureRead);
    m_drawnView = _view;
    m_drawnSites.assign(_sites.begin(), _sites.end());
    ++m_picturesDrawn;
  }
  if (timed)
  {
    Timestamp(commandList, firstQuery + 1);
  }

  {
    const GpuScope event(commandList, "Draw Terrain");
    constants.shift = {_area.left, _area.top};
    commandList->SetGraphicsRootShaderResourceView(ROOT_RECORDS, *marks);
    const D3D12_RECT clip = {std::clamp<LONG>(_area.clip[0], 0, static_cast<LONG>(_frame.widthPixels)),
                             std::clamp<LONG>(_area.clip[1], 0, static_cast<LONG>(_frame.heightPixels)),
                             std::clamp<LONG>(_area.clip[2], 0, static_cast<LONG>(_frame.widthPixels)),
                             std::clamp<LONG>(_area.clip[3], 0, static_cast<LONG>(_frame.heightPixels))};
    draw(m_groundPipeline.Get(), PASS_GROUND, textures, _frame.linearTarget,
         {static_cast<float>(_area.left), static_cast<float>(_area.top), static_cast<float>(_area.widthPixels),
          static_cast<float>(_area.heightPixels), 0.0f, 1.0f},
         clip);
  }
  if (timed)
  {
    Timestamp(commandList, firstQuery + 2);
    commandList->ResolveQueryData(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery, QUERIES_PER_FRAME,
                                  m_timestampReadback.Get(), static_cast<UINT64>(firstQuery) * sizeof(std::uint64_t));
    m_timestampsWritten[_frame.frameIndex] = true;
    m_pictureTimed[_frame.frameIndex] = !drawn;
  }
  commandList->OMSetRenderTargets(1, &_frame.renderTarget, FALSE, nullptr);
}

bool TerrainPipeline::CreateRootSignature() noexcept
{
  D3D12_DESCRIPTOR_RANGE range = {};
  range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
  range.NumDescriptors = TABLE_VIEWS;
  range.BaseShaderRegister = 1; // t1, the heights, and t2, the picture
  range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

  std::array<D3D12_ROOT_PARAMETER, 3> parameters = {};
  parameters[ROOT_CONSTANTS].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  parameters[ROOT_CONSTANTS].Constants.ShaderRegister = 0; // b0
  parameters[ROOT_CONSTANTS].Constants.Num32BitValues = CONSTANT_COUNT;
  parameters[ROOT_CONSTANTS].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_RECORDS].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
  parameters[ROOT_RECORDS].Descriptor.ShaderRegister = 0; // t0
  parameters[ROOT_RECORDS].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_TEXTURES].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[ROOT_TEXTURES].DescriptorTable.NumDescriptorRanges = 1;
  parameters[ROOT_TEXTURES].DescriptorTable.pDescriptorRanges = &range;
  parameters[ROOT_TEXTURES].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

  D3D12_ROOT_SIGNATURE_DESC desc = {};
  desc.NumParameters = static_cast<UINT>(parameters.size());
  desc.pParameters = parameters.data();
  desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_DENY_VERTEX_SHADER_ROOT_ACCESS | D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
               D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS | D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;

  Microsoft::WRL::ComPtr<ID3DBlob> serialized;
  Microsoft::WRL::ComPtr<ID3DBlob> errors;
  if (FAILED(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &serialized, &errors)))
  {
    return false;
  }
  return SUCCEEDED(
    m_device->CreateRootSignature(0, serialized->GetBufferPointer(), serialized->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature)));
}

bool TerrainPipeline::CreatePipelines() noexcept
{
  // Every state is spelled out, as in Renderer.cpp: a zeroed description is not a default but an invalid one. The ground
  // covers the frame by its own share of the pixel; the heights and the picture are whole numbers, written as they are.
  D3D12_RENDER_TARGET_BLEND_DESC blend = {
    .BlendEnable = TRUE,
    .LogicOpEnable = FALSE,
    .SrcBlend = D3D12_BLEND_ONE,
    .DestBlend = D3D12_BLEND_INV_SRC_ALPHA,
    .BlendOp = D3D12_BLEND_OP_ADD,
    .SrcBlendAlpha = D3D12_BLEND_ONE,
    .DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA,
    .BlendOpAlpha = D3D12_BLEND_OP_ADD,
    .LogicOp = D3D12_LOGIC_OP_NOOP,
    .RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL,
  };
  const D3D12_RASTERIZER_DESC rasterizer = {
    .FillMode = D3D12_FILL_MODE_SOLID,
    .CullMode = D3D12_CULL_MODE_NONE,
    .FrontCounterClockwise = FALSE,
    .DepthBias = D3D12_DEFAULT_DEPTH_BIAS,
    .DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP,
    .SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS,
    .DepthClipEnable = TRUE,
    .MultisampleEnable = FALSE,
    .AntialiasedLineEnable = FALSE,
    .ForcedSampleCount = 0,
    .ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF,
  };
  const D3D12_DEPTH_STENCILOP_DESC keep = {
    .StencilFailOp = D3D12_STENCIL_OP_KEEP,
    .StencilDepthFailOp = D3D12_STENCIL_OP_KEEP,
    .StencilPassOp = D3D12_STENCIL_OP_KEEP,
    .StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS,
  };
  const D3D12_DEPTH_STENCIL_DESC noDepth = {
    .DepthEnable = FALSE,
    .DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO,
    .DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS,
    .StencilEnable = FALSE,
    .StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK,
    .StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK,
    .FrontFace = keep,
    .BackFace = keep,
  };
  // The one triangle that covers a view, with no vertex buffer, is the mesh pass's resolve's.
  D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {
    .pRootSignature = m_rootSignature.Get(),
    .VS = {g_MeshResolveVS, sizeof(g_MeshResolveVS)},
    .PS = {g_TerrainPS, sizeof(g_TerrainPS)},
    .BlendState = {.AlphaToCoverageEnable = FALSE,
                   .IndependentBlendEnable = FALSE,
                   .RenderTarget = {blend, blend, blend, blend, blend, blend, blend, blend}},
    .SampleMask = UINT_MAX,
    .RasterizerState = rasterizer,
    .DepthStencilState = noDepth,
    .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
    .NumRenderTargets = 1,
    .RTVFormats = {SwapChain::LINEAR_TARGET_FORMAT},
    .SampleDesc = {1, 0},
  };
  if (FAILED(m_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_groundPipeline))))
  {
    return false;
  }
  blend.BlendEnable = FALSE;
  std::ranges::fill(desc.BlendState.RenderTarget, blend);
  desc.PS = {g_TerrainBakePS, sizeof(g_TerrainBakePS)};
  desc.RTVFormats[0] = HEIGHTS_FORMAT;
  if (FAILED(m_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_heightsPipeline))))
  {
    return false;
  }
  desc.RTVFormats[0] = PICTURE_FORMAT;
  return SUCCEEDED(m_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_picturePipeline)));
}

bool TerrainPipeline::CreateHeaps() noexcept
{
  const D3D12_DESCRIPTOR_HEAP_DESC shaderDesc = {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
                                                 .NumDescriptors = TABLE_VIEWS * TABLES,
                                                 .Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE};
  const D3D12_DESCRIPTOR_HEAP_DESC targetDesc = {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV, .NumDescriptors = TABLE_VIEWS};
  if (FAILED(m_device->CreateDescriptorHeap(&shaderDesc, IID_PPV_ARGS(&m_shaderHeap))) ||
      FAILED(m_device->CreateDescriptorHeap(&targetDesc, IID_PPV_ARGS(&m_targetHeap))))
  {
    return false;
  }
  // The first table holds no textures: the heights are drawn while nothing may read them.
  D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
  view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  view.Texture2D.MipLevels = 1;
  view.Format = HEIGHTS_FORMAT;
  D3D12_CPU_DESCRIPTOR_HANDLE handle = m_shaderHeap->GetCPUDescriptorHandleForHeapStart();
  m_device->CreateShaderResourceView(nullptr, &view, handle);
  handle.ptr += m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  view.Format = PICTURE_FORMAT;
  m_device->CreateShaderResourceView(nullptr, &view, handle);
  return true;
}

void TerrainPipeline::CreateTimestamps() noexcept
{
  // As the sky's: a queue that cannot time itself still draws; the terrain is only not measured.
  if (FAILED(m_graphics->Queue()->GetTimestampFrequency(&m_timestampFrequency)) || m_timestampFrequency == 0)
  {
    return;
  }
  D3D12_QUERY_HEAP_DESC heapDesc = {};
  heapDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
  heapDesc.Count = SwapChain::FRAME_COUNT * QUERIES_PER_FRAME;
  if (FAILED(m_device->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(&m_timestampHeap))))
  {
    m_timestampHeap.Reset();
    return;
  }
  const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_READBACK};
  D3D12_RESOURCE_DESC buffer = {};
  buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  buffer.Width = sizeof(std::uint64_t) * SwapChain::FRAME_COUNT * QUERIES_PER_FRAME;
  buffer.Height = 1;
  buffer.DepthOrArraySize = 1;
  buffer.MipLevels = 1;
  buffer.SampleDesc.Count = 1;
  buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                               IID_PPV_ARGS(&m_timestampReadback))))
  {
    m_timestampHeap.Reset();
  }
}

bool TerrainPipeline::EnsureTextures(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept
{
  if (_widthPixels == 0 || _heightPixels == 0 || _widthPixels > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
      _heightPixels > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION)
  {
    return false;
  }
  if (m_picture != nullptr && _widthPixels == m_widthPixels && _heightPixels == m_heightPixels)
  {
    return true;
  }
  if (m_picture != nullptr)
  {
    // The area may change its size with no change of the frame's, so a frame in flight may still read the old picture.
    m_graphics->WaitForIdle();
  }
  m_picture.Reset();
  m_pictureBytes = 0;
  m_drawnView.reset();

  const UINT shaderBytes = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  const UINT targetBytes = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  const auto make = [&](std::uint32_t _width, std::uint32_t _height, DXGI_FORMAT _format, UINT _view,
                        Microsoft::WRL::ComPtr<ID3D12Resource>& _outTexture, std::uint64_t& _outBytes)
  {
    const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = _width;
    desc.Height = _height;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = _format;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr,
                                                 IID_PPV_ARGS(&_outTexture))))
    {
      return false;
    }
    _outBytes = m_device->GetResourceAllocationInfo(0, 1, &desc).SizeInBytes;
    D3D12_CPU_DESCRIPTOR_HANDLE shader = m_shaderHeap->GetCPUDescriptorHandleForHeapStart();
    shader.ptr += static_cast<SIZE_T>(TABLE_VIEWS + _view) * shaderBytes;
    m_device->CreateShaderResourceView(_outTexture.Get(), nullptr, shader);
    D3D12_CPU_DESCRIPTOR_HANDLE target = m_targetHeap->GetCPUDescriptorHandleForHeapStart();
    target.ptr += static_cast<SIZE_T>(_view) * targetBytes;
    m_device->CreateRenderTargetView(_outTexture.Get(), nullptr, target);
    return true;
  };
  if (m_heights == nullptr && !make(MAP_SIDE_TEXELS, MAP_SIDE_TEXELS, HEIGHTS_FORMAT, TABLE_HEIGHTS, m_heights, m_heightsBytes))
  {
    return false;
  }
  if (!make(_widthPixels, _heightPixels, PICTURE_FORMAT, TABLE_PICTURE, m_picture, m_pictureBytes))
  {
    return false;
  }
  m_widthPixels = _widthPixels;
  m_heightPixels = _heightPixels;
  return true;
}

} // namespace NeuronClient
