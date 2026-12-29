#pragma once

#include "ModelTable.h"
#include "Png.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronClient
{

// A part's images made ready to draw (ADR-079), with no Windows in it: their mipmaps, made at load, and the rule a lit
// face takes its colour by, which Shader/MeshPS.hlsl follows to the letter, so that it is tested without a GPU.

/// What an image holds, which decides how its mipmaps are averaged.
enum class MipKind : std::uint8_t
{
  Color, // a base colour or an emission, sRGB: averaged in linear light, as the GPU's sRGB view reads it
  Normal // a normal map, its directions in tangent space: averaged and made unit again
};

/// Every mipmap of _image after its own, each half the one before a side and at least 1, to 1 x 1: each texel the mean of
/// the 2 x 2 it covers, the last row or column taken again where a side is odd.
[[nodiscard]] std::vector<PngImage> MakeMips(const PngImage& _image, MipKind _kind);

/// How a table's image is read where a part's slot names it: a normal map's slot as one, any other as a colour.
[[nodiscard]] constexpr MipKind MipKindOf(std::size_t _slot) noexcept
{
  return _slot == static_cast<std::size_t>(ModelSlot::Normal) ? MipKind::Normal : MipKind::Color;
}

/// The mipmaps of a table's images, made before the GPU's textures are (ADR-081): MakeMips's chain for each of the table's
/// images and each way a part's slot reads it, in the order the parts first name them, then the plating's two.
struct TableMips
{
  struct Chain
  {
    std::uint32_t image = 0;
    MipKind kind = MipKind::Color;
    std::vector<PngImage> mips;
  };
  std::vector<Chain> chains;

  /// The chain of the table's image _image read as _kind, if one was made.
  [[nodiscard]] const Chain* Find(std::uint32_t _image, MipKind _kind) const noexcept
  {
    for (const Chain& chain : chains)
    {
      if (chain.image == _image && chain.kind == _kind)
      {
        return &chain;
      }
    }
    return nullptr;
  }
};

/// Every chain _table's parts and its plating need, each made on a thread of its own, side by side, as MakeMips makes it alone.
[[nodiscard]] TableMips MakeTableMips(const ModelTable& _table);

/// The most GPU memory the game's images may take with their mipmaps, by TableTextureBytes: 96 MiB (ADR-079, D457).
inline constexpr std::uint64_t MODEL_TEXTURE_BUDGET_BYTES = 96ull * 1024 * 1024;

/// The bytes _table's images take in the GPU's memory with their mipmaps, four a texel, an image once for each way its
/// mipmaps are made. What Direct3D allocates is a little more, by its alignment.
[[nodiscard]] std::uint64_t TableTextureBytes(const ModelTable& _table);

/// The light _display, an 8-bit sRGB value, gives: sRGB's own curve.
[[nodiscard]] float LinearFromSrgb8(std::uint8_t _display) noexcept;
/// The 8-bit sRGB value nearest the light _linear, 0 to 1.
[[nodiscard]] std::uint8_t Srgb8FromLinear(float _linear) noexcept;

/// What a face is lit by and what it shows, for MeshSurfaceColor: the material's colour from the palette, its images'
/// texels where its part's slot takes the material, and the part's lamp.
struct MeshSurface
{
  std::array<float, 3> material = {};                       // the palette's colour of the face's material, linear
  std::array<float, 3> light = {};                          // the star, the fill, the ambient and the lamps' lights on it
  std::array<float, 3> lampColor = {};                      // the palette's lamp colour
  std::array<float, 3> panelColor = {};                     // the palette's panel colour: what a lamp's face is while it is off
  std::uint32_t materialNumber = 0;                         // 0 to 5
  float lamp = 0.0f;                                        // how far its part's lamps are lit
  std::optional<std::array<float, 3>> baseTexel;            // the base colour image, linear, where the part's slot takes it
  std::optional<std::array<float, 3>> emissionTexel;        // the emission image, linear, where the part's slot takes it
  std::array<float, 3> emissionFactor = {1.0f, 1.0f, 1.0f}; // the part's emission factor times its strength
  bool litRooms = false;                                    // the look: lit glass, emission and a lit lamp above the screen's white
};

/// Where the lit rooms' shoulder begins, in light, and how many times their light lit glass, a part's emission and a
/// fully lit lamp's face show under it (Shader/MeshPS.hlsl).
inline constexpr float MESH_SHOULDER = 0.6f;
inline constexpr float MESH_LIT_ROOMS_LEVEL = 3.0f;

/// _light with its largest channel bent under the screen's white above MESH_SHOULDER, and its hue kept: the other two
/// channels are scaled with it (Shader/MeshPS.hlsl, Shouldered).
[[nodiscard]] std::array<float, 3> MeshShouldered(const std::array<float, 3>& _light) noexcept;

/// The colour a face shows (Shader/MeshPS.hlsl): its material's colour times its base colour texel, lit; a lit lamp its
/// own colour and a lit window 55 per cent of it, by the lamp's share, a lamp that is off the panel's colour, lit; and
/// its emission texel times the emission's factor times the lamp's share, added, which lights nothing else. A face
/// whose part has no image is as it was before images. With the lit rooms, lit glass and the emission show
/// MESH_LIT_ROOMS_LEVEL times their light, a lamp's face as much by the square of its lamps' share, and what that adds is
/// bent under the screen's white (MeshShouldered).
[[nodiscard]] std::array<float, 3> MeshSurfaceColor(const MeshSurface& _surface) noexcept;

} // namespace NeuronClient
