#pragma once

#include "ModelTable.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace NeuronClient
{

// Every part of the station, the ships and the works on the ground, edited by hand with Tools/StationModels/PartNames.py,
// which Check.py holds it equal to, name for name and number for number. A part's file is GameData/Models/<name>.glb
// (ADR-077), and its number is its partId in the table. A new part takes the next free number, and a number is never given to
// another part.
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
  Raider = 25,      // a raider, 50 m
  Exhaust = 26,     // the seat's ship's engine's core, all of glow: its hot face, seen through the throat (C-36)
  Plume = 27,       // the room its plume is drawn in while it burns, all of glow (C-46)
  MineHead = 28,    // the Mine on the ground: its head, with the headframe over the shaft
  MineBin = 29,     // one bin of the Mine, on a ring round its head: one a level
  IceStill = 30,    // the Ice works on the ground: its still
  IceTank = 31,     // one tank of the Ice works, on a ring round its still: one a level
  LifterFoot = 32   // the pad and the mast the lifter's cable comes down to
};

inline constexpr std::uint32_t STATION_PART_COUNT = 33;

/// Each part's file, GameData/Models/<name>.glb, in the order of the parts' numbers.
inline constexpr std::array<std::string_view, STATION_PART_COUNT> STATION_PART_NAMES = {
  "Keel",        "DepotTier",  "DepotTank",  "ShipyardEnd", "ShipyardBay", "HabitatRing", "DockHub", "DockArm",    "CommandCore",
  "CommandDeck", "CommandCap", "LabCore",    "LabBoom",     "ArrayMast",   "ArrayTip",    "Collar",  "BuildFrame", "ShieldField",
  "ShieldCoil",  "SeatShip",   "SurveyShip", "GuardShip",   "Freighter",   "Settler",     "Trader",  "Raider",     "Exhaust",
  "Plume",       "MineHead",   "MineBin",    "IceStill",    "IceTank",     "LifterFoot",
};

/// What each part's plain walls take of the station's plating (D457, ModelPlating's values): its panels, and lit windows as
/// well where people live and work. The ships take none: their own finish is drawn close, and their size is not the
/// station's. The glow has no walls.
[[nodiscard]] constexpr ModelPlating StationPartPlating(StationPart _part) noexcept
{
  switch (_part)
  {
  case StationPart::HabitatRing:
  case StationPart::DockHub:
  case StationPart::CommandCore:
  case StationPart::CommandDeck:
  case StationPart::LabCore:
  case StationPart::MineHead:
  case StationPart::IceStill:
  case StationPart::LifterFoot:
    return ModelPlating::Windows;
  case StationPart::Keel:
  case StationPart::DepotTier:
  case StationPart::DepotTank:
  case StationPart::ShipyardEnd:
  case StationPart::ShipyardBay:
  case StationPart::DockArm:
  case StationPart::CommandCap:
  case StationPart::LabBoom:
  case StationPart::ArrayMast:
  case StationPart::ArrayTip:
  case StationPart::Collar:
  case StationPart::BuildFrame:
  case StationPart::ShieldCoil:
  case StationPart::MineBin:
  case StationPart::IceTank:
    return ModelPlating::Panels;
  case StationPart::ShieldField:
  case StationPart::SeatShip:
  case StationPart::SurveyShip:
  case StationPart::GuardShip:
  case StationPart::Freighter:
  case StationPart::Settler:
  case StationPart::Trader:
  case StationPart::Raider:
  case StationPart::Exhaust:
  case StationPart::Plume:
    break;
  }
  return ModelPlating::None;
}

/// A named point of a part that the game places by (ADR-077): an empty node of that name in the part's file. A part
/// whose file lacks one the game needs is refused at load.
struct StationNode
{
  StationPart part;
  std::string_view name;
};

/// How far up the spire a stacking part takes: an empty on the axis at the height the next part stands on (D318). A
/// repeated part's Top also turns the next one by its turn about the axis.
inline constexpr std::string_view STATION_TOP_NODE = "Top";
/// Command's lock: the middle of its face, its -Z out of the face. The seat's ship docks there and Command's berths line it.
inline constexpr std::string_view STATION_LOCK_NODE = "Lock";
/// A Dock arm's berth: a waiting ship's tail stands at it, its nose along the point's -Z.
inline constexpr std::string_view STATION_BERTH_NODE = "Berth";
/// Where a Dock hub carries its arm, and the arm's turn.
inline constexpr std::string_view STATION_ARM_NODE = "Arm";
/// Where a Depot tier carries its first and its second tank, and their turns.
inline constexpr std::string_view STATION_TANK1_NODE = "Tank1";
inline constexpr std::string_view STATION_TANK2_NODE = "Tank2";
/// Where the Lab's drum carries its first, second and third boom, and their turns.
inline constexpr std::string_view STATION_BOOM1_NODE = "Boom1";
inline constexpr std::string_view STATION_BOOM2_NODE = "Boom2";
inline constexpr std::string_view STATION_BOOM3_NODE = "Boom3";
/// The points the game reads, which every load requires.
inline constexpr std::array<StationNode, 22> STATION_REQUIRED_NODES = {{
  {StationPart::Keel, STATION_TOP_NODE},        {StationPart::DepotTier, STATION_TOP_NODE},   {StationPart::DepotTier, STATION_TANK1_NODE},
  {StationPart::DepotTier, STATION_TANK2_NODE}, {StationPart::ShipyardEnd, STATION_TOP_NODE}, {StationPart::ShipyardBay, STATION_TOP_NODE},
  {StationPart::HabitatRing, STATION_TOP_NODE}, {StationPart::DockHub, STATION_TOP_NODE},     {StationPart::DockHub, STATION_ARM_NODE},
  {StationPart::DockArm, STATION_BERTH_NODE},   {StationPart::CommandCore, STATION_TOP_NODE}, {StationPart::CommandCore, STATION_LOCK_NODE},
  {StationPart::CommandDeck, STATION_TOP_NODE}, {StationPart::CommandCap, STATION_TOP_NODE},  {StationPart::LabCore, STATION_TOP_NODE},
  {StationPart::LabCore, STATION_BOOM1_NODE},   {StationPart::LabCore, STATION_BOOM2_NODE},   {StationPart::LabCore, STATION_BOOM3_NODE},
  {StationPart::ArrayMast, STATION_TOP_NODE},   {StationPart::ArrayTip, STATION_TOP_NODE},    {StationPart::Collar, STATION_TOP_NODE},
  {StationPart::BuildFrame, STATION_TOP_NODE},
}};

} // namespace NeuronClient
