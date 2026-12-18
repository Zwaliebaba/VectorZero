#include "pch.h"

#include "Renderer.h"

#include "CompiledShader/BackdropPS.h"
#include "CompiledShader/PlanetPS.h"
#include "CompiledShader/ShapePS.h"
#include "CompiledShader/ShapeVS.h"
#include "CompiledShader/StarPS.h"
#include "CompiledShader/TextPS.h"
#include "CompiledShader/TextVS.h"
#include "GraphicsDevice.h"
#include "PixMarkers.h"
#include "TextSystem.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>

namespace NeuronClient
{

namespace
{

constexpr UINT ROOT_CONSTANTS = 0;
constexpr UINT ROOT_INSTANCES = 1;
constexpr UINT ROOT_ATLAS = 2;
// The viewport, the time and a spare, then the view basis's right, up and toward, each padded to four
// (ADR-045), the padding of right and up holding where the view's axis meets the screen (D307), and toward's the
// distance of a near surface's eye from its body's centre (C-19). The
// basis starts at BASIS_CONSTANT_OFFSET, and is set again for a batch laid on another.
constexpr UINT ROOT_CONSTANT_COUNT = 16;
constexpr UINT BASIS_CONSTANT_OFFSET = 4;
constexpr UINT BASIS_CONSTANT_COUNT = 12;

[[nodiscard]] std::array<float, BASIS_CONSTANT_COUNT> BasisConstants(const ViewBasis& _basis) noexcept
{
  return {_basis.right[0],  _basis.right[1],  _basis.right[2],  _basis.axisOffsetPixels[0],
          _basis.up[0],     _basis.up[1],     _basis.up[2],     _basis.axisOffsetPixels[1],
          _basis.toward[0], _basis.toward[1], _basis.toward[2], _basis.bodyDistanceRadii};
}
constexpr UINT QUAD_VERTICES = 4;
constexpr std::uint64_t INSTANCE_ALIGNMENT = 256;
constexpr std::uint64_t CONSTANT_BUFFER_ALIGNMENT = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;

[[nodiscard]] constexpr std::uint64_t AlignUp(std::uint64_t _value, std::uint64_t _alignment) noexcept
{
  return (_value + _alignment - 1) & ~(_alignment - 1);
}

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

/// Copies _count instances into the frame's upload memory; nothing when there are none.
template <typename T>
[[nodiscard]] std::optional<D3D12_GPU_VIRTUAL_ADDRESS> Upload(UploadRing& _ring, const T* _instances, std::size_t _count) noexcept
{
  if (_count == 0)
  {
    return D3D12_GPU_VIRTUAL_ADDRESS{0};
  }
  const std::optional<UploadAllocation> allocation = _ring.Allocate(sizeof(T) * _count, INSTANCE_ALIGNMENT);
  if (!allocation.has_value())
  {
    return std::nullopt;
  }
  std::memcpy(allocation->cpu, _instances, sizeof(T) * _count);
  return allocation->gpu;
}

// The GPU events the draws are grouped under, one per pipeline family rather than one per batch, so
// that a capture reads as a handful of passes (ADR-046). A star's photosphere and its corona are one group.
constexpr std::array<const char*, 5> DRAW_GROUP_NAMES = {"Draw Backdrop", "Draw Surfaces", "Draw Stars", "Draw Shapes", "Draw Text"};

[[nodiscard]] constexpr std::size_t DrawGroup(BatchKind _kind) noexcept
{
  switch (_kind)
  {
  case BatchKind::Backdrop:
    return 0;
  case BatchKind::Surfaces:
    return 1;
  case BatchKind::Stars:
  case BatchKind::Coronas:
    return 2;
  case BatchKind::Text:
    return 4;
  default:
    return 3;
  }
}

} // namespace

bool Renderer::Create(GraphicsDevice& _device) noexcept
{
  m_device = _device.Device();
  return m_ring.Create(m_device) && CreateRootSignature() &&
         CreatePipeline(g_ShapeVS, sizeof(g_ShapeVS), g_ShapePS, sizeof(g_ShapePS), m_shapePipeline) &&
         CreatePipeline(g_ShapeVS, sizeof(g_ShapeVS), g_PlanetPS, sizeof(g_PlanetPS), m_planetPipeline, false, true) &&
         CreatePipeline(g_ShapeVS, sizeof(g_ShapeVS), g_StarPS, sizeof(g_StarPS), m_starPipeline, false, true) &&
         CreatePipeline(g_ShapeVS, sizeof(g_ShapeVS), g_StarPS, sizeof(g_StarPS), m_coronaPipeline, true, true) &&
         CreatePipeline(g_ShapeVS, sizeof(g_ShapeVS), g_BackdropPS, sizeof(g_BackdropPS), m_backdropPipeline) &&
         CreatePipeline(g_TextVS, sizeof(g_TextVS), g_TextPS, sizeof(g_TextPS), m_textPipeline) && CreateAtlas();
}

bool Renderer::CreateMeshes(GraphicsDevice& _device, const ModelTable& _table, bool _multisample, const TableMips* _mips)
{
  return m_meshes.Create(_device, _table, _multisample, _mips);
}

bool Renderer::Record(const FrameTarget& _frame, const DrawList& _draw, TextSystem& _text)
{
  const CpuScope cpuEvent("Renderer.Record");
  _text.Build(_draw.Texts(), m_glyphs, m_firstGlyph);

  // Everything the frame will upload, said before anything is: the one moment the ring may grow.
  std::uint64_t bytes = UploadRing::Reserve(sizeof(ShapeInstance) * _draw.Shapes().size(), INSTANCE_ALIGNMENT) +
                        UploadRing::Reserve(sizeof(GlyphInstance) * m_glyphs.size(), INSTANCE_ALIGNMENT);
  for (const GlyphUpload& upload : _text.Uploads())
  {
    const std::uint64_t pitch = AlignUp(upload.width, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT);
    bytes += UploadRing::Reserve(pitch * upload.height, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT);
  }
  if (m_meshes.Ready())
  {
    // A mesh pass's scene is a constant buffer (ADR-072), and its lights, their indices and views buffers (ADR-078).
    for (const MeshPass& pass : _draw.MeshPasses())
    {
      bytes += UploadRing::Reserve(sizeof(MeshScene), CONSTANT_BUFFER_ALIGNMENT) +
               MeshPipeline::ReserveBytes(pass.lightCount, pass.lightIndexCount);
    }
    m_meshes.BeginFrame(_frame.frameIndex);
  }
  if (!m_ring.BeginFrame(_frame.frameIndex, bytes))
  {
    return false;
  }

  ID3D12GraphicsCommandList* commandList = _frame.commandList;
  const GpuScope gpuEvent(commandList, "Renderer");
  {
    const GpuScope uploadEvent(commandList, "Glyph Upload");
    if (!UploadGlyphs(commandList, _text))
    {
      return false;
    }
  }
  const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> shapes = Upload(m_ring, _draw.Shapes().data(), _draw.Shapes().size());
  const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> glyphs = Upload(m_ring, m_glyphs.data(), m_glyphs.size());
  if (!shapes.has_value() || !glyphs.has_value())
  {
    return false;
  }
  TransitionAtlas(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

  const D3D12_VIEWPORT viewport = {0.0f, 0.0f, static_cast<float>(_frame.widthPixels), static_cast<float>(_frame.heightPixels), 0.0f, 1.0f};
  const D3D12_RECT scissor = {0, 0, static_cast<LONG>(_frame.widthPixels), static_cast<LONG>(_frame.heightPixels)};
  const std::array<float, BASIS_CONSTANT_COUNT> identity = BasisConstants(ViewBasis{});
  std::array<float, ROOT_CONSTANT_COUNT> constants = {viewport.Width, viewport.Height, 0.0f, 0.0f};
  std::copy(identity.begin(), identity.end(), constants.begin() + BASIS_CONSTANT_OFFSET);
  ID3D12DescriptorHeap* const heaps[] = {m_atlasHeap.Get()};

  commandList->SetGraphicsRootSignature(m_rootSignature.Get());
  commandList->SetDescriptorHeaps(1, heaps);
  commandList->SetGraphicsRootDescriptorTable(ROOT_ATLAS, m_atlasHeap->GetGPUDescriptorHandleForHeapStart());
  commandList->SetGraphicsRoot32BitConstants(ROOT_CONSTANTS, ROOT_CONSTANT_COUNT, constants.data(), 0);
  commandList->RSSetViewports(1, &viewport);
  commandList->RSSetScissorRects(1, &scissor);
  commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

  ID3D12PipelineState* bound = nullptr;
  std::size_t boundBasis = 0;
  bool boundLinear = false; // the frame begins on the back buffer's own view (SwapChain::BeginFrame)
  std::optional<GpuScope> drawEvent;
  std::size_t drawGroup = DRAW_GROUP_NAMES.size();
  for (const Batch& batch : _draw.Batches())
  {
    if (batch.kind == BatchKind::Meshes)
    {
      // Solids, by a pipeline of their own with a depth buffer (ADR-072). Without it they are not drawn.
      if (!m_meshes.Ready())
      {
        continue;
      }
      drawEvent.reset();
      drawEvent.emplace(commandList, "Draw Meshes");
      drawGroup = DRAW_GROUP_NAMES.size();
      for (std::size_t index = batch.first; index < batch.first + batch.count; ++index)
      {
        const MeshPass& pass = _draw.MeshPasses()[index];
        // The scene as the shaders read it: the look is the renderer's to add, in the star's fourth value.
        MeshScene shown = pass.scene;
        if (m_litRooms)
        {
          shown.starToward[3] = 1.0f;
        }
        const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> scene = Upload(m_ring, &shown, 1);
        if (scene.has_value())
        {
          m_meshes.Record(_frame, *scene, pass.scene.starToward, std::span(_draw.Meshes()).subspan(pass.first, pass.count),
                          std::span(_draw.MeshLights()).subspan(pass.firstLight, pass.lightCount),
                          std::span(_draw.MeshLightIndices()).subspan(pass.firstLightIndex, pass.lightIndexCount), pass.frame, m_ring);
        }
      }
      // The pass left the command list on its own root signature, heap, pipeline and topology. What the batches
      // after it need is set again, as it was before the first of them.
      const std::array<float, BASIS_CONSTANT_COUNT> basis = BasisConstants(_draw.BasisAt(boundBasis));
      commandList->SetGraphicsRootSignature(m_rootSignature.Get());
      commandList->SetDescriptorHeaps(1, heaps);
      commandList->SetGraphicsRootDescriptorTable(ROOT_ATLAS, m_atlasHeap->GetGPUDescriptorHandleForHeapStart());
      commandList->SetGraphicsRoot32BitConstants(ROOT_CONSTANTS, ROOT_CONSTANT_COUNT, constants.data(), 0);
      commandList->SetGraphicsRoot32BitConstants(ROOT_CONSTANTS, BASIS_CONSTANT_COUNT, basis.data(), BASIS_CONSTANT_OFFSET);
      commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
      commandList->RSSetViewports(1, &viewport);
      commandList->RSSetScissorRects(1, &scissor);
      bound = nullptr;
      boundLinear = false; // the pass leaves the back buffer's own view bound
      continue;
    }
    if (batch.basis != boundBasis)
    {
      const std::array<float, BASIS_CONSTANT_COUNT> basis = BasisConstants(_draw.BasisAt(batch.basis));
      commandList->SetGraphicsRoot32BitConstants(ROOT_CONSTANTS, BASIS_CONSTANT_COUNT, basis.data(), BASIS_CONSTANT_OFFSET);
      boundBasis = batch.basis;
    }
    ID3D12PipelineState* pipeline = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS address = 0;
    std::size_t count = 0;
    if (batch.kind != BatchKind::Text)
    {
      // A procedural surface is a shape instance drawn by the planets pipeline (ADR-041), and a star's
      // photosphere and corona are drawn by the stars pipeline and its additive twin (ADR-043).
      switch (batch.kind)
      {
      case BatchKind::Surfaces:
        pipeline = m_planetPipeline.Get();
        break;
      case BatchKind::Stars:
        pipeline = m_starPipeline.Get();
        break;
      case BatchKind::Coronas:
        pipeline = m_coronaPipeline.Get();
        break;
      case BatchKind::Backdrop:
        pipeline = m_backdropPipeline.Get();
        break;
      default:
        pipeline = m_shapePipeline.Get();
        break;
      }
      address = *shapes + sizeof(ShapeInstance) * batch.first;
      count = batch.count;
    }
    else
    {
      const std::size_t first = m_firstGlyph[batch.first];
      pipeline = m_textPipeline.Get();
      address = *glyphs + sizeof(GlyphInstance) * first;
      count = m_firstGlyph[batch.first + batch.count] - first;
    }
    if (count == 0)
    {
      continue;
    }
    if (const std::size_t group = DrawGroup(batch.kind); group != drawGroup)
    {
      // The group's event ends before the next one begins: reset, then emplace.
      drawEvent.reset();
      drawEvent.emplace(commandList, DRAW_GROUP_NAMES[group]);
      drawGroup = group;
    }
    // The 3D passes, the bodies and the star, give light, through the sRGB view; the interface gives display values,
    // through the buffer's own. The draws keep their order, so what lies over what is as before (C-25).
    const bool linear = batch.kind == BatchKind::Surfaces || batch.kind == BatchKind::Stars || batch.kind == BatchKind::Coronas;
    if (linear != boundLinear)
    {
      commandList->OMSetRenderTargets(1, linear ? &_frame.linearTarget : &_frame.renderTarget, FALSE, nullptr);
      boundLinear = linear;
    }
    if (pipeline != bound)
    {
      commandList->SetPipelineState(pipeline);
      bound = pipeline;
    }
    commandList->SetGraphicsRootShaderResourceView(ROOT_INSTANCES, address);
    commandList->DrawInstanced(QUAD_VERTICES, static_cast<UINT>(count), 0, 0);
  }
  return true;
}

bool Renderer::UploadGlyphs(ID3D12GraphicsCommandList* _commandList, const TextSystem& _text) noexcept
{
  if (_text.Uploads().empty())
  {
    return true;
  }
  TransitionAtlas(_commandList, D3D12_RESOURCE_STATE_COPY_DEST);

  D3D12_TEXTURE_COPY_LOCATION destination = {};
  destination.pResource = m_atlas.Get();
  destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  destination.SubresourceIndex = 0;

  for (const GlyphUpload& upload : _text.Uploads())
  {
    const std::uint64_t pitch = AlignUp(upload.width, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT);
    const std::optional<UploadAllocation> allocation = m_ring.Allocate(pitch * upload.height, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT);
    if (!allocation.has_value())
    {
      return false;
    }
    const std::uint8_t* source = _text.PendingPixels().data() + upload.firstByte;
    for (std::uint32_t row = 0; row < upload.height; ++row)
    {
      std::memcpy(allocation->cpu + pitch * row, source + static_cast<std::size_t>(upload.width) * row, upload.width);
    }

    D3D12_TEXTURE_COPY_LOCATION from = {};
    from.pResource = allocation->resource;
    from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    from.PlacedFootprint.Offset = allocation->offset;
    from.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8_UNORM;
    from.PlacedFootprint.Footprint.Width = upload.width;
    from.PlacedFootprint.Footprint.Height = upload.height;
    from.PlacedFootprint.Footprint.Depth = 1;
    from.PlacedFootprint.Footprint.RowPitch = static_cast<UINT>(pitch);
    _commandList->CopyTextureRegion(&destination, upload.slot.x, upload.slot.y, 0, &from, nullptr);
  }
  return true;
}

void Renderer::TransitionAtlas(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _state) noexcept
{
  if (m_atlasState == _state)
  {
    return;
  }
  const GpuScope event(_commandList, "Atlas Transition");
  const D3D12_RESOURCE_BARRIER barrier = Transition(m_atlas.Get(), m_atlasState, _state);
  _commandList->ResourceBarrier(1, &barrier);
  m_atlasState = _state;
}

bool Renderer::CreateRootSignature() noexcept
{
  D3D12_DESCRIPTOR_RANGE atlasRange = {};
  atlasRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
  atlasRange.NumDescriptors = 1;
  atlasRange.BaseShaderRegister = 1; // t1
  atlasRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

  std::array<D3D12_ROOT_PARAMETER, 3> parameters = {};
  parameters[ROOT_CONSTANTS].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  parameters[ROOT_CONSTANTS].Constants.ShaderRegister = 0; // b0
  parameters[ROOT_CONSTANTS].Constants.Num32BitValues = ROOT_CONSTANT_COUNT;
  // The pixel shaders read the time and the view basis (ADR-043, ADR-045), so the constants are seen by both stages.
  parameters[ROOT_CONSTANTS].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
  parameters[ROOT_INSTANCES].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
  parameters[ROOT_INSTANCES].Descriptor.ShaderRegister = 0; // t0
  parameters[ROOT_INSTANCES].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
  parameters[ROOT_ATLAS].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[ROOT_ATLAS].DescriptorTable.NumDescriptorRanges = 1;
  parameters[ROOT_ATLAS].DescriptorTable.pDescriptorRanges = &atlasRange;
  parameters[ROOT_ATLAS].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

  D3D12_ROOT_SIGNATURE_DESC desc = {};
  desc.NumParameters = static_cast<UINT>(parameters.size());
  desc.pParameters = parameters.data();
  desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS | D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
               D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;

  Microsoft::WRL::ComPtr<ID3DBlob> serialized;
  Microsoft::WRL::ComPtr<ID3DBlob> errors;
  if (FAILED(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &serialized, &errors)))
  {
    return false;
  }
  return SUCCEEDED(
    m_device->CreateRootSignature(0, serialized->GetBufferPointer(), serialized->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature)));
}

bool Renderer::CreatePipeline(const void* _vertexShader, std::size_t _vertexBytes, const void* _pixelShader, std::size_t _pixelBytes,
                              Microsoft::WRL::ComPtr<ID3D12PipelineState>& _outPipeline, bool _additive, bool _linear) noexcept
{
  // Every state is spelled out: several of D3D12's enums have no zero value, so a zeroed
  // description is not a default but an invalid one.

  // Premultiplied alpha: what is drawn covers what is behind it by its own alpha. Additive: what is
  // drawn is added to what is behind it, whose alpha stays as it was (the corona, ADR-043).
  const D3D12_RENDER_TARGET_BLEND_DESC blend = {
    .BlendEnable = TRUE,
    .LogicOpEnable = FALSE,
    .SrcBlend = D3D12_BLEND_ONE,
    .DestBlend = _additive ? D3D12_BLEND_ONE : D3D12_BLEND_INV_SRC_ALPHA,
    .BlendOp = D3D12_BLEND_OP_ADD,
    .SrcBlendAlpha = _additive ? D3D12_BLEND_ZERO : D3D12_BLEND_ONE,
    .DestBlendAlpha = _additive ? D3D12_BLEND_ONE : D3D12_BLEND_INV_SRC_ALPHA,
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
  const D3D12_DEPTH_STENCIL_DESC depthStencil = {
    .DepthEnable = FALSE,
    .DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO,
    .DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS,
    .StencilEnable = FALSE,
    .StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK,
    .StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK,
    .FrontFace = keep,
    .BackFace = keep,
  };

  const D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {
    .pRootSignature = m_rootSignature.Get(),
    .VS = {_vertexShader, _vertexBytes},
    .PS = {_pixelShader, _pixelBytes},
    .BlendState = {.AlphaToCoverageEnable = FALSE,
                   .IndependentBlendEnable = FALSE,
                   .RenderTarget = {blend, blend, blend, blend, blend, blend, blend, blend}},
    .SampleMask = UINT_MAX,
    .RasterizerState = rasterizer,
    .DepthStencilState = depthStencil,
    .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
    .NumRenderTargets = 1,
    .RTVFormats = {_linear ? SwapChain::LINEAR_TARGET_FORMAT : SwapChain::BACK_BUFFER_FORMAT},
    .SampleDesc = {1, 0},
  };
  return SUCCEEDED(m_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&_outPipeline)));
}

bool Renderer::CreateAtlas() noexcept
{
  const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  D3D12_RESOURCE_DESC desc = {};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  desc.Width = TextSystem::ATLAS_TEXELS;
  desc.Height = TextSystem::ATLAS_TEXELS;
  desc.DepthOrArraySize = 1;
  desc.MipLevels = 1;
  desc.Format = DXGI_FORMAT_R8_UNORM;
  desc.SampleDesc.Count = 1;
  desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  m_atlasState = D3D12_RESOURCE_STATE_COPY_DEST;
  if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, m_atlasState, nullptr, IID_PPV_ARGS(&m_atlas))))
  {
    return false;
  }

  D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
  heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
  heapDesc.NumDescriptors = 1;
  heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
  if (FAILED(m_device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_atlasHeap))))
  {
    return false;
  }

  D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
  view.Format = DXGI_FORMAT_R8_UNORM;
  view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  view.Texture2D.MipLevels = 1;
  m_device->CreateShaderResourceView(m_atlas.Get(), &view, m_atlasHeap->GetCPUDescriptorHandleForHeapStart());
  return true;
}

} // namespace NeuronClient
