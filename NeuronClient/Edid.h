#pragma once

#include <cstddef>
#include <optional>
#include <span>

namespace NeuronClient
{

/// The size of the picture a display reports in its EDID, in millimetres, in the display's native
/// orientation.
struct EdidSize
{
  float widthMillimeters = 0.0f;
  float heightMillimeters = 0.0f;
};

/// Reads the image size from an EDID base block (VESA E-EDID 1.3 and 1.4). It prefers the first
/// detailed timing descriptor, which gives millimetres, and falls back to the basic block's
/// centimetres. Nothing when the block is not an EDID, its checksum is wrong, or it gives no size:
/// a projector, or a size field used for an aspect ratio, as EDID 1.4 allows.
[[nodiscard]] std::optional<EdidSize> ParseEdidSize(std::span<const std::byte> _edid) noexcept;

} // namespace NeuronClient
