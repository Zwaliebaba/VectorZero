#include "pch.h"

#include "Edid.h"

#include <array>
#include <cstdint>

namespace NeuronClient
{

namespace
{

constexpr std::size_t BASE_BLOCK_BYTES = 128;
constexpr std::array<std::uint8_t, 8> HEADER = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00};

// The basic block's maximum image size, in whole centimetres (EDID 1.4, bytes 0x15 and 0x16).
constexpr std::size_t WIDTH_CENTIMETERS_BYTE = 0x15;
constexpr std::size_t HEIGHT_CENTIMETERS_BYTE = 0x16;

// The first detailed timing descriptor (bytes 0x36 to 0x47). Its first two bytes are a pixel
// clock, zero when the slot holds something else; bytes 12 to 14 are the image size in millimetres,
// the low eight bits of each and then the high four bits of both.
constexpr std::size_t FIRST_DESCRIPTOR_BYTE = 0x36;
constexpr std::size_t DESCRIPTOR_WIDTH_LOW = 12;
constexpr std::size_t DESCRIPTOR_HEIGHT_LOW = 13;
constexpr std::size_t DESCRIPTOR_SIZE_HIGH = 14;

// Below this, a size field is an aspect ratio or a placeholder, not a picture.
constexpr unsigned SMALLEST_PLAUSIBLE_MILLIMETERS = 20;

[[nodiscard]] unsigned ByteAt(std::span<const std::byte> _edid, std::size_t _index) noexcept
{
  return std::to_integer<unsigned>(_edid[_index]);
}

} // namespace

std::optional<EdidSize> ParseEdidSize(std::span<const std::byte> _edid) noexcept
{
  if (_edid.size() < BASE_BLOCK_BYTES)
  {
    return std::nullopt;
  }
  for (std::size_t index = 0; index < HEADER.size(); ++index)
  {
    if (ByteAt(_edid, index) != HEADER[index])
    {
      return std::nullopt;
    }
  }
  unsigned sum = 0;
  for (std::size_t index = 0; index < BASE_BLOCK_BYTES; ++index)
  {
    sum += ByteAt(_edid, index);
  }
  if (sum % 256 != 0)
  {
    return std::nullopt;
  }

  const std::size_t descriptor = FIRST_DESCRIPTOR_BYTE;
  const bool isTiming = ByteAt(_edid, descriptor) != 0 || ByteAt(_edid, descriptor + 1) != 0;
  if (isTiming)
  {
    const unsigned high = ByteAt(_edid, descriptor + DESCRIPTOR_SIZE_HIGH);
    const unsigned width = ByteAt(_edid, descriptor + DESCRIPTOR_WIDTH_LOW) | ((high & 0xF0u) << 4u);
    const unsigned height = ByteAt(_edid, descriptor + DESCRIPTOR_HEIGHT_LOW) | ((high & 0x0Fu) << 8u);
    if (width >= SMALLEST_PLAUSIBLE_MILLIMETERS && height >= SMALLEST_PLAUSIBLE_MILLIMETERS)
    {
      return EdidSize{static_cast<float>(width), static_cast<float>(height)};
    }
  }

  const unsigned widthCentimeters = ByteAt(_edid, WIDTH_CENTIMETERS_BYTE);
  const unsigned heightCentimeters = ByteAt(_edid, HEIGHT_CENTIMETERS_BYTE);
  if (widthCentimeters * 10 >= SMALLEST_PLAUSIBLE_MILLIMETERS && heightCentimeters * 10 >= SMALLEST_PLAUSIBLE_MILLIMETERS)
  {
    return EdidSize{static_cast<float>(widthCentimeters * 10), static_cast<float>(heightCentimeters * 10)};
  }
  return std::nullopt;
}

} // namespace NeuronClient
