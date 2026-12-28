#include "pch.h"

#include "GltfModel.h"
#include "Json.h"
#include "Png.h"
#include "StationParts.h"
#include "StationPlating.h"
#include "TextureMips.h"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::AddGltfPart;
using NeuronClient::GltfFault;
using NeuronClient::ModelTable;

namespace NeuronClientTests
{

namespace
{

// Small glTF binary files made in the test, as Blender lays one out: the same cases as Tools/StationModels/TestCheck.py,
// which holds the Python mirror to them.

/// The BIN chunk of a test file, each block on a four-byte boundary.
class Bin
{
public:
  template <typename T> std::size_t Put(std::span<const T> _values)
  {
    while (m_bytes.size() % 4 != 0)
    {
      m_bytes.push_back(std::byte{0});
    }
    const std::size_t offset = m_bytes.size();
    m_bytes.resize(offset + _values.size_bytes());
    std::memcpy(m_bytes.data() + offset, _values.data(), _values.size_bytes());
    return offset;
  }

  [[nodiscard]] std::size_t Size() const noexcept
  {
    return m_bytes.size();
  }

  [[nodiscard]] const std::vector<std::byte>& Bytes() const noexcept
  {
    return m_bytes;
  }

private:
  std::vector<std::byte> m_bytes;
};

void PutU32(std::vector<std::byte>& _out, std::uint32_t _value)
{
  std::array<std::byte, 4> raw = {};
  std::memcpy(raw.data(), &_value, sizeof(_value));
  _out.insert(_out.end(), raw.begin(), raw.end());
}

/// A GLB of _json and _bin, as the format lays it: the header, the JSON chunk padded with blanks, the BIN chunk.
[[nodiscard]] std::vector<std::byte> Glb(std::string _json, const std::vector<std::byte>& _bin)
{
  while (_json.size() % 4 != 0)
  {
    _json += ' ';
  }
  std::vector<std::byte> bin = _bin;
  while (bin.size() % 4 != 0)
  {
    bin.push_back(std::byte{0});
  }
  std::vector<std::byte> out;
  PutU32(out, 0x46546C67);
  PutU32(out, 2);
  PutU32(out, static_cast<std::uint32_t>(12 + 8 + _json.size() + (bin.empty() ? 0 : 8 + bin.size())));
  PutU32(out, static_cast<std::uint32_t>(_json.size()));
  PutU32(out, 0x4E4F534A);
  for (const char letter : _json)
  {
    out.push_back(static_cast<std::byte>(letter));
  }
  if (!bin.empty())
  {
    PutU32(out, static_cast<std::uint32_t>(bin.size()));
    PutU32(out, 0x004E4942);
    out.insert(out.end(), bin.begin(), bin.end());
  }
  return out;
}

using Point = std::array<float, 3>;

/// A unit square in the plane z = 0, counter-clockwise from +Z: four corners, their normals, and two triangles.
constexpr std::array<Point, 4> SQUARE = {{{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}}};
constexpr std::array<Point, 4> UP = {{{0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}}};
constexpr std::array<std::uint16_t, 6> SQUARE_INDICES = {0, 1, 2, 0, 2, 3};

constexpr std::string_view HULL = R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.25,0.5,0.75,1]}})";

/// The pieces of a test document; each has the square's default.
struct Doc
{
  std::string materials = std::format("[{}]", HULL);
  std::string primitive = R"("attributes":{"POSITION":0,"NORMAL":1},"indices":2,"material":0)";
  std::string nodes = R"([{"mesh":0}])";
  std::string sceneNodes = "[0]";
  std::string accessors;   // empty: the square's
  std::string views;       // empty: the square's
  std::string extra;       // more members of the document, each with a leading comma
  std::string bufferExtra; // more members of buffer 0
};

/// The square's binary: positions at 0, normals at 48, u16 indices at 96.
[[nodiscard]] Bin SquareBin()
{
  Bin bin;
  bin.Put(std::span<const Point>(SQUARE));
  bin.Put(std::span<const Point>(UP));
  bin.Put(std::span<const std::uint16_t>(SQUARE_INDICES));
  return bin;
}

[[nodiscard]] std::vector<std::byte> Make(const Doc& _doc, const Bin& _bin)
{
  const std::string accessors = !_doc.accessors.empty() ? _doc.accessors
                                                        : R"([{"bufferView":0,"componentType":5126,"count":4,"type":"VEC3"},)"
                                                          R"({"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"},)"
                                                          R"({"bufferView":2,"componentType":5123,"count":6,"type":"SCALAR"}])";
  const std::string views = !_doc.views.empty()
                              ? _doc.views
                              : R"([{"buffer":0,"byteOffset":0,"byteLength":48},{"buffer":0,"byteOffset":48,"byteLength":48},)"
                                R"({"buffer":0,"byteOffset":96,"byteLength":12}])";
  const std::string json =
    std::format(R"({{"asset":{{"version":"2.0"}},"scene":0,"scenes":[{{"nodes":{}}}],"nodes":{},"meshes":[{{"primitives":[{{{}}}]}}],)"
                R"("materials":{},"accessors":{},"bufferViews":{},"buffers":[{{"byteLength":{}{}}}]{}}})",
                _doc.sceneNodes, _doc.nodes, _doc.primitive, _doc.materials, accessors, views, _bin.Size(), _doc.bufferExtra, _doc.extra);
  return Glb(json, _bin.Bytes());
}

[[nodiscard]] std::vector<std::byte> Make(const Doc& _doc)
{
  return Make(_doc, SquareBin());
}

/// One part read alone into a table of its own.
struct Read
{
  ModelTable table;
  std::optional<GltfFault> fault;
  std::size_t dropped = 0;
};

[[nodiscard]] Read ReadOne(const std::vector<std::byte>& _bytes)
{
  Read read;
  read.fault = AddGltfPart(_bytes, 0, read.table, read.dropped);
  return read;
}

void ExpectFault(const std::vector<std::byte>& _bytes, std::string_view _where, std::string_view _words)
{
  const Read read = ReadOne(_bytes);
  Assert::IsTrue(read.fault.has_value(), L"the file was accepted");
  const GltfFault fault = read.fault.value_or(GltfFault{});
  Assert::AreEqual(std::string(_where), fault.where);
  Assert::IsTrue(fault.message.find(_words) != std::string::npos);
  Assert::IsTrue(read.table.parts.empty() && read.table.vertices.empty() && read.table.attaches.empty() && read.table.lights.empty());
}

[[nodiscard]] bool Near(const Point& _a, const Point& _b, float _tolerance = 1e-6f)
{
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    if (std::abs(_a[axis] - _b[axis]) > _tolerance)
    {
      return false;
    }
  }
  return true;
}

/// GameData\Models beside this DLL, where the build copies the committed files, as it does beside the executable.
[[nodiscard]] std::filesystem::path ModelsFolder()
{
  HMODULE module = nullptr;
  const BOOL found = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                        reinterpret_cast<LPCWSTR>(&ModelsFolder), &module);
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
  return std::filesystem::path(path).parent_path() / L"GameData" / L"Models";
}

/// The committed files as the station names them, with the points each must have.
[[nodiscard]] std::vector<NeuronClient::GltfFile>
StationFiles(std::array<std::vector<std::string_view>, NeuronClient::STATION_PART_COUNT>& _required)
{
  for (const NeuronClient::StationNode& node : NeuronClient::STATION_REQUIRED_NODES)
  {
    _required[static_cast<std::size_t>(node.part)].push_back(node.name);
  }
  std::vector<NeuronClient::GltfFile> files;
  files.reserve(NeuronClient::STATION_PART_COUNT);
  for (std::uint32_t part = 0; part < NeuronClient::STATION_PART_COUNT; ++part)
  {
    files.push_back({part, NeuronClient::STATION_PART_NAMES[part], _required[part]});
  }
  return files;
}

/// Whether two floats are the same bits.
[[nodiscard]] bool SameBits(float _a, float _b) noexcept
{
  return std::bit_cast<std::uint32_t>(_a) == std::bit_cast<std::uint32_t>(_b);
}

template <std::size_t N> [[nodiscard]] bool SameBits(const std::array<float, N>& _a, const std::array<float, N>& _b) noexcept
{
  for (std::size_t at = 0; at < N; ++at)
  {
    if (!SameBits(_a[at], _b[at]))
    {
      return false;
    }
  }
  return true;
}

/// Whether _a and _b hold the same, bit for bit where they hold floats.
[[nodiscard]] bool SameTable(const ModelTable& _a, const ModelTable& _b)
{
  if (_a.parts.size() != _b.parts.size() || _a.vertices.size() != _b.vertices.size() || _a.indices != _b.indices ||
      _a.paletteFrom != _b.paletteFrom || _a.attaches.size() != _b.attaches.size() || _a.lights.size() != _b.lights.size() ||
      _a.images.size() != _b.images.size())
  {
    return false;
  }
  for (std::size_t at = 0; at < _a.palette.size(); ++at)
  {
    if (!SameBits(_a.palette[at], _b.palette[at]))
    {
      return false;
    }
  }
  for (std::size_t at = 0; at < _a.vertices.size(); ++at)
  {
    const NeuronClient::ModelVertex& a = _a.vertices[at];
    const NeuronClient::ModelVertex& b = _b.vertices[at];
    if (!SameBits(a.position, b.position) || !SameBits(a.normal, b.normal) || a.material != b.material || !SameBits(a.uv, b.uv) ||
        !SameBits(a.tangent, b.tangent))
    {
      return false;
    }
  }
  for (std::size_t at = 0; at < _a.parts.size(); ++at)
  {
    const NeuronClient::ModelPart& a = _a.parts[at];
    const NeuronClient::ModelPart& b = _b.parts[at];
    if (a.partId != b.partId || a.firstIndex != b.firstIndex || a.indexCount != b.indexCount || a.baseVertex != b.baseVertex ||
        !SameBits(a.boundsMin, b.boundsMin) || !SameBits(a.boundsMax, b.boundsMax) || a.glow != b.glow || a.firstLight != b.firstLight ||
        a.lightCount != b.lightCount)
    {
      return false;
    }
    for (std::size_t material = 0; material < a.looks.size(); ++material)
    {
      const NeuronClient::ModelMaterialLook& lookA = a.looks[material];
      const NeuronClient::ModelMaterialLook& lookB = b.looks[material];
      if (!SameBits(lookA.emission, lookB.emission) || !SameBits(lookA.normalScale, lookB.normalScale))
      {
        return false;
      }
      for (std::size_t slot = 0; slot < lookA.textures.size(); ++slot)
      {
        const std::optional<NeuronClient::ModelTexture>& textureA = lookA.textures[slot];
        const std::optional<NeuronClient::ModelTexture>& textureB = lookB.textures[slot];
        if (textureA.has_value() != textureB.has_value() ||
            (textureA.has_value() && textureB.has_value() && (textureA->image != textureB->image || textureA->wrap != textureB->wrap)))
        {
          return false;
        }
      }
    }
  }
  for (std::size_t at = 0; at < _a.attaches.size(); ++at)
  {
    const NeuronClient::ModelAttach& a = _a.attaches[at];
    const NeuronClient::ModelAttach& b = _b.attaches[at];
    if (a.partId != b.partId || a.name != b.name || !SameBits(a.position, b.position) || !SameBits(a.forward, b.forward))
    {
      return false;
    }
  }
  for (std::size_t at = 0; at < _a.lights.size(); ++at)
  {
    const NeuronClient::ModelLight& a = _a.lights[at];
    const NeuronClient::ModelLight& b = _b.lights[at];
    if (a.partId != b.partId || a.kind != b.kind || !SameBits(a.color, b.color) || !SameBits(a.intensityCandela, b.intensityCandela) ||
        a.rangeMeters.has_value() != b.rangeMeters.has_value() || !SameBits(a.rangeMeters.value_or(0.0f), b.rangeMeters.value_or(0.0f)) ||
        !SameBits(a.innerConeRadians, b.innerConeRadians) || !SameBits(a.outerConeRadians, b.outerConeRadians) ||
        !SameBits(a.position, b.position) || !SameBits(a.direction, b.direction))
    {
      return false;
    }
  }
  for (std::size_t at = 0; at < _a.images.size(); ++at)
  {
    if (_a.images[at].width != _b.images[at].width || _a.images[at].height != _b.images[at].height ||
        _a.images[at].rgba != _b.images[at].rgba)
    {
      return false;
    }
  }
  return true;
}

/// A folder of the test's own, emptied, for files a test writes (AGENTS.md section 3: tests run side by side).
[[nodiscard]] std::filesystem::path TestFolder(std::string_view _test)
{
  const std::filesystem::path folder = std::filesystem::temp_directory_path() / "VectorZeroTests" / std::string(_test);
  std::filesystem::remove_all(folder);
  std::filesystem::create_directories(folder);
  return folder;
}

void WriteFile(const std::filesystem::path& _path, const std::vector<std::byte>& _bytes)
{
  std::ofstream out(_path, std::ios::binary);
  out.write(reinterpret_cast<const char*>(_bytes.data()), static_cast<std::streamsize>(_bytes.size()));
}

/// A square with texture coordinates, as Blender lays an image on it, and one PNG image: positions at 0, normals at 48,
/// indices at 96, coordinates at 108, tangents after them where asked, and the image last. The document's textures,
/// images and samplers are _textures; the material is _material.
struct Textured
{
  std::string material = R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.25,0.5,0.75,1],"baseColorTexture":{"index":0}}})";
  std::string textures = R"("textures":[{"source":0,"sampler":0}],"images":[{"bufferView":4,"mimeType":"image/png"}],)"
                         R"("samplers":[{"wrapS":33071,"wrapT":33648}])";
  bool uvs = true;
  std::optional<std::array<float, 4>> tangent; // every corner's, when the file gives them
  std::string nodes = R"([{"mesh":0}])";
  std::uint32_t imageWidth = 2;
  std::uint32_t imageHeight = 2;
  std::string secondMaterial; // when given, a second primitive of the same square takes it, as material 1 of the file
  bool secondImage = false;   // a second image, of other pixels, in bufferView 6
};

[[nodiscard]] std::vector<std::byte> Make(const Textured& _doc)
{
  constexpr std::array<std::array<float, 2>, 4> UVS = {{{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}}};
  Bin bin = SquareBin();
  const std::size_t uvAt = bin.Put(std::span<const std::array<float, 2>>(UVS));
  std::size_t tangentAt = 0;
  if (_doc.tangent.has_value())
  {
    const std::array<std::array<float, 4>, 4> tangents = {*_doc.tangent, *_doc.tangent, *_doc.tangent, *_doc.tangent};
    tangentAt = bin.Put(std::span<const std::array<float, 4>>(tangents));
  }
  NeuronClient::PngImage image;
  image.width = _doc.imageWidth;
  image.height = _doc.imageHeight;
  image.rgba.assign(static_cast<std::size_t>(image.width) * image.height * 4, 200);
  const std::vector<std::byte> png = NeuronClient::EncodePng(image);
  const std::size_t pngAt = bin.Put(std::span<const std::byte>(png));
  image.rgba.assign(image.rgba.size(), 90);
  const std::vector<std::byte> otherPng = NeuronClient::EncodePng(image);
  const std::size_t otherAt = _doc.secondImage ? bin.Put(std::span<const std::byte>(otherPng)) : 0;
  Doc doc;
  doc.materials = "[" + _doc.material + (_doc.secondMaterial.empty() ? "" : "," + _doc.secondMaterial) + "]";
  doc.nodes = _doc.nodes;
  doc.sceneNodes = "[0]";
  doc.primitive = std::string(R"("attributes":{"POSITION":0,"NORMAL":1)") + (_doc.uvs ? R"(,"TEXCOORD_0":3)" : "") +
                  (_doc.tangent.has_value() ? R"(,"TANGENT":4)" : "") + R"(},"indices":2,"material":0)";
  if (!_doc.secondMaterial.empty())
  {
    doc.primitive += "},{" + doc.primitive.substr(0, doc.primitive.size() - 1) + "1";
  }
  doc.accessors = R"([{"bufferView":0,"componentType":5126,"count":4,"type":"VEC3"},)"
                  R"({"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"},)"
                  R"({"bufferView":2,"componentType":5123,"count":6,"type":"SCALAR"},)"
                  R"({"bufferView":3,"componentType":5126,"count":4,"type":"VEC2"},)"
                  R"({"bufferView":5,"componentType":5126,"count":4,"type":"VEC4"}])";
  doc.views =
    std::format(R"([{{"buffer":0,"byteOffset":0,"byteLength":48}},{{"buffer":0,"byteOffset":48,"byteLength":48}},)"
                R"({{"buffer":0,"byteOffset":96,"byteLength":12}},{{"buffer":0,"byteOffset":{},"byteLength":32}},)"
                R"({{"buffer":0,"byteOffset":{},"byteLength":{}}},{{"buffer":0,"byteOffset":{},"byteLength":64}},)"
                R"({{"buffer":0,"byteOffset":{},"byteLength":{}}}])",
                uvAt, pngAt, png.size(), _doc.tangent.has_value() ? tangentAt : 0, otherAt, _doc.secondImage ? otherPng.size() : 1);
  doc.extra = "," + _doc.textures;
  return Make(doc, bin);
}

} // namespace

// ADR-077: the reader of the parts' glTF files and its JSON reader, which have no Windows in them, and the files as
// committed.
TEST_CLASS(GltfModelTests)
{
public:
  TEST_METHOD(TheJsonReaderReadsWhatAGltfFileHolds)
  {
    NeuronClient::JsonValue value;
    Assert::IsFalse(NeuronClient::ParseJson(R"( {"a":[1,-2.5e1,true,null],"b":"é😀\n","a":3} )", value).has_value());
    Assert::AreEqual(std::size_t{2}, value.keys.size(), L"a key written twice keeps its last value");
    Assert::AreEqual(3.0, value.Find("a")->number);
    Assert::IsTrue(value.Find("a")->Size() == std::optional<std::size_t>{3});
    Assert::AreEqual(std::string("\xC3\xA9\xF0\x9F\x98\x80\n"), value.Find("b")->text);
    NeuronClient::JsonValue numbers;
    Assert::IsFalse(NeuronClient::ParseJson("[2.0, -1, 7]", numbers).has_value());
    Assert::IsFalse(numbers.items[0].Size().has_value(), L"2.0 is no index");
    Assert::IsFalse(numbers.items[1].Size().has_value(), L"-1 is no index");
    for (const std::string_view bad : {"", "[1,]", "{\"a\" 1}", "01", "[1e999]", "\"a", "[1] x", "{\"a\":nul}"})
    {
      NeuronClient::JsonValue refused;
      Assert::IsTrue(NeuronClient::ParseJson(bad, refused).has_value());
    }
  }

  TEST_METHOD(TheSquareReadsWithItsColorAndNormals)
  {
    const Read read = ReadOne(Make(Doc{}));
    Assert::IsFalse(read.fault.has_value());
    Assert::AreEqual(std::size_t{4}, read.table.vertices.size());
    Assert::IsTrue(read.table.indices == std::vector<std::uint32_t>{0, 1, 2, 0, 2, 3});
    Assert::IsTrue(read.table.palette[0] == std::array<float, 4>{0.25f, 0.5f, 0.75f, 1.0f});
    Assert::IsTrue(read.table.paletteFrom[0] == std::optional<std::uint32_t>{0});
    Assert::IsTrue(read.table.palette[2] == std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f}, L"A material no part uses is black");
    Assert::IsTrue(Near(read.table.vertices[0].normal, {0.0f, 0.0f, 1.0f}));
    Assert::IsTrue(read.table.parts[0].boundsMax == Point{1.0f, 1.0f, 0.0f});
  }

  TEST_METHOD(EveryIndexFormAndStrideReads)
  {
    // u8 and u32 indices, none at all, and positions and normals interleaved by a stride with an offset.
    for (const int form : {5121, 5125, 0})
    {
      Bin bin;
      bin.Put(std::span<const Point>(SQUARE));
      bin.Put(std::span<const Point>(UP));
      std::string accessors =
        R"([{"bufferView":0,"componentType":5126,"count":4,"type":"VEC3"},{"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"})";
      Doc doc;
      if (form == 5121)
      {
        constexpr std::array<std::uint8_t, 6> INDICES = {0, 1, 2, 0, 2, 3};
        bin.Put(std::span<const std::uint8_t>(INDICES));
        accessors += R"(,{"bufferView":2,"componentType":5121,"count":6,"type":"SCALAR"}])";
        doc.views =
          R"([{"buffer":0,"byteLength":48},{"buffer":0,"byteOffset":48,"byteLength":48},{"buffer":0,"byteOffset":96,"byteLength":6}])";
      }
      else if (form == 5125)
      {
        constexpr std::array<std::uint32_t, 6> INDICES = {0, 1, 2, 0, 2, 3};
        bin.Put(std::span<const std::uint32_t>(INDICES));
        accessors += R"(,{"bufferView":2,"componentType":5125,"count":6,"type":"SCALAR"}])";
        doc.views =
          R"([{"buffer":0,"byteLength":48},{"buffer":0,"byteOffset":48,"byteLength":48},{"buffer":0,"byteOffset":96,"byteLength":24}])";
      }
      else
      {
        constexpr std::array<std::uint32_t, 3> PAD = {};
        bin.Put(std::span<const std::uint32_t>(PAD));
        accessors =
          R"([{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":1,"componentType":5126,"count":3,"type":"VEC3"}])";
        doc.primitive = R"("attributes":{"POSITION":0,"NORMAL":1},"material":0)";
      }
      doc.accessors = accessors;
      const Read read = ReadOne(Make(doc, bin));
      Assert::IsFalse(read.fault.has_value());
      Assert::AreEqual(form == 0 ? std::size_t{3} : std::size_t{6}, read.table.indices.size());
    }
    // Interleaved: each vertex a position and then its normal, 24 bytes, the accessors 0 and 12 into the view.
    Bin bin;
    std::array<float, 24> interleaved = {};
    for (std::size_t corner = 0; corner < 4; ++corner)
    {
      std::memcpy(&interleaved[corner * 6], SQUARE[corner].data(), sizeof(Point));
      std::memcpy(&interleaved[corner * 6 + 3], UP[corner].data(), sizeof(Point));
    }
    bin.Put(std::span<const float>(interleaved));
    bin.Put(std::span<const std::uint16_t>(SQUARE_INDICES));
    const std::string json = std::format(
      R"({{"asset":{{"version":"2.0"}},"scenes":[{{"nodes":[0]}}],"nodes":[{{"mesh":0}}],"meshes":[{{"primitives":[{{"attributes":)"
      R"({{"POSITION":0,"NORMAL":1}},"indices":2,"material":0}}]}}],"materials":[{}],"accessors":[{{"bufferView":0,"componentType":5126,)"
      R"("count":4,"type":"VEC3"}},{{"bufferView":0,"byteOffset":12,"componentType":5126,"count":4,"type":"VEC3"}},{{"bufferView":1,)"
      R"("componentType":5123,"count":6,"type":"SCALAR"}}],"bufferViews":[{{"buffer":0,"byteLength":96,"byteStride":24}},{{"buffer":0,)"
      R"("byteOffset":96,"byteLength":12}}],"buffers":[{{"byteLength":{}}}]}})",
      HULL, bin.Size());
    const Read read = ReadOne(Glb(json, bin.Bytes()));
    Assert::IsFalse(read.fault.has_value());
    Assert::IsTrue(read.table.vertices[2].position == SQUARE[2]);
    Assert::IsTrue(Near(read.table.vertices[2].normal, {0.0f, 0.0f, 1.0f}));
  }

  TEST_METHOD(ATriangleWithoutNormalsGetsItsFlatNormal)
  {
    Doc doc;
    doc.primitive = R"("attributes":{"POSITION":0},"indices":2,"material":0)";
    const Read read = ReadOne(Make(doc));
    Assert::IsFalse(read.fault.has_value());
    Assert::IsTrue(Near(read.table.vertices[0].normal, {0.0f, 0.0f, 1.0f}));
  }

  TEST_METHOD(NodesPlaceTheirMeshesAndTurnTheirNormals)
  {
    // A translation, a parent's rotation, and a matrix.
    Doc moved;
    moved.nodes = R"([{"rotation":[0,0.7071067811865476,0,0.7071067811865476],"children":[1]},{"mesh":0,"translation":[10,0,0]}])";
    const Read turned = ReadOne(Make(moved));
    Assert::IsFalse(turned.fault.has_value());
    // A quarter turn about +Y carries +X to -Z: the square's first corner, 10 along +X in the child, is 10 along -Z.
    Assert::IsTrue(Near(turned.table.vertices[0].position, {0.0f, 0.0f, -10.0f}, 1e-5f));
    Assert::IsTrue(Near(turned.table.vertices[0].normal, {1.0f, 0.0f, 0.0f}, 1e-6f));
    Doc matrix;
    matrix.nodes = R"([{"mesh":0,"matrix":[1,0,0,0, 0,1,0,0, 0,0,1,0, 5,6,7,1]}])";
    Assert::IsTrue(ReadOne(Make(matrix)).table.vertices[0].position == Point{5.0f, 6.0f, 7.0f});

    // A scale that is not uniform turns a slanted normal by the inverse transpose: a face 45 degrees between +X and +Y,
    // stretched twice along X, faces more toward +Y.
    Bin bin;
    constexpr std::array<Point, 3> SLANT = {{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 1.0f}}};
    const float half = std::sqrt(0.5f);
    const std::array<Point, 3> slantNormals = {{{half, half, 0.0f}, {half, half, 0.0f}, {half, half, 0.0f}}};
    bin.Put(std::span<const Point>(SLANT));
    bin.Put(std::span<const Point>(slantNormals));
    Doc stretched;
    stretched.nodes = R"([{"mesh":0,"scale":[2,1,1]}])";
    stretched.primitive = R"("attributes":{"POSITION":0,"NORMAL":1},"material":0)";
    stretched.accessors =
      R"([{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":1,"componentType":5126,"count":3,"type":"VEC3"}])";
    stretched.views = R"([{"buffer":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":36}])";
    const Read read = ReadOne(Make(stretched, bin));
    Assert::IsFalse(read.fault.has_value());
    const float length = std::sqrt(0.25f + 1.0f);
    Assert::IsTrue(Near(read.table.vertices[0].normal, {0.5f / length, 1.0f / length, 0.0f}, 1e-6f));
    Assert::IsTrue(read.table.vertices[0].position == Point{2.0f, 0.0f, 0.0f});

    // A mirror reverses the winding, so the faces still face their normals.
    Doc mirrored;
    mirrored.nodes = R"([{"mesh":0,"scale":[-1,1,1]}])";
    const Read flipped = ReadOne(Make(mirrored));
    // Each triangle's second and third corners swap: (0, 2, 1) and (0, 3, 2), numbered as first used.
    Assert::IsTrue(flipped.table.indices == std::vector<std::uint32_t>{0, 1, 2, 0, 3, 1});
    Assert::IsTrue(flipped.table.vertices[2].position == Point{-1.0f, 0.0f, 0.0f});
    Assert::IsTrue(Near(flipped.table.vertices[0].normal, {0.0f, 0.0f, 1.0f}));
  }

  TEST_METHOD(CornersAreOneVertexAndTrianglesWithNoAreaAreDropped)
  {
    Bin bin;
    bin.Put(std::span<const Point>(SQUARE));
    bin.Put(std::span<const Point>(UP));
    constexpr std::array<std::uint16_t, 12> INDICES = {0, 1, 2, 0, 2, 3, 0, 1, 2, 0, 0, 1};
    bin.Put(std::span<const std::uint16_t>(INDICES));
    Doc doc;
    doc.accessors =
      R"([{"bufferView":0,"componentType":5126,"count":4,"type":"VEC3"},{"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"},)"
      R"({"bufferView":2,"componentType":5123,"count":12,"type":"SCALAR"}])";
    doc.views =
      R"([{"buffer":0,"byteLength":48},{"buffer":0,"byteOffset":48,"byteLength":48},{"buffer":0,"byteOffset":96,"byteLength":24}])";
    const Read read = ReadOne(Make(doc, bin));
    Assert::IsFalse(read.fault.has_value());
    Assert::AreEqual(std::size_t{4}, read.table.vertices.size(), L"a repeated triangle shares its corners");
    Assert::AreEqual(std::size_t{9}, read.table.indices.size());
    Assert::AreEqual(std::size_t{1}, read.dropped);
  }

  TEST_METHOD(EachFaultSaysWhere)
  {
    Doc sparse;
    sparse.accessors =
      R"([{"bufferView":0,"componentType":5126,"count":4,"type":"VEC3","sparse":{"count":1}},)"
      R"({"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"},{"bufferView":2,"componentType":5123,"count":6,"type":"SCALAR"}])";
    ExpectFault(Make(sparse), "accessors[0].sparse", "sparse");
    Doc draco;
    draco.primitive += R"(,"extensions":{"KHR_draco_mesh_compression":{}})";
    ExpectFault(Make(draco), "meshes[0].primitives[0].extensions", "Draco");
    Doc required;
    required.extra = R"(,"extensionsRequired":["KHR_texture_transform"])";
    ExpectFault(Make(required), "extensionsRequired", "no extension");
    Doc lines;
    lines.primitive += R"(,"mode":1)";
    ExpectFault(Make(lines), "meshes[0].primitives[0].mode", "only triangles");
    Doc external;
    external.bufferExtra = R"(,"uri":"part.bin")";
    ExpectFault(Make(external), "buffers[0].uri", "external");
    Doc textured;
    textured.materials = R"([{"name":"hull","pbrMetallicRoughness":{"baseColorTexture":{"index":0}}}])";
    ExpectFault(Make(textured), "materials[0].pbrMetallicRoughness", "only a texture");
    Doc copy;
    copy.materials = R"([{"name":"hull.001"}])";
    ExpectFault(Make(copy), "materials[0].name", "hull.001");
    Doc none;
    none.primitive = R"("attributes":{"POSITION":0,"NORMAL":1},"indices":2)";
    ExpectFault(Make(none), "meshes[0].primitives[0]", "no material");
    Doc past;
    past.accessors =
      R"([{"bufferView":0,"componentType":5126,"count":5,"type":"VEC3"},)"
      R"({"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"},{"bufferView":2,"componentType":5123,"count":6,"type":"SCALAR"}])";
    ExpectFault(Make(past), "accessors[0]", "runs past");
    Doc empty;
    empty.nodes = R"([{"name":"Lock"}])";
    ExpectFault(Make(empty), "", "no faces");
    std::vector<std::byte> notGlb = Make(Doc{});
    notGlb[0] = std::byte{'X'};
    ExpectFault(notGlb, "the container", "magic");
  }

  TEST_METHOD(APartIsAllGlowOrHasNoneAndTheGlowsColorIsNeverRead)
  {
    Doc glow;
    glow.materials = R"([{"name":"glow","pbrMetallicRoughness":{"baseColorFactor":[0,1,0,1]}}])";
    const Read read = ReadOne(Make(glow));
    Assert::IsTrue(read.table.parts[0].glow);
    Assert::IsFalse(read.table.paletteFrom[0].has_value());
    Doc half;
    half.materials = std::format(R"([{},{{"name":"glow"}}])", HULL);
    half.nodes = R"([{"mesh":0},{"mesh":1}])";
    half.sceneNodes = "[0,1]";
    half.primitive += R"(}]},{"primitives":[{"attributes":{"POSITION":0,"NORMAL":1},"indices":2,"material":1)";
    ExpectFault(Make(half), "meshes[1].primitives[0]", "glow and some are not");
  }

  TEST_METHOD(EveryPartGivesAMaterialOneColor)
  {
    ModelTable table;
    std::size_t dropped = 0;
    Assert::IsFalse(AddGltfPart(Make(Doc{}), 3, table, dropped).has_value());
    Doc close;
    close.materials = R"([{"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.2505,0.5,0.75,1]}}])";
    Assert::IsFalse(AddGltfPart(Make(close), 4, table, dropped).has_value(), L"within 1/1000 a channel");
    Assert::AreEqual(0.25f, table.palette[0][0], L"the first part's colour stands");
    Doc other;
    other.materials = R"([{"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.3,0.5,0.75,1]}}])";
    const std::optional<GltfFault> fault = AddGltfPart(Make(other), 5, table, dropped);
    Assert::IsTrue(fault.has_value());
    Assert::IsTrue(fault.value_or(GltfFault{}).otherPart == std::optional<std::uint32_t>{3});
    Assert::AreEqual(std::size_t{2}, table.parts.size());

    // The lamp's colour is its emission times its strength, at most 1 a channel; black emission leaves its base colour.
    Doc lamp;
    lamp.materials =
      R"([{"name":"lamp","emissiveFactor":[0.5,0.25,0.125],"extensions":{"KHR_materials_emissive_strength":{"emissiveStrength":4}},)"
      R"("pbrMetallicRoughness":{"baseColorFactor":[0.1,0.1,0.1,1]}}])";
    const Read lit = ReadOne(Make(lamp));
    Assert::IsTrue(lit.table.palette[3] == std::array<float, 4>{1.0f, 1.0f, 0.5f, 1.0f});
    Doc dark;
    dark.materials = R"([{"name":"lamp","emissiveFactor":[0,0,0],"pbrMetallicRoughness":{"baseColorFactor":[0.1,0.2,0.3,1]}}])";
    Assert::IsTrue(ReadOne(Make(dark)).table.palette[3] == std::array<float, 4>{0.1f, 0.2f, 0.3f, 1.0f});
  }

  TEST_METHOD(NamedEmptyNodesArePointsAndARequiredOneMustBeThere)
  {
    Doc pointed;
    pointed.nodes = R"([{"mesh":0},{"name":"Berth","translation":[55,6,0],"rotation":[0,-0.7071067811865476,0,0.7071067811865476]},)"
                    R"({"name":"Light","extensions":{"KHR_lights_punctual":{"light":0}}},{"name":"Camera","camera":0}])";
    pointed.sceneNodes = "[0,1,2,3]";
    pointed.extra = R"(,"extensions":{"KHR_lights_punctual":{"lights":[{"type":"point"}]}})";
    const Read read = ReadOne(Make(pointed));
    Assert::IsFalse(read.fault.has_value());
    Assert::AreEqual(std::size_t{1}, read.table.attaches.size(), L"a light and a camera are not points");
    const NeuronClient::ModelAttach* berth = read.table.FindAttach(0, "Berth");
    Assert::IsTrue(berth != nullptr);
    Assert::IsTrue(berth->position == Point{55.0f, 6.0f, 0.0f});
    Assert::IsTrue(Near(berth->forward, {1.0f, 0.0f, 0.0f}));

    // The folder loader refuses a part without a point the game needs, naming the file and the point.
    const std::filesystem::path folder = TestFolder("GltfModelTests.MissingNode");
    WriteFile(folder / "Arm.glb", Make(Doc{}));
    constexpr std::array<std::string_view, 1> NEEDED = {"Berth"};
    const std::array<NeuronClient::GltfFile, 1> files = {{{7, "Arm", NEEDED}}};
    ModelTable table;
    std::size_t dropped = 0;
    const std::optional<std::string> fault = NeuronClient::LoadGltfFolder(folder, files, table, dropped);
    Assert::IsTrue(fault.has_value());
    Assert::IsTrue(fault.value_or(std::string{}).find("Arm.glb: the part has no node named Berth") != std::string::npos);
    Assert::IsTrue(table.parts.empty());
    WriteFile(folder / "Arm.glb", Make(pointed));
    Assert::IsFalse(NeuronClient::LoadGltfFolder(folder, files, table, dropped).has_value());
  }

  TEST_METHOD(PointAndSpotLightsReadWithTheirRangeAndCone)
  {
    // ADR-078: KHR_lights_punctual's lights on nodes, in the part's space; a scale moves a light and never stretches it.
    Doc lit;
    lit.extra = R"(,"extensionsUsed":["KHR_lights_punctual"],"extensions":{"KHR_lights_punctual":{"lights":[)"
                R"({"type":"point","color":[1,0.5,0.25],"intensity":200,"range":40},)"
                R"({"type":"spot","intensity":1000,"spot":{"innerConeAngle":0.2,"outerConeAngle":0.6}}]}})";
    lit.nodes = R"([{"mesh":0},{"scale":[3,3,3],"children":[2]},{"name":"Lamp","translation":[1,2,3],)"
                R"("extensions":{"KHR_lights_punctual":{"light":0}}},)"
                R"({"name":"Flood","translation":[0,10,0],"rotation":[-0.7071067811865476,0,0,0.7071067811865476],)"
                R"("extensions":{"KHR_lights_punctual":{"light":1}}}])";
    lit.sceneNodes = "[0,1,3]";
    ModelTable table;
    std::size_t dropped = 0;
    Assert::IsFalse(AddGltfPart(Make(Doc{}), 0, table, dropped).has_value());
    Assert::IsFalse(AddGltfPart(Make(lit), 5, table, dropped).has_value());
    Assert::AreEqual(std::size_t{2}, table.lights.size());
    Assert::AreEqual(std::uint32_t{0}, table.parts[0].lightCount);
    Assert::AreEqual(std::uint32_t{0}, table.parts[1].firstLight);
    Assert::AreEqual(std::uint32_t{2}, table.parts[1].lightCount);
    Assert::IsTrue(table.attaches.empty(), L"a light's node is no point");
    const NeuronClient::ModelLight& point = table.lights[0];
    Assert::AreEqual(std::uint32_t{5}, point.partId);
    Assert::IsTrue(point.kind == NeuronClient::ModelLightKind::Point);
    Assert::IsTrue(point.color == Point{1.0f, 0.5f, 0.25f});
    Assert::AreEqual(200.0f, point.intensityCandela);
    Assert::IsTrue(point.rangeMeters == std::optional<float>{40.0f});
    Assert::IsTrue(Near(point.position, {3.0f, 6.0f, 9.0f}), L"its parent's scale moves it");
    const NeuronClient::ModelLight& spot = table.lights[1];
    Assert::IsTrue(spot.kind == NeuronClient::ModelLightKind::Spot);
    Assert::IsTrue(spot.color == Point{1.0f, 1.0f, 1.0f}, L"glTF's default colour");
    Assert::IsFalse(spot.rangeMeters.has_value());
    Assert::AreEqual(0.2f, spot.innerConeRadians);
    Assert::AreEqual(0.6f, spot.outerConeRadians);
    Assert::IsTrue(Near(spot.position, {0.0f, 10.0f, 0.0f}));
    Assert::IsTrue(Near(spot.direction, {0.0f, -1.0f, 0.0f}), L"a spot points along its node's -Z");

    // A directional light, a negative intensity, a cone out of order, and a node naming no light are refused.
    const auto with = [](std::string_view _light, std::string_view _node = R"({"light":0})")
    {
      Doc doc;
      doc.extra = std::format(R"(,"extensions":{{"KHR_lights_punctual":{{"lights":[{}]}}}})", _light);
      doc.nodes = std::format(R"([{{"mesh":0}},{{"extensions":{{"KHR_lights_punctual":{}}}}}])", _node);
      doc.sceneNodes = "[0,1]";
      return Make(doc);
    };
    ExpectFault(with(R"({"type":"directional"})"), "extensions.KHR_lights_punctual.lights[0].type", "directional");
    ExpectFault(with(R"({"type":"point","intensity":-5})"), "extensions.KHR_lights_punctual.lights[0].intensity", "no less than 0");
    ExpectFault(with(R"({"type":"point","range":0})"), "extensions.KHR_lights_punctual.lights[0].range", "above 0");
    ExpectFault(with(R"({"type":"point","color":[2,1,1]})"), "extensions.KHR_lights_punctual.lights[0].color", "0 to 1");
    ExpectFault(with(R"({"type":"spot","spot":{"innerConeAngle":0.7,"outerConeAngle":0.6}})"),
                "extensions.KHR_lights_punctual.lights[0].spot", "inner < outer");
    ExpectFault(with(R"({"type":"point"})", R"({"light":1})"), "nodes[1].extensions.KHR_lights_punctual.light", "names none");
    Assert::IsTrue(ReadOne(with(R"({"type":"point"})")).table.lights[0].intensityCandela == 1.0f, L"glTF's default intensity");
  }

  TEST_METHOD(ATexturedPartReadsItsImagesTheirWrapsAndItsCoordinates)
  {
    // ADR-079: one image in all three slots of the hull, its sampler clamped along u and mirrored along v; the emission's
    // factor times its strength; the normal map's scale; and tangents made at load, the file giving none.
    Textured textured;
    textured.material =
      R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.25,0.5,0.75,1],"baseColorTexture":{"index":0}},)"
      R"("emissiveTexture":{"index":0},"emissiveFactor":[1,0.5,0.25],)"
      R"("extensions":{"KHR_materials_emissive_strength":{"emissiveStrength":2}},"normalTexture":{"index":0,"scale":0.5}})";
    const Read read = ReadOne(Make(textured));
    const std::string why = read.fault.has_value() ? read.fault->message : std::string();
    Assert::IsFalse(read.fault.has_value(), std::wstring(why.begin(), why.end()).c_str());
    Assert::AreEqual(std::size_t{1}, read.table.images.size(), L"one image, read once for its three slots");
    Assert::AreEqual(2u, read.table.images[0].width);
    Assert::AreEqual(std::uint8_t{200}, read.table.images[0].rgba[5]);
    const NeuronClient::ModelPart& part = read.table.parts[0];
    const NeuronClient::ModelMaterialLook& hull = part.looks[0];
    for (const std::optional<NeuronClient::ModelTexture>& texture : hull.textures)
    {
      Assert::IsTrue(texture.has_value());
      Assert::AreEqual(0u, texture.value_or(NeuronClient::ModelTexture{}).image);
      Assert::IsTrue(texture.value_or(NeuronClient::ModelTexture{}).wrap ==
                     std::array<NeuronClient::ModelWrap, 2>{NeuronClient::ModelWrap::Clamp, NeuronClient::ModelWrap::Mirror});
    }
    Assert::IsTrue(hull.emission == Point{2.0f, 1.0f, 0.5f});
    Assert::AreEqual(0.5f, hull.normalScale);
    for (std::size_t material = 1; material < NeuronClient::MODEL_SURFACE_COUNT; ++material)
    {
      Assert::IsTrue(std::ranges::none_of(part.looks[material].textures, [](const auto& _texture) { return _texture.has_value(); }),
                     L"the hull's images are the hull's alone");
    }
    Assert::IsTrue(read.table.palette[0] == std::array<float, 4>{0.25f, 0.5f, 0.75f, 1.0f}, L"the palette is the factor");
    Assert::AreEqual(std::size_t{4}, read.table.vertices.size());
    Assert::IsTrue(read.table.vertices[2].uv == std::array<float, 2>{1.0f, 0.0f});
    for (const NeuronClient::ModelVertex& vertex : read.table.vertices)
    {
      Assert::IsTrue(vertex.tangent == std::array<float, 4>{1.0f, 0.0f, 0.0f, 1.0f}, L"made as MikkTSpace makes it");
    }

    // A part with no image is as it was: no slot, its coordinates 0, its tangent's sign 1.
    const Read plain = ReadOne(Make(Doc{}));
    Assert::IsFalse(plain.table.parts[0].Textured());
    Assert::IsTrue(plain.table.images.empty());
    Assert::IsTrue(plain.table.vertices[0].uv == std::array<float, 2>{0.0f, 0.0f});
    Assert::IsTrue(plain.table.vertices[0].tangent == std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f});
  }

  TEST_METHOD(ATangentTheFileGivesTurnsWithItsPartAndAMirrorTurnsItsSign)
  {
    Textured textured;
    textured.material = R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.25,0.5,0.75,1]},"normalTexture":{"index":0}})";
    textured.tangent = std::array<float, 4>{1.0f, 0.0f, 0.0f, 1.0f};
    // A quarter turn about +Z carries +X to +Y.
    textured.nodes = R"([{"mesh":0,"rotation":[0,0,0.7071067811865476,0.7071067811865476]}])";
    const Read turned = ReadOne(Make(textured));
    Assert::IsFalse(turned.fault.has_value());
    Assert::IsTrue(Near({turned.table.vertices[0].tangent[0], turned.table.vertices[0].tangent[1], turned.table.vertices[0].tangent[2]},
                        {0.0f, 1.0f, 0.0f}));
    Assert::AreEqual(1.0f, turned.table.vertices[0].tangent[3]);
    textured.nodes = R"([{"mesh":0,"scale":[-1,1,1]}])";
    const Read mirrored = ReadOne(Make(textured));
    Assert::IsTrue(
      Near({mirrored.table.vertices[0].tangent[0], mirrored.table.vertices[0].tangent[1], mirrored.table.vertices[0].tangent[2]},
           {-1.0f, 0.0f, 0.0f}));
    Assert::AreEqual(-1.0f, mirrored.table.vertices[0].tangent[3], L"a mirror turns the bitangent");
  }

  TEST_METHOD(EachTextureFaultSaysWhere)
  {
    const auto with = [](std::string _textures)
    {
      Textured textured;
      textured.textures = std::move(_textures);
      return Make(textured);
    };
    ExpectFault(with(R"("textures":[{"source":0}],"images":[{"bufferView":4,"mimeType":"image/jpeg"}])"), "images[0].mimeType",
                "PNG alone");
    ExpectFault(with(R"("textures":[{"source":0}],"images":[{"uri":"panel.png"}])"), "images[0].uri", "inside its .glb");
    ExpectFault(
      with(
        R"("textures":[{"source":0,"extensions":{"KHR_texture_basisu":{"source":0}}}],"images":[{"bufferView":4,"mimeType":"image/png"}])"),
      "textures[0].extensions", "KTX2");
    Textured set;
    set.material = R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[1,1,1,1],"baseColorTexture":{"index":0,"texCoord":1}}})";
    ExpectFault(Make(set), "materials[0].pbrMetallicRoughness.baseColorTexture.texCoord", "TEXCOORD_0 alone");
    Textured moved;
    moved.material = R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[1,1,1,1],"baseColorTexture":{"index":0,)"
                     R"("extensions":{"KHR_texture_transform":{"scale":[2,2]}}}}})";
    ExpectFault(Make(moved), "materials[0].pbrMetallicRoughness.baseColorTexture.extensions", "KHR_texture_transform");
    Textured bare;
    bare.uvs = false;
    ExpectFault(Make(bare), "meshes[0].primitives[0].attributes", "no TEXCOORD_0");
    Textured big;
    big.imageWidth = 2049;
    big.imageHeight = 1;
    ExpectFault(Make(big), "images[0]", "over the 2048");
    Textured only;
    only.material = R"({"name":"hull","pbrMetallicRoughness":{"baseColorTexture":{"index":0}}})";
    ExpectFault(Make(only), "materials[0].pbrMetallicRoughness", "Mix node");
    Textured glow;
    glow.material = R"({"name":"glow","emissiveFactor":[0.2,0.5,1],"emissiveTexture":{"index":0}})";
    ExpectFault(Make(glow), "", "a glow part takes no image");
  }

  TEST_METHOD(EachMaterialOfAPartCarriesItsOwnImages)
  {
    // ADR-079: the hull takes one image and the panel another, in the same part, each with its own emission factor; and
    // one material naming two images in one slot is refused.
    Textured two;
    two.material = R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.25,0.5,0.75,1],"baseColorTexture":{"index":0}},)"
                   R"("emissiveTexture":{"index":0},"emissiveFactor":[1,0.5,0.25]})";
    two.secondMaterial = R"({"name":"panel","pbrMetallicRoughness":{"baseColorFactor":[0.3,0.3,0.3,1],"baseColorTexture":{"index":1}},)"
                         R"("emissiveTexture":{"index":1},"emissiveFactor":[0.2,0.4,0.6]})";
    two.textures = R"("textures":[{"source":0,"sampler":0},{"source":1}],)"
                   R"("images":[{"bufferView":4,"mimeType":"image/png"},{"bufferView":6,"mimeType":"image/png"}],)"
                   R"("samplers":[{"wrapS":33071,"wrapT":33648}])";
    two.secondImage = true;
    const Read read = ReadOne(Make(two));
    const std::string why = read.fault.has_value() ? read.fault->message : std::string();
    Assert::IsFalse(read.fault.has_value(), std::wstring(why.begin(), why.end()).c_str());
    Assert::AreEqual(std::size_t{2}, read.table.images.size(), L"two images, one for each material");
    Assert::AreEqual(std::uint8_t{200}, read.table.images[0].rgba[0]);
    Assert::AreEqual(std::uint8_t{90}, read.table.images[1].rgba[0]);
    const NeuronClient::ModelPart& part = read.table.parts[0];
    const NeuronClient::ModelMaterialLook& hull = part.looks[0];
    const NeuronClient::ModelMaterialLook& panel = part.looks[1];
    Assert::AreEqual(0u, hull.textures[0].value_or(NeuronClient::ModelTexture{}).image);
    Assert::AreEqual(1u, panel.textures[0].value_or(NeuronClient::ModelTexture{9}).image);
    Assert::IsTrue(panel.textures[0].value_or(NeuronClient::ModelTexture{}).wrap ==
                   std::array<NeuronClient::ModelWrap, 2>{NeuronClient::ModelWrap::Repeat, NeuronClient::ModelWrap::Repeat});
    Assert::IsTrue(hull.emission == Point{1.0f, 0.5f, 0.25f} && panel.emission == Point{0.2f, 0.4f, 0.6f});
    Assert::IsFalse(panel.textures[2].has_value());
    Assert::IsTrue(part.Textured());
    Assert::IsTrue(read.table.palette[1] == std::array<float, 4>{0.3f, 0.3f, 0.3f, 1.0f}, L"the palette still takes the factors");

    Textured clash = two;
    clash.secondMaterial = R"({"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.25,0.5,0.75,1],"baseColorTexture":{"index":1}}})";
    ExpectFault(Make(clash), "meshes[0].primitives[1].material", "hull takes two base colour images in this part");
  }

  TEST_METHOD(PartsThatShareAnImageTakeItOnce)
  {
    // ADR-079: two parts whose files carry the same image, pixel for pixel, hold one image in the table between them.
    ModelTable table;
    std::size_t dropped = 0;
    Assert::IsFalse(AddGltfPart(Make(Textured{}), 0, table, dropped).has_value());
    Assert::IsFalse(AddGltfPart(Make(Textured{}), 1, table, dropped).has_value());
    Assert::AreEqual(std::size_t{1}, table.images.size());
    Assert::AreEqual(0u, table.parts[1].looks[0].textures[0].value_or(NeuronClient::ModelTexture{9}).image);
    Textured other;
    other.imageWidth = 3;
    Assert::IsFalse(AddGltfPart(Make(other), 2, table, dropped).has_value());
    Assert::AreEqual(std::size_t{2}, table.images.size(), L"another image is its own");
    Assert::AreEqual(1u, table.parts[2].looks[0].textures[0].value_or(NeuronClient::ModelTexture{}).image);
  }

  TEST_METHOD(ByteIdenticalImagesAreDecodedOnce)
  {
    // ADR-079: a PNG whose bytes the table already took, through the load's cache, is not decoded again; another is.
    ModelTable table;
    NeuronClient::GltfImageCache images;
    std::size_t dropped = 0;
    Assert::IsFalse(AddGltfPart(Make(Textured{}), 0, table, dropped, &images).has_value());
    Assert::IsFalse(AddGltfPart(Make(Textured{}), 1, table, dropped, &images).has_value());
    Assert::AreEqual(std::size_t{1}, images.decodes, L"the second part's PNG is the first's, byte for byte");
    Assert::AreEqual(std::size_t{1}, table.images.size());
    Assert::AreEqual(0u, table.parts[1].looks[0].textures[0].value_or(NeuronClient::ModelTexture{9}).image);
    Textured other;
    other.imageWidth = 3;
    Assert::IsFalse(AddGltfPart(Make(other), 2, table, dropped, &images).has_value());
    Assert::AreEqual(std::size_t{2}, images.decodes, L"other bytes are decoded");
    Assert::AreEqual(std::size_t{2}, table.images.size());
    Assert::AreEqual(1u, table.parts[2].looks[0].textures[0].value_or(NeuronClient::ModelTexture{}).image);
  }

  TEST_METHOD(APaletteMismatchNamesBothFiles)
  {
    const std::filesystem::path folder = TestFolder("GltfModelTests.PaletteMismatch");
    WriteFile(folder / "First.glb", Make(Doc{}));
    Doc other;
    other.materials = R"([{"name":"hull","pbrMetallicRoughness":{"baseColorFactor":[0.9,0.5,0.75,1]}}])";
    WriteFile(folder / "Second.glb", Make(other));
    const std::array<NeuronClient::GltfFile, 2> files = {{{0, "First", {}}, {1, "Second", {}}}};
    ModelTable table;
    std::size_t dropped = 0;
    const std::string fault = NeuronClient::LoadGltfFolder(folder, files, table, dropped).value_or(std::string{});
    Assert::IsTrue(fault.starts_with("Second.glb: gives hull"));
    Assert::IsTrue(fault.find("First.glb") != std::string::npos);
  }

  TEST_METHOD(NoBudgetHoldsOverTheParts)
  {
    // The parts have no budget (ADR-077). 50,001 triangles of three corners each, no two alike: 150,003 vertices in one
    // part, which the budget of 100,000 refused.
    constexpr std::size_t TRIANGLES = 50'001;
    std::vector<Point> corners;
    corners.reserve(3 * TRIANGLES);
    for (std::size_t triangle = 0; triangle < TRIANGLES; ++triangle)
    {
      const auto x = static_cast<float>(triangle);
      corners.push_back({x, 0.0f, 0.0f});
      corners.push_back({x + 0.5f, 0.0f, 0.0f});
      corners.push_back({x, 1.0f, 0.0f});
    }
    Bin bin;
    bin.Put(std::span<const Point>(corners));
    const std::string json = std::format(
      R"({{"asset":{{"version":"2.0"}},"scenes":[{{"nodes":[0]}}],"nodes":[{{"mesh":0}}],"meshes":[{{"primitives":[{{"attributes":)"
      R"({{"POSITION":0}},"material":0}}]}}],"materials":[{}],"accessors":[{{"bufferView":0,"componentType":5126,"count":{},"type":"VEC3"}}],)"
      R"("bufferViews":[{{"buffer":0,"byteLength":{}}}],"buffers":[{{"byteLength":{}}}]}})",
      HULL, corners.size(), bin.Size(), bin.Size());
    const Read read = ReadOne(Glb(json, bin.Bytes()));
    Assert::IsFalse(read.fault.has_value());
    Assert::AreEqual(corners.size(), read.table.vertices.size());
    Assert::AreEqual(corners.size(), read.table.indices.size());
    Assert::AreEqual(std::size_t{0}, read.dropped);
  }

  // The committed files, as the build copies them beside the executable: every part reads clean, none is empty, no
  // triangle is dropped, the points the game needs are there, and the palette is whole.
  TEST_METHOD(EveryCommittedFileReadsClean)
  {
    std::array<std::vector<std::string_view>, NeuronClient::STATION_PART_COUNT> required;
    for (const NeuronClient::StationNode& node : NeuronClient::STATION_REQUIRED_NODES)
    {
      required[static_cast<std::size_t>(node.part)].push_back(node.name);
    }
    std::vector<NeuronClient::GltfFile> files;
    files.reserve(NeuronClient::STATION_PART_COUNT);
    for (std::uint32_t part = 0; part < NeuronClient::STATION_PART_COUNT; ++part)
    {
      files.push_back({part, NeuronClient::STATION_PART_NAMES[part], required[part]});
    }
    ModelTable table;
    std::size_t dropped = 0;
    const auto started = std::chrono::steady_clock::now();
    const std::optional<std::string> fault = NeuronClient::LoadGltfFolder(ModelsFolder(), files, table, dropped);
    const double milliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    const std::string why = fault.value_or(std::string{});
    Assert::IsFalse(fault.has_value(), std::wstring(why.begin(), why.end()).c_str());
    Logger::WriteMessage(std::format("GltfModel: {} files read in {:.1f} ms: {} vertices, {} triangles, {} dropped.\n", files.size(),
                                     milliseconds, table.vertices.size(), table.indices.size() / 3, dropped)
                           .c_str());
    Assert::AreEqual(files.size(), table.parts.size());
    Assert::AreEqual(std::size_t{0}, dropped);
    for (std::size_t part = 0; part < files.size(); ++part)
    {
      Assert::AreEqual(static_cast<std::uint32_t>(part), table.parts[part].partId);
      Assert::IsTrue(table.parts[part].indexCount > 0);
    }
    Assert::IsTrue(table.parts[static_cast<std::size_t>(NeuronClient::StationPart::ShieldField)].glow);
    for (const std::optional<std::uint32_t>& from : table.paletteFrom)
    {
      Assert::IsTrue(from.has_value(), L"every surface has a colour from some part");
    }
  }

  TEST_METHOD(ThePlatingIsReadIntoTheStationsTableInsideTheBudget)
  {
    // D457 (ADR-079): the plating's two images join the table, each part's plain walls take what its kind takes, the
    // ships none, and every image the game holds, with its mipmaps, keeps inside the budget.
    std::array<std::vector<std::string_view>, NeuronClient::STATION_PART_COUNT> required;
    ModelTable table;
    std::size_t dropped = 0;
    Assert::IsFalse(NeuronClient::LoadGltfFolder(ModelsFolder(), StationFiles(required), table, dropped).has_value());
    const std::uint64_t before = NeuronClient::TableTextureBytes(table);
    const std::size_t images = table.images.size();
    const std::filesystem::path textures = ModelsFolder().parent_path() / L"Textures";
    const std::string fault = NeuronClient::LoadStationPlating(textures, table).value_or(std::string{});
    Assert::AreEqual(std::string{}, fault);
    Assert::AreEqual(images + 2, table.images.size());
    Assert::IsTrue(table.plating.has_value());
    const std::uint64_t bytes = NeuronClient::TableTextureBytes(table);
    Assert::AreEqual(std::uint64_t{2 * 5'592'404}, bytes - before, L"Two of 1,024 a side with their mipmaps");
    Assert::IsTrue(bytes <= NeuronClient::MODEL_TEXTURE_BUDGET_BYTES, L"Every image inside the budget");
    const auto platingOf = [&](NeuronClient::StationPart _part)
    { return table.parts.at(table.Find(static_cast<std::uint32_t>(_part)).value_or(table.parts.size())).plating; };
    Assert::IsTrue(platingOf(NeuronClient::StationPart::CommandCore) == NeuronClient::ModelPlating::Windows);
    Assert::IsTrue(platingOf(NeuronClient::StationPart::DepotTank) == NeuronClient::ModelPlating::Panels);
    Assert::IsTrue(platingOf(NeuronClient::StationPart::SeatShip) == NeuronClient::ModelPlating::None);
    // Its mipmaps are made with the parts', the window's light in the colour's alpha among them.
    const NeuronClient::TableMips mips = NeuronClient::MakeTableMips(table);
    const NeuronClient::ModelTable::PlatingImages plating = table.plating.value_or(NeuronClient::ModelTable::PlatingImages{});
    const NeuronClient::TableMips::Chain* const color = mips.Find(plating.color, NeuronClient::MipKind::Color);
    Assert::IsTrue(color != nullptr && color->mips.size() == 10 && color->mips.back().rgba[3] > 0);
    Assert::IsTrue(mips.Find(plating.relief, NeuronClient::MipKind::Normal) != nullptr);

    // A folder without them names the file, and leaves the table as it was.
    ModelTable bare;
    const std::string missing = NeuronClient::LoadStationPlating(textures / L"Nowhere", bare).value_or(std::string{});
    Assert::IsTrue(missing.starts_with("PlatingColor.png"));
    Assert::IsTrue(bare.images.empty() && !bare.plating.has_value());
  }

  TEST_METHOD(TheLoadSideBySideMakesTheTableReadingInOrderMakes)
  {
    // ADR-081: LoadGltfFolder reads the parts and decodes the PNGs on threads side by side; the table is the one adding the
    // parts one by one in order makes, as the load did before, with the same cache of PNGs.
    std::array<std::vector<std::string_view>, NeuronClient::STATION_PART_COUNT> required;
    const std::vector<NeuronClient::GltfFile> files = StationFiles(required);
    ModelTable inOrder;
    NeuronClient::GltfImageCache images;
    std::size_t droppedInOrder = 0;
    for (const NeuronClient::GltfFile& file : files)
    {
      std::ifstream in(ModelsFolder() / std::format("{}.glb", file.name), std::ios::binary);
      Assert::IsTrue(static_cast<bool>(in));
      const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      const std::span<const std::byte> view(reinterpret_cast<const std::byte*>(bytes.data()), bytes.size());
      Assert::IsFalse(AddGltfPart(view, file.partId, inOrder, droppedInOrder, &images).has_value());
    }
    ModelTable sideBySide;
    std::size_t dropped = 0;
    NeuronClient::GltfLoadCost cost;
    Assert::IsFalse(NeuronClient::LoadGltfFolder(ModelsFolder(), files, sideBySide, dropped, &cost).has_value());
    Assert::AreEqual(droppedInOrder, dropped);
    Assert::IsTrue(SameTable(inOrder, sideBySide), L"the same table, bit for bit");
    Assert::IsTrue(cost.parseMilliseconds > 0.0 && cost.decodeMilliseconds > 0.0, L"the side-by-side load ran, and was timed");
  }

  TEST_METHOD(AFaultInTheLoadSideBySideIsNamedAsReadingInOrderNamesIt)
  {
    // A file that goes missing after another is read: the load names it as the load in order always has.
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroGltfLoadFaultTest";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    std::array<std::vector<std::string_view>, NeuronClient::STATION_PART_COUNT> required;
    const std::vector<NeuronClient::GltfFile> files = StationFiles(required);
    for (std::size_t at = 0; at + 1 < files.size(); ++at)
    {
      const std::string name = std::format("{}.glb", files[at].name);
      std::filesystem::copy_file(ModelsFolder() / name, folder / name);
    }
    ModelTable table;
    std::size_t dropped = 0;
    const std::optional<std::string> fault = NeuronClient::LoadGltfFolder(folder, files, table, dropped);
    std::filesystem::remove_all(folder);
    Assert::IsTrue(fault.has_value());
    Assert::AreEqual(std::format("{}.glb is missing", files.back().name), *fault);
    Assert::IsTrue(table.parts.empty(), L"the table is empty on a fault");
  }
};

} // namespace NeuronClientTests
