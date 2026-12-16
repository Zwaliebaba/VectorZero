#pragma once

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
  std::uint32_t materialNumber = 0;                         // 0 to 5
  float lamp = 0.0f;                                        // how far its part's lamps are lit
  std::optional<std::array<float, 3>> baseTexel;            // the base colour image, linear, where the part's slot takes it
  std::optional<std::array<float, 3>> emissionTexel;        // the emission image, linear, where the part's slot takes it
  std::array<float, 3> emissionFactor = {1.0f, 1.0f, 1.0f}; // the part's emission factor times its strength
};

/// The colour a face shows (Shader/MeshPS.hlsl): its material's colour times its base colour texel, lit; a lit lamp its
/// own colour and a lit window 55 per cent of it, by the lamp's share; and its emission texel times the emission's factor
/// times the lamp's share, added, which lights nothing else. A face whose part has no image is as it was before images.
[[nodiscard]] std::array<float, 3> MeshSurfaceColor(const MeshSurface& _surface) noexcept;

} // namespace NeuronClient
