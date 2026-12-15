#include "pch.h"

#include "ModelTable.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::ModelFault;
using NeuronClient::ModelTable;
using NeuronClient::ReadModelTable;

namespace NeuronClientTests
{

namespace
{

/// A table written field by field, as a tool of the layout writes it (ADR-072), for a test to spoil.
class TableBytes
{
public:
  template <typename T> void Put(T _value)
  {
    std::array<std::byte, sizeof(T)> raw = {};
    std::memcpy(raw.data(), &_value, sizeof(T));
    m_bytes.insert(m_bytes.end(), raw.begin(), raw.end());
  }
  /// Writes _value over what is at _offset.
  template <typename T> void Set(std::size_t _offset, T _value)
  {
    std::memcpy(m_bytes.data() + _offset, &_value, sizeof(T));
  }
  [[nodiscard]] std::vector<std::byte>& Bytes() noexcept
  {
    return m_bytes;
  }

private:
  std::vector<std::byte> m_bytes;
};

// Where the fields a test spoils lie in SmallTable's bytes.
constexpr std::size_t FIRST_PART_OFFSET = NeuronClient::MODEL_HEADER_BYTES;
constexpr std::size_t SECOND_PART_OFFSET = FIRST_PART_OFFSET + NeuronClient::MODEL_PART_BYTES;
constexpr std::size_t PART_FIRST_INDEX_OFFSET = 4;
constexpr std::size_t PART_INDEX_COUNT_OFFSET = 8;
constexpr std::size_t PART_BASE_VERTEX_OFFSET = 12;
constexpr std::size_t VERTICES_OFFSET = SECOND_PART_OFFSET + NeuronClient::MODEL_PART_BYTES;
constexpr std::size_t VERTEX_MATERIAL_OFFSET = 24;
constexpr std::uint32_t SMALL_VERTEX_COUNT = 7;
constexpr std::uint32_t SMALL_INDEX_COUNT = 9;
constexpr std::size_t INDICES_OFFSET = VERTICES_OFFSET + SMALL_VERTEX_COUNT * NeuronClient::MODEL_VERTEX_BYTES;

/// Two parts: a quad of four vertices and two triangles, then a triangle of three whose indices lean on its base vertex.
[[nodiscard]] TableBytes SmallTable()
{
  TableBytes table;
  for (const char letter : NeuronClient::MODEL_TABLE_MAGIC)
  {
    table.Put(letter);
  }
  table.Put<std::uint32_t>(2);
  table.Put<std::uint32_t>(SMALL_VERTEX_COUNT);
  table.Put<std::uint32_t>(SMALL_INDEX_COUNT);

  const auto part = [&table](std::uint32_t _id, std::uint32_t _firstIndex, std::uint32_t _indexCount, std::int32_t _baseVertex)
  {
    table.Put(_id);
    table.Put(_firstIndex);
    table.Put(_indexCount);
    table.Put(_baseVertex);
    for (const float bound : {-1.0f, 0.0f, -2.0f, 1.0f, 40.0f, 2.0f})
    {
      table.Put(bound);
    }
    table.Put<std::uint32_t>(0);
    table.Put<std::uint32_t>(0);
  };
  part(7, 0, 6, 0);
  part(3, 6, 3, 4);

  for (std::uint32_t vertex = 0; vertex < SMALL_VERTEX_COUNT; ++vertex)
  {
    table.Put(static_cast<float>(vertex));
    table.Put(0.5f);
    table.Put(-1.0f);
    table.Put(0.0f);
    table.Put(1.0f);
    table.Put(0.0f);
    table.Put<std::uint32_t>(vertex % NeuronClient::MODEL_MATERIAL_GLOW); // every solid material, and no glow
  }
  for (const std::uint32_t index : {0U, 1U, 2U, 0U, 2U, 3U, 0U, 1U, 2U})
  {
    table.Put(index);
  }
  return table;
}

[[nodiscard]] ModelFault Read(TableBytes& _bytes, ModelTable& _outTable)
{
  return ReadModelTable(std::span<const std::byte>(_bytes.Bytes()), _outTable);
}

} // namespace

// ADR-072: the reader of the baked table of models, which has no Windows in it.
TEST_CLASS(ModelTableTests)
{
public:
  TEST_METHOD(ATableIsReadAsItWasWritten)
  {
    TableBytes bytes = SmallTable();
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::None);
    Assert::AreEqual(std::size_t{2}, table.parts.size());
    Assert::AreEqual(std::size_t{SMALL_VERTEX_COUNT}, table.vertices.size());
    Assert::AreEqual(std::size_t{SMALL_INDEX_COUNT}, table.indices.size());

    const NeuronClient::ModelPart& second = table.parts[1];
    Assert::AreEqual(3U, second.partId);
    Assert::AreEqual(6U, second.firstIndex);
    Assert::AreEqual(3U, second.indexCount);
    Assert::AreEqual(4, second.baseVertex);
    Assert::AreEqual(-2.0f, second.boundsMin[2]);
    Assert::AreEqual(40.0f, second.boundsMax[1]);

    Assert::AreEqual(5.0f, table.vertices[5].position[0]);
    Assert::AreEqual(1.0f, table.vertices[5].normal[1]);
    Assert::AreEqual(5U, table.vertices[5].material);
    Assert::AreEqual(3U, table.indices[5]);

    Assert::IsTrue(table.Find(3) == std::size_t{1}, L"A part is found by its id, not by where it lies");
    Assert::IsTrue(table.Find(7) == std::size_t{0});
    Assert::IsFalse(table.Find(4).has_value());
  }

  TEST_METHOD(ABadMagicIsRefused)
  {
    TableBytes bytes = SmallTable();
    bytes.Set<char>(3, '2');
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::BadMagic);
    Assert::IsTrue(table.parts.empty() && table.vertices.empty() && table.indices.empty(), L"A refused table leaves nothing behind");
  }

  TEST_METHOD(WhatIsShorterThanAHeaderIsRefused)
  {
    TableBytes bytes = SmallTable();
    bytes.Bytes().resize(NeuronClient::MODEL_HEADER_BYTES - 1);
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::TooShort);
    Assert::IsTrue(ReadModelTable({}, table) == ModelFault::TooShort);
  }

  TEST_METHOD(CountsThatRunPastTheEndAreRefused)
  {
    // Each count in turn asks for one record more than the bytes hold, then for as many as 32 bits can say.
    for (const std::size_t offset : {std::size_t{4}, std::size_t{8}, std::size_t{12}})
    {
      for (const std::uint32_t more : {1U, 0xFFFF'FFFFU})
      {
        TableBytes bytes = SmallTable();
        std::uint32_t count = 0;
        std::memcpy(&count, bytes.Bytes().data() + offset, sizeof(count));
        bytes.Set<std::uint32_t>(offset, more == 1U ? count + 1 : more);
        ModelTable table;
        Assert::IsTrue(Read(bytes, table) == ModelFault::CountsPastEnd);
      }
    }

    // A table cut short, and one with a byte left over: the size is exact.
    TableBytes cut = SmallTable();
    cut.Bytes().pop_back();
    ModelTable table;
    Assert::IsTrue(Read(cut, table) == ModelFault::CountsPastEnd);
    TableBytes over = SmallTable();
    over.Put<std::uint8_t>(0);
    Assert::IsTrue(Read(over, table) == ModelFault::CountsPastEnd);
  }

  TEST_METHOD(AnIndexCountThatIsNotAMultipleOfThreeIsRefused)
  {
    TableBytes bytes = SmallTable();
    bytes.Set<std::uint32_t>(FIRST_PART_OFFSET + PART_INDEX_COUNT_OFFSET, 5);
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::NotWholeTriangles);
  }

  TEST_METHOD(APartThatRunsPastTheIndexTableIsRefused)
  {
    TableBytes bytes = SmallTable();
    bytes.Set<std::uint32_t>(SECOND_PART_OFFSET + PART_FIRST_INDEX_OFFSET, 9);
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::PartPastIndices);

    TableBytes wrapped = SmallTable();
    wrapped.Set<std::uint32_t>(SECOND_PART_OFFSET + PART_FIRST_INDEX_OFFSET, 0xFFFF'FFFEU);
    Assert::IsTrue(Read(wrapped, table) == ModelFault::PartPastIndices, L"A first index that wraps with its count is past the end too");
  }

  TEST_METHOD(AnIndexOutOfRangeIsRefused)
  {
    // The first part's last index names the vertex after the last.
    TableBytes bytes = SmallTable();
    bytes.Set<std::uint32_t>(INDICES_OFFSET + 5 * NeuronClient::MODEL_INDEX_BYTES, SMALL_VERTEX_COUNT);
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::IndexOutOfRange);

    // The second part's indices are in range only with its own base vertex: one more, and its last is past the end.
    TableBytes leaning = SmallTable();
    leaning.Set<std::int32_t>(SECOND_PART_OFFSET + PART_BASE_VERTEX_OFFSET, 5);
    Assert::IsTrue(Read(leaning, table) == ModelFault::IndexOutOfRange);

    // A base vertex below zero puts its first index before the first vertex.
    TableBytes before = SmallTable();
    before.Set<std::int32_t>(SECOND_PART_OFFSET + PART_BASE_VERTEX_OFFSET, -1);
    Assert::IsTrue(Read(before, table) == ModelFault::IndexOutOfRange);
  }

  TEST_METHOD(AMaterialThePipelineLacksIsRefused)
  {
    TableBytes bytes = SmallTable();
    bytes.Set<std::uint32_t>(VERTICES_OFFSET + VERTEX_MATERIAL_OFFSET, NeuronClient::MODEL_MATERIAL_COUNT);
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::BadMaterial);
  }

  TEST_METHOD(APartAllOfGlowIsMarkedAndOneHalfGlowIsRefused)
  {
    // C-21: the glow is light, drawn by the pipeline's second pass, so a part is all glow or has none. The second
    // part's three vertices are 4, 5 and 6.
    TableBytes bytes = SmallTable();
    for (std::size_t vertex = 4; vertex < SMALL_VERTEX_COUNT; ++vertex)
    {
      bytes.Set<std::uint32_t>(VERTICES_OFFSET + vertex * NeuronClient::MODEL_VERTEX_BYTES + VERTEX_MATERIAL_OFFSET,
                               NeuronClient::MODEL_MATERIAL_GLOW);
    }
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::None);
    Assert::IsFalse(table.parts[0].glow);
    Assert::IsTrue(table.parts[1].glow);

    TableBytes half = SmallTable();
    half.Set<std::uint32_t>(VERTICES_OFFSET + 4 * NeuronClient::MODEL_VERTEX_BYTES + VERTEX_MATERIAL_OFFSET,
                            NeuronClient::MODEL_MATERIAL_GLOW);
    Assert::IsTrue(Read(half, table) == ModelFault::MixedGlow);
    Assert::IsTrue(table.parts.empty());
  }

  TEST_METHOD(ATableOfNothingIsATable)
  {
    TableBytes bytes;
    for (const char letter : NeuronClient::MODEL_TABLE_MAGIC)
    {
      bytes.Put(letter);
    }
    for (int count = 0; count < 3; ++count)
    {
      bytes.Put<std::uint32_t>(0);
    }
    ModelTable table;
    Assert::IsTrue(Read(bytes, table) == ModelFault::None);
    Assert::IsTrue(table.parts.empty());
  }
};

} // namespace NeuronClientTests
