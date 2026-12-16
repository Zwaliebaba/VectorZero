#pragma once

#include "ModelTable.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace NeuronClient
{

// The models as files (ADR-076): one Wavefront OBJ a part, edited by hand in Blender, read at startup into a ModelTable
// of exactly the shape the baked table had (ADR-072). The reader is ours (R14) and a pure function over text, so that
// it is tested without a file; Tools/StationModels/ObjModel.py applies the same rules on Linux, without the game.
//
//   Read      v, vn, f (v, v/vt, v//vn, v/vt/vn; negative indices; polygons of 3 or more corners), usemtl, comments.
//   Ignored   vt, o, g, s, mtllib, l, and any other keyword.
//   Polygons  triangulated by ear clipping in their best-fit plane (Newell's normal), concave ones included.
//   Normals   a vn is made unit when it is off by more than 1e-5, and one of zero length is a fault; a face with no vn
//             gets its flat normal.
//   Corners   that share a position, a normal and a material are one vertex, in the order they are first used.
//   Dropped   a triangle whose cross product is no longer than 1e-9 m², as Blender may export: counted, not refused.

/// The seven materials, by the names a file gives them with usemtl, in the order of their numbers.
inline constexpr std::array<std::string_view, MODEL_MATERIAL_COUNT> MODEL_MATERIAL_NAMES = {"hull",  "panel",  "glass", "lamp",
                                                                                            "truss", "accent", "glow"};
/// The budget over every part: the vertices, and the bytes the baked layout would take for them (ADR-072).
inline constexpr std::size_t MODEL_BUDGET_VERTICES = 100'000;
inline constexpr std::size_t MODEL_BUDGET_BYTES = 3'000'000;
/// A normal further than this from unit length is made unit.
inline constexpr double MODEL_UNIT_TOLERANCE = 1.0e-5;
/// A triangle whose cross product's square is no more than this, in m⁴, has no area to draw and is dropped.
inline constexpr double MODEL_DEGENERATE_CROSS_SQUARED = 1.0e-18;

/// Why a file was refused: the line, from 1, or 0 for the file as a whole, and what is wrong there.
struct ObjFault
{
  std::size_t line = 0;
  std::string message;
};

/// One file to read: the part's number, and the name of its file without ".obj".
struct ObjFile
{
  std::uint32_t partId = 0;
  std::string_view name;
};

/// The bytes the baked layout would take for a table of these counts (ADR-072): what the budget counts.
[[nodiscard]] std::size_t ModelTableBytes(std::size_t _partCount, std::size_t _vertexCount, std::size_t _indexCount) noexcept;

/// Reads the OBJ text _text as the part _partId and adds it at the end of _table, its indices and vertices after the
/// parts before it. On a fault, including the budget over all of _table's parts, _table is as it was. A triangle with no
/// area is dropped and counted in _droppedTriangles.
[[nodiscard]] std::optional<ObjFault> AddObjPart(std::string_view _text, std::uint32_t _partId, ModelTable& _table,
                                                 std::size_t& _droppedTriangles);

/// Reads <_folder>/<name>.obj for each of _files, in order, into _outTable. On a fault it returns what to tell the
/// player, naming the file and its line ("Keel.obj, line 12: ..."), and _outTable is empty.
[[nodiscard]] std::optional<std::string> LoadObjFolder(const std::filesystem::path& _folder, std::span<const ObjFile> _files,
                                                       ModelTable& _outTable, std::size_t& _droppedTriangles);

} // namespace NeuronClient
