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

// The models as files (ADR-077): one glTF 2.0 binary file a part, edited in Blender, read at startup into a ModelTable.
// The reader is ours (R14), with our own JSON reader (Json.h), and a pure function over bytes, so that it is tested
// without a file; Tools/StationModels/GltfModel.py applies the same rules on Linux, without the game.
//
//   Container  GLB version 2: a JSON chunk, and one BIN chunk that buffer 0 is; a buffer with a uri is a fault.
//   Scene      the default scene's node tree, each node by TRS or a matrix: every mesh node's triangles in the part's
//              space, normals by the inverse transpose, made unit; a node that mirrors reverses its triangles' winding.
//   Meshes     primitives of mode 4; POSITION float32 VEC3; NORMAL float32 VEC3, or the flat normal; indices u8, u16 or
//              u32, or none; byteStride and byteOffset. Every primitive names a material.
//   Materials  the name is one of the seven. A surface's colour is its baseColorFactor RGB, linear; the lamp's is
//              emissiveFactor times KHR_materials_emissive_strength when that is not black, each channel at most 1. The
//              glow's colour is never read. Every part gives a material the same colour, within 1/1000 a channel.
//   Attach     a named node with no mesh, camera or light: its position in the part's space and its -Z, made unit.
//   Lights     KHR_lights_punctual's point and spot lights on the scene's nodes (ADR-078): type, colour (0 to 1 a channel),
//              intensity in candela (no less than 0), range (above 0) where given, a spot's cone (0 <= inner < outer <=
//              pi/2), the node's origin in the part's space, and a spot's axis, the node's -Z, made unit.
//   Faults     sparse accessors, Draco, any extensionsRequired, a mode other than 4, a buffer with a uri, a colour only a
//              texture gives; a material outside the seven; a part with no faces, or half glow; the budget; a
//              directional light, or a light outside those rules.
//   Ignored    textures, UVs, tangents, skins, animations and cameras.
//   Corners    that share a position, a normal and a material are one vertex, in the order first used; a triangle whose
//              cross product is no longer than 1e-9 m² is dropped and counted.

/// The seven materials, by the names a file gives them, in the order of their numbers.
inline constexpr std::array<std::string_view, MODEL_MATERIAL_COUNT> MODEL_MATERIAL_NAMES = {"hull",  "panel",  "glass", "lamp",
                                                                                            "truss", "accent", "glow"};
/// The lamp: its colour is its emission's, where it has one.
inline constexpr std::uint32_t MODEL_MATERIAL_LAMP = 3;
/// The budget over every part: the vertices, and the bytes the baked layout would take for them (ADR-072).
inline constexpr std::size_t MODEL_BUDGET_VERTICES = 100'000;
inline constexpr std::size_t MODEL_BUDGET_BYTES = 3'000'000;
/// A normal further than this from unit length is made unit.
inline constexpr double MODEL_UNIT_TOLERANCE = 1.0e-5;
/// A triangle whose cross product's square is no more than this, in m⁴, has no area to draw and is dropped.
inline constexpr double MODEL_DEGENERATE_CROSS_SQUARED = 1.0e-18;
/// Two parts give a material one colour when every channel agrees within this.
inline constexpr float MODEL_PALETTE_TOLERANCE = 1.0e-3f;

/// Why a file was refused: where in it, a JSON path such as "meshes[0].primitives[2].mode" or a part of the container,
/// empty for the part as a whole; and what is wrong there.
struct GltfFault
{
  std::string where;
  std::string message;
  std::optional<std::uint32_t> otherPart; // the part that gave a colour this file contradicts
};

/// One file to read: the part's number, the name of its file without ".glb", and the points the game needs it to name.
struct GltfFile
{
  std::uint32_t partId = 0;
  std::string_view name;
  std::span<const std::string_view> requiredNodes;
};

/// The bytes the baked layout would take for a table of these counts (ADR-072): what the budget counts.
[[nodiscard]] std::size_t ModelTableBytes(std::size_t _partCount, std::size_t _vertexCount, std::size_t _indexCount) noexcept;

/// Reads the glTF binary _bytes as the part _partId and adds it at the end of _table: its triangles after the parts
/// before it, its colours to the palette, its points to the attaches, its lights to the lights. On a fault _table is as it was: a colour another
/// part gave otherwise, the budget over all of _table's parts, or anything the reader refuses. A triangle with no area is
/// dropped and counted in _droppedTriangles.
[[nodiscard]] std::optional<GltfFault> AddGltfPart(std::span<const std::byte> _bytes, std::uint32_t _partId, ModelTable& _table,
                                                   std::size_t& _droppedTriangles);

/// Reads <_folder>/<name>.glb for each of _files, in order, into _outTable. On a fault it returns what to tell the player,
/// naming the file and where in it ("Keel.glb, meshes[0].primitives[1].mode: ..."), and _outTable is empty.
[[nodiscard]] std::optional<std::string> LoadGltfFolder(const std::filesystem::path& _folder, std::span<const GltfFile> _files,
                                                        ModelTable& _outTable, std::size_t& _droppedTriangles);

} // namespace NeuronClient
