#include "pch.h"

#include "EngineGlowScene.h"
#include "GltfModel.h"
#include "GraphicsDevice.h"
#include "MeshPipeline.h"
#include "Png.h"
#include "Renderer.h"
#include "StationParts.h"
#include "SwapChain.h"
#include "TerrainScene.h"
#include "TexturedSlabScene.h"
#include "TextSystem.h"
#include "UploadRing.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

namespace
{

/// Tests/NeuronClientTests/Fixtures, which the build copies beside the test DLL.
[[nodiscard]] std::filesystem::path FixturesFolder()
{
  HMODULE module = nullptr;
  const BOOL found = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                        reinterpret_cast<LPCWSTR>(&FixturesFolder), &module);
  Assert::IsTrue(found != FALSE);
  std::wstring path(MAX_PATH, L'\0');
  for (;;)
  {
    const DWORD length = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    Assert::IsTrue(length > 0);
    if (length < path.size())
    {
      path.resize(length);
      break;
    }
    path.resize(path.size() * 2);
  }
  return std::filesystem::path(path).parent_path() / L"Fixtures";
}

[[nodiscard]] std::vector<std::byte> ReadBytes(const std::filesystem::path& _path)
{
  std::ifstream in(_path, std::ios::binary);
  Assert::IsTrue(in.good(), _path.c_str());
  const std::vector<char> raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::vector<std::byte> bytes(raw.size());
  std::memcpy(bytes.data(), raw.data(), raw.size());
  return bytes;
}

/// The textured slab's table, with its images or without them (_bare).
[[nodiscard]] NeuronClient::ModelTable SlabTable(bool _bare)
{
  NeuronClient::ModelTable table;
  std::size_t dropped = 0;
  const std::optional<NeuronClient::GltfFault> fault =
    NeuronClient::AddGltfPart(ReadBytes(FixturesFolder() / L"TexturedSlab.glb"), 0, table, dropped);
  Assert::IsFalse(fault.has_value());
  if (_bare)
  {
    table.parts[0].looks = {};
  }
  return table;
}

/// The engine's two parts of glow (C-46) as the game's files give them, GameData/Models beside the test DLL: the core's
/// exit face, then its plume.
[[nodiscard]] NeuronClient::ModelTable GlowTable()
{
  static_assert(EngineGlow::WIDTH_PIXELS == TexturedSlab::WIDTH_PIXELS && EngineGlow::HEIGHT_PIXELS == TexturedSlab::HEIGHT_PIXELS,
                "the pictures are compared at one size");
  const std::filesystem::path models = FixturesFolder().parent_path() / L"GameData" / L"Models";
  NeuronClient::ModelTable table;
  std::size_t dropped = 0;
  Assert::IsFalse(NeuronClient::AddGltfPart(ReadBytes(models / L"Exhaust.glb"),
                                            static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust), table, dropped)
                    .has_value());
  Assert::IsFalse(NeuronClient::AddGltfPart(ReadBytes(models / L"Plume.glb"), static_cast<std::uint32_t>(NeuronClient::StationPart::Plume),
                                            table, dropped)
                    .has_value());
  return table;
}

/// What _record draws on _device into a frame as SwapChain::BeginFrame opens one: a target cleared to black, whose views are
/// the back buffer's, at one sample, with its own view bound. Read back as 8-bit RGBA rows.
template <typename Record> [[nodiscard]] std::vector<std::uint8_t> DrawOnWarp(NeuronClient::GraphicsDevice& _device, Record&& _record)
{
  ID3D12Device* device = _device.Device();
  constexpr UINT WIDTH = TexturedSlab::WIDTH_PIXELS;
  constexpr UINT HEIGHT = TexturedSlab::HEIGHT_PIXELS;

  // A target whose views are the back buffer's: the display values, and the sRGB view the pass writes light through.
  const D3D12_HEAP_PROPERTIES defaultHeap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  D3D12_RESOURCE_DESC targetDesc = {};
  targetDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  targetDesc.Width = WIDTH;
  targetDesc.Height = HEIGHT;
  targetDesc.DepthOrArraySize = 1;
  targetDesc.MipLevels = 1;
  targetDesc.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
  targetDesc.SampleDesc.Count = 1;
  targetDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  targetDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
  Microsoft::WRL::ComPtr<ID3D12Resource> target;
  Assert::IsTrue(SUCCEEDED(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &targetDesc,
                                                           D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&target))));
  D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
  heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
  heapDesc.NumDescriptors = 2;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> views;
  Assert::IsTrue(SUCCEEDED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&views))));
  const UINT viewBytes = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  NeuronClient::FrameTarget frame;
  frame.renderTarget = views->GetCPUDescriptorHandleForHeapStart();
  frame.linearTarget = {frame.renderTarget.ptr + viewBytes};
  for (const auto& [handle, format] : {std::pair{frame.renderTarget, NeuronClient::SwapChain::BACK_BUFFER_FORMAT},
                                       std::pair{frame.linearTarget, NeuronClient::SwapChain::LINEAR_TARGET_FORMAT}})
  {
    D3D12_RENDER_TARGET_VIEW_DESC view = {};
    view.Format = format;
    view.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    device->CreateRenderTargetView(target.Get(), &view, handle);
  }

  Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator;
  Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> list;
  Assert::IsTrue(SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))));
  Assert::IsTrue(SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr, IID_PPV_ARGS(&list))));
  constexpr std::array<float, 4> BLACK = {0.0f, 0.0f, 0.0f, 1.0f};
  list->ClearRenderTargetView(frame.renderTarget, BLACK.data(), 0, nullptr);
  list->OMSetRenderTargets(1, &frame.renderTarget, FALSE, nullptr);
  frame.commandList = list.Get();
  frame.frameIndex = 0;
  frame.widthPixels = WIDTH;
  frame.heightPixels = HEIGHT;
  _record(frame);

  // Read back.
  D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
  UINT64 readBytes = 0;
  targetDesc.Format = NeuronClient::SwapChain::BACK_BUFFER_FORMAT;
  device->GetCopyableFootprints(&targetDesc, 0, 1, 0, &footprint, nullptr, nullptr, &readBytes);
  const D3D12_HEAP_PROPERTIES readbackHeap = {.Type = D3D12_HEAP_TYPE_READBACK};
  D3D12_RESOURCE_DESC bufferDesc = {};
  bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  bufferDesc.Width = readBytes;
  bufferDesc.Height = 1;
  bufferDesc.DepthOrArraySize = 1;
  bufferDesc.MipLevels = 1;
  bufferDesc.SampleDesc.Count = 1;
  bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  Microsoft::WRL::ComPtr<ID3D12Resource> readback;
  Assert::IsTrue(SUCCEEDED(device->CreateCommittedResource(&readbackHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_COPY_DEST,
                                                           nullptr, IID_PPV_ARGS(&readback))));
  D3D12_RESOURCE_BARRIER toCopy = {};
  toCopy.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  toCopy.Transition.pResource = target.Get();
  toCopy.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  toCopy.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
  toCopy.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
  list->ResourceBarrier(1, &toCopy);
  D3D12_TEXTURE_COPY_LOCATION destination = {};
  destination.pResource = readback.Get();
  destination.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  destination.PlacedFootprint = footprint;
  D3D12_TEXTURE_COPY_LOCATION source = {};
  source.pResource = target.Get();
  source.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  source.SubresourceIndex = 0;
  list->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
  Assert::IsTrue(SUCCEEDED(list->Close()));
  ID3D12CommandList* const lists[] = {list.Get()};
  _device.Queue()->ExecuteCommandLists(1, lists);
  _device.WaitForIdle();
  Assert::IsFalse(_device.IsLost());

  std::vector<std::uint8_t> pixels(static_cast<std::size_t>(WIDTH) * HEIGHT * 4);
  void* mapped = nullptr;
  const D3D12_RANGE readRange = {0, static_cast<SIZE_T>(readBytes)};
  Assert::IsTrue(SUCCEEDED(readback->Map(0, &readRange, &mapped)));
  for (UINT row = 0; row < HEIGHT; ++row)
  {
    std::memcpy(pixels.data() + static_cast<std::size_t>(row) * WIDTH * 4,
                static_cast<const std::byte*>(mapped) + footprint.Offset + static_cast<std::size_t>(row) * footprint.Footprint.RowPitch,
                static_cast<std::size_t>(WIDTH) * 4);
  }
  const D3D12_RANGE nothingWritten = {0, 0};
  readback->Unmap(0, &nothingWritten);
  return pixels;
}

/// One part of _table, _instance, under _sceneValue, drawn by the game's mesh pass on _device as the frame's pass draws it
/// (Renderer.cpp), through the target's sRGB view; with the solids' depth drawn first where _depthFirst, and at four
/// samples a pixel where _fourSamples.
[[nodiscard]] std::vector<std::uint8_t> DrawPass(NeuronClient::GraphicsDevice& _device, const NeuronClient::ModelTable& _table,
                                                 const NeuronClient::MeshScene& _sceneValue, const NeuronClient::MeshInstance& _instance,
                                                 bool _depthFirst = false, bool _fourSamples = false)
{
  NeuronClient::MeshPipeline pipeline;
  pipeline.SetDepthFirst(_depthFirst);
  Assert::IsTrue(pipeline.Create(_device, _table, _fourSamples), L"the mesh pipeline is made on WARP");
  Assert::IsTrue(pipeline.Multisampled() == _fourSamples, L"WARP draws at four samples where it is asked to");
  Assert::IsTrue(pipeline.DepthFirst() == _depthFirst, L"the depth is drawn first where it was asked for, and only there");
  NeuronClient::UploadRing ring;
  Assert::IsTrue(ring.Create(_device.Device()));
  return DrawOnWarp(_device,
                    [&](const NeuronClient::FrameTarget& _frame)
                    {
                      constexpr std::uint64_t CONSTANT_ALIGNMENT = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;
                      Assert::IsTrue(
                        ring.BeginFrame(0, NeuronClient::UploadRing::Reserve(sizeof(NeuronClient::MeshScene), CONSTANT_ALIGNMENT) +
                                             NeuronClient::MeshPipeline::ReserveBytes(0, 0)));
                      const NeuronClient::UploadAllocation scene =
                        ring.Allocate(sizeof(NeuronClient::MeshScene), CONSTANT_ALIGNMENT).value_or(NeuronClient::UploadAllocation{});
                      Assert::IsTrue(scene.cpu != nullptr, L"the frame's upload memory holds the scene");
                      const NeuronClient::MeshScene sceneValue = _sceneValue;
                      std::memcpy(scene.cpu, &sceneValue, sizeof(sceneValue));
                      pipeline.BeginFrame(0);
                      const std::array<NeuronClient::MeshInstance, 1> instances = {_instance};
                      pipeline.Record(_frame, scene.gpu, sceneValue.starToward, instances, {}, {}, NeuronClient::MESH_IDENTITY, ring);
                    });
}

/// The sky that MeshParityTests compares (D364): BackdropPS.hlsl over the whole target, on a camera turned and tilted, whose
/// axis is off the middle. Tools/ScreenPreview/SlabGolden.py draws the preview's picture of it with the same figures.
constexpr float SKY_FOCAL_PIXELS = 400.0f;
constexpr float SKY_CELL_PIXELS = 18.9f; // 2.5 mm at the desktop's 7.56 px/mm
[[nodiscard]] NeuronClient::ViewBasis SkyBasis() noexcept
{
  NeuronClient::ViewBasis basis;
  basis.right = {0.8f, 0.0f, 0.6f};
  basis.up = {-0.36f, 0.8f, 0.48f};
  basis.toward = {-0.48f, -0.6f, 0.64f};
  basis.axisOffsetPixels = {24.0f, -12.0f};
  return basis;
}

/// The camera turned about to look the other way, its up as it was: between them the two see all six faces of the cube the
/// sky's clouds are kept in (D446).
[[nodiscard]] NeuronClient::ViewBasis SkyBehindBasis() noexcept
{
  NeuronClient::ViewBasis basis = SkyBasis();
  basis.right = {-0.8f, 0.0f, -0.6f};
  basis.toward = {0.48f, 0.6f, -0.64f};
  return basis;
}

/// That sky, drawn by the game's renderer on _device as a frame draws its list.
[[nodiscard]] std::vector<std::uint8_t> DrawSky(NeuronClient::GraphicsDevice& _device, const NeuronClient::ViewBasis& _basis,
                                                float _focalPixels, float _starFocalPixels)
{
  NeuronClient::Renderer renderer;
  Assert::IsTrue(renderer.Create(_device), L"the renderer is made on WARP");
  NeuronClient::TextSystem text;
  Assert::IsTrue(text.Create(), L"the text system is made");
  NeuronClient::DrawList draw;
  draw.SetViewBasis(_basis);
  draw.FillBackdrop({0.0f, 0.0f, static_cast<float>(TexturedSlab::WIDTH_PIXELS), static_cast<float>(TexturedSlab::HEIGHT_PIXELS)},
                    _focalPixels, SKY_CELL_PIXELS, NeuronClient::Color{1.0f, 1.0f, 1.0f, 1.0f}, _starFocalPixels);
  draw.SetViewBasis({});
  return DrawOnWarp(_device, [&](const NeuronClient::FrameTarget& _frame)
                    { Assert::IsTrue(renderer.Record(_frame, draw, text), L"the renderer records the sky"); });
}

/// TerrainScene.h's ground, drawn by the game's renderer on _device as a frame draws its list, on black.
[[nodiscard]] std::vector<std::uint8_t> DrawGroundOnce(NeuronClient::GraphicsDevice& _device, NeuronClient::Renderer& _renderer,
                                                       NeuronClient::TextSystem& _text, const NeuronClient::TerrainView& _view,
                                                       const NeuronClient::TerrainArea& _area,
                                                       std::span<const NeuronClient::TerrainMark> _marks)
{
  static_assert(TerrainScene::WIDTH_PIXELS == TexturedSlab::WIDTH_PIXELS && TerrainScene::HEIGHT_PIXELS == TexturedSlab::HEIGHT_PIXELS,
                "the pictures are compared at one size");
  NeuronClient::DrawList draw;
  draw.DrawTerrain(_view, _area, TerrainScene::SITES, _marks, TerrainScene::RIM_PIXELS);
  return DrawOnWarp(_device, [&](const NeuronClient::FrameTarget& _frame)
                    { Assert::IsTrue(_renderer.Record(_frame, draw, _text), L"the renderer records the ground"); });
}

/// The slab drawn so; with its lit rooms where _litRooms, its depth drawn first where _depthFirst, and four samples a
/// pixel where _fourSamples.
[[nodiscard]] std::vector<std::uint8_t> DrawSlab(NeuronClient::GraphicsDevice& _device, const NeuronClient::ModelTable& _table,
                                                 bool _litRooms = false, bool _depthFirst = false, bool _fourSamples = false)
{
  return DrawPass(_device, _table, TexturedSlab::Scene(_table, _litRooms), TexturedSlab::Instance(), _depthFirst, _fourSamples);
}

/// The game's picture against the preview's, in 8-bit levels: the mean absolute difference of the three channels over the
/// pixels either drew on, and that count.
struct Difference
{
  double meanLevels = 0.0;
  std::size_t pixels = 0;
};

[[nodiscard]] Difference Compare(const std::vector<std::uint8_t>& _game, const NeuronClient::PngImage& _preview)
{
  Assert::AreEqual(TexturedSlab::WIDTH_PIXELS, _preview.width);
  Assert::AreEqual(TexturedSlab::HEIGHT_PIXELS, _preview.height);
  Difference difference;
  double sum = 0.0;
  for (std::size_t at = 0; at < _game.size(); at += 4)
  {
    const bool drawn = _game[at] + _game[at + 1] + _game[at + 2] + _preview.rgba[at] + _preview.rgba[at + 1] + _preview.rgba[at + 2] > 0;
    if (!drawn)
    {
      continue;
    }
    ++difference.pixels;
    for (std::size_t channel = 0; channel < 3; ++channel)
    {
      sum += std::abs(static_cast<int>(_game[at + channel]) - static_cast<int>(_preview.rgba[at + channel]));
    }
  }
  difference.meanLevels = difference.pixels == 0 ? 0.0 : sum / (3.0 * static_cast<double>(difference.pixels));
  return difference;
}

/// The same over the pixels where _preview and _other differ by SHOWN_LEVELS or more in a channel: where a look shows.
[[nodiscard]] Difference CompareWhereTheyDiffer(const std::vector<std::uint8_t>& _game, const NeuronClient::PngImage& _preview,
                                                const NeuronClient::PngImage& _other)
{
  constexpr int SHOWN_LEVELS = 16;
  Difference difference;
  double sum = 0.0;
  for (std::size_t at = 0; at < _game.size(); at += 4)
  {
    bool shown = false;
    for (std::size_t channel = 0; channel < 3; ++channel)
    {
      shown =
        shown || std::abs(static_cast<int>(_preview.rgba[at + channel]) - static_cast<int>(_other.rgba[at + channel])) >= SHOWN_LEVELS;
    }
    if (!shown)
    {
      continue;
    }
    ++difference.pixels;
    for (std::size_t channel = 0; channel < 3; ++channel)
    {
      sum += std::abs(static_cast<int>(_game[at + channel]) - static_cast<int>(_preview.rgba[at + channel]));
    }
  }
  difference.meanLevels = difference.pixels == 0 ? 0.0 : sum / (3.0 * static_cast<double>(difference.pixels));
  return difference;
}

[[nodiscard]] NeuronClient::PngImage Preview(const wchar_t* _name)
{
  NeuronClient::PngImage image;
  const std::optional<std::string> fault = NeuronClient::DecodePng(ReadBytes(FixturesFolder() / _name), 4096, image);
  Assert::IsFalse(fault.has_value());
  return image;
}

} // namespace

// ADR-079: the game's mesh pass, on WARP, and Tools/ScreenPreview draw the textured slab alike, as they draw it bare: the
// preview's pictures (Tools/ScreenPreview/SlabGolden.py) against the pass read back from the GPU. The engine's glow (C-46),
// the sky (D364) and the ground on a slant (ADR-102) are held the same way.
TEST_CLASS(MeshParityTests)
{
public:
  TEST_METHOD(TheGamesPassAndThePreviewDrawTheLitRoomsAlike)
  {
    // ADR-072, amended 18 December 2026: the slab's windows at three times their light, bent under the screen's white by
    // MeshPS.hlsl on WARP and by the preview's copy of it. The windows are a small share of the slab, so the game's
    // picture is also held to the look where it shows: on the pixels the two previews differ on, it is far nearer the
    // lit rooms' than the look's as built.
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    const std::vector<std::uint8_t> game = DrawSlab(device, SlabTable(false), true);
    const NeuronClient::PngImage litRooms = Preview(L"TexturedSlabLitRoomsPreview.png");
    const NeuronClient::PngImage asBuilt = Preview(L"TexturedSlabPreview.png");
    const Difference whole = Compare(game, litRooms);
    const Difference shown = CompareWhereTheyDiffer(game, litRooms, asBuilt);
    const Difference shownAsBuilt = CompareWhereTheyDiffer(game, asBuilt, litRooms);
    const std::wstring figures =
      std::format(L"MeshParity: lit rooms {:.3f} levels over {} pixels; where the look shows, {:.3f} over {} against {:.3f} as built",
                  whole.meanLevels, whole.pixels, shown.meanLevels, shown.pixels, shownAsBuilt.meanLevels);
    Logger::WriteMessage(figures.c_str());
    Assert::IsTrue(whole.pixels > 10'000 && shown.pixels > 500, figures.c_str());
    Assert::IsTrue(whole.meanLevels <= TEXTURED_LIMIT_LEVELS, figures.c_str());
    Assert::IsTrue(2.0 * shown.meanLevels < shownAsBuilt.meanLevels, figures.c_str());
  }

  TEST_METHOD(TheGamesPassAndThePreviewDrawTheWearAlike)
  {
    // D458: the wear by MeshPS.hlsl on WARP and by the preview's copy of it, its noise from the same whole numbers. Where
    // the wear shows, the game's picture is far nearer the worn preview's than the clean one's.
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    const NeuronClient::ModelTable table = SlabTable(false);
    const std::vector<std::uint8_t> game = DrawPass(device, table, TexturedSlab::Scene(table, false, true), TexturedSlab::Instance(true));
    const NeuronClient::PngImage worn = Preview(L"TexturedSlabWornPreview.png");
    const NeuronClient::PngImage clean = Preview(L"TexturedSlabPreview.png");
    const Difference whole = Compare(game, worn);
    const Difference shown = CompareWhereTheyDiffer(game, worn, clean);
    const Difference shownClean = CompareWhereTheyDiffer(game, clean, worn);
    const std::wstring figures =
      std::format(L"MeshParity: worn {:.3f} levels over {} pixels; where the wear shows, {:.3f} over {} against {:.3f} clean",
                  whole.meanLevels, whole.pixels, shown.meanLevels, shown.pixels, shownClean.meanLevels);
    Logger::WriteMessage(figures.c_str());
    Assert::IsTrue(whole.pixels > 10'000 && shown.pixels > 500, figures.c_str());
    Assert::IsTrue(whole.meanLevels <= TEXTURED_LIMIT_LEVELS, figures.c_str());
    Assert::IsTrue(2.0 * shown.meanLevels < shownClean.meanLevels, figures.c_str());
  }

  TEST_METHOD(TheDepthDrawnFirstLeavesThePictureAsItWas)
  {
    // ADR-072, amended 18 December 2026: with the solids' depth drawn first, the lit pass shades each pixel's nearest
    // surface and no other. It is the surface the pass showed before, so on one device the picture is the same bytes.
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    const NeuronClient::ModelTable table = SlabTable(false);
    // At one sample a pixel, and at the four the game draws (D453).
    for (const bool fourSamples : {false, true})
    {
      const std::vector<std::uint8_t> litAlone = DrawSlab(device, table, false, false, fourSamples);
      const std::vector<std::uint8_t> depthFirst = DrawSlab(device, table, false, true, fourSamples);
      Assert::AreEqual(litAlone.size(), depthFirst.size());
      std::size_t differing = 0;
      for (std::size_t at = 0; at < litAlone.size(); ++at)
      {
        differing += litAlone[at] != depthFirst[at] ? std::size_t{1} : std::size_t{0};
      }
      Assert::AreEqual(std::size_t{0}, differing, L"bytes of the picture that the depth drawn first changed");
    }
  }

  TEST_METHOD(FourSamplesSmoothTheSlabsEdgesAndLeaveItsFaces)
  {
    // D453: the resolve gives a pixel inside a face what one sample gave it, near enough, and only an edge a new colour.
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    const NeuronClient::ModelTable table = SlabTable(true);
    const std::vector<std::uint8_t> one = DrawSlab(device, table);
    const std::vector<std::uint8_t> four = DrawSlab(device, table, false, false, true);
    Assert::AreEqual(one.size(), four.size());
    std::size_t drawn = 0;
    std::size_t moved = 0;
    for (std::size_t at = 0; at < one.size(); at += 4)
    {
      const int before = one[at] + one[at + 1] + one[at + 2];
      const int after = four[at] + four[at + 1] + four[at + 2];
      drawn += before + after > 0 ? std::size_t{1} : std::size_t{0};
      moved += std::abs(before - after) > 6 ? std::size_t{1} : std::size_t{0};
    }
    Assert::IsTrue(moved > 0, L"an edge is smoothed");
    Assert::IsTrue(moved * 10 < drawn, L"and the faces stand as they were");
  }

  TEST_METHOD(TheGamesPassAndThePreviewDrawTheTexturedSlabAsAlikeAsTheBareOne)
  {
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    const Difference bare = Compare(DrawSlab(device, SlabTable(true)), Preview(L"TexturedSlabBarePreview.png"));
    const Difference textured = Compare(DrawSlab(device, SlabTable(false)), Preview(L"TexturedSlabPreview.png"));
    const std::wstring figures = std::format(L"MeshParity: bare {:.3f} levels over {} pixels; textured {:.3f} levels over {} pixels",
                                             bare.meanLevels, bare.pixels, textured.meanLevels, textured.pixels);
    Logger::WriteMessage(figures.c_str());
    Assert::IsTrue(bare.pixels > 10'000 && textured.pixels > 10'000, figures.c_str());
    Assert::IsTrue(bare.meanLevels <= BARE_LIMIT_LEVELS, figures.c_str());
    Assert::IsTrue(textured.meanLevels <= TEXTURED_LIMIT_LEVELS, figures.c_str());
  }

  TEST_METHOD(TheGamesPassAndThePreviewDrawTheCoresFaceAndItsPlumeAlike)
  {
    // C-46: MeshGlowPS.hlsl as the game compiles it, run on WARP, against Tools/ScreenPreview/Render.py's mirror of it:
    // the core's exit face, cooler at its rim and its seams, and the plume summed along each line of sight.
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    const NeuronClient::ModelTable table = GlowTable();
    const auto drawn = [&](EngineGlow::Picture _picture, NeuronClient::StationPart _part, const wchar_t* _preview)
    {
      const std::optional<std::size_t> part = table.Find(static_cast<std::uint32_t>(_part));
      Assert::IsTrue(part.has_value());
      return Compare(
        DrawPass(device, table, EngineGlow::Scene(_picture), EngineGlow::Instance(_picture, static_cast<std::uint32_t>(part.value_or(0)))),
        Preview(_preview));
    };
    const Difference face = drawn(EngineGlow::Picture::Face, NeuronClient::StationPart::Exhaust, L"EngineFacePreview.png");
    const Difference plume = drawn(EngineGlow::Picture::Plume, NeuronClient::StationPart::Plume, L"EnginePlumePreview.png");
    const std::wstring figures =
      std::format(L"MeshParity: the core's face {:.3f} levels over {} pixels; its plume {:.3f} levels over {} pixels", face.meanLevels,
                  face.pixels, plume.meanLevels, plume.pixels);
    Logger::WriteMessage(figures.c_str());
    Assert::IsTrue(face.pixels > 10'000 && plume.pixels > 10'000, figures.c_str());
    Assert::IsTrue(face.meanLevels <= FACE_LIMIT_LEVELS, figures.c_str());
    Assert::IsTrue(plume.meanLevels <= PLUME_LIMIT_LEVELS, figures.c_str());
  }

  TEST_METHOD(MaterialHighlightsFollowTheEyeAndNeedLight)
  {
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true));
    const auto table = SlabTable(false);
    auto scene = TexturedSlab::Scene(table);
    const auto look = TexturedSlab::Toward(32.0, 24.0);
    for (std::size_t axis = 0; axis < look.size(); ++axis)
    {
      scene.eye[axis] = static_cast<float>(34.0 * look[axis]);
    }
    auto part = TexturedSlab::Instance();
    const auto plain = DrawPass(device, table, scene, part);
    part.flags = NeuronClient::MESH_INSTANCE_HIGHLIGHTS;
    const auto finish = DrawPass(device, table, scene, part);
    Assert::IsTrue(finish != plain, L"On a lit surface the finish catches the star");
    scene.eye[0] = -scene.eye[0];
    Assert::IsTrue(finish != DrawPass(device, table, scene, part), L"The reflection moves with the viewer");
    scene.starColor = {};
    const auto dark = DrawPass(device, table, scene, part);
    part.flags = 0;
    Assert::IsTrue(dark == DrawPass(device, table, scene, part), L"The finish adds no light of its own");
  }

  TEST_METHOD(ZoomKeepsHollinsStormAndCradlesIceOnTheirBodyNormals)
  {
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true));
    NeuronClient::Renderer renderer;
    Assert::IsTrue(renderer.Create(device));
    NeuronClient::TextSystem text;
    Assert::IsTrue(text.Create());
    using NeuronClient::SurfacePalette;
    const auto check = [&](SurfacePalette _palette, std::uint32_t _seed, float _dx, float _dy)
    {
      const auto capture = [&](float _zoom)
      {
        NeuronClient::DrawList draw;
        draw.FillSurface({240.0f + _dx * _zoom, 150.0f + _dy * _zoom}, 900.0f * _zoom, _palette, _seed,
                         NeuronClient::Color{1.0f, 1.0f, 1.0f, 1.0f}, 0.0f, 0.0f, 1.0f);
        return DrawOnWarp(device, [&](const NeuronClient::FrameTarget& _frame) { Assert::IsTrue(renderer.Record(_frame, draw, text)); });
      };
      const auto wide = capture(1.0f);
      const auto zoom = capture(3.0f);
      // The same pixel centres at both scales, well inside the limb and above the detail fade.
      constexpr std::size_t ROW = static_cast<std::size_t>(TexturedSlab::WIDTH_PIXELS) * 4;
      std::size_t samples = 0;
      double difference = 0.0;
      int darkest = 255;
      int brightest = 0;
      for (std::size_t y = 1; y < TexturedSlab::HEIGHT_PIXELS; y += 3)
      {
        for (std::size_t x = 1; x < TexturedSlab::WIDTH_PIXELS; x += 3)
        {
          const int level = zoom[y * ROW + 4 * x + 1];
          const int same = wide[(100 + y / 3) * ROW + 4 * (160 + x / 3) + 1];
          difference += std::abs(level - same);
          brightest = std::max(brightest, level);
          darkest = std::min(darkest, level);
          ++samples;
        }
      }
      Assert::IsTrue(brightest - darkest > 40, L"The patch contains distinct cloud or ice features");
      Assert::IsTrue(difference < static_cast<double>(samples), L"Resolved terrain stays within one level on average");
    };
    check(SurfacePalette::GasGiant, 2431u, 380.0f, 308.0f);
    check(SurfacePalette::IceShell, 3354u, 0.0f, 0.0f);
  }

  TEST_METHOD(ZoomingProjectsTheSameStarsOnWarp)
  {
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true));
    const auto wide = DrawSky(device, SkyBasis(), SKY_FOCAL_PIXELS, SKY_FOCAL_PIXELS);
    const auto zoom = DrawSky(device, SkyBasis(), 3.0f * SKY_FOCAL_PIXELS, SKY_FOCAL_PIXELS);
    // SkyBasis puts the axis at (264, 138). At triple magnification every third pixel centre coincides
    // with a wide pixel centre. Bright peaks there must already be bright in the wide view.
    constexpr std::size_t ROW = static_cast<std::size_t>(TexturedSlab::WIDTH_PIXELS) * 4;
    std::size_t peaks = 0;
    double difference = 0.0;
    for (std::size_t y = 7; y + 6 < TexturedSlab::HEIGHT_PIXELS; y += 3)
    {
      for (std::size_t x = 7; x + 6 < TexturedSlab::WIDTH_PIXELS; x += 3)
      {
        const std::size_t at = y * ROW + x * 4 + 1;
        const double around = 0.25 * (zoom[at - 24] + zoom[at + 24] + zoom[at - 6 * ROW] + zoom[at + 6 * ROW]);
        if (zoom[at] > around + 18.0)
        {
          const std::size_t sameRay = (92 + y / 3) * ROW + (176 + x / 3) * 4 + 1;
          difference += std::abs(static_cast<int>(wide[sameRay]) - zoom[at]);
          ++peaks;
        }
      }
    }
    Assert::IsTrue(peaks >= 3 && difference / static_cast<double>(peaks) < 12.0, L"Stars stay on their celestial directions");
  }

  TEST_METHOD(TheHollinNebulaIsContinuousAcrossItsSharedCorners)
  {
    // A 480 by 300 window at (110, 290) of the 2878 by 1918 recording. The cloud's second octave
    // crosses lattice y = 14 here. Average across the run of the diagonal to reject isolated stars.
    NeuronClient::ViewBasis basis;
    basis.right = {-0.680617f, 0.0f, 0.732639f};
    basis.up = {0.242317f, 0.943720f, 0.225111f};
    basis.toward = {-0.691407f, 0.330745f, -0.642312f};
    basis.axisOffsetPixels = {1089.0f, 519.0f};
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true));
    const auto sky = DrawSky(device, basis, 13'287.72f, 0.0f);
    constexpr std::size_t ROW = static_cast<std::size_t>(TexturedSlab::WIDTH_PIXELS) * 4;
    double step = 0.0;
    for (std::size_t x = 90; x <= 360; ++x)
    {
      const auto y = static_cast<std::size_t>(std::lround(430.0 - 0.814 * static_cast<double>(x + 110)));
      const std::size_t at = y * ROW + x * 4;
      for (std::size_t channel = 0; channel < 3; ++channel)
      {
        step += static_cast<int>(sky[at + channel + 8 * ROW]) - sky[at + channel - 8 * ROW];
      }
    }
    Assert::IsTrue(std::abs(step) / (271.0 * 3.0) < 2.0, L"No sharp brightness step along the cloud boundary");
  }

  TEST_METHOD(TheGamesBackdropAndThePreviewDrawTheSkyAlike)
  {
    // D364: BackdropPS.hlsl as the game compiles it, run on WARP, against Tools/ScreenPreview/Render.py's mirror of it, which
    // MapMetrics.py measures: the clouds, their lanes, the stars and their crosses, and the dither. The mirror works the
    // clouds out at each pixel, so this holds the cube they are read from to the noise it was drawn from as well (D446).
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    for (const auto& [basis, preview] :
         {std::pair{SkyBasis(), L"BackdropPreview.png"}, std::pair{SkyBehindBasis(), L"BackdropBehindPreview.png"}})
    {
      const Difference sky = Compare(DrawSky(device, basis, SKY_FOCAL_PIXELS, 0.0f), Preview(preview));
      const std::wstring figures =
        std::format(L"MeshParity: the sky of {} {:.3f} levels over {} pixels", preview, sky.meanLevels, sky.pixels);
      Logger::WriteMessage(figures.c_str());
      Assert::IsTrue(sky.pixels > 100'000, figures.c_str());
      Assert::IsTrue(sky.meanLevels <= SKY_LIMIT_LEVELS, figures.c_str());
    }
  }

  TEST_METHOD(TheGamesGroundAndThePreviewDrawTheSlantAlikeFromOnePicture)
  {
    // ADR-102: TerrainBakePS.hlsl and TerrainPS.hlsl as the game compiles them, run on WARP, against Tools/ScreenPreview/
    // Terrain.py's mirror of them, with a mark of each kind. The ground's picture is drawn once: a frame with other marks,
    // or with the area moved, draws it no second time, and a turn of the camera does.
    NeuronClient::GraphicsDevice device;
    Assert::IsTrue(device.Create(true), L"a WARP device");
    NeuronClient::Renderer renderer;
    Assert::IsTrue(renderer.Create(device), L"the renderer is made on WARP");
    NeuronClient::TextSystem text;
    Assert::IsTrue(text.Create(), L"the text system is made");
    NeuronClient::TerrainView view = TerrainScene::View();
    NeuronClient::TerrainArea area = TerrainScene::Area();
    const std::vector<std::uint8_t> game = DrawGroundOnce(device, renderer, text, view, area, TerrainScene::MARKS);
    const Difference ground = Compare(game, Preview(L"TerrainPreview.png"));
    const std::wstring figures = std::format(L"MeshParity: the ground {:.3f} levels over {} pixels", ground.meanLevels, ground.pixels);
    Logger::WriteMessage(figures.c_str());
    Assert::IsTrue(ground.pixels > 100'000, figures.c_str());
    Assert::IsTrue(ground.meanLevels <= GROUND_LIMIT_LEVELS, figures.c_str());
    Assert::AreEqual(1u, renderer.TerrainPicturesDrawn());

    area.top = -40;
    const std::vector<std::uint8_t> moved = DrawGroundOnce(device, renderer, text, view, area, std::span(TerrainScene::MARKS).first(2));
    Assert::AreEqual(1u, renderer.TerrainPicturesDrawn(), L"Neither the marks nor a move draws the picture again");
    const std::size_t row = static_cast<std::size_t>(TerrainScene::WIDTH_PIXELS) * 4;
    Assert::IsTrue(std::equal(moved.begin() + static_cast<std::ptrdiff_t>(row * 200),
                              moved.begin() + static_cast<std::ptrdiff_t>(row * 201),
                              game.begin() + static_cast<std::ptrdiff_t>(row * 240)),
                   L"and it stands so many pixels higher");

    view.seed += 1;
    static_cast<void>(DrawGroundOnce(device, renderer, text, view, area, {}));
    Assert::AreEqual(2u, renderer.TerrainPicturesDrawn());
  }

private:
  // The shaders translated to Vulkan's and run on a CPU gave 0.005 levels against the same mirror (ADR-102).
  static constexpr double GROUND_LIMIT_LEVELS = 0.1;
  static constexpr double BARE_LIMIT_LEVELS = 0.05;
  static constexpr double TEXTURED_LIMIT_LEVELS = 1.0;
  // CI's WARP gave 0.047 levels for the face and 0.315 for the plume (run 50302549535).
  static constexpr double FACE_LIMIT_LEVELS = 0.1;
  static constexpr double PLUME_LIMIT_LEVELS = 0.5;
  // CI's WARP gave 0.000 levels for the sky, once the preview hashed in float32 as the GPU does (run 50350226384). Read
  // from the clouds' cube, the preview's own arithmetic puts it at 0.004 (D446).
  static constexpr double SKY_LIMIT_LEVELS = 0.05;
};

} // namespace NeuronClientTests
