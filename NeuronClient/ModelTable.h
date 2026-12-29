#pragma once

#include "Png.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace NeuronClient
{

// The models, read and checked (ADR-072, ADR-077, ADR-078): every part's triangles in one index table and one vertex table,
// as the mesh pipeline draws them, the colours of the six surfaces, the named points ships stand by, and the lamps' lights.
// GltfModel.h reads them from the parts' files. The conventions are glTF's: right-handed, a front face counter-clockwise. This file has no Windows in it: it builds wherever the portable code does.

/// The bytes of one vertex in the vertex buffer: ADR-072's 28 and a texture's coordinates and tangent (ADR-079).
inline constexpr std::size_t MODEL_VERTEX_BYTES = 52;
/// The bytes of one vertex in the baked layout ADR-072 had, which the proof of C-29's seed still lays out (ADR-077).
inline constexpr std::size_t MODEL_BAKED_VERTEX_BYTES = 28;
/// How many materials a vertex may name: hull, panel, glass, lamp, truss, accent and glow, 0 to 6.
inline constexpr std::uint32_t MODEL_MATERIAL_COUNT = 7;
/// The glow: light added over the solids and never a solid itself (C-21). A part is all glow or has none.
inline constexpr std::uint32_t MODEL_MATERIAL_GLOW = 6;
/// The materials with a colour of their own, the six before the glow: their colours are the table's palette.
inline constexpr std::size_t MODEL_SURFACE_COUNT = 6;

/// A material's three images within a part (ADR-079): a base colour that multiplies its colour, an emission that goes with
/// its part's lamps, and a normal map. Each is optional, and each material of a part has its own.
enum class ModelSlot : std::uint32_t
{
  BaseColor = 0,
  Emission = 1,
  Normal = 2
};
inline constexpr std::size_t MODEL_SLOT_COUNT = 3;
/// The most pixels an image may have a side, for now: the budget is set from what the textures cost (D320).
inline constexpr std::uint32_t MODEL_IMAGE_MOST_PIXELS = 2048;

/// How a texture's coordinates outside 0 to 1 are taken, as glTF's sampler says (the filter is always trilinear and
/// anisotropic, whatever it says).
enum class ModelWrap : std::uint32_t
{
  Repeat = 0,
  Clamp = 1,
  Mirror = 2
};

/// One image of a part's material, in one of its slots: which of the table's images, and how it wraps along u and v.
struct ModelTexture
{
  std::uint32_t image = 0;
  std::array<ModelWrap, 2> wrap = {ModelWrap::Repeat, ModelWrap::Repeat};
};

/// How a material looks within a part (ADR-079): its images by ModelSlot; its emission's factor times its strength, linear;
/// and its normal map's scale, glTF's normalTexture scale. A material with no image is its palette colour alone.
struct ModelMaterialLook
{
  std::array<std::optional<ModelTexture>, MODEL_SLOT_COUNT> textures = {};
  std::array<float, 3> emission = {1.0f, 1.0f, 1.0f};
  float normalScale = 1.0f;
};

/// What a part's plain walls take of the station's plating, which repeats over them (ADR-079, D457): nothing, its panels, or
/// its panels with their windows lit by the part's lamps.
enum class ModelPlating : std::uint32_t
{
  None = 0,
  Panels = 1,
  Windows = 2
};

/// One part of the table: a run of the index table, and the box that holds it, in the part's own space.
struct ModelPart
{
  std::uint32_t partId = 0; // the game's name for it; the engine only carries it (R9)
  std::uint32_t firstIndex = 0;
  std::uint32_t indexCount = 0;
  std::int32_t baseVertex = 0;
  std::array<float, 3> boundsMin = {};
  std::array<float, 3> boundsMax = {};
  bool glow = false;            // every face is of the glow material: drawn as added light, by the pipeline's second pass
  std::uint32_t firstLight = 0; // its lights, a run of the table's lights (ADR-078)
  std::uint32_t lightCount = 0;
  std::array<ModelMaterialLook, MODEL_SURFACE_COUNT> looks = {}; // by material, the six with a colour (ADR-079)
  ModelPlating plating = ModelPlating::None;                     // what its plain walls take of the table's plating, if it has one

  /// Whether any of its materials has an image.
  [[nodiscard]] bool Textured() const noexcept
  {
    for (const ModelMaterialLook& look : looks)
    {
      for (const std::optional<ModelTexture>& texture : look.textures)
      {
        if (texture.has_value())
        {
          return true;
        }
      }
    }
    return false;
  }
};

/// One vertex, as the table holds it and as the mesh pipeline's input layout reads it (Shader/MeshVS.hlsl).
struct ModelVertex
{
  std::array<float, 3> position = {};
  std::array<float, 3> normal = {};
  std::uint32_t material = 0;
  std::array<float, 2> uv = {};                            // TEXCOORD_0: 0 for a part with no image
  std::array<float, 4> tangent = {0.0f, 0.0f, 0.0f, 1.0f}; // glTF's TANGENT: its direction, and its fourth the bitangent's sign
};
static_assert(sizeof(ModelVertex) == MODEL_VERTEX_BYTES, "ModelVertex is the vertex buffer's 52-byte record");

/// A named point of a part, in the part's own space: where something stands by it, and the way it faces (ADR-077).
struct ModelAttach
{
  std::uint32_t partId = 0;
  std::string name;
  std::array<float, 3> position = {};
  std::array<float, 3> forward = {0.0f, 0.0f, -1.0f}; // the point's -Z, unit length
};

/// What a lamp light is (KHR_lights_punctual): one that shines every way, or a cone. A part has no directional light: the
/// star is the scene's (ADR-078).
enum class ModelLightKind : std::uint32_t
{
  Point = 0,
  Spot = 1
};

/// A light a part carries, in the part's own space (ADR-078): where it is, the way a spot points, and how strong it is, as
/// glTF gives it. It goes up and down with the part's lamps.
struct ModelLight
{
  std::uint32_t partId = 0;
  ModelLightKind kind = ModelLightKind::Point;
  std::array<float, 3> color = {1.0f, 1.0f, 1.0f}; // linear RGB, each 0 to 1
  float intensityCandela = 1.0f;                   // candela, as glTF defines a point's or a spot's intensity
  std::optional<float> rangeMeters;                // where the file says the light ends; nothing for no end
  float innerConeRadians = 0.0f;                   // a spot's: full strength inside this angle from its axis
  float outerConeRadians = 0.785398163f;           // a spot's: none outside this one; glTF's default, a quarter turn's half
  std::array<float, 3> position = {};
  std::array<float, 3> direction = {0.0f, 0.0f, -1.0f}; // a spot's axis: its node's -Z, unit length
};

/// The table, read and checked: what GltfModel.h accepted can be drawn without another check.
struct ModelTable
{
  std::vector<ModelPart> parts;
  std::vector<ModelVertex> vertices;
  std::vector<std::uint32_t> indices;
  /// The six surfaces' colours, linear RGB and an alpha of 1, as the mesh pass reads them; black where no part uses one.
  std::array<std::array<float, 4>, MODEL_SURFACE_COUNT> palette = {{{0.0f, 0.0f, 0.0f, 1.0f},
                                                                    {0.0f, 0.0f, 0.0f, 1.0f},
                                                                    {0.0f, 0.0f, 0.0f, 1.0f},
                                                                    {0.0f, 0.0f, 0.0f, 1.0f},
                                                                    {0.0f, 0.0f, 0.0f, 1.0f},
                                                                    {0.0f, 0.0f, 0.0f, 1.0f}}};
  /// Which part first gave each surface its colour, or nothing for one no part uses.
  std::array<std::optional<std::uint32_t>, MODEL_SURFACE_COUNT> paletteFrom = {};
  std::vector<ModelAttach> attaches;
  /// Every part's lights, part by part in the order of parts: a part's are lights[firstLight, firstLight + lightCount).
  std::vector<ModelLight> lights;
  /// Every part's images, read from their PNG, 8-bit RGBA, each once; a part's slots name them (ADR-079).
  std::vector<PngImage> images;
  /// The plating's two among images, its colour with its windows' light in its alpha and its normals; none without it.
  struct PlatingImages
  {
    std::uint32_t color = 0;
    std::uint32_t relief = 0;
  };
  std::optional<PlatingImages> plating;

  /// Where the part with _partId is in parts, or nothing when the table has none.
  [[nodiscard]] std::optional<std::size_t> Find(std::uint32_t _partId) const noexcept;
  /// The point _name of the part _partId, or nothing.
  [[nodiscard]] const ModelAttach* FindAttach(std::uint32_t _partId, std::string_view _name) const noexcept;
};

} // namespace NeuronClient
