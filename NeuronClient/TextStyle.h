#pragma once

#include <cstdint>

namespace NeuronClient
{

enum class FontWeight : std::uint8_t
{
  Regular,
  Bold
};

enum class TextAlign : std::uint8_t
{
  Leading,
  Center,
  Trailing
};

/// How a piece of text is set. The face is always Segoe UI (MvpPlan 3.9), which ships with Windows.
struct TextStyle
{
  float emPixels = 16.0f;
  FontWeight weight = FontWeight::Regular;
  TextAlign align = TextAlign::Leading;
  bool singleLine = false;  // controls and tags retain one baseline at their measured width
  float trackingEms = 0.0f; // the room added after each letter, in ems: a heading's capitals stand apart

  [[nodiscard]] friend constexpr bool operator==(const TextStyle&, const TextStyle&) noexcept = default;
};

} // namespace NeuronClient
