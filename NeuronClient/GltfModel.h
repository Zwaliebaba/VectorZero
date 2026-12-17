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
#include <vector>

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
//              directional light, or a light outside those rules; an image of JPEG, WebP or KTX2, or in a file of its own;
//              a texture on a coordinate set other than 0, or moved by KHR_texture_transform; a base colour that only
//              its texture gives; a primitive with an image and no TEXCOORD_0; a part with two images in one slot.
//   Textures   a part's three images (ADR-079): a material's baseColorTexture, emissiveTexture and normalTexture with its
//              scale, each a glTF texture whose image is PNG in a bufferView, no larger than 2048 a side, its sampler's wraps
//              kept; TEXCOORD_0, float32 VEC2, which a primitive whose material takes an image must have; and TANGENT,
//              float32 VEC4, or tangents made at load (MakeTangents) where a normal map has none. Each material of a part
//              takes its own images, one a slot, with its own emission factor and normal scale; an image two parts share,
//              pixel for pixel, the table holds once.
//   Ignored    skins, animations and cameras, a sampler's filters, and an image's alpha.
//   Corners    that share a position, a normal and a material are one vertex, in the order first used; a triangle whose
//              cross product is no longer than 1e-9 m² is dropped and counted.

/// The seven materials, by the names a file gives them, in the order of their numbers.
inline constexpr std::array<std::string_view, MODEL_MATERIAL_COUNT> MODEL_MATERIAL_NAMES = {"hull",  "panel",  "glass", "lamp",
                                                                                            "truss", "accent", "glow"};
/// The lamp: its colour is its emission's, where it has one.
inline constexpr std::uint32_t MODEL_MATERIAL_LAMP = 3;
/// The budget over every part: the vertices, and the bytes the baked layout would take for them (ADR-072).
inline constexpr std::size_t MODEL_BUDGET_VERTICES = 100'000;
inline constexpr std::size_t MODEL_BUDGET_BYTES = 6'500'000; // 100,000 vertices at 52 bytes and 3 indices a vertex: ADR-079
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

/// What a load cost, for the startup timeline (ADR-081), in wall time: its files read; its parts read from their bytes,
/// their PNGs aside; each distinct PNG decoded; and the parts added to the table, in order. The parts are read side by
/// side, and the PNGs decoded side by side, on as many threads as the machine runs; a load that met a fault is read again
/// in order, where the parse is the time less the read and the decodes, and takes in the adding. The tangents' time is
/// part of the parse, summed over the threads.
struct GltfLoadCost
{
  double readMilliseconds = 0.0;
  double parseMilliseconds = 0.0;
  double decodeMilliseconds = 0.0;
  double assembleMilliseconds = 0.0;
  double tangentMilliseconds = 0.0;
};

/// The PNGs a table's images were decoded from, kept for one load so that a part's image whose file bytes are another's
/// is not decoded again (ADR-079): each PNG's bytes and the image of the table it is, and how many PNGs were decoded,
/// for the tests. It belongs to one table, the one AddGltfPart is given with it, and is filled only when a part is added.
struct GltfImageCache
{
  struct Entry
  {
    std::vector<std::byte> png;
    std::uint32_t image = 0;
  };
  std::vector<Entry> entries;
  std::size_t decodes = 0;
  /// The time this load spent decoding and making tangents.
  GltfLoadCost cost;

  /// The table's image whose PNG is _png, byte for byte, if any was read.
  [[nodiscard]] std::optional<std::uint32_t> Find(std::span<const std::byte> _png) const noexcept;
};

/// One file to read: the part's number, the name of its file without ".glb", and the points the game needs it to name.
struct GltfFile
{
  std::uint32_t partId = 0;
  std::string_view name;
  std::span<const std::string_view> requiredNodes;
};

/// Gives each of _vertices whose tangent's fourth is 0 a tangent from the triangles of _indices that use it, as MikkTSpace
/// weighs them: each triangle's way u grows, laid on the corner's normal and weighed by the corner's angle, summed and made
/// unit; and the sign of its bitangent, the way up the image, which glTF's v runs down (ADR-079). A corner with no extent
/// in the image takes any direction across its normal. Vertices are already one per position, normal and coordinates,
/// so MikkTSpace's split of a vertex whose corners disagree is not made.
void MakeTangents(std::vector<ModelVertex>& _vertices, std::span<const std::uint32_t> _indices);

/// The bytes a table of these counts would take, each vertex MODEL_VERTEX_BYTES: what the budget counts.
[[nodiscard]] std::size_t ModelTableBytes(std::size_t _partCount, std::size_t _vertexCount, std::size_t _indexCount) noexcept;

/// Reads the glTF binary _bytes as the part _partId and adds it at the end of _table: its triangles after the parts
/// before it, its colours to the palette, its points to the attaches, its lights to the lights. On a fault _table is as it was: a colour another
/// part gave otherwise, the budget over all of _table's parts, or anything the reader refuses. A triangle with no area is
/// dropped and counted in _droppedTriangles. With _images, a PNG byte for byte one _table already took is not decoded
/// again; one that decodes to an image _table holds, pixel for pixel, is that image either way.
[[nodiscard]] std::optional<GltfFault> AddGltfPart(std::span<const std::byte> _bytes, std::uint32_t _partId, ModelTable& _table,
                                                   std::size_t& _droppedTriangles, GltfImageCache* _images = nullptr);

/// Reads <_folder>/<name>.glb for each of _files into _outTable, each PNG of the same bytes decoded once: the parts and
/// the PNGs on threads side by side, and the table as reading them in order makes it, bit for bit (ADR-081). On a
/// fault it returns what to tell the player, naming the file and where in it ("Keel.glb, meshes[0].primitives[1].mode:
/// ..."), and _outTable is empty. With _cost, what the load cost (GltfLoadCost).
[[nodiscard]] std::optional<std::string> LoadGltfFolder(const std::filesystem::path& _folder, std::span<const GltfFile> _files,
                                                        ModelTable& _outTable, std::size_t& _droppedTriangles,
                                                        GltfLoadCost* _cost = nullptr);

} // namespace NeuronClient
