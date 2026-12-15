#pragma once

#include "ModelTable.h"

#include <array>
#include <cstddef>
#include <cstdint>

// The baked table's parts as boxes, for the suites that draw the station without the executable's resource
// (ADR-072): the resource is the executable's, so a test DLL builds its own table.

namespace GameAppTests
{

struct Box
{
  std::array<float, 3> low;
  std::array<float, 3> high;
};

// The boxes of the 26 parts of the baked table, to a tenth of a metre, in the order of their numbers.
inline constexpr std::array<Box, 26> PART_BOXES = {{
  {{-47.0f, 0.2f, -14.9f}, {47.0f, 44.0f, 14.9f}},     {{-8.3f, 0.0f, -9.5f}, {8.3f, 20.0f, 9.5f}},
  {{4.5f, 1.0f, -7.7f}, {23.1f, 19.9f, 7.7f}},         {{-20.8f, 0.0f, -20.8f}, {20.8f, 3.0f, 20.8f}},
  {{-20.9f, -0.3f, -21.5f}, {20.9f, 42.3f, 20.9f}},    {{-26.2f, 0.0f, -38.0f}, {26.2f, 13.0f, 38.0f}},
  {{-10.0f, 0.0f, -10.0f}, {10.0f, 12.0f, 10.0f}},     {{9.0f, 0.1f, -2.5f}, {55.0f, 11.9f, 2.5f}},
  {{-44.0f, 0.0f, -26.0f}, {44.0f, 36.0f, 36.4f}},     {{-44.0f, 0.0f, -19.1f}, {44.0f, 12.0f, 19.1f}},
  {{-22.0f, 0.0f, -19.1f}, {22.0f, 15.2f, 19.1f}},     {{-13.0f, 0.0f, -13.0f}, {13.0f, 24.0f, 13.0f}},
  {{-38.0f, -4.5f, -4.5f}, {53.0f, 4.5f, 4.5f}},       {{-4.2f, 0.0f, -8.0f}, {16.9f, 24.2f, 8.0f}},
  {{-7.1f, -0.1f, -4.5f}, {7.1f, 40.0f, 4.6f}},        {{-16.4f, 0.0f, -16.3f}, {16.4f, 14.0f, 16.3f}},
  {{-31.9f, -0.4f, -31.9f}, {31.9f, 20.4f, 31.9f}},    {{-140.0f, -25.0f, -140.0f}, {140.0f, 625.0f, 140.0f}},
  {{-125.5f, -0.5f, -125.5f}, {125.5f, 0.5f, 125.5f}}, {{-5.0f, -7.4f, -15.0f}, {5.0f, 7.4f, 15.0f}},
  {{-20.7f, -10.5f, -22.5f}, {20.7f, 10.5f, 22.5f}},   {{-14.4f, -11.5f, -30.0f}, {14.4f, 11.5f, 30.0f}},
  {{-19.0f, -5.5f, -55.0f}, {19.0f, 5.5f, 55.0f}},     {{-17.7f, -17.7f, -60.0f}, {17.7f, 17.7f, 60.0f}},
  {{-15.0f, -10.0f, -40.0f}, {15.0f, 12.1f, 40.0f}},   {{-17.4f, -9.0f, -25.0f}, {17.4f, 9.0f, 25.0f}},
}};

/// A table with every part as a box of its size and nothing to draw: the view reads only the parts. They are laid
/// in the reverse of their numbers, since a part is found by its number and not by where it lies.
[[nodiscard]] inline NeuronClient::ModelTable BoxedParts()
{
  NeuronClient::ModelTable table;
  for (std::size_t number = PART_BOXES.size(); number-- > 0;)
  {
    NeuronClient::ModelPart part;
    part.partId = static_cast<std::uint32_t>(number);
    part.indexCount = 36;
    part.boundsMin = PART_BOXES[number].low;
    part.boundsMax = PART_BOXES[number].high;
    table.parts.push_back(part);
  }
  return table;
}

/// The boxed table, made once, for a screen that keeps a pointer to it: the base view and the system screen draw their
/// base as its station with it (D296).
[[nodiscard]] inline const NeuronClient::ModelTable& StationTable()
{
  static const NeuronClient::ModelTable STATION_TABLE = BoxedParts();
  return STATION_TABLE;
}

} // namespace GameAppTests
