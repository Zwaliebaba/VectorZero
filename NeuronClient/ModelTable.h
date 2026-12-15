#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronClient
{

// The baked table of models (ADR-072): one file a tool writes and the executable carries, little-endian.
//
//   Header, 16 bytes:    "VZM1", then partCount, vertexCount and indexCount, each a uint32.
//   Parts, 48 bytes:     partId, firstIndex, indexCount (a multiple of 3), baseVertex (int32, added to each index),
//                        boundsMin[3] and boundsMax[3] in metres, and two reserved uint32.
//   Vertices, 28 bytes:  position[3] in metres and normal[3], floats, then the material, a uint32.
//   Indices:             indexCount values of uint32.
//
// The conventions are glTF's: right-handed, a front face counter-clockwise. This file has no Windows in it: it
// builds wherever the portable code does, and the renderer and the tests read the table through it alone.

inline constexpr std::array<char, 4> MODEL_TABLE_MAGIC = {'V', 'Z', 'M', '1'};
inline constexpr std::size_t MODEL_HEADER_BYTES = 16;
inline constexpr std::size_t MODEL_PART_BYTES = 48;
inline constexpr std::size_t MODEL_VERTEX_BYTES = 28;
inline constexpr std::size_t MODEL_INDEX_BYTES = 4;
/// How many materials a vertex may name: hull, panel, glass, lamp, truss, accent and glow, 0 to 6.
inline constexpr std::uint32_t MODEL_MATERIAL_COUNT = 7;
/// The glow: light added over the solids and never a solid itself (C-21). A part is all glow or has none.
inline constexpr std::uint32_t MODEL_MATERIAL_GLOW = 6;

/// One part of the table: a run of the index table, and the box that holds it, in the part's own space.
struct ModelPart
{
  std::uint32_t partId = 0; // the game's name for it; the engine only carries it (R9)
  std::uint32_t firstIndex = 0;
  std::uint32_t indexCount = 0;
  std::int32_t baseVertex = 0;
  std::array<float, 3> boundsMin = {};
  std::array<float, 3> boundsMax = {};
  bool glow = false; // every face is of the glow material: drawn as added light, by the pipeline's second pass
};

/// One vertex, as the table holds it and as the mesh pipeline's input layout reads it (Shader/MeshVS.hlsl).
struct ModelVertex
{
  std::array<float, 3> position = {};
  std::array<float, 3> normal = {};
  std::uint32_t material = 0;
};
static_assert(sizeof(ModelVertex) == MODEL_VERTEX_BYTES, "ModelVertex is the table's 28-byte record and the vertex buffer's");

/// Why a table was refused.
enum class ModelFault : std::uint8_t
{
  None,
  TooShort,          // not even a header
  BadMagic,          // not "VZM1"
  CountsPastEnd,     // the header's counts need more bytes than there are, or fewer: the size is exact
  NotWholeTriangles, // a part's indexCount is not a multiple of 3
  PartPastIndices,   // a part's run of indices ends beyond the index table
  IndexOutOfRange,   // an index, with its part's baseVertex added, names no vertex
  BadMaterial,       // a vertex names a material the pipeline does not have
  MixedGlow          // a part has faces of the glow material and faces of another

};

/// The table, read and checked: what Read accepted can be drawn without another check.
struct ModelTable
{
  std::vector<ModelPart> parts;
  std::vector<ModelVertex> vertices;
  std::vector<std::uint32_t> indices;

  /// Where the part with _partId is in parts, or nothing when the table has none.
  [[nodiscard]] std::optional<std::size_t> Find(std::uint32_t _partId) const noexcept;
};

/// Reads _bytes into _outTable. On anything but None, _outTable is empty.
[[nodiscard]] ModelFault ReadModelTable(std::span<const std::byte> _bytes, ModelTable& _outTable);

} // namespace NeuronClient
