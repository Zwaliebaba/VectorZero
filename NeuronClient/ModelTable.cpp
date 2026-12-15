#include "pch.h"

#include "ModelTable.h"

#include <algorithm>
#include <bit>
#include <cstring>
#include <utility>

namespace NeuronClient
{

namespace
{

// The table is little-endian and so is every machine the game is built for, so a record is copied as it lies.
static_assert(std::endian::native == std::endian::little, "ReadModelTable copies little-endian records as they lie");
static_assert(sizeof(float) == 4, "the table's floats are IEEE 754 singles");

/// Copies one value out of _bytes at _offset, which the caller has checked is inside it.
template <typename T> [[nodiscard]] T ValueAt(std::span<const std::byte> _bytes, std::size_t _offset) noexcept
{
  T value;
  std::memcpy(&value, _bytes.data() + _offset, sizeof(T));
  return value;
}

[[nodiscard]] ModelFault Check(ModelTable& _table) noexcept
{
  const std::int64_t vertexCount = static_cast<std::int64_t>(_table.vertices.size());
  for (const ModelPart& part : _table.parts)
  {
    if (part.indexCount % 3 != 0)
    {
      return ModelFault::NotWholeTriangles;
    }
    if (static_cast<std::uint64_t>(part.firstIndex) + part.indexCount > _table.indices.size())
    {
      return ModelFault::PartPastIndices;
    }
    for (std::uint32_t index = part.firstIndex; index < part.firstIndex + part.indexCount; ++index)
    {
      const std::int64_t vertex = static_cast<std::int64_t>(_table.indices[index]) + part.baseVertex;
      if (vertex < 0 || vertex >= vertexCount)
      {
        return ModelFault::IndexOutOfRange;
      }
    }
  }
  const bool materialsKnown =
    std::ranges::all_of(_table.vertices, [](const ModelVertex& _vertex) { return _vertex.material < MODEL_MATERIAL_COUNT; });
  if (!materialsKnown)
  {
    return ModelFault::BadMaterial;
  }
  // A part is drawn by one pipeline or the other, the solids' or the glow's, so it is all glow or has none.
  for (ModelPart& part : _table.parts)
  {
    const auto glowAt = [&](std::uint32_t _index)
    {
      const std::int64_t vertex = static_cast<std::int64_t>(_table.indices[_index]) + part.baseVertex;
      return _table.vertices[static_cast<std::size_t>(vertex)].material == MODEL_MATERIAL_GLOW;
    };

    part.glow = part.indexCount > 0 && glowAt(part.firstIndex);
    for (std::uint32_t index = part.firstIndex; index < part.firstIndex + part.indexCount; ++index)
    {
      if (glowAt(index) != part.glow)
      {
        return ModelFault::MixedGlow;
      }
    }
  }
  return ModelFault::None;
}

} // namespace

std::optional<std::size_t> ModelTable::Find(std::uint32_t _partId) const noexcept
{
  const auto found = std::ranges::find(parts, _partId, &ModelPart::partId);
  return found != parts.end() ? std::optional<std::size_t>{static_cast<std::size_t>(found - parts.begin())} : std::nullopt;
}

ModelFault ReadModelTable(std::span<const std::byte> _bytes, ModelTable& _outTable)
{
  _outTable = {};
  if (_bytes.size() < MODEL_HEADER_BYTES)
  {
    return ModelFault::TooShort;
  }
  if (std::memcmp(_bytes.data(), MODEL_TABLE_MAGIC.data(), MODEL_TABLE_MAGIC.size()) != 0)
  {
    return ModelFault::BadMagic;
  }
  const std::uint64_t partCount = ValueAt<std::uint32_t>(_bytes, 4);
  const std::uint64_t vertexCount = ValueAt<std::uint32_t>(_bytes, 8);
  const std::uint64_t indexCount = ValueAt<std::uint32_t>(_bytes, 12);
  // In 64 bits no count of 32 can overflow the sum. The size is exact: a table with bytes left over is not one a
  // tool of this layout wrote.
  const std::uint64_t needed =
    MODEL_HEADER_BYTES + partCount * MODEL_PART_BYTES + vertexCount * MODEL_VERTEX_BYTES + indexCount * MODEL_INDEX_BYTES;
  if (needed != _bytes.size())
  {
    return ModelFault::CountsPastEnd;
  }

  ModelTable table;
  table.parts.resize(static_cast<std::size_t>(partCount));
  table.vertices.resize(static_cast<std::size_t>(vertexCount));
  table.indices.resize(static_cast<std::size_t>(indexCount));

  std::size_t offset = MODEL_HEADER_BYTES;
  for (ModelPart& part : table.parts)
  {
    part.partId = ValueAt<std::uint32_t>(_bytes, offset);
    part.firstIndex = ValueAt<std::uint32_t>(_bytes, offset + 4);
    part.indexCount = ValueAt<std::uint32_t>(_bytes, offset + 8);
    part.baseVertex = ValueAt<std::int32_t>(_bytes, offset + 12);
    part.boundsMin = ValueAt<std::array<float, 3>>(_bytes, offset + 16);
    part.boundsMax = ValueAt<std::array<float, 3>>(_bytes, offset + 28);
    offset += MODEL_PART_BYTES;
  }
  if (!table.vertices.empty())
  {
    std::memcpy(table.vertices.data(), _bytes.data() + offset, table.vertices.size() * MODEL_VERTEX_BYTES);
    offset += table.vertices.size() * MODEL_VERTEX_BYTES;
  }
  if (!table.indices.empty())
  {
    std::memcpy(table.indices.data(), _bytes.data() + offset, table.indices.size() * MODEL_INDEX_BYTES);
  }

  const ModelFault fault = Check(table);
  if (fault == ModelFault::None)
  {
    _outTable = std::move(table);
  }
  return fault;
}

} // namespace NeuronClient
