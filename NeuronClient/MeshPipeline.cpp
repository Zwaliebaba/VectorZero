#include "pch.h"

#include "MeshPipeline.h"

#include "CompiledShader/MeshGlowPS.h"
#include "CompiledShader/MeshGlowVS.h"
#include "CompiledShader/MeshPS.h"
#include "CompiledShader/MeshResolvePS.h"
#include "CompiledShader/MeshResolveVS.h"
#include "CompiledShader/MeshShadowPS.h"
#include "CompiledShader/MeshShadowVS.h"
#include "CompiledShader/MeshStarShadowVS.h"
#include "CompiledShader/MeshVS.h"
#include "GraphicsDevice.h"
#include "PixMarkers.h"
#include "TextureMips.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <utility>

namespace NeuronClient
{

namespace
{

constexpr UINT ROOT_SCENE = 0;         // b0: the MeshScene, a constant buffer in upload memory
constexpr UINT ROOT_INSTANCE = 1;      // b1: the MeshInstance, as root constants
constexpr UINT ROOT_LIGHTS = 2;        // t1: the pass's lights, in upload memory
constexpr UINT ROOT_LIGHT_INDICES = 3; // t2: each instance's run of them
constexpr UINT ROOT_SHADOW_VIEWS = 4;  // t3: the lights' views
constexpr UINT ROOT_SHADOWS = 5;       // t4: the shadow array
constexpr UINT ROOT_PART = 6;          // t0, space2: every part's materials' looks, read by the instance's part
constexpr UINT ROOT_TEXTURES = 7;      // t0 to t17, space1: the part's images, three a material
constexpr UINT ROOT_STAR_MAP = 8;      // t8: the star's shadow map (D321)
constexpr UINT ROOT_STAR = 9;          // b3: the world to it and its texels' size, as root constants
constexpr UINT ROOT_PLATING = 10;      // t0 and t1, space3: the plating's colour and its normals (D457)
constexpr UINT ROOT_SAMPLES = 11;      // t0: the multisampled colour target, for the resolve
constexpr UINT INSTANCE_CONSTANT_COUNT = static_cast<UINT>(sizeof(MeshInstance) / sizeof(std::uint32_t));
// The lit pass's root signature's size in DWORDs: a root view takes two, a table one, a constant one; static samplers
// take none. At most 64 (ROOT_SIGNATURE_DWORDS, below).
constexpr UINT ROOT_VIEW_DWORDS = 2;
constexpr UINT RESOLVE_VERTICES = 3;
// A frame's first pass: its start, the end of its copies to the GPU (the first pass's alone), the end of the lamps' shadow
// maps, the end of the star's, and its end.
constexpr UINT QUERIES_PER_FRAME = 5;
// The shader-visible heap: the multisampled target's view, the shadow array's, the star's map's, the plating's two, the
// neutral textures' eighteen, then eighteen for each part with an image. There is no sampler heap: every sampler is static.
constexpr UINT HEAP_SAMPLES = 0;
constexpr UINT HEAP_SHADOWS = 1;
constexpr UINT HEAP_STAR = 2;
constexpr UINT HEAP_PLATING = 3;
constexpr UINT PLATING_COUNT = 2;
constexpr UINT HEAP_NEUTRAL = HEAP_PLATING + PLATING_COUNT;
// A part's images: three a material, for each of the six with a colour (ADR-079), t0 to t17 in space 1.
constexpr UINT IMAGE_COUNT = static_cast<UINT>(MODEL_SURFACE_COUNT * MODEL_SLOT_COUNT);
constexpr UINT HEAP_FIXED = HEAP_NEUTRAL + IMAGE_COUNT;
// Every image is filtered trilinearly and anisotropically, whatever its file's sampler asks (ADR-079), through one static
// sampler for each pair of wraps along u and v, s0 to s8 in space 1, at 3 x u's + v's.
constexpr UINT TEXTURE_ANISOTROPY = 8;
constexpr UINT WRAP_COUNT = 3;
constexpr UINT IMAGE_SAMPLER_COUNT = WRAP_COUNT * WRAP_COUNT;
// The pixel stage's samplers: the shadows' comparison and the images' nine. Resource binding tier 1, which feature level
// 11_0 hardware may be, allows 16 a stage.
constexpr UINT PIXEL_SAMPLER_COUNT = 1 + IMAGE_SAMPLER_COUNT;
constexpr UINT TIER_1_SAMPLERS_PER_STAGE = 16;
static_assert(PIXEL_SAMPLER_COUNT <= TIER_1_SAMPLERS_PER_STAGE, "the pixel shader's samplers must fit resource binding tier 1");
// The bits an image's wrap code takes in PartLook::wraps, and how many codes a word holds.
constexpr UINT WRAP_BITS = 4;
constexpr UINT WRAPS_PER_WORD = 32 / WRAP_BITS;
constexpr std::uint64_t BUFFER_ALIGNMENT = 256;

/// What a shadow view is drawn with (Shader/MeshShadowVS.hlsl): the world to the view, where the part stands, and the
/// light's place and reach.
struct ShadowConstants
{
  ClipTransform view = {};
  MeshTransform world = {};
  std::array<float, 4> light = {};
};
constexpr UINT SHADOW_CONSTANT_COUNT = static_cast<UINT>(sizeof(ShadowConstants) / sizeof(std::uint32_t));

/// What the lit pass reads of the star's map (Shader/MeshPS.hlsl, b3): the world to the map, a texel's metres along u and
/// v, the depth's range in metres, and 1 when there is a map.
struct StarConstants
{
  ClipTransform rows = {};
  std::array<float, 4> map = {0.0f, 0.0f, 1.0f, 0.0f};
};
constexpr UINT STAR_CONSTANT_COUNT = static_cast<UINT>(sizeof(StarConstants) / sizeof(std::uint32_t));
static_assert(STAR_CONSTANT_COUNT == 20, "the star's map's constants are 20 root constants");
// The lit pass's root signature's size: 5 root views, the instance's and the star's constants, and 5 tables, the shadow
// array's, the images', the star's map's, the plating's and the resolve's.
constexpr UINT ROOT_SIGNATURE_DWORDS = (5 * ROOT_VIEW_DWORDS) + INSTANCE_CONSTANT_COUNT + STAR_CONSTANT_COUNT + 5;
static_assert(ROOT_SIGNATURE_DWORDS == 51, "the lit pass's root signature is 51 DWORDs: change ADR-079 and D321's ADR when it changes");
static_assert(ROOT_SIGNATURE_DWORDS <= 64, "a root signature is at most 64 DWORDs");

// The bits of PartLook::images above the images': its plain walls take the plating, and that with its windows lit (D457).
constexpr std::uint32_t LOOK_PLATED = 1u << IMAGE_COUNT;
constexpr std::uint32_t LOOK_WINDOWS = 1u << (IMAGE_COUNT + 1);

/// How a part's materials look, as Shader/MeshPS.hlsl reads it from g_partLooks by the instance's part: each material's
/// emission factor times its strength, the fourth its normal map's scale; and which of its eighteen images it has, bit
/// 3 x material + slot. A part with none has no bit set, and is drawn as it was before images. And each image's wraps,
/// WrapCode's, WRAP_BITS an image, image i in wraps[i / WRAPS_PER_WORD]: the static sampler it is read through. Above the
/// images' bits, LOOK_PLATED: its plain walls take the plating; and LOOK_WINDOWS: with its windows lit (D457).
struct PartLook
{
  std::array<std::array<float, 4>, MODEL_SURFACE_COUNT> emission = {};
  std::uint32_t images = 0;
  std::array<std::uint32_t, 3> wraps = {};
};
static_assert(sizeof(PartLook) == 112, "PartLook is read by Shader/MeshPS.hlsl as a 112-byte structure");
static_assert(IMAGE_COUNT <= WRAPS_PER_WORD * PartLook{}.wraps.size(), "every image's wraps fit PartLook");
static_assert(SHADOW_CONSTANT_COUNT == 32, "a shadow view's constants are 32 root constants");

// What the multisampled colour target is cleared to: nothing, so that the resolve lays only the solids over the frame.
constexpr std::array<float, 4> CLEAR_COLOR = {0.0f, 0.0f, 0.0f, 0.0f};
constexpr float CLEAR_DEPTH = 1.0f;

[[nodiscard]] D3D12_RESOURCE_BARRIER Transition(ID3D12Resource* _resource, D3D12_RESOURCE_STATES _before,
                                                D3D12_RESOURCE_STATES _after) noexcept
{
  D3D12_RESOURCE_BARRIER barrier = {};
  barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
  barrier.Transition.pResource = _resource;
  barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  barrier.Transition.StateBefore = _before;
  barrier.Transition.StateAfter = _after;
  return barrier;
}

[[nodiscard]] D3D12_RESOURCE_DESC BufferDesc(std::uint64_t _bytes) noexcept
{
  D3D12_RESOURCE_DESC desc = {};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  desc.Width = _bytes;
  desc.Height = 1;
  desc.DepthOrArraySize = 1;
  desc.MipLevels = 1;
  desc.SampleDesc.Count = 1;
  desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  return desc;
}

[[nodiscard]] D3D12_RESOURCE_DESC TargetDesc(std::uint32_t _widthPixels, std::uint32_t _heightPixels, DXGI_FORMAT _format,
                                             std::uint32_t _samples, D3D12_RESOURCE_FLAGS _flags) noexcept
{
  D3D12_RESOURCE_DESC desc = {};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  desc.Width = _widthPixels;
  desc.Height = _heightPixels;
  desc.DepthOrArraySize = 1;
  desc.MipLevels = 1;
  desc.Format = _format;
  desc.SampleDesc.Count = _samples;
  desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  desc.Flags = _flags;
  return desc;
}

[[nodiscard]] Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> MakeHeap(ID3D12Device* _device, D3D12_DESCRIPTOR_HEAP_TYPE _type,
                                                                    D3D12_DESCRIPTOR_HEAP_FLAGS _flags, UINT _count = 1) noexcept
{
  D3D12_DESCRIPTOR_HEAP_DESC desc = {};
  desc.Type = _type;
  desc.NumDescriptors = _count;
  desc.Flags = _flags;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heap;
  if (FAILED(_device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap))))
  {
    heap.Reset();
  }
  return heap;
}

/// _values copied into _ring at the buffer alignment, or a single zeroed element when there are none, so that a root view
/// always names memory; nothing when the ring has no room.
template <typename T>
[[nodiscard]] std::optional<D3D12_GPU_VIRTUAL_ADDRESS> UploadAtLeastOne(UploadRing& _ring, std::span<const T> _values) noexcept
{
  const std::size_t count = std::max<std::size_t>(_values.size(), 1);
  const std::optional<UploadAllocation> allocation = _ring.Allocate(sizeof(T) * count, BUFFER_ALIGNMENT);
  if (!allocation.has_value())
  {
    return std::nullopt;
  }
  if (_values.empty())
  {
    std::memset(allocation->cpu, 0, sizeof(T));
  }
  else
  {
    std::memcpy(allocation->cpu, _values.data(), sizeof(T) * _values.size());
  }
  return allocation->gpu;
}

[[nodiscard]] D3D12_TEXTURE_ADDRESS_MODE AddressOf(ModelWrap _wrap) noexcept
{
  switch (_wrap)
  {
  case ModelWrap::Clamp:
    return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
  case ModelWrap::Mirror:
    return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
  case ModelWrap::Repeat:
    break;
  }
  return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
}

/// Which of the images' static samplers reads an image that wraps so: 3 x u's + v's.
[[nodiscard]] std::uint32_t WrapCode(const std::array<ModelWrap, 2>& _wrap) noexcept
{
  return (static_cast<std::uint32_t>(_wrap[0]) * WRAP_COUNT) + static_cast<std::uint32_t>(_wrap[1]);
}

/// The images' static sampler _code, s_code in space 1.
[[nodiscard]] D3D12_STATIC_SAMPLER_DESC ImageSampler(UINT _code) noexcept
{
  return {
    .Filter = D3D12_FILTER_ANISOTROPIC,
    .AddressU = AddressOf(static_cast<ModelWrap>(_code / WRAP_COUNT)),
    .AddressV = AddressOf(static_cast<ModelWrap>(_code % WRAP_COUNT)),
    .AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
    .MipLODBias = 0.0f,
    .MaxAnisotropy = TEXTURE_ANISOTROPY,
    .ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER,
    .BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK,
    .MinLOD = 0.0f,
    .MaxLOD = D3D12_FLOAT32_MAX,
    .ShaderRegister = _code,
    .RegisterSpace = 1,
    .ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL,
  };
}

/// How many mipmaps an image of _width by _height has, its own among them, to 1 x 1 (TextureMips.h).
[[nodiscard]] UINT MipCount(std::uint32_t _width, std::uint32_t _height) noexcept
{
  UINT count = 1;
  for (std::uint32_t side = std::max(_width, _height); side > 1; side /= 2)
  {
    ++count;
  }
  return count;
}

} // namespace

std::uint64_t MeshPipeline::ReserveBytes(std::size_t _lightCount, std::size_t _lightIndexCount) noexcept
{
  // A point light has six views; at least one element of each, as UploadAtLeastOne takes.
  const std::size_t lights = std::max<std::size_t>(_lightCount, 1);
  return UploadRing::Reserve(sizeof(MeshLight) * lights, BUFFER_ALIGNMENT) +
         UploadRing::Reserve(sizeof(std::uint32_t) * std::max<std::size_t>(_lightIndexCount, 1), BUFFER_ALIGNMENT) +
         UploadRing::Reserve(sizeof(ClipTransform) * lights * 6, BUFFER_ALIGNMENT);
}

bool MeshPipeline::Create(GraphicsDevice& _device, const ModelTable& _table, bool _multisample, const TableMips* _mips)
{
  // Made again, for another table (the measure of textures, ADR-079): once the GPU has finished with the old one, every
  // target, map and texture goes, and the new heaps' views are made afresh.
  if (m_graphics != nullptr)
  {
    m_graphics->WaitForIdle();
  }
  m_depth.Reset();
  m_color.Reset();
  m_widthPixels = 0;
  m_heightPixels = 0;
  m_shadows.Reset();
  m_shadowBytes = 0;
  m_shadowCache.Resize(0);
  m_starShadow.Reset();
  m_starKey.reset();
  m_starView = {};
  m_timestampsWritten = {};
  m_uploadTimed = {};
  m_uploadGpuMilliseconds.reset();
  m_graphics = &_device;
  m_device = _device.Device();
  m_multisample = false;
  if (_multisample)
  {
    // Four samples of the sRGB view's format, which the pass lights through (C-25), is asked of every device at the
    // game's feature level; ask all the same.
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS levels = {};
    levels.Format = SwapChain::LINEAR_TARGET_FORMAT;
    levels.SampleCount = SAMPLE_COUNT;
    levels.Flags = D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE;
    m_multisample = SUCCEEDED(m_device->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &levels, sizeof(levels))) &&
                    levels.NumQualityLevels > 0;
  }
  m_parts = _table.parts;
  m_createCost = {};
  // Each step timed for the startup timeline; CreateTextures times its mipmaps apart from the rest of it.
  const auto timed = [](double& _milliseconds, auto&& _step)
  {
    const auto started = std::chrono::steady_clock::now();
    const bool made = _step();
    _milliseconds += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    return made;
  };
  if (!timed(m_createCost.pipelineMilliseconds, [this] { return CreateRootSignatures(); }) ||
      !timed(m_createCost.uploadMilliseconds, [this, &_table] { return CreateGeometry(_table); }) ||
      !timed(m_createCost.uploadMilliseconds, [this, &_table, _mips] { return CreateTextures(_table, _mips); }) ||
      !timed(m_createCost.otherMilliseconds, [this] { return CreateHeaps() && CreateStarShadow(); }) ||
      !timed(m_createCost.pipelineMilliseconds, [this] { return CreatePipelines(); }))
  {
    m_pipeline.Reset();
    return false;
  }
  timed(m_createCost.otherMilliseconds,
        [this, &_device]
        {
          CreateTimestamps(_device);
          return true;
        });
  m_createCost.uploadMilliseconds -= m_createCost.mipMilliseconds;
  return true;
}

void MeshPipeline::BeginFrame(std::uint32_t _frameIndex) noexcept
{
  m_timedThisFrame = false;
  // The upload buffer goes once every frame that could still be copying from it has been waited for.
  if (m_geometryUploaded && m_staging != nullptr)
  {
    ++m_framesSinceUpload;
    if (m_framesSinceUpload > SwapChain::FRAME_COUNT)
    {
      m_staging.Reset();
      m_textureStaging.Reset();
      m_textureCopies.clear();
    }
  }
  if (_frameIndex >= SwapChain::FRAME_COUNT || !m_timestampsWritten[_frameIndex] || m_timestampReadback == nullptr)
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

  const auto milliseconds = [this](std::uint64_t _from, std::uint64_t _to)
  { return static_cast<double>(_to - _from) * 1000.0 / static_cast<double>(m_timestampFrequency); };
  if (std::is_sorted(ticks.begin(), ticks.end()))
  {
    if (m_uploadTimed[_frameIndex])
    {
      m_uploadGpuMilliseconds = milliseconds(ticks[0], ticks[1]);
    }
    m_lastShadowGpuMilliseconds = milliseconds(ticks[1], ticks[2]);
    m_lastStarShadowGpuMilliseconds = milliseconds(ticks[2], ticks[3]);
    m_lastLitGpuMilliseconds = milliseconds(ticks[3], ticks[4]);
    m_lastGpuMilliseconds = milliseconds(ticks[1], ticks[4]);
  }
  m_uploadTimed[_frameIndex] = false;
}

void MeshPipeline::Record(const FrameTarget& _frame, D3D12_GPU_VIRTUAL_ADDRESS _sceneConstants, const std::array<float, 4>& _starToward,
                          std::span<const MeshInstance> _instances, std::span<const MeshLight> _lights,
                          std::span<const std::uint32_t> _lightIndices, const MeshTransform& _stationFrame, UploadRing& _ring)
{
  if (!Ready() || _frame.frameIndex >= SwapChain::FRAME_COUNT || !EnsureTargets(_frame.widthPixels, _frame.heightPixels))
  {
    return;
  }
  ID3D12GraphicsCommandList* commandList = _frame.commandList;

  // Only the frame's first pass is timed: its start, the end of its copies, the end of its shadow maps, and its end.
  const bool timed = m_timestampHeap != nullptr && !m_timedThisFrame;
  const UINT firstQuery = _frame.frameIndex * QUERIES_PER_FRAME;
  if (timed)
  {
    commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery);
  }
  const bool uploaded = UploadGeometry(commandList);
  if (timed)
  {
    commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery + 1);
  }

  // The lamps' lights' maps, made where their keys are new (ADR-078), before the lit pass reads them.
  m_lights.assign(_lights.begin(), _lights.end());
  {
    const GpuScope shadowEvent(commandList, "Mesh Shadows");
    RecordShadows(commandList, _instances);
  }
  if (timed)
  {
    commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery + 2);
  }
  // The star's map (D321), made when the star's direction in the station's space or what it falls on changes.
  {
    const GpuScope starEvent(commandList, "Mesh Star Shadow");
    RecordStarShadow(commandList, _instances, MeshStarInStation(_starToward, _stationFrame));
  }
  if (timed)
  {
    commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery + 3);
  }
  // The lit pass reads the lights and their views from the world: the station's space carried by its frame.
  const MeshTransform fromWorld = MeshRigidInverse(_stationFrame);
  m_worldLights.clear();
  m_worldLights.reserve(m_lights.size());
  for (const MeshLight& light : m_lights)
  {
    m_worldLights.push_back(MeshLightAt(light, _stationFrame));
  }
  m_worldViews.clear();
  m_worldViews.reserve(m_views.size());
  for (const ClipTransform& view : m_views)
  {
    m_worldViews.push_back(MeshClipAfter(fromWorld, view));
  }
  const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> lights = UploadAtLeastOne(_ring, std::span<const MeshLight>(m_worldLights));
  const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> lightIndices = UploadAtLeastOne(_ring, _lightIndices);
  const std::optional<D3D12_GPU_VIRTUAL_ADDRESS> views = UploadAtLeastOne(_ring, std::span<const ClipTransform>(m_worldViews));
  if (!lights.has_value() || !lightIndices.has_value() || !views.has_value())
  {
    return;
  }

  const D3D12_VIEWPORT viewport = {0.0f, 0.0f, static_cast<float>(_frame.widthPixels), static_cast<float>(_frame.heightPixels), 0.0f, 1.0f};
  const D3D12_RECT scissor = {0, 0, static_cast<LONG>(_frame.widthPixels), static_cast<LONG>(_frame.heightPixels)};
  commandList->RSSetViewports(1, &viewport);
  commandList->RSSetScissorRects(1, &scissor);

  const D3D12_CPU_DESCRIPTOR_HANDLE depth = m_depthHeap->GetCPUDescriptorHandleForHeapStart();
  // The pass gives light, so it draws through the back buffer's sRGB view, which encodes it as it is written (C-25).
  D3D12_CPU_DESCRIPTOR_HANDLE target = _frame.linearTarget;
  commandList->SetGraphicsRootSignature(m_rootSignature.Get());
  // Every table is set before anything is drawn, so that no draw meets a root parameter that was never set.
  ID3D12DescriptorHeap* const heaps[] = {m_shaderHeap.Get()};
  commandList->SetDescriptorHeaps(1, heaps);
  const D3D12_GPU_DESCRIPTOR_HANDLE shaderTable = m_shaderHeap->GetGPUDescriptorHandleForHeapStart();
  const auto viewsAt = [&](UINT _index)
  { return D3D12_GPU_DESCRIPTOR_HANDLE{shaderTable.ptr + static_cast<UINT64>(_index) * m_shaderDescriptorBytes}; };
  commandList->SetGraphicsRootDescriptorTable(ROOT_SHADOWS, viewsAt(HEAP_SHADOWS));
  commandList->SetGraphicsRootShaderResourceView(ROOT_PART, m_looks->GetGPUVirtualAddress());
  commandList->SetGraphicsRootDescriptorTable(ROOT_TEXTURES, viewsAt(HEAP_NEUTRAL));
  commandList->SetGraphicsRootDescriptorTable(ROOT_PLATING, viewsAt(HEAP_PLATING));
  // The star's map, seen from the world as the lamps' are.
  StarConstants star;
  if (m_starView.valid)
  {
    star.rows = MeshClipAfter(fromWorld, m_starView.clip);
    star.map = {m_starView.texelMeters[0], m_starView.texelMeters[1], m_starView.depthMeters, 1.0f};
  }
  commandList->SetGraphicsRoot32BitConstants(ROOT_STAR, STAR_CONSTANT_COUNT, &star, 0);
  commandList->SetGraphicsRootDescriptorTable(ROOT_STAR_MAP, viewsAt(HEAP_STAR));
  if (m_multisample)
  {
    target = m_colorTargetHeap->GetCPUDescriptorHandleForHeapStart();
    if (m_colorState != D3D12_RESOURCE_STATE_RENDER_TARGET)
    {
      const D3D12_RESOURCE_BARRIER toTarget = Transition(m_color.Get(), m_colorState, D3D12_RESOURCE_STATE_RENDER_TARGET);
      commandList->ResourceBarrier(1, &toTarget);
      m_colorState = D3D12_RESOURCE_STATE_RENDER_TARGET;
    }
    commandList->ClearRenderTargetView(target, CLEAR_COLOR.data(), 0, nullptr);
    commandList->SetGraphicsRootDescriptorTable(ROOT_SAMPLES, shaderTable);
  }
  commandList->ClearDepthStencilView(depth, D3D12_CLEAR_FLAG_DEPTH, CLEAR_DEPTH, 0, 0, nullptr);
  commandList->OMSetRenderTargets(1, &target, FALSE, &depth);

  commandList->SetPipelineState(m_pipeline.Get());
  commandList->SetGraphicsRootConstantBufferView(ROOT_SCENE, _sceneConstants);
  commandList->SetGraphicsRootShaderResourceView(ROOT_LIGHTS, *lights);
  commandList->SetGraphicsRootShaderResourceView(ROOT_LIGHT_INDICES, *lightIndices);
  commandList->SetGraphicsRootShaderResourceView(ROOT_SHADOW_VIEWS, *views);
  commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  commandList->IASetVertexBuffers(0, 1, &m_vertexView);
  commandList->IASetIndexBuffer(&m_indexView);
  // Depth first, where it was asked for: every solid's depth, and then the lit pass shades a pixel's nearest surface
  // alone. Without it a surface is lit in full and then covered by a nearer one drawn after it.
  if (m_depthPipeline != nullptr)
  {
    const GpuScope depthEvent(commandList, "Mesh Depth");
    commandList->SetPipelineState(m_depthPipeline.Get());
    commandList->OMSetRenderTargets(0, nullptr, FALSE, &depth);
    for (const MeshInstance& instance : _instances)
    {
      if (instance.part >= m_parts.size() || m_parts[instance.part].glow)
      {
        continue;
      }
      const ModelPart& part = m_parts[instance.part];
      MeshInstance placed = instance;
      placed.world = MeshThen(instance.world, _stationFrame);
      commandList->SetGraphicsRoot32BitConstants(ROOT_INSTANCE, INSTANCE_CONSTANT_COUNT, &placed, 0);
      commandList->DrawIndexedInstanced(part.indexCount, 1, part.firstIndex, part.baseVertex, 0);
    }
    commandList->OMSetRenderTargets(1, &target, FALSE, &depth);
    commandList->SetPipelineState(m_shadedOncePipeline.Get());
  }
  // The solids first, then the glow over them: it is tested against their depth and is light added, so it is drawn
  // once every solid has written its depth.
  bool glowing = false;
  for (const bool glow : {false, true})
  {
    for (const MeshInstance& instance : _instances)
    {
      if (instance.part >= m_parts.size() || m_parts[instance.part].glow != glow)
      {
        continue;
      }
      if (glow && !glowing)
      {
        commandList->SetPipelineState(m_glowPipeline.Get());
        glowing = true;
      }
      const ModelPart& part = m_parts[instance.part];
      MeshInstance placed = instance;
      placed.world = MeshThen(instance.world, _stationFrame);
      placed.lightCount = static_cast<std::uint16_t>(std::min<std::uint32_t>(instance.lightCount, m_lightsPerPart)); // strongest first
      commandList->SetGraphicsRoot32BitConstants(ROOT_INSTANCE, INSTANCE_CONSTANT_COUNT, &placed, 0);
      // A part's images, or the neutral ones, which no material takes.
      const PartTextures& textures = m_partTextures[instance.part];
      commandList->SetGraphicsRootDescriptorTable(ROOT_TEXTURES, viewsAt(textures.views));
      commandList->DrawIndexedInstanced(part.indexCount, 1, part.firstIndex, part.baseVertex, 0);
    }
  }

  commandList->OMSetRenderTargets(1, &_frame.linearTarget, FALSE, nullptr);
  if (m_multisample)
  {
    const GpuScope resolveEvent(commandList, "Mesh Resolve");
    const D3D12_RESOURCE_BARRIER toSamples = Transition(m_color.Get(), m_colorState, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commandList->ResourceBarrier(1, &toSamples);
    m_colorState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    commandList->SetPipelineState(m_resolvePipeline.Get());
    commandList->DrawInstanced(RESOLVE_VERTICES, 1, 0, 0);
  }
  // The interface after the pass draws display values through the buffer's own view.
  commandList->OMSetRenderTargets(1, &_frame.renderTarget, FALSE, nullptr);

  if (timed)
  {
    commandList->EndQuery(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery + 4);
    commandList->ResolveQueryData(m_timestampHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery, QUERIES_PER_FRAME,
                                  m_timestampReadback.Get(), static_cast<UINT64>(firstQuery) * sizeof(std::uint64_t));
    m_timestampsWritten[_frame.frameIndex] = true;
    m_uploadTimed[_frame.frameIndex] = uploaded;
    m_timedThisFrame = true;
  }
}

bool MeshPipeline::CreateRootSignatures() noexcept
{
  const auto serialize = [this](const D3D12_ROOT_SIGNATURE_DESC& _desc, Microsoft::WRL::ComPtr<ID3D12RootSignature>& _outSignature)
  {
    Microsoft::WRL::ComPtr<ID3DBlob> serialized;
    Microsoft::WRL::ComPtr<ID3DBlob> errors;
    if (FAILED(D3D12SerializeRootSignature(&_desc, D3D_ROOT_SIGNATURE_VERSION_1, &serialized, &errors)))
    {
      return false;
    }
    return SUCCEEDED(
      m_device->CreateRootSignature(0, serialized->GetBufferPointer(), serialized->GetBufferSize(), IID_PPV_ARGS(&_outSignature)));
  };

  D3D12_DESCRIPTOR_RANGE samplesRange = {};
  samplesRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
  samplesRange.NumDescriptors = 1;
  samplesRange.BaseShaderRegister = 0; // t0
  samplesRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
  D3D12_DESCRIPTOR_RANGE shadowsRange = samplesRange;
  shadowsRange.BaseShaderRegister = 4; // t4
  D3D12_DESCRIPTOR_RANGE texturesRange = samplesRange;
  texturesRange.NumDescriptors = IMAGE_COUNT;
  texturesRange.BaseShaderRegister = 0; // t0 to t17, space 1
  texturesRange.RegisterSpace = 1;
  D3D12_DESCRIPTOR_RANGE starRange = samplesRange;
  starRange.BaseShaderRegister = 8; // t8
  D3D12_DESCRIPTOR_RANGE platingRange = samplesRange;
  platingRange.NumDescriptors = PLATING_COUNT;
  platingRange.RegisterSpace = 3; // t0 and t1, space 3

  std::array<D3D12_ROOT_PARAMETER, 12> parameters = {};
  parameters[ROOT_SCENE].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
  parameters[ROOT_SCENE].Descriptor.ShaderRegister = 0; // b0
  parameters[ROOT_SCENE].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
  parameters[ROOT_INSTANCE].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  parameters[ROOT_INSTANCE].Constants.ShaderRegister = 1; // b1
  parameters[ROOT_INSTANCE].Constants.Num32BitValues = INSTANCE_CONSTANT_COUNT;
  parameters[ROOT_INSTANCE].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
  for (const auto& [parameter, reg] : {std::pair<UINT, UINT>{ROOT_LIGHTS, 1}, {ROOT_LIGHT_INDICES, 2}, {ROOT_SHADOW_VIEWS, 3}})
  {
    parameters[parameter].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
    parameters[parameter].Descriptor.ShaderRegister = reg; // t1, t2, t3
    parameters[parameter].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  }
  parameters[ROOT_SHADOWS].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[ROOT_SHADOWS].DescriptorTable.NumDescriptorRanges = 1;
  parameters[ROOT_SHADOWS].DescriptorTable.pDescriptorRanges = &shadowsRange;
  parameters[ROOT_SHADOWS].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_PART].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
  parameters[ROOT_PART].Descriptor.ShaderRegister = 0; // t0, space 2
  parameters[ROOT_PART].Descriptor.RegisterSpace = 2;
  parameters[ROOT_PART].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_TEXTURES].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[ROOT_TEXTURES].DescriptorTable.NumDescriptorRanges = 1;
  parameters[ROOT_TEXTURES].DescriptorTable.pDescriptorRanges = &texturesRange;
  parameters[ROOT_TEXTURES].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_STAR_MAP].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[ROOT_STAR_MAP].DescriptorTable.NumDescriptorRanges = 1;
  parameters[ROOT_STAR_MAP].DescriptorTable.pDescriptorRanges = &starRange;
  parameters[ROOT_STAR_MAP].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_STAR].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  parameters[ROOT_STAR].Constants.ShaderRegister = 3; // b3
  parameters[ROOT_STAR].Constants.Num32BitValues = STAR_CONSTANT_COUNT;
  parameters[ROOT_STAR].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_PLATING].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[ROOT_PLATING].DescriptorTable.NumDescriptorRanges = 1;
  parameters[ROOT_PLATING].DescriptorTable.pDescriptorRanges = &platingRange;
  parameters[ROOT_PLATING].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[ROOT_SAMPLES].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[ROOT_SAMPLES].DescriptorTable.NumDescriptorRanges = 1;
  parameters[ROOT_SAMPLES].DescriptorTable.pDescriptorRanges = &samplesRange;
  parameters[ROOT_SAMPLES].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

  // The shadow maps are compared, filtered between texels (PCF); outside a map, as at its far end, is lit. Then the
  // images' nine.
  const D3D12_STATIC_SAMPLER_DESC shadowSampler = {
    .Filter = D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT,
    .AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER,
    .AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER,
    .AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
    .MipLODBias = 0.0f,
    .MaxAnisotropy = 1,
    .ComparisonFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL,
    .BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE,
    .MinLOD = 0.0f,
    .MaxLOD = 0.0f,
    .ShaderRegister = 0, // s0
    .RegisterSpace = 0,
    .ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL,
  };
  static_assert(PIXEL_SAMPLER_COUNT == 10, "the shadows' sampler and the images' nine, as Shader/MeshPS.hlsl names them");
  const std::array<D3D12_STATIC_SAMPLER_DESC, PIXEL_SAMPLER_COUNT> samplers = {
    shadowSampler,   ImageSampler(0), ImageSampler(1), ImageSampler(2), ImageSampler(3),
    ImageSampler(4), ImageSampler(5), ImageSampler(6), ImageSampler(7), ImageSampler(8),
  };

  D3D12_ROOT_SIGNATURE_DESC desc = {};
  // Without multisampling there is no resolve, and so no table for it.
  desc.NumParameters = m_multisample ? static_cast<UINT>(parameters.size()) : ROOT_SAMPLES;
  desc.pParameters = parameters.data();
  desc.NumStaticSamplers = static_cast<UINT>(samplers.size());
  desc.pStaticSamplers = samplers.data();
  desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT | D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
               D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS | D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;
  if (!serialize(desc, m_rootSignature))
  {
    return false;
  }

  // A shadow view's: its constants alone (Shader/MeshShadowVS.hlsl).
  D3D12_ROOT_PARAMETER shadowConstants = {};
  shadowConstants.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  shadowConstants.Constants.ShaderRegister = 0; // b0
  shadowConstants.Constants.Num32BitValues = SHADOW_CONSTANT_COUNT;
  shadowConstants.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
  D3D12_ROOT_SIGNATURE_DESC shadowDesc = {};
  shadowDesc.NumParameters = 1;
  shadowDesc.pParameters = &shadowConstants;
  shadowDesc.Flags = desc.Flags;
  return serialize(shadowDesc, m_shadowRootSignature);
}

bool MeshPipeline::CreatePipelines() noexcept
{
  // Every state is spelled out, as in Renderer.cpp: a zeroed description is not a default but an invalid one.
  const D3D12_RENDER_TARGET_BLEND_DESC opaque = {
    .BlendEnable = FALSE,
    .LogicOpEnable = FALSE,
    .SrcBlend = D3D12_BLEND_ONE,
    .DestBlend = D3D12_BLEND_ZERO,
    .BlendOp = D3D12_BLEND_OP_ADD,
    .SrcBlendAlpha = D3D12_BLEND_ONE,
    .DestBlendAlpha = D3D12_BLEND_ZERO,
    .BlendOpAlpha = D3D12_BLEND_OP_ADD,
    .LogicOp = D3D12_LOGIC_OP_NOOP,
    .RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL,
  };
  // Premultiplied alpha, for the resolve: the mean of a pixel's samples covers the frame by its own alpha.
  const D3D12_RENDER_TARGET_BLEND_DESC over = {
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
  // The table's conventions are glTF's: a front face is counter-clockwise, and the back of a closed part is not drawn.
  const D3D12_RASTERIZER_DESC solid = {
    .FillMode = D3D12_FILL_MODE_SOLID,
    .CullMode = D3D12_CULL_MODE_BACK,
    .FrontCounterClockwise = TRUE,
    .DepthBias = D3D12_DEFAULT_DEPTH_BIAS,
    .DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP,
    .SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS,
    .DepthClipEnable = TRUE,
    .MultisampleEnable = m_multisample ? TRUE : FALSE,
    .AntialiasedLineEnable = FALSE,
    .ForcedSampleCount = 0,
    .ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF,
  };
  // Light added over what is drawn, and the alpha left as it is: in the target of four samples, which the resolve
  // lays over the frame by its alpha, the glow is then added to the frame wherever no solid covers it.
  const D3D12_RENDER_TARGET_BLEND_DESC added = {
    .BlendEnable = TRUE,
    .LogicOpEnable = FALSE,
    .SrcBlend = D3D12_BLEND_ONE,
    .DestBlend = D3D12_BLEND_ONE,
    .BlendOp = D3D12_BLEND_OP_ADD,
    .SrcBlendAlpha = D3D12_BLEND_ZERO,
    .DestBlendAlpha = D3D12_BLEND_ONE,
    .BlendOpAlpha = D3D12_BLEND_OP_ADD,
    .LogicOp = D3D12_LOGIC_OP_NOOP,
    .RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL,
  };
  // A thin shell is seen from either side, and the far wall's light reaches the eye where no solid hides it.
  D3D12_RASTERIZER_DESC bothSides = solid;
  bothSides.CullMode = D3D12_CULL_MODE_NONE;
  D3D12_RASTERIZER_DESC flat = solid;
  flat.CullMode = D3D12_CULL_MODE_NONE;
  flat.MultisampleEnable = FALSE;
  const D3D12_DEPTH_STENCILOP_DESC keep = {
    .StencilFailOp = D3D12_STENCIL_OP_KEEP,
    .StencilDepthFailOp = D3D12_STENCIL_OP_KEEP,
    .StencilPassOp = D3D12_STENCIL_OP_KEEP,
    .StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS,
  };
  const D3D12_DEPTH_STENCIL_DESC nearest = {
    .DepthEnable = TRUE,
    .DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL,
    .DepthFunc = D3D12_COMPARISON_FUNC_LESS,
    .StencilEnable = FALSE,
    .StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK,
    .StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK,
    .FrontFace = keep,
    .BackFace = keep,
  };
  // Behind a solid the glow is hidden, and it writes no depth: it is never a surface.
  D3D12_DEPTH_STENCIL_DESC seenOnly = nearest;
  seenOnly.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
  D3D12_DEPTH_STENCIL_DESC noDepth = nearest;
  noDepth.DepthEnable = FALSE;
  noDepth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
  noDepth.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;

  // The vertex is the table's record as it lies (ModelVertex): 52 bytes. The glow's vertex shader reads the first three.
  const std::array<D3D12_INPUT_ELEMENT_DESC, 5> layout = {{
    {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, static_cast<UINT>(offsetof(ModelVertex, position)),
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, static_cast<UINT>(offsetof(ModelVertex, normal)),
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"MATERIAL", 0, DXGI_FORMAT_R32_UINT, 0, static_cast<UINT>(offsetof(ModelVertex, material)), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
     0},
    {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, static_cast<UINT>(offsetof(ModelVertex, uv)), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
     0},
    {"TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, static_cast<UINT>(offsetof(ModelVertex, tangent)),
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
  }};

  const D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {
    .pRootSignature = m_rootSignature.Get(),
    .VS = {g_MeshVS, sizeof(g_MeshVS)},
    .PS = {g_MeshPS, sizeof(g_MeshPS)},
    .BlendState = {.AlphaToCoverageEnable = FALSE,
                   .IndependentBlendEnable = FALSE,
                   .RenderTarget = {opaque, opaque, opaque, opaque, opaque, opaque, opaque, opaque}},
    .SampleMask = UINT_MAX,
    .RasterizerState = solid,
    .DepthStencilState = nearest,
    .InputLayout = {layout.data(), static_cast<UINT>(layout.size())},
    .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
    .NumRenderTargets = 1,
    .RTVFormats = {SwapChain::LINEAR_TARGET_FORMAT},
    .DSVFormat = DEPTH_FORMAT,
    .SampleDesc = {m_multisample ? SAMPLE_COUNT : 1, 0},
  };
  if (FAILED(m_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_pipeline))))
  {
    return false;
  }
  // Depth first (ADR-072): the solids once with the lit pass's own vertex shader and no pixel shader or target, which
  // leaves each pixel its nearest depth; then the lit pass where a fragment's depth is that depth, writing none. The
  // two give one depth to one fragment, since they run one vertex shader on one vertex.
  m_depthPipeline.Reset();
  m_shadedOncePipeline.Reset();
  if (m_depthFirst)
  {
    D3D12_GRAPHICS_PIPELINE_STATE_DESC depthOnly = desc;
    depthOnly.PS = {nullptr, 0};
    depthOnly.NumRenderTargets = 0;
    depthOnly.RTVFormats[0] = DXGI_FORMAT_UNKNOWN;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC shadedOnce = desc;
    shadedOnce.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    shadedOnce.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_EQUAL;
    if (FAILED(m_device->CreateGraphicsPipelineState(&depthOnly, IID_PPV_ARGS(&m_depthPipeline))) ||
        FAILED(m_device->CreateGraphicsPipelineState(&shadedOnce, IID_PPV_ARGS(&m_shadedOncePipeline))))
    {
      return false;
    }
  }
  D3D12_GRAPHICS_PIPELINE_STATE_DESC glow = desc;
  glow.VS = {g_MeshGlowVS, sizeof(g_MeshGlowVS)};
  glow.PS = {g_MeshGlowPS, sizeof(g_MeshGlowPS)};
  glow.BlendState.RenderTarget[0] = added;
  glow.RasterizerState = bothSides;
  glow.DepthStencilState = seenOnly;
  if (FAILED(m_device->CreateGraphicsPipelineState(&glow, IID_PPV_ARGS(&m_glowPipeline))))
  {
    return false;
  }

  // A light's map (ADR-078): depth alone, the distance its pixel shader writes, from both sides, since a thin shell hides a
  // light from either; at one sample, into a slice of the shadow array. It reads the position and the material alone, at
  // the full vertex's stride: the shadows stay the geometry's (ADR-079).
  D3D12_RASTERIZER_DESC shadowRaster = solid;
  shadowRaster.CullMode = D3D12_CULL_MODE_NONE;
  shadowRaster.MultisampleEnable = FALSE;
  const std::array<D3D12_INPUT_ELEMENT_DESC, 2> shadowLayout = {{
    {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, static_cast<UINT>(offsetof(ModelVertex, position)),
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"MATERIAL", 0, DXGI_FORMAT_R32_UINT, 0, static_cast<UINT>(offsetof(ModelVertex, material)), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
     0},
  }};
  D3D12_GRAPHICS_PIPELINE_STATE_DESC shadow = desc;
  shadow.pRootSignature = m_shadowRootSignature.Get();
  shadow.VS = {g_MeshShadowVS, sizeof(g_MeshShadowVS)};
  shadow.PS = {g_MeshShadowPS, sizeof(g_MeshShadowPS)};
  shadow.RasterizerState = shadowRaster;
  shadow.InputLayout = {shadowLayout.data(), static_cast<UINT>(shadowLayout.size())};
  shadow.NumRenderTargets = 0;
  shadow.RTVFormats[0] = DXGI_FORMAT_UNKNOWN;
  shadow.DSVFormat = SHADOW_FORMAT;
  shadow.SampleDesc = {1, 0};
  if (FAILED(m_device->CreateGraphicsPipelineState(&shadow, IID_PPV_ARGS(&m_shadowPipeline))))
  {
    return false;
  }
  // The star's map (D321): the depth the orthographic view gives, with no pixel shader; a caster nearer the star than the
  // fit's near end, a moving ship, is clamped to it rather than clipped, so it still casts.
  D3D12_GRAPHICS_PIPELINE_STATE_DESC star = shadow;
  star.VS = {g_MeshStarShadowVS, sizeof(g_MeshStarShadowVS)};
  star.PS = {nullptr, 0};
  star.RasterizerState.DepthClipEnable = FALSE;
  if (FAILED(m_device->CreateGraphicsPipelineState(&star, IID_PPV_ARGS(&m_starShadowPipeline))))
  {
    return false;
  }
  if (!m_multisample)
  {
    return true;
  }

  const D3D12_GRAPHICS_PIPELINE_STATE_DESC resolve = {
    .pRootSignature = m_rootSignature.Get(),
    .VS = {g_MeshResolveVS, sizeof(g_MeshResolveVS)},
    .PS = {g_MeshResolvePS, sizeof(g_MeshResolvePS)},
    .BlendState = {.AlphaToCoverageEnable = FALSE,
                   .IndependentBlendEnable = FALSE,
                   .RenderTarget = {over, over, over, over, over, over, over, over}},
    .SampleMask = UINT_MAX,
    .RasterizerState = flat,
    .DepthStencilState = noDepth,
    .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
    .NumRenderTargets = 1,
    .RTVFormats = {SwapChain::LINEAR_TARGET_FORMAT},
    .SampleDesc = {1, 0},
  };
  return SUCCEEDED(m_device->CreateGraphicsPipelineState(&resolve, IID_PPV_ARGS(&m_resolvePipeline)));
}

bool MeshPipeline::CreateGeometry(const ModelTable& _table) noexcept
{
  const std::uint64_t vertexBytes = _table.vertices.size() * sizeof(ModelVertex);
  const std::uint64_t indexBytes = _table.indices.size() * sizeof(std::uint32_t);
  if (vertexBytes == 0 || indexBytes == 0 || vertexBytes > UINT_MAX || indexBytes > UINT_MAX)
  {
    return false;
  }

  // One upload buffer holds both, the vertices first, until the first pass copies them to the GPU's own buffers.
  // A buffer is made in COMMON, whatever is asked: the copy promotes it to COPY_DEST, where its barrier starts.
  const D3D12_HEAP_PROPERTIES uploadHeap = {.Type = D3D12_HEAP_TYPE_UPLOAD};
  const D3D12_HEAP_PROPERTIES defaultHeap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  const D3D12_RESOURCE_DESC stagingDesc = BufferDesc(vertexBytes + indexBytes);
  const D3D12_RESOURCE_DESC vertexDesc = BufferDesc(vertexBytes);
  const D3D12_RESOURCE_DESC indexDesc = BufferDesc(indexBytes);
  if (FAILED(m_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &stagingDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                               IID_PPV_ARGS(&m_staging))) ||
      FAILED(m_device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &vertexDesc, D3D12_RESOURCE_STATE_COMMON, nullptr,
                                               IID_PPV_ARGS(&m_vertices))) ||
      FAILED(m_device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &indexDesc, D3D12_RESOURCE_STATE_COMMON, nullptr,
                                               IID_PPV_ARGS(&m_indices))))
  {
    return false;
  }

  const D3D12_RANGE nothingRead = {0, 0};
  void* mapped = nullptr;
  if (FAILED(m_staging->Map(0, &nothingRead, &mapped)))
  {
    return false;
  }
  std::memcpy(mapped, _table.vertices.data(), static_cast<std::size_t>(vertexBytes));
  std::memcpy(static_cast<std::byte*>(mapped) + vertexBytes, _table.indices.data(), static_cast<std::size_t>(indexBytes));
  m_staging->Unmap(0, nullptr);

  m_vertexView.BufferLocation = m_vertices->GetGPUVirtualAddress();
  m_vertexView.SizeInBytes = static_cast<UINT>(vertexBytes);
  m_vertexView.StrideInBytes = static_cast<UINT>(sizeof(ModelVertex));
  m_indexView.BufferLocation = m_indices->GetGPUVirtualAddress();
  m_indexView.SizeInBytes = static_cast<UINT>(indexBytes);
  m_indexView.Format = DXGI_FORMAT_R32_UINT;
  m_geometryUploaded = false;
  m_framesSinceUpload = 0;
  return true;
}

bool MeshPipeline::CreateHeaps() noexcept
{
  m_depthHeap = MakeHeap(m_device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE);
  m_shaderHeap = MakeHeap(m_device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, m_shaderHeapSize);
  m_shadowTargetHeap = MakeHeap(m_device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, MESH_SHADOW_SLICE_LIMIT);
  if (m_depthHeap == nullptr || m_shaderHeap == nullptr || m_shadowTargetHeap == nullptr)
  {
    return false;
  }
  m_shaderDescriptorBytes = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

  // The neutral textures' views, then each part's own, as CreateTextures placed them.
  const D3D12_CPU_DESCRIPTOR_HANDLE viewStart = m_shaderHeap->GetCPUDescriptorHandleForHeapStart();
  const PartTextures neutral = {.views = HEAP_NEUTRAL};
  const auto place = [&](const PartTextures& _textures) noexcept
  {
    for (UINT slot = 0; slot < IMAGE_COUNT; ++slot)
    {
      const D3D12_CPU_DESCRIPTOR_HANDLE view = {viewStart.ptr + static_cast<SIZE_T>(_textures.views + slot) * m_shaderDescriptorBytes};
      m_device->CreateShaderResourceView(m_textures[_textures.texture[slot]].Get(), nullptr, view);
    }
  };
  place(neutral);
  // The plating's two, or the neutral white and flat, which no part's look then takes.
  for (UINT at = 0; at < PLATING_COUNT; ++at)
  {
    const D3D12_CPU_DESCRIPTOR_HANDLE view = {viewStart.ptr + static_cast<SIZE_T>(HEAP_PLATING + at) * m_shaderDescriptorBytes};
    m_device->CreateShaderResourceView(m_textures[m_platingTextures[at]].Get(), nullptr, view);
  }
  for (const PartTextures& textures : m_partTextures)
  {
    if (textures.views != HEAP_NEUTRAL)
    {
      place(textures);
    }
  }
  m_shadowTargetBytes = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
  // Until a light needs one there is no shadow array: its view names none, which reads as nothing and is never read.
  D3D12_SHADER_RESOURCE_VIEW_DESC none = {};
  none.Format = DXGI_FORMAT_R16_UNORM;
  none.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
  none.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  none.Texture2DArray.MipLevels = 1;
  none.Texture2DArray.ArraySize = 1;
  D3D12_CPU_DESCRIPTOR_HANDLE shadows = m_shaderHeap->GetCPUDescriptorHandleForHeapStart();
  shadows.ptr += static_cast<SIZE_T>(HEAP_SHADOWS) * m_shaderDescriptorBytes;
  m_device->CreateShaderResourceView(nullptr, &none, shadows);
  if (!m_multisample)
  {
    return true;
  }
  m_colorTargetHeap = MakeHeap(m_device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE);
  return m_colorTargetHeap != nullptr;
}

void MeshPipeline::CreateTimestamps(GraphicsDevice& _device) noexcept
{
  // As the swap chain's: a queue that cannot time itself still draws; the pass is only not measured.
  if (FAILED(_device.Queue()->GetTimestampFrequency(&m_timestampFrequency)) || m_timestampFrequency == 0)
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
  const D3D12_RESOURCE_DESC buffer = BufferDesc(sizeof(std::uint64_t) * SwapChain::FRAME_COUNT * QUERIES_PER_FRAME);
  if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                               IID_PPV_ARGS(&m_timestampReadback))))
  {
    m_timestampHeap.Reset();
  }
}

bool MeshPipeline::EnsureTargets(std::uint32_t _widthPixels, std::uint32_t _heightPixels) noexcept
{
  if (_widthPixels == 0 || _heightPixels == 0)
  {
    return false;
  }
  if (m_depth != nullptr && _widthPixels == m_widthPixels && _heightPixels == m_heightPixels)
  {
    return true;
  }
  // The frame's size changes only when the swap chain is resized, which waits for the GPU to finish every frame
  // before it: nothing in flight still draws into the targets let go of here.
  m_depth.Reset();
  m_color.Reset();
  m_widthPixels = 0;
  m_heightPixels = 0;

  const std::uint32_t samples = m_multisample ? SAMPLE_COUNT : 1;
  const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  const D3D12_RESOURCE_DESC depthDesc = TargetDesc(_widthPixels, _heightPixels, DEPTH_FORMAT, samples,
                                                   D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE);
  D3D12_CLEAR_VALUE depthClear = {};
  depthClear.Format = DEPTH_FORMAT;
  depthClear.DepthStencil.Depth = CLEAR_DEPTH;
  if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &depthDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClear,
                                               IID_PPV_ARGS(&m_depth))))
  {
    return false;
  }
  m_device->CreateDepthStencilView(m_depth.Get(), nullptr, m_depthHeap->GetCPUDescriptorHandleForHeapStart());

  if (m_multisample)
  {
    const D3D12_RESOURCE_DESC colorDesc =
      TargetDesc(_widthPixels, _heightPixels, SwapChain::LINEAR_TARGET_FORMAT, samples, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    D3D12_CLEAR_VALUE colorClear = {};
    colorClear.Format = SwapChain::LINEAR_TARGET_FORMAT;
    std::memcpy(colorClear.Color, CLEAR_COLOR.data(), sizeof(colorClear.Color));
    m_colorState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    if (FAILED(
          m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &colorDesc, m_colorState, &colorClear, IID_PPV_ARGS(&m_color))))
    {
      m_depth.Reset();
      return false;
    }
    m_device->CreateRenderTargetView(m_color.Get(), nullptr, m_colorTargetHeap->GetCPUDescriptorHandleForHeapStart());
    D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
    view.Format = SwapChain::LINEAR_TARGET_FORMAT;
    view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
    view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    D3D12_CPU_DESCRIPTOR_HANDLE samplesView = m_shaderHeap->GetCPUDescriptorHandleForHeapStart();
    samplesView.ptr += static_cast<SIZE_T>(HEAP_SAMPLES) * m_shaderDescriptorBytes;
    m_device->CreateShaderResourceView(m_color.Get(), &view, samplesView);
  }
  m_widthPixels = _widthPixels;
  m_heightPixels = _heightPixels;
  return true;
}

bool MeshPipeline::CreateTextures(const ModelTable& _table, const TableMips* _mips)
{
  const auto started = std::chrono::steady_clock::now();
  m_textures.clear();
  m_textureCopies.clear();
  m_textureStaging.Reset();
  m_textureBytes = 0;
  m_partTextures.assign(m_parts.size(), PartTextures{});
  m_platingTextures = {0, 2};

  // What each texture is made from: the neutral three, white, black and flat, then each image of the table once for each
  // way its mipmaps are made, a colour's or a normal map's.
  const auto pixel = [](std::uint8_t _r, std::uint8_t _g, std::uint8_t _b)
  { return PngImage{.width = 1, .height = 1, .rgba = {_r, _g, _b, 255}}; };
  const std::array<PngImage, MODEL_SLOT_COUNT> neutral = {pixel(255, 255, 255), pixel(0, 0, 0), pixel(128, 128, 255)};
  struct Source
  {
    const PngImage* image = nullptr;
    MipKind kind = MipKind::Color;
    std::optional<std::uint32_t> tableImage; // the table's image it is; none for the neutral three
  };
  std::vector<Source> sources = {{&neutral[0], MipKind::Color}, {&neutral[1], MipKind::Color}, {&neutral[2], MipKind::Normal}};
  std::map<std::pair<std::uint32_t, MipKind>, UINT> made;
  UINT views = HEAP_FIXED;
  std::vector<PartLook> looks(std::max<std::size_t>(m_parts.size(), 1));
  for (std::size_t at = 0; at < m_parts.size(); ++at)
  {
    const ModelPart& part = m_parts[at];
    PartTextures& textures = m_partTextures[at];
    textures.views = HEAP_NEUTRAL;
    if (!part.Textured())
    {
      continue;
    }
    textures.views = views;
    views += IMAGE_COUNT;
    for (std::size_t material = 0; material < MODEL_SURFACE_COUNT; ++material)
    {
      const ModelMaterialLook& look = part.looks[material];
      looks[at].emission[material] = {look.emission[0], look.emission[1], look.emission[2], look.normalScale};
      for (std::size_t slot = 0; slot < MODEL_SLOT_COUNT; ++slot)
      {
        const std::optional<ModelTexture>& texture = look.textures[slot];
        if (!texture.has_value())
        {
          continue;
        }
        if (texture->image >= _table.images.size())
        {
          return false;
        }
        const MipKind kind = MipKindOf(slot);
        const auto [found, isNew] = made.try_emplace({texture->image, kind}, static_cast<UINT>(sources.size()));
        if (isNew)
        {
          sources.push_back({&_table.images[texture->image], kind, texture->image});
        }
        const std::size_t image = material * MODEL_SLOT_COUNT + slot;
        textures.texture[image] = found->second;
        looks[at].images |= 1u << image;
        looks[at].wraps[image / WRAPS_PER_WORD] |= WrapCode(texture->wrap) << ((image % WRAPS_PER_WORD) * WRAP_BITS);
      }
    }
  }
  if (_table.plating.has_value())
  {
    const std::array<std::pair<std::uint32_t, MipKind>, PLATING_COUNT> images = {
      {{_table.plating->color, MipKind::Color}, {_table.plating->relief, MipKind::Normal}}};
    for (std::size_t at = 0; at < images.size(); ++at)
    {
      const auto& [image, kind] = images[at];
      if (image >= _table.images.size())
      {
        return false;
      }
      const auto [found, isNew] = made.try_emplace({image, kind}, static_cast<UINT>(sources.size()));
      if (isNew)
      {
        sources.push_back({&_table.images[image], kind, image});
      }
      m_platingTextures[at] = found->second;
    }
    for (std::size_t at = 0; at < m_parts.size(); ++at)
    {
      if (m_parts[at].plating != ModelPlating::None)
      {
        looks[at].images |= LOOK_PLATED | (m_parts[at].plating == ModelPlating::Windows ? LOOK_WINDOWS : 0u);
      }
    }
  }
  // The parts' looks, in a buffer of upload memory the pixel shader reads for the whole of the table's life.
  {
    const D3D12_HEAP_PROPERTIES uploadHeap = {.Type = D3D12_HEAP_TYPE_UPLOAD};
    const D3D12_RESOURCE_DESC looksDesc = BufferDesc(sizeof(PartLook) * looks.size());
    if (FAILED(m_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &looksDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                 IID_PPV_ARGS(&m_looks))))
    {
      return false;
    }
    void* mapped = nullptr;
    const D3D12_RANGE nothingRead = {0, 0};
    if (FAILED(m_looks->Map(0, &nothingRead, &mapped)))
    {
      return false;
    }
    std::memcpy(mapped, looks.data(), sizeof(PartLook) * looks.size());
    m_looks->Unmap(0, nullptr);
  }
  m_shaderHeapSize = views;

  // Each texture in the GPU's memory, made in COPY_DEST; where each of its mipmaps lies in one upload buffer.
  const D3D12_HEAP_PROPERTIES defaultHeap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  std::uint64_t stagingBytes = 0;
  std::vector<UINT> firstCopies;
  firstCopies.reserve(sources.size());
  m_textures.resize(sources.size());
  for (std::size_t at = 0; at < sources.size(); ++at)
  {
    const PngImage& image = *sources[at].image;
    D3D12_RESOURCE_DESC desc = TargetDesc(image.width, image.height,
                                          sources[at].kind == MipKind::Color ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM,
                                          1, D3D12_RESOURCE_FLAG_NONE);
    desc.MipLevels = static_cast<UINT16>(MipCount(image.width, image.height));
    if (FAILED(m_device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                 IID_PPV_ARGS(&m_textures[at]))))
    {
      return false;
    }
    m_textureBytes += m_device->GetResourceAllocationInfo(0, 1, &desc).SizeInBytes;
    std::array<D3D12_PLACED_SUBRESOURCE_FOOTPRINT, D3D12_REQ_MIP_LEVELS> footprints = {};
    UINT64 bytes = 0;
    m_device->GetCopyableFootprints(&desc, 0, desc.MipLevels, 0, footprints.data(), nullptr, nullptr, &bytes);
    stagingBytes = (stagingBytes + D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT - 1) / D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT *
                   D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT;
    firstCopies.push_back(static_cast<UINT>(m_textureCopies.size()));
    for (UINT level = 0; level < desc.MipLevels; ++level)
    {
      D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = footprints[level];
      footprint.Offset += stagingBytes;
      m_textureCopies.push_back({m_textures[at].Get(), level, footprint});
    }
    stagingBytes += bytes;
  }

  // The mipmaps, made here (TextureMips.h), each written row by row where its copy reads it.
  const D3D12_HEAP_PROPERTIES uploadHeap = {.Type = D3D12_HEAP_TYPE_UPLOAD};
  const D3D12_RESOURCE_DESC stagingDesc = BufferDesc(stagingBytes);
  if (FAILED(m_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &stagingDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                               IID_PPV_ARGS(&m_textureStaging))))
  {
    return false;
  }
  const D3D12_RANGE nothingRead = {0, 0};
  void* mapped = nullptr;
  if (FAILED(m_textureStaging->Map(0, &nothingRead, &mapped)))
  {
    return false;
  }
  for (std::size_t at = 0; at < sources.size(); ++at)
  {
    // The chain made before, where there is a whole one (ADR-081); otherwise made here, the same.
    const std::vector<PngImage>* ready = nullptr;
    const std::optional<std::uint32_t>& tableImage = sources[at].tableImage;
    if (_mips != nullptr && tableImage.has_value())
    {
      const TableMips::Chain* chain = _mips->Find(*tableImage, sources[at].kind);
      if (chain != nullptr && chain->mips.size() + 1 == MipCount(sources[at].image->width, sources[at].image->height))
      {
        ready = &chain->mips;
      }
    }
    std::vector<PngImage> madeHere;
    if (ready == nullptr)
    {
      const auto mipsStarted = std::chrono::steady_clock::now();
      madeHere = MakeMips(*sources[at].image, sources[at].kind);
      m_createCost.mipMilliseconds += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - mipsStarted).count();
      ready = &madeHere;
    }
    const std::vector<PngImage>& mips = *ready;
    for (std::size_t level = 0; level <= mips.size(); ++level)
    {
      const PngImage& image = level == 0 ? *sources[at].image : mips[level - 1];
      const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& footprint = m_textureCopies[firstCopies[at] + level].footprint;
      const std::size_t rowBytes = static_cast<std::size_t>(image.width) * 4;
      for (std::uint32_t row = 0; row < image.height; ++row)
      {
        std::memcpy(static_cast<std::byte*>(mapped) + footprint.Offset + static_cast<std::uint64_t>(row) * footprint.Footprint.RowPitch,
                    image.rgba.data() + row * rowBytes, rowBytes);
      }
    }
  }
  m_textureStaging->Unmap(0, nullptr);
  m_texturePrepareMilliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  return true;
}

bool MeshPipeline::UploadGeometry(ID3D12GraphicsCommandList* _commandList) noexcept
{
  if (m_geometryUploaded || m_staging == nullptr)
  {
    return false;
  }
  const GpuScope uploadEvent(_commandList, "Mesh Upload");
  _commandList->CopyBufferRegion(m_vertices.Get(), 0, m_staging.Get(), 0, m_vertexView.SizeInBytes);
  _commandList->CopyBufferRegion(m_indices.Get(), 0, m_staging.Get(), m_vertexView.SizeInBytes, m_indexView.SizeInBytes);
  const std::array<D3D12_RESOURCE_BARRIER, 2> toDrawn = {
    Transition(m_vertices.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER),
    Transition(m_indices.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_INDEX_BUFFER),
  };
  _commandList->ResourceBarrier(static_cast<UINT>(toDrawn.size()), toDrawn.data());
  // Each texture's mipmaps, then the texture made ready to be read.
  for (const TextureCopy& copy : m_textureCopies)
  {
    D3D12_TEXTURE_COPY_LOCATION destination = {};
    destination.pResource = copy.texture;
    destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    destination.SubresourceIndex = copy.subresource;
    D3D12_TEXTURE_COPY_LOCATION source = {};
    source.pResource = m_textureStaging.Get();
    source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    source.PlacedFootprint = copy.footprint;
    _commandList->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
  }
  for (const Microsoft::WRL::ComPtr<ID3D12Resource>& texture : m_textures)
  {
    const D3D12_RESOURCE_BARRIER toRead =
      Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    _commandList->ResourceBarrier(1, &toRead);
  }
  m_geometryUploaded = true;
  m_framesSinceUpload = 0;
  return true;
}

bool MeshPipeline::EnsureShadowArray(std::uint32_t _slices)
{
  if (m_shadows != nullptr && m_shadowCache.Slices() == _slices)
  {
    return true;
  }
  // A frame still in flight may read the old array: it goes once the GPU has finished with everything before it.
  if (m_graphics != nullptr)
  {
    m_graphics->WaitForIdle();
  }
  m_shadows.Reset();
  m_shadowBytes = 0;
  m_shadowCache.Resize(0);
  if (_slices == 0)
  {
    return true;
  }
  D3D12_RESOURCE_DESC desc = {};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  desc.Width = MESH_SHADOW_SIZE;
  desc.Height = MESH_SHADOW_SIZE;
  desc.DepthOrArraySize = static_cast<UINT16>(_slices);
  desc.MipLevels = 1;
  desc.Format = DXGI_FORMAT_R16_TYPELESS; // written as depth, read as a number
  desc.SampleDesc.Count = 1;
  desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
  D3D12_CLEAR_VALUE clear = {};
  clear.Format = SHADOW_FORMAT;
  clear.DepthStencil.Depth = CLEAR_DEPTH;
  const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  m_shadowState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
  if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, m_shadowState, &clear, IID_PPV_ARGS(&m_shadows))))
  {
    m_shadows.Reset();
    return false;
  }
  m_shadowBytes = m_device->GetResourceAllocationInfo(0, 1, &desc).SizeInBytes;
  for (std::uint32_t slice = 0; slice < _slices; ++slice)
  {
    D3D12_DEPTH_STENCIL_VIEW_DESC target = {};
    target.Format = SHADOW_FORMAT;
    target.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
    target.Texture2DArray.FirstArraySlice = slice;
    target.Texture2DArray.ArraySize = 1;
    D3D12_CPU_DESCRIPTOR_HANDLE handle = m_shadowTargetHeap->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(slice) * m_shadowTargetBytes;
    m_device->CreateDepthStencilView(m_shadows.Get(), &target, handle);
  }
  D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
  view.Format = DXGI_FORMAT_R16_UNORM;
  view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
  view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  view.Texture2DArray.MipLevels = 1;
  view.Texture2DArray.ArraySize = _slices;
  D3D12_CPU_DESCRIPTOR_HANDLE shadows = m_shaderHeap->GetCPUDescriptorHandleForHeapStart();
  shadows.ptr += static_cast<SIZE_T>(HEAP_SHADOWS) * m_shaderDescriptorBytes;
  m_device->CreateShaderResourceView(m_shadows.Get(), &view, shadows);
  m_shadowCache.Resize(_slices);
  return true;
}

bool MeshPipeline::CreateStarShadow() noexcept
{
  m_starTargetHeap = MakeHeap(m_device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, D3D12_DESCRIPTOR_HEAP_FLAG_NONE);
  if (m_starTargetHeap == nullptr)
  {
    return false;
  }
  D3D12_RESOURCE_DESC desc = {};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  desc.Width = MESH_STAR_SHADOW_SIZE;
  desc.Height = MESH_STAR_SHADOW_SIZE;
  desc.DepthOrArraySize = 1;
  desc.MipLevels = 1;
  desc.Format = DXGI_FORMAT_R16_TYPELESS; // written as depth, read as a number
  desc.SampleDesc.Count = 1;
  desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
  D3D12_CLEAR_VALUE clear = {};
  clear.Format = SHADOW_FORMAT;
  clear.DepthStencil.Depth = CLEAR_DEPTH;
  const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  m_starState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
  if (FAILED(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, m_starState, &clear, IID_PPV_ARGS(&m_starShadow))))
  {
    m_starShadow.Reset();
    return false;
  }
  m_starShadowBytes = m_device->GetResourceAllocationInfo(0, 1, &desc).SizeInBytes;
  D3D12_DEPTH_STENCIL_VIEW_DESC target = {};
  target.Format = SHADOW_FORMAT;
  target.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
  m_device->CreateDepthStencilView(m_starShadow.Get(), &target, m_starTargetHeap->GetCPUDescriptorHandleForHeapStart());
  D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
  view.Format = DXGI_FORMAT_R16_UNORM;
  view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  view.Texture2D.MipLevels = 1;
  D3D12_CPU_DESCRIPTOR_HANDLE star = m_shaderHeap->GetCPUDescriptorHandleForHeapStart();
  star.ptr += static_cast<SIZE_T>(HEAP_STAR) * m_shaderDescriptorBytes;
  m_device->CreateShaderResourceView(m_starShadow.Get(), &view, star);
  return true;
}

void MeshPipeline::RecordStarShadow(ID3D12GraphicsCommandList* _commandList, std::span<const MeshInstance> _instances,
                                    const std::array<float, 3>& _towardStar)
{
  m_lastStarShadowMade = false;
  const std::uint64_t key = MeshStarShadowKey(_towardStar, _instances, m_parts);
  if (m_starKey == key || m_starShadow == nullptr)
  {
    return;
  }
  m_starKey = key;
  m_starView = MeshStarShadowView(_towardStar, _instances, m_parts);
  if (!m_starView.valid)
  {
    return;
  }
  const auto toState = [&](D3D12_RESOURCE_STATES _state)
  {
    const D3D12_RESOURCE_BARRIER barrier = Transition(m_starShadow.Get(), m_starState, _state);
    _commandList->ResourceBarrier(1, &barrier);
    m_starState = _state;
  };
  toState(D3D12_RESOURCE_STATE_DEPTH_WRITE);
  const D3D12_VIEWPORT viewport = {0.0f, 0.0f, static_cast<float>(MESH_STAR_SHADOW_SIZE), static_cast<float>(MESH_STAR_SHADOW_SIZE),
                                   0.0f, 1.0f};
  const D3D12_RECT scissor = {0, 0, static_cast<LONG>(MESH_STAR_SHADOW_SIZE), static_cast<LONG>(MESH_STAR_SHADOW_SIZE)};
  _commandList->RSSetViewports(1, &viewport);
  _commandList->RSSetScissorRects(1, &scissor);
  _commandList->SetGraphicsRootSignature(m_shadowRootSignature.Get());
  _commandList->SetPipelineState(m_starShadowPipeline.Get());
  _commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  _commandList->IASetVertexBuffers(0, 1, &m_vertexView);
  _commandList->IASetIndexBuffer(&m_indexView);
  const D3D12_CPU_DESCRIPTOR_HANDLE target = m_starTargetHeap->GetCPUDescriptorHandleForHeapStart();
  _commandList->ClearDepthStencilView(target, D3D12_CLEAR_FLAG_DEPTH, CLEAR_DEPTH, 0, 0, nullptr);
  _commandList->OMSetRenderTargets(0, nullptr, FALSE, &target);
  // Every solid, the lamps' faces among them and the moving ships too; never a glow.
  ShadowConstants constants;
  constants.view = m_starView.clip;
  for (const MeshInstance& instance : _instances)
  {
    if (instance.part >= m_parts.size() || m_parts[instance.part].glow)
    {
      continue;
    }
    const ModelPart& part = m_parts[instance.part];
    constants.world = instance.world;
    _commandList->SetGraphicsRoot32BitConstants(0, SHADOW_CONSTANT_COUNT, &constants, 0);
    _commandList->DrawIndexedInstanced(part.indexCount, 1, part.firstIndex, part.baseVertex, 0);
  }
  toState(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  m_lastStarShadowMade = true;
}

void MeshPipeline::TransitionShadows(ID3D12GraphicsCommandList* _commandList, D3D12_RESOURCE_STATES _state) noexcept
{
  if (m_shadows == nullptr || m_shadowState == _state)
  {
    return;
  }
  const D3D12_RESOURCE_BARRIER barrier = Transition(m_shadows.Get(), m_shadowState, _state);
  _commandList->ResourceBarrier(1, &barrier);
  m_shadowState = _state;
}

void MeshPipeline::RecordShadows(ID3D12GraphicsCommandList* _commandList, std::span<const MeshInstance> _instances)
{
  m_views.clear();
  m_lastLightCount = m_lights.size();
  m_lastShadowViewsMade = 0;
  m_lastShadowFaults = 0;
  if (m_lights.empty())
  {
    return;
  }
  m_keys.clear();
  m_keys.reserve(m_lights.size());
  for (const MeshLight& light : m_lights)
  {
    m_keys.push_back(MeshShadowKey(light, _instances, m_parts));
  }
  MeshShadowCache::Placement placement = m_shadowCache.Place(m_keys, m_lights);
  if (placement.faults > 0 && m_shadowCache.Slices() < MESH_SHADOW_SLICE_LIMIT)
  {
    // The array grows to hold every light, a step at a time, and every map in it is made again.
    const std::uint32_t steps = (placement.slicesWanted + MESH_SHADOW_SLICE_STEP - 1) / MESH_SHADOW_SLICE_STEP;
    const std::uint32_t slices =
      std::min(MESH_SHADOW_SLICE_LIMIT, std::max(steps * MESH_SHADOW_SLICE_STEP, m_shadowCache.Slices() + MESH_SHADOW_SLICE_STEP));
    if (EnsureShadowArray(slices))
    {
      placement = m_shadowCache.Place(m_keys, m_lights);
    }
  }
  m_lastShadowFaults = placement.faults;
  m_views.reserve(m_lights.size() * 6);
  for (std::size_t at = 0; at < m_lights.size(); ++at)
  {
    MeshLight& light = m_lights[at];
    light.shadowSlice = placement.slices[at];
    light.shadowView = static_cast<std::uint32_t>(m_views.size());
    if (light.shadowSlice == MESH_NO_SHADOW)
    {
      continue;
    }
    for (std::uint32_t view = 0; view < MeshShadowViewCount(light); ++view)
    {
      m_views.push_back(MeshShadowView(light, view));
    }
  }
  if (placement.made.empty() || m_shadows == nullptr)
  {
    return;
  }

  TransitionShadows(_commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);
  const D3D12_VIEWPORT viewport = {0.0f, 0.0f, static_cast<float>(MESH_SHADOW_SIZE), static_cast<float>(MESH_SHADOW_SIZE), 0.0f, 1.0f};
  const D3D12_RECT scissor = {0, 0, static_cast<LONG>(MESH_SHADOW_SIZE), static_cast<LONG>(MESH_SHADOW_SIZE)};
  _commandList->RSSetViewports(1, &viewport);
  _commandList->RSSetScissorRects(1, &scissor);
  _commandList->SetGraphicsRootSignature(m_shadowRootSignature.Get());
  _commandList->SetPipelineState(m_shadowPipeline.Get());
  _commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  _commandList->IASetVertexBuffers(0, 1, &m_vertexView);
  _commandList->IASetIndexBuffer(&m_indexView);
  ShadowConstants constants;
  for (const std::size_t at : placement.made)
  {
    const MeshLight& light = m_lights[at];
    const bool moves = (light.flags & MESH_LIGHT_MOVES) != 0;
    constants.light = {light.position[0], light.position[1], light.position[2], light.reachMeters};
    for (std::uint32_t view = 0; view < MeshShadowViewCount(light); ++view)
    {
      D3D12_CPU_DESCRIPTOR_HANDLE target = m_shadowTargetHeap->GetCPUDescriptorHandleForHeapStart();
      target.ptr += static_cast<SIZE_T>(light.shadowSlice + view) * m_shadowTargetBytes;
      _commandList->ClearDepthStencilView(target, D3D12_CLEAR_FLAG_DEPTH, CLEAR_DEPTH, 0, 0, nullptr);
      _commandList->OMSetRenderTargets(0, nullptr, FALSE, &target);
      constants.view = m_views[light.shadowView + view];
      // The solids its reach meets, as its key holds them: a glow is never one, and a part that moves is one only for a
      // light that moves.
      for (const MeshInstance& instance : _instances)
      {
        if (instance.part >= m_parts.size() || m_parts[instance.part].glow || (!moves && (instance.flags & MESH_INSTANCE_MOVES) != 0))
        {
          continue;
        }
        const ModelPart& part = m_parts[instance.part];
        if (!MeshBallMeetsBox(light.position, light.reachMeters, MeshBoxAt(instance.world, part.boundsMin, part.boundsMax)))
        {
          continue;
        }
        constants.world = instance.world;
        _commandList->SetGraphicsRoot32BitConstants(0, SHADOW_CONSTANT_COUNT, &constants, 0);
        _commandList->DrawIndexedInstanced(part.indexCount, 1, part.firstIndex, part.baseVertex, 0);
      }
      ++m_lastShadowViewsMade;
    }
  }
  TransitionShadows(_commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

} // namespace NeuronClient
