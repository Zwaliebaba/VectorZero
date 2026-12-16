#include "pch.h"

#include "BaseModel.h"
#include "BaseStation.h"
#include "GltfModel.h"
#include "MeshView.h"
#include "ModelTable.h"
#include "ShieldGlow.h"
#include "ShipKind.h"
#include "StationParts.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <numbers>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

// TEMPORARY (D318): proves that the seed files' Tops and sockets place every part exactly where GameApp's constants did,
// bit for bit, by enumerating every placement against those constants. The constants and the code that used them are
// copied here verbatim from GameApp/BaseStation.cpp and ShieldGlow.cpp before they were removed. This file is deleted
// once it has passed on CI; ADR-077 records the result.

namespace GameAppTests
{

namespace
{

using GameApp::ModuleKind;
using GameApp::ShipBerth;
using GameApp::StationPlan;
using GameApp::StationSection;
using GameApp::StationSectionKind;
using GameApp::StationShip;
using GameApp::StationState;
using NeuronClient::MeshAxis;
using NeuronClient::MeshInstance;
using NeuronClient::MeshTransform;
using NeuronClient::ModelTable;
using NeuronClient::StationPart;

constexpr double PI = std::numbers::pi;

constexpr float SHIELD_MADE_FOR_METERS = 600.0f;
constexpr float SHIELD_FIELD_RADIUS_METERS = 140.0f;
constexpr float SHIELD_FIELD_LOW_METERS = -25.0f;
constexpr float SHIELD_FIELD_HIGH_METERS = 625.0f;

// Tools/StationModels/README.md section 4: the heights a part takes on the spire, in metres.
constexpr float KEEL_METERS = 44.0f;
constexpr float COLLAR_METERS = 14.0f;
constexpr float BUILD_FRAME_METERS = 20.0f; // the build frame as made, stretched to the section it stands round
constexpr float DEPOT_TIER_METERS = 20.0f;
constexpr float SHIPYARD_END_METERS = 3.0f;
constexpr float SHIPYARD_BAY_METERS = 42.0f;
constexpr float HABITAT_RING_METERS = 13.0f;
constexpr float DOCK_HUB_METERS = 12.0f;
constexpr float COMMAND_CORE_METERS = 36.0f;
constexpr float COMMAND_DECK_METERS = 12.0f;
constexpr float COMMAND_CAP_METERS = 8.0f;
constexpr float LAB_METERS = 24.0f;
constexpr std::array<float, 3> LAB_BOOM_METERS = {6.5f, 12.0f, 17.5f};
constexpr float ARRAY_MAST_METERS = 24.0f;
constexpr float ARRAY_TIP_METERS = 40.0f;

// Where ships wait (README section 4): a Dock arm's berth in the arm's space, and Command's lock in its core's.
constexpr float ARM_BERTH_METERS = 55.0f;
constexpr float ARM_BERTH_HEIGHT_METERS = 6.0f;
constexpr float LOCK_HEIGHT_METERS = 15.0f;
constexpr float LOCK_REACH_METERS = 36.0f;
constexpr float SEAT_SHIP_OUT_METERS = 2.4f; // the seat's ship's belly off the lock's face, as Render.py stands it
// Command's berths (D97: COMMAND_BERTHS).
constexpr std::uint32_t COMMAND_PLACES = 2;
// How far apart ships wait beside the seat's ship at Command, in metres.
constexpr float SHIP_SIDE_GAP_METERS = 4.0f;

float OldModuleHeightMeters(ModuleKind _kind, std::int32_t _level) noexcept
{
  const std::int32_t level = GameApp::StationLevelOf(_kind, _level);
  const auto count = static_cast<float>(level);
  switch (_kind)
  {
  case ModuleKind::Array:
    return ARRAY_MAST_METERS * count + ARRAY_TIP_METERS;
  case ModuleKind::Lab:
    return LAB_METERS;
  case ModuleKind::Command:
    return COMMAND_CORE_METERS + COMMAND_DECK_METERS * (count - 1.0f) + COMMAND_CAP_METERS;
  case ModuleKind::Dock:
    return DOCK_HUB_METERS * count;
  case ModuleKind::Habitat:
    return HABITAT_RING_METERS * count;
  case ModuleKind::Shipyard:
    return 2.0f * SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * count;
  case ModuleKind::Depot:
  {
    // A tier for every two tanks, the odd one with a tier of its own: the count is whole.
    const std::int32_t tiers = (level + 1) / 2;
    return DEPOT_TIER_METERS * static_cast<float>(tiers);
  }
  case ModuleKind::Mine:
  case ModuleKind::IceWorks:
  case ModuleKind::Defenses:
    break;
  }
  return 0.0f;
}

std::vector<MeshInstance> OldStationInstances(const ModelTable& _table, const StationPlan& _plan, double _turnRadians)
{
  std::vector<MeshInstance> station;
  const MeshTransform turned = NeuronClient::MeshTurned(MeshAxis::Y, _turnRadians);
  // The README's placement: turned about the spire, counter-clockwise from above, and then raised.
  const auto place = [&](StationPart _part, float _heightMeters, double _turnDegrees, float _lamp)
  {
    const std::optional<std::size_t> found = _table.Find(static_cast<std::uint32_t>(_part));
    if (!found.has_value())
    {
      return;
    }
    MeshInstance instance;
    instance.part = static_cast<std::uint32_t>(*found);
    const MeshTransform at = NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, _turnDegrees * PI / 180.0),
                                                    NeuronClient::MeshMoved(0.0f, _heightMeters, 0.0f));
    instance.world = NeuronClient::MeshThen(at, turned);
    instance.lamp = _lamp;
    station.push_back(instance);
  };

  for (const StationSection& section : _plan.sections)
  {
    const float foot = section.footMeters;
    const std::int32_t level = section.level;
    const auto count = static_cast<std::size_t>(std::max(level, 0));
    // A standing module and the keel are lit at the plan's share, a rising module is dark (C-17).
    const float lit = section.state == StationState::Rising ? 0.0f : _plan.lampShare;
    switch (section.kind)
    {
    case StationSectionKind::Keel:
      place(StationPart::Keel, foot, 0.0, _plan.lampShare);
      continue;
    case StationSectionKind::Collar:
      // A free collar has no lamp; a planned one is outlined by the lamps' spill on its struts.
      place(StationPart::Collar, foot, 0.0, section.state == StationState::Planned ? 1.0f : 0.0f);
      continue;
    case StationSectionKind::Module:
      break;
    }
    switch (section.module)
    {
    case ModuleKind::Depot:
      // A tier for every two tanks, each turned 60 degrees on from the one below, and its tanks to one side and the other.
      for (std::size_t tank = 0; tank < count; ++tank)
      {
        const std::size_t tier = tank / 2;
        const float height = foot + DEPOT_TIER_METERS * static_cast<float>(tier);
        const double turn = 60.0 * static_cast<double>(tier);
        if (tank % 2 == 0)
        {
          place(StationPart::DepotTier, height, turn, lit);
        }
        place(StationPart::DepotTank, height, turn + (tank % 2 == 0 ? 0.0 : 180.0), lit);
      }
      break;
    case ModuleKind::Shipyard:
      place(StationPart::ShipyardEnd, foot, 0.0, lit);
      for (std::size_t bay = 0; bay < count; ++bay)
      {
        place(StationPart::ShipyardBay, foot + SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * static_cast<float>(bay), 0.0, lit);
      }
      place(StationPart::ShipyardEnd, foot + SHIPYARD_END_METERS + SHIPYARD_BAY_METERS * static_cast<float>(count), 0.0, lit);
      break;
    case ModuleKind::Habitat:
      for (std::size_t ring = 0; ring < count; ++ring)
      {
        place(StationPart::HabitatRing, foot + HABITAT_RING_METERS * static_cast<float>(ring), 0.0, lit);
      }
      break;
    case ModuleKind::Dock:
      // The first arm is the topmost, and the arms stand to one side and the other in turn.
      for (std::size_t arm = 0; arm < count; ++arm)
      {
        const float height = foot + DOCK_HUB_METERS * static_cast<float>(count - 1 - arm);
        place(StationPart::DockHub, height, 0.0, lit);
        place(StationPart::DockArm, height, 180.0 * static_cast<double>(arm), lit);
      }
      break;
    case ModuleKind::Command:
      place(StationPart::CommandCore, foot, 0.0, lit);
      for (std::size_t deck = 0; deck + 1 < count; ++deck)
      {
        place(StationPart::CommandDeck, foot + COMMAND_CORE_METERS + COMMAND_DECK_METERS * static_cast<float>(deck), 0.0, lit);
      }
      place(StationPart::CommandCap, foot + COMMAND_CORE_METERS + COMMAND_DECK_METERS * static_cast<float>(count - 1), 0.0, lit);
      break;
    case ModuleKind::Lab:
      // The drum, and its booms in one plane, the long end to one side and the other in turn.
      place(StationPart::LabCore, foot, 0.0, lit);
      for (std::size_t boom = 0; boom < std::min(count, LAB_BOOM_METERS.size()); ++boom)
      {
        place(StationPart::LabBoom, foot + LAB_BOOM_METERS[boom], boom % 2 == 0 ? 0.0 : 180.0, lit);
      }
      break;
    case ModuleKind::Array:
      // Lengths of mast, each a quarter turn on, and the mast's head.
      for (std::size_t mast = 0; mast < count; ++mast)
      {
        place(StationPart::ArrayMast, foot + ARRAY_MAST_METERS * static_cast<float>(mast), 90.0 * static_cast<double>(mast), lit);
      }
      place(StationPart::ArrayTip, foot + ARRAY_MAST_METERS * static_cast<float>(count), 0.0, lit);
      break;
    case ModuleKind::Mine:
    case ModuleKind::IceWorks:
    case ModuleKind::Defenses:
      break;
    }
    if (section.state == StationState::Rising || section.state == StationState::Upgrading)
    {
      // A frame of struts round the section going up, stretched to its height (README section 4); it has no lamp.
      if (const std::optional<std::size_t> frame = _table.Find(static_cast<std::uint32_t>(StationPart::BuildFrame)); frame.has_value())
      {
        MeshInstance instance;
        instance.part = static_cast<std::uint32_t>(*frame);
        const MeshTransform stretched = NeuronClient::MeshThen(
          NeuronClient::MeshStretched(1.0f, section.heightMeters / BUILD_FRAME_METERS, 1.0f), NeuronClient::MeshMoved(0.0f, foot, 0.0f));
        instance.world = NeuronClient::MeshThen(stretched, turned);
        station.push_back(instance);
      }
    }
  }
  return station;
}

std::vector<ShipBerth> OldPlaceShips(const StationPlan& _plan, std::span<const StationShip> _ships)
{
  std::vector<ShipBerth> berths;
  const StationSection* dock = nullptr;
  const StationSection* command = nullptr;
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Dock)
    {
      dock = &section;
    }
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      command = &section;
    }
  }
  const auto arms = static_cast<std::size_t>(dock != nullptr ? std::max(dock->level, 0) : 0);
  if (arms == 0 && command == nullptr)
  {
    return berths;
  }

  // An arm's ships in line out from its berth, nose out, the longest hull and a gap apart.
  const auto atArm = [&](const StationShip& _ship, std::uint32_t _place)
  {
    const std::size_t arm = _place % arms;
    const std::size_t place = _place / arms; // how many ships out in line from the arm
    const auto inLine = static_cast<float>(place);
    const StationPart hull = GameApp::HullOf(_ship.kind);
    const float out = ARM_BERTH_METERS + inLine * GameApp::SHIP_LINE_PITCH_METERS + 0.5f * GameApp::HullSizeOf(hull).lengthMeters;
    // The first arm is the topmost, and the arms stand to one side and the other in turn, as StationInstances has them.
    const float height = dock->footMeters + DOCK_HUB_METERS * static_cast<float>(arms - 1 - arm) + ARM_BERTH_HEIGHT_METERS;
    const double turn = PI * static_cast<double>(arm % 2);
    ShipBerth berth{_ship.ship, _ship.kind, _ship.slot, hull};
    // Its nose from -Z to +X, out along the arm, then turned with its arm and raised to it.
    berth.world = NeuronClient::MeshThen(
      NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, -0.5 * PI), NeuronClient::MeshMoved(out, height, 0.0f)),
      NeuronClient::MeshTurned(MeshAxis::Y, turn));
    berth.nose = {static_cast<float>(std::cos(turn)), 0.0f, -static_cast<float>(std::sin(turn))};
    berth.away = berth.nose;
    berths.push_back(berth);
  };
  // Command's berths, to either side of the seat's ship at the lock, a little further out each time they are full.
  const auto atCommand = [&](const StationShip& _ship, std::uint32_t _place)
  {
    const StationPart hull = GameApp::HullOf(_ship.kind);
    const GameApp::HullSize size = GameApp::HullSizeOf(hull);
    const float side = _place % 2 == 0 ? 1.0f : -1.0f;
    const std::uint32_t pair = _place / 2; // which pair of places out from the lock's face
    const auto ring = static_cast<float>(pair);
    const GameApp::HullSize seat = GameApp::HullSizeOf(StationPart::SeatShip);
    const GameApp::HullSize widest = GameApp::HullSizeOf(StationPart::SurveyShip);
    // Along the lock's face, its tail beside the seat's ship and its nose out to its side; a further pair stands
    // further out from the face.
    const float x = side * (seat.halfWidthMeters + SHIP_SIDE_GAP_METERS + 0.5f * size.lengthMeters);
    const float y = command->footMeters + LOCK_HEIGHT_METERS;
    const float z = LOCK_REACH_METERS + 1.0f + size.halfWidthMeters + ring * (2.0f * widest.halfWidthMeters + SHIP_SIDE_GAP_METERS);
    ShipBerth berth{_ship.ship, _ship.kind, _ship.slot, hull};
    // Its nose from -Z to +X or to -X, roof up.
    berth.world = NeuronClient::MeshThen(NeuronClient::MeshTurned(MeshAxis::Y, -0.5 * side * PI), NeuronClient::MeshMoved(x, y, z));
    berth.nose = {side, 0.0f, 0.0f};
    berth.away = {0.0f, 0.0f, 1.0f};
    berths.push_back(berth);
  };

  // The arms first, then Command's two berths (D97), then in line beyond the arms.
  const auto armSlots = static_cast<std::uint32_t>(arms);
  const std::uint32_t commandSlots = command != nullptr ? COMMAND_PLACES : 0;
  for (const StationShip& ship : _ships)
  {
    if (arms == 0)
    {
      atCommand(ship, ship.slot);
    }
    else if (ship.slot < armSlots)
    {
      atArm(ship, ship.slot);
    }
    else if (ship.slot < armSlots + commandSlots)
    {
      atCommand(ship, ship.slot - armSlots);
    }
    else
    {
      atArm(ship, ship.slot - commandSlots);
    }
  }
  return berths;
}

std::optional<MeshTransform> OldSeatShipAt(const StationPlan& _plan)
{
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      return NeuronClient::MeshThen(
        NeuronClient::MeshTurned(MeshAxis::X, 0.5 * PI),
        NeuronClient::MeshMoved(0.0f, section.footMeters + LOCK_HEIGHT_METERS, LOCK_REACH_METERS + SEAT_SHIP_OUT_METERS));
    }
  }
  return std::nullopt;
}

std::vector<float> OldShieldCoilHeights(float _stationMeters, int _level, std::optional<std::array<float, 2>> _dockBand)
{
  const float stretch = _stationMeters / SHIELD_MADE_FOR_METERS;
  const float low = (SHIELD_FIELD_LOW_METERS + SHIELD_FIELD_RADIUS_METERS) * stretch;
  const float high = (SHIELD_FIELD_HIGH_METERS - SHIELD_FIELD_RADIUS_METERS) * stretch;
  const float below = _dockBand.has_value() ? std::max(0.0f, std::min((*_dockBand)[0], high) - low) : high - low;
  const float above = _dockBand.has_value() ? std::max(0.0f, high - std::max((*_dockBand)[1], low)) : 0.0f;
  const float resume = _dockBand.has_value() ? std::max((*_dockBand)[1], low) : high;
  std::vector<float> heights;
  for (int coil = 0; coil < std::max(_level, 0); ++coil)
  {
    const float share = (static_cast<float>(coil) + 0.5f) / static_cast<float>(_level) * (below + above);
    heights.push_back(share < below ? low + share : resume + share - below);
  }
  return heights;
}

/// GameData\Models beside this DLL, where the build copies the committed files.
[[nodiscard]] std::filesystem::path ModelsFolder()
{
  HMODULE module = nullptr;
  const BOOL found = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                        reinterpret_cast<LPCWSTR>(&ModelsFolder), &module);
  Assert::IsTrue(found != FALSE);
  std::wstring path(MAX_PATH, L'\0');
  for (;;)
  {
    const DWORD length = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    Assert::IsTrue(length > 0);
    if (length < path.size())
    {
      path.resize(length);
      break;
    }
    path.resize(path.size() * 2);
  }
  return std::filesystem::path(path).parent_path() / L"GameData" / L"Models";
}

/// The committed files, loaded as the client loads them.
[[nodiscard]] ModelTable LoadSeed()
{
  std::array<std::vector<std::string_view>, NeuronClient::STATION_PART_COUNT> required;
  for (const NeuronClient::StationNode& node : NeuronClient::STATION_REQUIRED_NODES)
  {
    required[static_cast<std::size_t>(node.part)].push_back(node.name);
  }
  std::vector<NeuronClient::GltfFile> files;
  files.reserve(NeuronClient::STATION_PART_COUNT);
  for (std::uint32_t part = 0; part < NeuronClient::STATION_PART_COUNT; ++part)
  {
    files.push_back({part, NeuronClient::STATION_PART_NAMES[part], required[part]});
  }
  ModelTable table;
  std::size_t dropped = 0;
  const std::string fault = NeuronClient::LoadGltfFolder(ModelsFolder(), files, table, dropped).value_or(std::string{});
  Assert::IsTrue(fault.empty(), std::wstring(fault.begin(), fault.end()).c_str());
  return table;
}

[[nodiscard]] GameApp::BaseSnapshot BaseOf(std::vector<GameApp::BaseSite> _sites)
{
  GameApp::BaseSnapshot base;
  base.sites = std::move(_sites);
  return base;
}

/// Whether _a and _b are the same bits: 0 and -0 differ, as nothing else does.
[[nodiscard]] bool SameBits(float _a, float _b)
{
  return std::bit_cast<std::uint32_t>(_a) == std::bit_cast<std::uint32_t>(_b);
}

template <std::size_t N> [[nodiscard]] bool SameBits(const std::array<float, N>& _a, const std::array<float, N>& _b)
{
  for (std::size_t at = 0; at < N; ++at)
  {
    if (!SameBits(_a[at], _b[at]))
    {
      return false;
    }
  }
  return true;
}

void ExpectSame(const std::vector<MeshInstance>& _old, const std::vector<MeshInstance>& _new)
{
  Assert::AreEqual(_old.size(), _new.size());
  for (std::size_t at = 0; at < _old.size(); ++at)
  {
    Assert::AreEqual(_old[at].part, _new[at].part);
    Assert::IsTrue(SameBits(_old[at].world, _new[at].world), L"a placement differs");
    Assert::IsTrue(SameBits(_old[at].lamp, _new[at].lamp));
  }
}

void ExpectSame(const std::vector<ShipBerth>& _old, const std::vector<ShipBerth>& _new)
{
  Assert::AreEqual(_old.size(), _new.size());
  for (std::size_t at = 0; at < _old.size(); ++at)
  {
    Assert::IsTrue(SameBits(_old[at].world, _new[at].world), L"a berth differs");
    Assert::IsTrue(SameBits(_old[at].nose, _new[at].nose) && SameBits(_old[at].away, _new[at].away), L"a nose differs");
  }
}

constexpr std::array<ModuleKind, 7> FAMILIES = {ModuleKind::Depot,   ModuleKind::Shipyard, ModuleKind::Habitat, ModuleKind::Dock,
                                                ModuleKind::Command, ModuleKind::Lab,      ModuleKind::Array};
constexpr std::array<std::int32_t, 7> MOST = {6, 3, 6, 5, 5, 3, 4};

} // namespace

TEST_CLASS(SeedStackTests)
{
public:
  TEST_METHOD(TheSeedFilesPlaceEveryPartAsTheOldConstantsDid)
  {
    const ModelTable table = LoadSeed();
    const GameApp::StationGeometry geometry = GameApp::StationGeometryOf(&table);
    std::size_t placements = 0;
    for (std::size_t family = 0; family < FAMILIES.size(); ++family)
    {
      for (std::int32_t level = 1; level <= MOST[family]; ++level)
      {
        Assert::IsTrue(
          SameBits(OldModuleHeightMeters(FAMILIES[family], level), GameApp::ModuleHeightMeters(FAMILIES[family], level, geometry)));
        // The module standing over the keel and a free site, then going up, inside its build frame.
        GameApp::BaseSnapshot base = BaseOf({{FAMILIES[family], level}, {std::nullopt, 0}});
        const StationPlan plan = GameApp::PlanStation(base, geometry);
        float foot = 0.0f;
        for (const StationSection& section : plan.sections)
        {
          const float expected = section.kind == StationSectionKind::Keel     ? KEEL_METERS
                                 : section.kind == StationSectionKind::Collar ? COLLAR_METERS
                                                                              : OldModuleHeightMeters(section.module, section.level);
          Assert::IsTrue(SameBits(foot, section.footMeters) && SameBits(expected, section.heightMeters), L"a height differs");
          foot += expected;
        }
        for (const double turn : {0.0, 0.7})
        {
          const std::vector<MeshInstance> now = GameApp::StationInstances(table, plan, turn);
          ExpectSame(OldStationInstances(table, plan, turn), now);
          placements += now.size();
        }
        StationPlan rising = plan;
        for (StationSection& section : rising.sections)
        {
          if (section.kind == StationSectionKind::Module)
          {
            section.state = StationState::Rising;
          }
        }
        const std::vector<MeshInstance> framed = GameApp::StationInstances(table, rising, 0.3);
        ExpectSame(OldStationInstances(table, rising, 0.3), framed);
        placements += framed.size();
      }
    }
    Logger::WriteMessage(std::format("SeedStack: {} placements, each bit-equal to the old constants'.\n", placements).c_str());
  }

  TEST_METHOD(TheHomeStationIsStill130And626Metres)
  {
    const ModelTable table = LoadSeed();
    const GameApp::StationGeometry geometry = GameApp::StationGeometryOf(&table);
    const StationPlan home =
      GameApp::PlanStation(BaseOf({{ModuleKind::Command, 1}, {std::nullopt, 0}, {std::nullopt, 0}, {std::nullopt, 0}}), geometry);
    Assert::AreEqual(130.0f, home.heightMeters);
    std::vector<GameApp::BaseSite> full;
    for (std::size_t family = 0; family < FAMILIES.size(); ++family)
    {
      full.push_back({FAMILIES[family], MOST[family]});
    }
    const StationPlan highest = GameApp::PlanStation(BaseOf(full), geometry);
    Assert::AreEqual(626.0f, highest.heightMeters);
    ExpectSame(OldStationInstances(table, highest, 1.1), GameApp::StationInstances(table, highest, 1.1));
  }

  TEST_METHOD(TheSeedFilesPlaceShipsAndTheShieldAsTheOldConstantsDid)
  {
    const ModelTable table = LoadSeed();
    const GameApp::StationGeometry geometry = GameApp::StationGeometryOf(&table);
    for (std::int32_t arms = 0; arms <= 5; ++arms)
    {
      std::vector<GameApp::BaseSite> sites = {{ModuleKind::Command, 2}};
      if (arms > 0)
      {
        sites.push_back({ModuleKind::Dock, arms});
      }
      const StationPlan plan = GameApp::PlanStation(BaseOf(sites), geometry);
      std::vector<StationShip> ships;
      for (std::uint32_t slot = 0; slot < 14; ++slot)
      {
        ships.push_back({slot, slot % 2 == 0 ? CommonLogic::ShipKind::Settler : CommonLogic::ShipKind::Survey, slot});
      }
      ExpectSame(OldPlaceShips(plan, ships), GameApp::PlaceShips(plan, ships));
      Assert::IsTrue(SameBits(OldSeatShipAt(plan).value_or(MeshTransform{}), GameApp::SeatShipAt(plan).value_or(MeshTransform{})));
    }
    const GameApp::ShieldShape shape = GameApp::ShieldShapeOf(&table);
    for (const float meters : {130.0f, 450.0f, 600.0f, 626.0f})
    {
      for (int level = 0; level <= 5; ++level)
      {
        for (const std::optional<std::array<float, 2>> dock :
             {std::optional<std::array<float, 2>>{}, std::optional<std::array<float, 2>>{{{300.0f, 360.0f}}}})
        {
          const std::vector<float> old = OldShieldCoilHeights(meters, level, dock);
          const std::vector<float> now = GameApp::ShieldCoilHeights(shape, meters, level, dock);
          Assert::AreEqual(old.size(), now.size());
          for (std::size_t coil = 0; coil < old.size(); ++coil)
          {
            Assert::IsTrue(SameBits(old[coil], now[coil]), L"the coils differ");
          }
        }
      }
    }
  }
};

} // namespace GameAppTests
