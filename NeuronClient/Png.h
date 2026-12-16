#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace NeuronClient
{

// PNG images, read and written by our own code (R14, ADR-079): the parts' textures are PNG inside their .glb, as
// Blender's glTF Binary export writes them, and this reads them without a library, so that the game, its tests and the
// Linux preview read them alike. It has no Windows in it.
//
//   Read     8-bit grey, grey and alpha, RGB and RGBA; 16-bit of each, taken to 8 by rounding; palette images of 1, 2,
//            4 or 8 bits, their tRNS alpha with them. Every chunk's CRC is checked, and the zlib stream's Adler-32.
//   Refused  an interlaced image; a bit depth or colour type outside those; a critical chunk not known; a chunk or a
//            stream that runs past its end; a palette index past the palette; an image wider or taller than asked.
//   Out      always 8-bit RGBA, row after row from the top, alpha 255 where the image has none.

/// An image of 8-bit RGBA: width x height pixels of four bytes, row after row from the top.
struct PngImage
{
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::uint8_t> rgba;
};

/// The zlib stream _stream inflated: exactly _expectedBytes, or why not. Every length and distance is checked against
/// what the stream and the output hold, and the Adler-32 at its end against what came out.
[[nodiscard]] std::optional<std::string> InflateZlib(std::span<const std::byte> _stream, std::size_t _expectedBytes,
                                                     std::vector<std::uint8_t>& _outBytes);

/// The PNG _bytes as 8-bit RGBA, or why not. An image wider or taller than _mostPixels a side is refused before it is
/// inflated.
[[nodiscard]] std::optional<std::string> DecodePng(std::span<const std::byte> _bytes, std::uint32_t _mostPixels, PngImage& _outImage);

/// _image as a PNG of 8-bit RGBA, each row filtered by Paeth and the stream compressed by our own deflate, with fixed
/// codes: for the images the game makes itself, such as the texture measure's (ADR-079).
[[nodiscard]] std::vector<std::byte> EncodePng(const PngImage& _image);

} // namespace NeuronClient
