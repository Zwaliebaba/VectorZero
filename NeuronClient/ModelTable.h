#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronClient
{

// The models, read and checked (ADR-072, ADR-076): every part's triangles in one index table and one vertex table, as the
// mesh pipeline draws them. ObjModel.h reads them from the parts' files. The conventions are glTF's: right-handed, a front
// face counter-clockwise. This file has no Windows in it: it builds wherever the portable code does.

/// The bytes of one vertex, in the vertex buffer as in the baked layout ADR-072 had.
inline constexpr std::size_t MODEL_VERTEX_BYTES = 28;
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
static_assert(sizeof(ModelVertex) == MODEL_VERTEX_BYTES, "ModelVertex is the vertex buffer's 28-byte record");

/// The table, read and checked: what ObjModel.h accepted can be drawn without another check.
struct ModelTable
{
  std::vector<ModelPart> parts;
  std::vector<ModelVertex> vertices;
  std::vector<std::uint32_t> indices;

  /// Where the part with _partId is in parts, or nothing when the table has none.
  [[nodiscard]] std::optional<std::size_t> Find(std::uint32_t _partId) const noexcept;
};

} // namespace NeuronClient
