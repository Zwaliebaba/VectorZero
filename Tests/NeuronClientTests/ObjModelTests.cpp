#include "pch.h"

#include "ObjModel.h"
#include "StationParts.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::AddObjPart;
using NeuronClient::ModelTable;
using NeuronClient::ObjFault;

namespace NeuronClientTests
{

namespace
{

// The same cases as Tools/StationModels/TestCheck.py, which holds the Python mirror to them.
constexpr std::string_view SQUARE = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nvn 0 0 1\nvt 0 0\n";
/// An L of six corners in the plane z = 0, counter-clockwise from +Z: concave at (1, 1).
constexpr std::string_view ELL = "usemtl hull\nv 0 0 0\nv 2 0 0\nv 2 1 0\nv 1 1 0\nv 1 2 0\nv 0 2 0\nf 1 2 3 4 5 6\n";

/// One part read alone into a table of its own.
struct Read
{
  ModelTable table;
  std::optional<ObjFault> fault;
  std::size_t dropped = 0;
};

[[nodiscard]] Read ReadOne(std::string_view _text)
{
  Read read;
  read.fault = AddObjPart(_text, 0, read.table, read.dropped);
  return read;
}

[[nodiscard]] Read ReadSquare(std::string_view _before, std::string_view _after)
{
  return ReadOne(std::format("{}{}{}", _before, SQUARE, _after));
}

void ExpectFault(std::string_view _text, std::size_t _line, std::string_view _words)
{
  const Read read = ReadOne(_text);
  Assert::IsTrue(read.fault.has_value(), L"the text was accepted");
  const ObjFault fault = read.fault.value_or(ObjFault{});
  Assert::AreEqual(_line, fault.line);
  Assert::IsTrue(fault.message.find(_words) != std::string::npos);
  Assert::IsTrue(read.table.parts.empty() && read.table.vertices.empty() && read.table.indices.empty());
}

[[nodiscard]] bool AllNormals(const ModelTable& _table, const std::array<float, 3>& _normal)
{
  for (const NeuronClient::ModelVertex& vertex : _table.vertices)
  {
    if (vertex.normal != _normal)
    {
      return false;
    }
  }
  return true;
}

/// The area the table's triangles cover in the plane z = 0, signed by their winding.
[[nodiscard]] double AreaInZ(const ModelTable& _table)
{
  double area = 0.0;
  for (std::size_t at = 0; at < _table.indices.size(); at += 3)
  {
    const auto& a = _table.vertices[_table.indices[at]].position;
    const auto& b = _table.vertices[_table.indices[at + 1]].position;
    const auto& c = _table.vertices[_table.indices[at + 2]].position;
    area += 0.5 * ((static_cast<double>(b[0]) - a[0]) * (static_cast<double>(c[1]) - a[1]) -
                   (static_cast<double>(b[1]) - a[1]) * (static_cast<double>(c[0]) - a[0]));
  }
  return area;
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

[[nodiscard]] std::vector<NeuronClient::ObjFile> StationFiles()
{
  std::vector<NeuronClient::ObjFile> files;
  files.reserve(NeuronClient::STATION_PART_COUNT);
  for (std::uint32_t part = 0; part < NeuronClient::STATION_PART_COUNT; ++part)
  {
    files.push_back({part, NeuronClient::STATION_PART_NAMES[part]});
  }
  return files;
}

/// FNV-1a of 64 bits over _bytes.
void Hash(std::uint64_t& _hash, const void* _bytes, std::size_t _count)
{
  constexpr std::uint64_t PRIME = 1099511628211ULL;
  const auto* bytes = static_cast<const unsigned char*>(_bytes);
  for (std::size_t at = 0; at < _count; ++at)
  {
    _hash = (_hash ^ bytes[at]) * PRIME;
  }
}

template <typename T> void HashValue(std::uint64_t& _hash, const T& _value)
{
  Hash(_hash, &_value, sizeof(T));
}

/// The table's hash as the old baked layout lays it out (ADR-072, "VZM1"), field by field.
[[nodiscard]] std::uint64_t TableHash(const ModelTable& _table)
{
  std::uint64_t hash = 14695981039346656037ULL;
  Hash(hash, "VZM1", 4);
  HashValue(hash, static_cast<std::uint32_t>(_table.parts.size()));
  HashValue(hash, static_cast<std::uint32_t>(_table.vertices.size()));
  HashValue(hash, static_cast<std::uint32_t>(_table.indices.size()));
  for (const NeuronClient::ModelPart& part : _table.parts)
  {
    HashValue(hash, part.partId);
    HashValue(hash, part.firstIndex);
    HashValue(hash, part.indexCount);
    HashValue(hash, part.baseVertex);
    HashValue(hash, part.boundsMin);
    HashValue(hash, part.boundsMax);
    HashValue(hash, std::uint64_t{0});
  }
  for (const NeuronClient::ModelVertex& vertex : _table.vertices)
  {
    HashValue(hash, vertex);
  }
  for (const std::uint32_t index : _table.indices)
  {
    HashValue(hash, index);
  }
  return hash;
}

/// What the scripts last baked, NeuronClient/Model/StationParts.bin before it was retired (ADR-076): each part's
/// vertices and triangles, and FNV-1a over the file's 915,836 bytes.
constexpr std::array<std::array<std::size_t, 2>, NeuronClient::STATION_PART_COUNT> SEED_COUNTS = {{
  {1321, 1052}, {346, 256}, {582, 800}, {242, 176},  {528, 304},   {1430, 1384}, {362, 384},   {222, 140},  {568, 340},
  {318, 176},   {285, 180}, {482, 480}, {248, 240},  {1626, 1052}, {748, 396},   {1262, 672},  {1296, 752}, {1538, 3072},
  {768, 1536},  {646, 600}, {721, 652}, {1082, 776}, {982, 608},   {2706, 3120}, {1878, 2560}, {902, 632},
}};
constexpr std::uint64_t SEED_TABLE_HASH = 0xcf466d7c1e8d5437ULL;

} // namespace

// ADR-076: the reader of the parts' OBJ files, which has no Windows in it, and the files as committed.
TEST_CLASS(ObjModelTests)
{
public:
  TEST_METHOD(EveryFormOfACornerReadsAndTheRestIsPassedOver)
  {
    const Read read = ReadSquare("# a comment\nmtllib Materials.mtl\no Square\ng side\ns 1\nl 1 2\nusemtl panel\n",
                                 "f 1 2 3\nf 1/1 3/1 4/1\nf 1//1 2//1 3//1 # after\nf 1/1/1 3/1/1 4/1/1\nfoo bar\n");
    Assert::IsFalse(read.fault.has_value());
    Assert::AreEqual(std::size_t{12}, read.table.indices.size());
    // The flat normal and the vn given agree here, so the corners are shared.
    Assert::AreEqual(std::size_t{4}, read.table.vertices.size());
    for (const NeuronClient::ModelVertex& vertex : read.table.vertices)
    {
      Assert::AreEqual(1U, vertex.material);
    }
    Assert::AreEqual(std::size_t{0}, read.dropped);
  }

  TEST_METHOD(NegativeIndicesCountBackFromTheLastDefined)
  {
    const Read negative = ReadSquare("usemtl hull\n", "f -4//-1 -3//-1 -2//-1\nf -4//1 -2//1 -1//1\n");
    const Read positive = ReadSquare("usemtl hull\n", "f 1//1 2//1 3//1\nf 1//1 3//1 4//1\n");
    Assert::IsFalse(negative.fault.has_value());
    Assert::IsTrue(negative.table.indices == positive.table.indices);
    Assert::AreEqual(TableHash(positive.table), TableHash(negative.table));
  }

  TEST_METHOD(AConvexPolygonIsAFanFromItsFirstCorner)
  {
    const Read read = ReadSquare("usemtl hull\n", "f 1 2 3 4\n");
    Assert::IsTrue(read.table.indices == std::vector<std::uint32_t>{0, 1, 2, 0, 2, 3});
  }

  TEST_METHOD(AConcavePolygonIsClippedIntoTrianglesThatCoverIt)
  {
    const Read read = ReadOne(ELL);
    Assert::IsFalse(read.fault.has_value());
    Assert::AreEqual(std::size_t{12}, read.table.indices.size());
    Assert::AreEqual(3.0, AreaInZ(read.table), 1.0e-9);
    Assert::IsTrue(AllNormals(read.table, {0.0f, 0.0f, 1.0f}));

    // The same L facing -X, in the plane x = 0: it is clipped in its own plane.
    const Read turned = ReadOne("usemtl hull\nv 0 0 0\nv 0 0 2\nv 0 1 2\nv 0 1 1\nv 0 2 1\nv 0 2 0\nf 1 2 3 4 5 6\n");
    Assert::AreEqual(std::size_t{12}, turned.table.indices.size());
    Assert::IsTrue(AllNormals(turned.table, {-1.0f, 0.0f, 0.0f}));
  }

  TEST_METHOD(CornersAreOneVertexWhenPositionNormalAndMaterialAgree)
  {
    const Read read =
      ReadSquare("usemtl hull\n", "vn 0 0 -1\nf 1//1 2//1 3//1\nf 1//1 3//1 4//1\nf 1//2 3//2 2//2\nusemtl truss\nf 1//1 3//1 4//1\n");
    Assert::AreEqual(std::size_t{4 + 3 + 3}, read.table.vertices.size());
    Assert::IsTrue(std::vector<std::uint32_t>(read.table.indices.begin(), read.table.indices.begin() + 6) ==
                   std::vector<std::uint32_t>{0, 1, 2, 0, 2, 3});
  }

  TEST_METHOD(AFaceWithoutNormalsGetsItsFlatNormalAndALongOneIsMadeUnit)
  {
    const Read flat = ReadOne("usemtl hull\nv 0 0 0\nv 0 0 -1\nv 0 1 0\nf 1 2 3\n");
    Assert::IsTrue(AllNormals(flat.table, {1.0f, 0.0f, 0.0f}));
    const Read longNormal = ReadOne("usemtl hull\nv 0 0 0\nv 1 0 0\nv 0 1 0\nvn 0 0 2\nf 1//1 2//1 3//1\n");
    Assert::IsTrue(AllNormals(longNormal.table, {0.0f, 0.0f, 1.0f}));
  }

  TEST_METHOD(TrianglesWithNoAreaAreDroppedAndCounted)
  {
    const Read read = ReadSquare("usemtl hull\n", "v 2 0 0\nf 1 2 3\nf 1 2 5\nf 1 1 2\n");
    Assert::IsFalse(read.fault.has_value());
    Assert::AreEqual(std::size_t{3}, read.table.indices.size());
    Assert::AreEqual(std::size_t{2}, read.dropped);
  }

  TEST_METHOD(EachFaultNamesItsLine)
  {
    const std::string square(SQUARE);
    ExpectFault("usemtl hull.001\n" + square + "f 1 2 3\n", 1, "hull.001");
    ExpectFault(square + "f 1 2 3\n", 7, "before any usemtl");
    ExpectFault("usemtl hull\n" + square + "f 1 2 5\n", 8, "vertex 5");
    ExpectFault("usemtl hull\n" + square + "f 0 1 2\n", 8, "vertex 0");
    ExpectFault("usemtl hull\n" + square + "f -5 1 2\n", 8, "vertex -5");
    ExpectFault("usemtl hull\n" + square + "f 1//2 2//2 3//2\n", 8, "normal 2");
    ExpectFault("usemtl hull\nvn 0 0 0\n", 2, "zero length");
    ExpectFault("usemtl hull\nv 0 x 0\n", 2, "\"x\"");
    ExpectFault("usemtl hull\nv 0 1e39 0\n", 2, "not finite");
    ExpectFault("usemtl hull\nvn nan 0 1\n", 2, "not finite");
    ExpectFault("usemtl hull\n" + square + "f 1 2\n", 8, "three corners");
    ExpectFault("usemtl hull\n" + square + "f 1//1 2 3\n", 8, "some corners");
    ExpectFault("usemtl hull\n" + square, 0, "no faces");
    ExpectFault("usemtl hull\n" + square + "f 1 1 2\n", 0, "no faces");
  }

  TEST_METHOD(APartIsAllGlowOrHasNone)
  {
    const Read glow = ReadSquare("usemtl glow\n", "f 1 2 3\n");
    Assert::IsTrue(glow.table.parts.front().glow);
    Assert::AreEqual(NeuronClient::MODEL_MATERIAL_GLOW, glow.table.vertices.front().material);
    Assert::IsFalse(ReadSquare("usemtl lamp\n", "f 1 2 3\n").table.parts.front().glow);
    ExpectFault(std::format("usemtl glow\n{}f 1 2 3\nusemtl hull\nf 1 3 4\n", SQUARE), 10, "glow and some are not");
  }

  TEST_METHOD(APartFollowsThePartsBeforeIt)
  {
    ModelTable table;
    std::size_t dropped = 0;
    Assert::IsFalse(AddObjPart(std::format("usemtl hull\n{}f 1 2 3 4\n", SQUARE), 7, table, dropped).has_value());
    Assert::IsFalse(AddObjPart("usemtl glow\nv 0 0 -2\nv 3 0 -2\nv 0 40 -2\nf 1 2 3\n", 3, table, dropped).has_value());
    const NeuronClient::ModelPart& second = table.parts[1];
    Assert::AreEqual(3U, second.partId);
    Assert::AreEqual(6U, second.firstIndex);
    Assert::AreEqual(3U, second.indexCount);
    Assert::AreEqual(4, second.baseVertex);
    Assert::AreEqual(-2.0f, second.boundsMin[2]);
    Assert::AreEqual(40.0f, second.boundsMax[1]);
    Assert::IsTrue(second.glow);
    Assert::IsTrue(table.Find(3) == std::optional<std::size_t>{1});
  }

  TEST_METHOD(TheBudgetHoldsOverEveryPart)
  {
    // A strip of quads, each four new corners: 12,501 of them are 50,004 vertices, and two such parts are over the budget.
    std::string strip = "usemtl hull\n";
    constexpr int QUADS = 12'501;
    for (int quad = 0; quad < QUADS; ++quad)
    {
      strip += std::format("v {0} 0 0\nv {0}.5 0 0\nv {0}.5 1 0\nv {0} 1 0\nf -4 -3 -2 -1\n", quad);
    }
    ModelTable table;
    std::size_t dropped = 0;
    Assert::IsFalse(AddObjPart(strip, 0, table, dropped).has_value());
    const std::size_t vertices = table.vertices.size();
    const std::optional<ObjFault> fault = AddObjPart(strip, 1, table, dropped);
    Assert::IsTrue(fault.has_value());
    const ObjFault refused = fault.value_or(ObjFault{});
    Assert::AreEqual(std::size_t{0}, refused.line);
    Assert::IsTrue(refused.message.find("budget") != std::string::npos);
    Assert::AreEqual(std::size_t{1}, table.parts.size());
    Assert::AreEqual(vertices, table.vertices.size());
  }

  TEST_METHOD(AMissingFileIsNamed)
  {
    const std::array<NeuronClient::ObjFile, 1> files = {{{0, "NoSuchPart"}}};
    ModelTable table;
    std::size_t dropped = 0;
    const std::optional<std::string> fault = NeuronClient::LoadObjFolder(ModelsFolder(), files, table, dropped);
    Assert::IsTrue(fault == std::optional<std::string>{"NoSuchPart.obj is missing"});
  }

  // The committed files, as the build copies them beside the executable: they read clean, and they are the table the
  // scripts last baked, to the bit. The first hand edit of a model changes that table: it updates SEED_COUNTS and
  // SEED_TABLE_HASH, or drops them and keeps the rest.
  TEST_METHOD(TheCommittedFilesReadCleanAndAreTheSeedTable)
  {
    const std::vector<NeuronClient::ObjFile> files = StationFiles();
    ModelTable table;
    std::size_t dropped = 0;
    const auto started = std::chrono::steady_clock::now();
    const std::optional<std::string> fault = NeuronClient::LoadObjFolder(ModelsFolder(), files, table, dropped);
    const double milliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
    const std::string why = fault.value_or(std::string{});
    Assert::IsFalse(fault.has_value(), std::wstring(why.begin(), why.end()).c_str());
    Logger::WriteMessage(std::format("ObjModel: {} files read in {:.1f} ms: {} vertices, {} triangles, {} dropped.\n", files.size(),
                                     milliseconds, table.vertices.size(), table.indices.size() / 3, dropped)
                           .c_str());
    Assert::AreEqual(files.size(), table.parts.size());
    Assert::AreEqual(std::size_t{0}, dropped);
    for (std::size_t part = 0; part < files.size(); ++part)
    {
      const std::size_t next = part + 1 < files.size() ? static_cast<std::size_t>(table.parts[part + 1].baseVertex) : table.vertices.size();
      Assert::AreEqual(static_cast<std::uint32_t>(part), table.parts[part].partId);
      Assert::AreEqual(SEED_COUNTS[part][0], next - static_cast<std::size_t>(table.parts[part].baseVertex));
      Assert::AreEqual(SEED_COUNTS[part][1], std::size_t{table.parts[part].indexCount} / 3);
    }
    Assert::AreEqual(SEED_TABLE_HASH, TableHash(table));
    Assert::IsTrue(table.parts[static_cast<std::size_t>(NeuronClient::StationPart::ShieldField)].glow);
  }
};

} // namespace NeuronClientTests
