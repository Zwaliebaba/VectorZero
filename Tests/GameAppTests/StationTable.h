#pragma once

#include "ModelTable.h"

#include "StationParts.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

// The parts as boxes, for the suites that draw the station without the models' files (ADR-077): a test DLL builds its
// own table, with the seed's colours and points, which the files were written with.

namespace GameAppTests
{

struct Box
{
  std::array<float, 3> low;
  std::array<float, 3> high;
};

// The boxes of the 33 parts, to a tenth of a metre, in the order of their numbers.
inline constexpr std::array<Box, 33> PART_BOXES = {{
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
  {{-0.7f, -0.7f, -2.9f}, {0.7f, 0.7f, -2.9f}},        {{-18.0f, -18.0f, 0.1f}, {18.0f, 18.0f, 60.0f}},
  {{-31.0f, 0.0f, -25.0f}, {31.0f, 77.4f, 25.0f}},     {{-10.0f, 0.0f, -24.3f}, {10.0f, 28.0f, 16.9f}},
  {{-24.5f, 0.0f, -24.4f}, {24.5f, 47.9f, 21.6f}},     {{-12.0f, 0.0f, -26.0f}, {12.0f, 21.4f, 12.0f}},
  {{-30.0f, 0.0f, -31.4f}, {30.0f, 77.6f, 30.0f}},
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
  // The seed palette, the colours the files give (hull, panel, glass, lamp, truss, accent), to the bit.
  const auto color = [](std::uint32_t _red, std::uint32_t _green, std::uint32_t _blue)
  { return std::array<float, 4>{std::bit_cast<float>(_red), std::bit_cast<float>(_green), std::bit_cast<float>(_blue), 1.0f}; };
  table.palette = {color(0x3e1ecf2d, 0x3e3d120b, 0x3e551625), color(0x3d6fcf1e, 0x3d927d1b, 0x3dac81ba),
                   color(0x3b709c42, 0x3be37378, 0x3c55c259), color(0x3f2a3443, 0x3ee3ea1f, 0x3e2f9270),
                   color(0x3e8997e6, 0x3ea488ad, 0x3eb9f586), color(0x3e42d9f3, 0x3ea327de, 0x3ed70e9c)};
  // The seed's points (ADR-077, D318): each stacking part's Top, the sockets, Command's lock, a Dock arm's berth and the
  // Shipyard's frame, each with its -Z, the way it faces: (0, 0, -1) for no turn, (0, 0, 1) for half a turn.
  using NeuronClient::StationPart;
  const auto at = [](StationPart _part, const char* _name, float _height, std::array<float, 3> _forward)
  { return NeuronClient::ModelAttach{static_cast<std::uint32_t>(_part), _name, {0.0f, _height, 0.0f}, _forward}; };
  constexpr std::array<float, 3> NONE = {0.0f, 0.0f, -1.0f};
  constexpr std::array<float, 3> HALF = {0.0f, 0.0f, 1.0f};
  table.attaches = {at(StationPart::Keel, "Top", 44.0f, NONE),
                    at(StationPart::Collar, "Top", 14.0f, NONE),
                    at(StationPart::BuildFrame, "Top", 20.0f, NONE),
                    at(StationPart::DepotTier, "Top", 20.0f, NONE), // no turn since D357, where the seed had 60 degrees
                    at(StationPart::DepotTier, "Tank1", 0.0f, NONE),
                    at(StationPart::DepotTier, "Tank2", 0.0f, HALF),
                    at(StationPart::ShipyardEnd, "Top", 3.0f, NONE),
                    at(StationPart::ShipyardBay, "Top", 42.0f, NONE),
                    at(StationPart::ShipyardBay, "Frame", 21.0f, {0.0f, 1.0f, 0.0f}),
                    at(StationPart::HabitatRing, "Top", 13.0f, NONE),
                    at(StationPart::DockHub, "Top", 12.0f, NONE),
                    at(StationPart::DockHub, "Arm", 0.0f, NONE),
                    at(StationPart::CommandCore, "Top", 36.0f, NONE),
                    at(StationPart::CommandDeck, "Top", 12.0f, NONE),
                    at(StationPart::CommandCap, "Top", 8.0f, NONE),
                    at(StationPart::LabCore, "Top", 24.0f, NONE),
                    at(StationPart::LabCore, "Boom1", 6.5f, NONE),
                    at(StationPart::LabCore, "Boom2", 12.0f, HALF),
                    at(StationPart::LabCore, "Boom3", 17.5f, NONE),
                    at(StationPart::ArrayMast, "Top", 24.0f, {-1.0f, 0.0f, 0.0f}), // a quarter turn on
                    at(StationPart::ArrayTip, "Top", 40.0f, NONE),
                    {static_cast<std::uint32_t>(StationPart::CommandCore), "Lock", {0.0f, 15.0f, 36.0f}, {0.0f, 0.0f, 1.0f}},
                    {static_cast<std::uint32_t>(StationPart::DockArm), "Berth", {55.0f, 6.0f, 0.0f}, {1.0f, 0.0f, 0.0f}}};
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
