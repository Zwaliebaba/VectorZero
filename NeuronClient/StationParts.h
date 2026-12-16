#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace NeuronClient
{

// Every part of the station and the ships, edited by hand with Tools/StationModels/PartNames.py, which Check.py holds it
// equal to, name for name and number for number. A part's file is GameData/Models/<name>.glb (ADR-077), and its number
// is its partId in the table. A new part takes the next free number, and a number is never given to another part.
enum class StationPart : std::uint32_t
{
  Keel = 0,         // the lifter's berth, the reactor and its radiators: the foot of every station
  DepotTier = 1,    // a length of spine with two cradles: one for every two levels of the Depot
  DepotTank = 2,    // one tank, at +X of its tier: one a level
  ShipyardEnd = 3,  // the spider at each end of the Shipyard's frame
  ShipyardBay = 4,  // one bay of the frame a hull is built in: one a level
  HabitatRing = 5,  // one ring: one a level
  DockHub = 6,      // one length of the Dock's hub, the socket of one arm: one a level
  DockArm = 7,      // one arm, along +X: one a level
  CommandCore = 8,  // Command at level 1, with the lock toward +Z
  CommandDeck = 9,  // one deck on the core: one for each level above 1
  CommandCap = 10,  // the roof over the topmost deck
  LabCore = 11,     // the drum the booms pass through
  LabBoom = 12,     // one instrument boom, along X: one a level
  ArrayMast = 13,   // a length of mast with a dish: one a level
  ArrayTip = 14,    // the mast's head, with its fine antennae
  Collar = 15,      // the empty place of a free site
  BuildFrame = 16,  // the scaffold round a section in build, stretched along the spire to fit
  ShieldField = 17, // the Shield's glow, a capsule all of glow, made for a station 600 m tall
  ShieldCoil = 18,  // one coil of the field, round the spire, with no lamp: one a level
  SeatShip = 19,    // the seat's own ship, 30 m
  SurveyShip = 20,  // the survey ship, 45 m
  GuardShip = 21,   // the guard ship, 60 m
  Freighter = 22,   // the freighter, 110 m
  Settler = 23,     // the settler, 120 m
  Trader = 24,      // the trader's ship, 80 m
  Raider = 25       // a raider, 50 m
};

inline constexpr std::uint32_t STATION_PART_COUNT = 26;

/// Each part's file, GameData/Models/<name>.glb, in the order of the parts' numbers.
inline constexpr std::array<std::string_view, STATION_PART_COUNT> STATION_PART_NAMES = {
  "Keel",        "DepotTier",  "DepotTank",  "ShipyardEnd", "ShipyardBay", "HabitatRing", "DockHub", "DockArm",    "CommandCore",
  "CommandDeck", "CommandCap", "LabCore",    "LabBoom",     "ArrayMast",   "ArrayTip",    "Collar",  "BuildFrame", "ShieldField",
  "ShieldCoil",  "SeatShip",   "SurveyShip", "GuardShip",   "Freighter",   "Settler",     "Trader",  "Raider",
};

/// A named point of a part that the game places by (ADR-077): an empty node of that name in the part's file. A part
/// whose file lacks one the game needs is refused at load.
struct StationNode
{
  StationPart part;
  std::string_view name;
};

/// Command's lock: the middle of its face, its -Z out of the face. The seat's ship docks there and Command's berths line it.
inline constexpr std::string_view STATION_LOCK_NODE = "Lock";
/// A Dock arm's berth: a waiting ship's tail stands at it, its nose along the point's -Z.
inline constexpr std::string_view STATION_BERTH_NODE = "Berth";
/// The points the game reads, which every load requires.
inline constexpr std::array<StationNode, 2> STATION_REQUIRED_NODES = {{
  {StationPart::CommandCore, STATION_LOCK_NODE},
  {StationPart::DockArm, STATION_BERTH_NODE},
}};

} // namespace NeuronClient
