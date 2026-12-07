#include "pch.h"

#include "BaseFixture.h"

#include "SeatText.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimDuration;
using CommonLogic::SimTime;

// ── The provisional tables of Overhaul.md 3.1, as Tools/OverhaulTuning/Tables.py holds them ──────────────────
// The curve (D95): each build sits on one of eight steps, with a time and a number of cost units.
constexpr std::array<std::int64_t, 8> STEP_MINUTES = {8, 21, 54, 140, 365, 950, 2'460, 6'420};
constexpr std::array<std::int64_t, 8> STEP_COST_UNITS = {1, 1, 1, 1, 1, 2, 3, 5};

struct ModuleRules
{
  std::array<std::uint8_t, 8> steps{}; // the step of each level, from level 1; 0 past the top level
  std::int64_t materialsShareHalves = 0;
  std::int64_t propellantShareHalves = 0;
  bool staffed = false;
  std::uint32_t commandLevel = 1;
  bool needsDugInDefenses = false;
};

// In the order of ModuleKind.
constexpr std::array<ModuleRules, MODULE_KIND_COUNT> MODULE_RULES = {{
  {{4, 6, 7, 7, 8}, 6, 1, false, 1, false},         // Command
  {{1, 2, 3, 4, 5, 6, 7, 8}, 3, 0, true, 1, false}, // Mine
  {{1, 2, 3, 4, 5, 6, 7, 8}, 3, 0, true, 1, false}, // Ice works
  {{2, 3, 4, 5, 6, 7}, 4, 0, true, 1, false},       // Depot
  {{1, 4, 7}, 4, 1, true, 1, false},                // Shipyard
  {{1, 3, 5, 7}, 3, 0, true, 1, false},             // Array
  {{1, 3, 6}, 4, 1, true, 1, false},                // Lab
  {{3, 4, 5, 6, 7}, 4, 0, true, 2, true},           // Defences
  {{3, 4, 5, 6, 7}, 3, 0, true, 2, false},          // Dock
  {{2, 3, 4, 5, 6, 7}, 3, 0, false, 1, false},      // Habitat
}};

constexpr std::array<std::uint32_t, 5> COMMAND_SITES = {6, 7, 8, 9, 10};
constexpr std::array<std::uint32_t, 5> COMMAND_STAFF = {6, 7, 8, 9, 10};
constexpr std::array<std::uint32_t, 5> COMMAND_QUEUE_SLOTS = {2, 3, 4, 4, 5};
constexpr std::array<std::uint32_t, 5> COMMAND_CREWS = {1, 1, 2, 2, 2};
constexpr std::uint32_t MODULE_LEVELS_ABOVE_COMMAND = 3;
constexpr std::uint32_t MAXIMUM_SITES = 10;

constexpr std::array<std::int64_t, 8> MINE_MATERIALS_PER_DAY = {6, 8, 9, 10, 12, 14, 16, 18};
constexpr std::array<std::int64_t, 8> ICE_WORKS_PROPELLANT_PER_DAY = {2, 3, 3, 4, 4, 5, 6, 7};
constexpr std::int64_t SETTLEMENT_PROPELLANT_USE_PER_DAY = 1;

struct Store
{
  std::int64_t materialsLimit = 0;
  std::int64_t materialsReserve = 0;
  std::int64_t propellantLimit = 0;
  std::int64_t propellantReserve = 0;
};
constexpr Store COMMAND_STORE = {150, 30, 60, 15};
constexpr std::array<Store, 6> DEPOT_STORE = {
  {{80, 40, 40, 20}, {120, 60, 60, 30}, {170, 85, 85, 40}, {230, 115, 115, 55}, {300, 150, 150, 75}, {380, 190, 190, 95}}};
constexpr std::array<std::uint32_t, 6> HABITAT_STAFF = {4, 8, 13, 19, 26, 34};
constexpr std::array<std::uint32_t, 5> DEFENCES_DUG_IN_POINTS = {1, 2, 3, 4, 5};
constexpr std::uint32_t COMMAND_BERTHS = 2;
constexpr std::array<std::uint32_t, 5> DOCK_BERTHS = {2, 4, 6, 8, 10};
constexpr std::uint32_t ARRAY_LEVEL_NEEDING_DEEP_ARRAY = 3;

// The start (D94): the stores hold Command's store, full.
constexpr std::int64_t START_MATERIALS = 150;
constexpr std::int64_t START_PROPELLANT = 60;

// The layout (3.1): Cradle to Veil, and the raider's base half an AU out at 1 g (D122).
constexpr double CRADLE_VEIL_METERS = 400'000.0 * CommonLogic::METERS_PER_KILOMETER;
constexpr double RAIDER_BASE_METERS = 0.5 * CommonLogic::METERS_PER_AU;

constexpr std::int64_t TENTHS = 10;

[[nodiscard]] const ModuleRules& RulesOf(ModuleKind _kind) noexcept
{
  return MODULE_RULES[static_cast<std::size_t>(_kind)];
}

[[nodiscard]] std::uint32_t MaximumLevel(ModuleKind _kind) noexcept
{
  const ModuleRules& rules = RulesOf(_kind);
  return static_cast<std::uint32_t>(std::ranges::count_if(rules.steps, [](std::uint8_t _step) { return _step != 0; }));
}

[[nodiscard]] std::size_t StepIndex(ModuleKind _kind, std::uint32_t _level) noexcept
{
  return static_cast<std::size_t>(RulesOf(_kind).steps[_level - 1]) - 1;
}

/// Half of _twice, with a tie going to the even number, as Python's round() does in Tables.py.
[[nodiscard]] std::int64_t HalfRoundedEven(std::int64_t _twice) noexcept
{
  const std::int64_t half = _twice / 2;
  return (_twice % 2 != 0 && half % 2 != 0) ? half + 1 : half;
}

struct Cost
{
  std::int64_t materials = 0;
  std::int64_t propellant = 0;
};

[[nodiscard]] Cost CostOf(ModuleKind _kind, std::uint32_t _level) noexcept
{
  const ModuleRules& rules = RulesOf(_kind);
  const std::int64_t units = STEP_COST_UNITS[StepIndex(_kind, _level)];
  const std::int64_t materials =
    rules.materialsShareHalves == 0 ? 0 : std::max<std::int64_t>(1, HalfRoundedEven(units * rules.materialsShareHalves));
  return {materials, HalfRoundedEven(units * rules.propellantShareHalves)};
}

[[nodiscard]] SimDuration BuildTimeOf(ModuleKind _kind, std::uint32_t _level) noexcept
{
  return SimDuration::Minutes(STEP_MINUTES[StepIndex(_kind, _level)]);
}

[[nodiscard]] std::uint32_t StaffFor(std::uint32_t _level) noexcept
{
  return (_level + 1) / 2;
}

/// Accelerate to the midpoint and brake: 2√(d/a) (MvpPlan 3.3).
[[nodiscard]] SimDuration FlightTime(double _meters, double _thrustG)
{
  return SimDuration::SecondsRoundedUp(2.0 * std::sqrt(_meters / (_thrustG * CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED)));
}

[[nodiscard]] SimDuration LightTime(double _meters)
{
  return SimDuration::SecondsRoundedUp(_meters / CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND);
}

/// How far a ship that accelerates to the midpoint of _meters and brakes has still to go, _elapsed
/// into its flight.
[[nodiscard]] double RemainingMeters(double _meters, double _thrustG, SimDuration _elapsed)
{
  const double acceleration = _thrustG * CommonLogic::ACCELERATION_PER_G_METERS_PER_SECOND_SQUARED;
  const double total = FlightTime(_meters, _thrustG).InSeconds();
  const double t = std::clamp(_elapsed.InSeconds(), 0.0, total);
  const double travelled = t <= total / 2.0 ? 0.5 * acceleration * t * t : _meters - 0.5 * acceleration * (total - t) * (total - t);
  return std::max(0.0, _meters - travelled);
}

/// What one level of a module gives, in the words of 3.1's last column.
[[nodiscard]] std::vector<std::wstring> GivesOf(ModuleKind _kind, std::uint32_t _level)
{
  const std::size_t index = _level - 1;
  switch (_kind)
  {
  case ModuleKind::Command:
  {
    std::vector<std::wstring> gives = {std::format(L"{} build sites, staff for {}", COMMAND_SITES[index], COMMAND_STAFF[index]),
                                       std::format(L"{} queue slots, {} {} building at once", COMMAND_QUEUE_SLOTS[index],
                                                   COMMAND_CREWS[index], COMMAND_CREWS[index] == 1 ? L"crew" : L"crews"),
                                       std::format(L"Other modules up to level {}", _level + MODULE_LEVELS_ABOVE_COMMAND)};
    if (_level == 2)
    {
      gives.emplace_back(L"Allows Defences and the Dock");
    }
    return gives;
  }
  case ModuleKind::Mine:
    return {std::format(L"{} materials a day", MINE_MATERIALS_PER_DAY[index])};
  case ModuleKind::IceWorks:
    return {std::format(L"{} propellant a day", ICE_WORKS_PROPELLANT_PER_DAY[index])};
  case ModuleKind::Depot:
  {
    const Store& store = DEPOT_STORE[index];
    return {std::format(L"Stores {} more materials, {} kept in reserve", store.materialsLimit, store.materialsReserve),
            std::format(L"Stores {} more propellant, {} kept in reserve", store.propellantLimit, store.propellantReserve)};
  }
  case ModuleKind::Shipyard:
    if (_level == 1)
    {
      return {L"Builds the survey ship"};
    }
    if (_level == 2)
    {
      return {L"Builds the settler and the guard ship, once each is researched"};
    }
    return {L"Builds the freighter, once researched"};
  case ModuleKind::Array:
    if (_level == 1)
    {
      return {L"Sees hard burns to 40 AU, low burns to 0.3 AU", L"Sees coasting ships to 100,000 km"};
    }
    if (_level == 2)
    {
      return {L"Sees hard burns to 40 AU, low burns to 1 AU", L"Sees coasting ships to 200,000 km"};
    }
    if (_level == 3)
    {
      return {L"Sees hard burns to 100 AU, low burns to 3 AU", L"Sees coasting ships to 300,000 km"};
    }
    return {L"Sees hard burns to 100 AU, low burns to 10 AU", L"Sees coasting ships to 400,000 km"};
  case ModuleKind::Lab:
    if (_level == 1)
    {
      return {L"Opens research, tier 1:", L"Settler ship, Deep array, Low-thrust drive, Guard ship"};
    }
    if (_level == 2)
    {
      return {L"Opens research, tier 2:", L"Freighter, Picket buoy, Hard-burn drive, Dug-in defences"};
    }
    return {L"Opens research, tiers 3 and 4"};
  case ModuleKind::Defenses:
    return {std::format(L"{} dug-in {}", DEFENCES_DUG_IN_POINTS[index], DEFENCES_DUG_IN_POINTS[index] == 1 ? L"point" : L"points")};
  case ModuleKind::Dock:
    return {std::format(L"{} berths beyond Command's {}", DOCK_BERTHS[index], COMMAND_BERTHS)};
  case ModuleKind::Habitat:
    return {std::format(L"Houses {} staff beyond Command's", HABITAT_STAFF[index])};
  }
  return {};
}

} // namespace

BaseFixture::BaseFixture(Moment _moment)
  : m_moment(_moment),
    m_sites(MAXIMUM_SITES)
{
  m_sites[0] = {ModuleKind::Command, 1};
  if (_moment == Moment::Start)
  {
    // D94: Command 1, Mine 1 and Ice works 1, on six sites; the stores full.
    m_sites[1] = {ModuleKind::Mine, 1};
    m_sites[2] = {ModuleKind::IceWorks, 1};
    m_materialsTenths = START_MATERIALS * TENTHS;
    m_propellantTenths = START_PROPELLANT * TENTHS;
    m_news.push_back({RailSection::News, L"Outpost founded on Cradle", L"Mine 1 and Ice works 1 are running.", SimTime{}, {}, {}, {}});
    return;
  }

  // Day 3 at 19:00, the evening the raider scout is sighted (D122): a base as the model's normal
  // player has it then. Its stores are the fixture's, not a computed history.
  m_now = SimTime{} + SimDuration::Days(2) + SimDuration::Hours(12);
  m_storesSince = m_now;
  m_sites[0] = {ModuleKind::Command, 2};
  m_sites[1] = {ModuleKind::Mine, 3};
  m_sites[2] = {ModuleKind::IceWorks, 2};
  m_sites[3] = {ModuleKind::Lab, 1};
  m_sites[4] = {ModuleKind::Shipyard, 2};
  m_sites[5] = {ModuleKind::Array, 1};
  m_materialsTenths = 640;
  m_propellantTenths = 380;
  m_veil = false;

  // Habitat 1 on the last free site, under way; Mine 4 waits behind it.
  m_queue.push_back({6, ModuleKind::Habitat, 1, BuildTimeOf(ModuleKind::Habitat, 1),
                     m_now - SimDuration::Minutes(9) + BuildTimeOf(ModuleKind::Habitat, 1)});
  m_queue.push_back({1, ModuleKind::Mine, 4, BuildTimeOf(ModuleKind::Mine, 4), std::nullopt});

  const SimTime command2 = SimTime{} + SimDuration::Days(1) + SimDuration::Hours(6) + SimDuration::Minutes(55);
  m_news.push_back(
    {RailSection::News, L"Command 2 finished", L"Seven build sites. Defences and the Dock are allowed.", command2, {}, {}, {}});
  m_news.back().jump = {RailJump::Kind::Site, 0};
}

void BaseFixture::AdvanceTo(SimTime _now)
{
  if (_now < m_now)
  {
    return;
  }
  while (true)
  {
    const std::optional<SimTime> next = NextEnd();
    if (!next.has_value() || *next > _now)
    {
      break;
    }
    Settle(*next);
    m_now = *next;
    const auto done = std::ranges::find(m_queue, *next, [](const Entry& _entry) { return _entry.end.value_or(SimTime::Milliseconds(-1)); });
    const Entry finished = *done;
    m_queue.erase(done);
    Finish(finished);
    StartWaiting();
  }
  Settle(_now);
  m_now = _now;
}

std::optional<SimTime> BaseFixture::NextEnd() const noexcept
{
  std::optional<SimTime> next;
  for (const Entry& entry : m_queue)
  {
    if (entry.end.has_value() && (!next.has_value() || *entry.end < *next))
    {
      next = entry.end;
    }
  }
  return next;
}

void BaseFixture::Finish(const Entry& _entry)
{
  Settle(m_now);
  m_sites[_entry.site] = {_entry.module, _entry.level};
  RailItem news;
  news.section = RailSection::News;
  news.title = ModuleLevelName(_entry.module, _entry.level) + L" finished";
  const std::vector<std::wstring> gives = GivesOf(_entry.module, _entry.level);
  news.detail = gives.empty() ? std::wstring{} : gives.front() + L".";
  news.at = m_now;
  news.jump = {RailJump::Kind::Site, _entry.site};
  m_news.push_back(std::move(news));
}

void BaseFixture::StartWaiting()
{
  for (Entry& entry : m_queue)
  {
    const auto running =
      static_cast<std::uint32_t>(std::ranges::count_if(m_queue, [](const Entry& _entry) { return _entry.end.has_value(); }));
    if (running >= Crews())
    {
      break;
    }
    if (!entry.end.has_value())
    {
      entry.end = m_now + entry.duration;
    }
  }
}

void BaseFixture::Settle(SimTime _time)
{
  if (_time <= m_storesSince)
  {
    return;
  }
  const std::int64_t elapsed = (_time - m_storesSince).InMilliseconds();
  const auto grow = [elapsed](std::int64_t& _amount, const GoodReading& _good)
  {
    const std::int64_t gained = _good.ratePerDayTenths * elapsed / CommonLogic::MILLISECONDS_PER_DAY;
    if (gained >= 0)
    {
      _amount = std::max(_amount, std::min(_good.limitTenths, _amount + gained));
    }
    else
    {
      _amount = std::max<std::int64_t>(0, _amount + gained);
    }
  };
  const GoodReading materials = Materials();
  const GoodReading propellant = Propellant();
  grow(m_materialsTenths, materials);
  grow(m_propellantTenths, propellant);
  m_storesSince = _time;
}

std::uint32_t BaseFixture::LevelOf(ModuleKind _kind) const noexcept
{
  const auto found = std::ranges::find(m_sites, std::optional<ModuleKind>{_kind}, &BaseSite::module);
  return found == m_sites.end() ? 0 : found->level;
}

std::uint32_t BaseFixture::ProjectedLevel(ModuleKind _kind) const noexcept
{
  return LevelOf(_kind) + static_cast<std::uint32_t>(std::ranges::count(m_queue, _kind, &Entry::module));
}

std::uint32_t BaseFixture::SiteCount() const noexcept
{
  return COMMAND_SITES[LevelOf(ModuleKind::Command) - 1];
}

std::uint32_t BaseFixture::Crews() const noexcept
{
  return COMMAND_CREWS[LevelOf(ModuleKind::Command) - 1];
}

std::uint32_t BaseFixture::Slots() const noexcept
{
  return COMMAND_QUEUE_SLOTS[LevelOf(ModuleKind::Command) - 1];
}

std::uint32_t BaseFixture::StaffHoused() const noexcept
{
  std::uint32_t housed = COMMAND_STAFF[LevelOf(ModuleKind::Command) - 1];
  if (const std::uint32_t habitat = LevelOf(ModuleKind::Habitat); habitat > 0)
  {
    housed += HABITAT_STAFF[habitat - 1];
  }
  return housed;
}

std::uint32_t BaseFixture::StaffUsed(std::optional<ModuleKind> _adding) const noexcept
{
  std::uint32_t staff = 0;
  for (const ModuleKind kind : ALL_MODULE_KINDS)
  {
    const std::uint32_t level = ProjectedLevel(kind) + (_adding == kind ? 1u : 0u);
    if (RulesOf(kind).staffed && level > 0)
    {
      staff += StaffFor(level);
    }
  }
  return staff;
}

GoodReading BaseFixture::Materials() const noexcept
{
  GoodReading good;
  good.amountTenths = m_materialsTenths;
  good.limitTenths = COMMAND_STORE.materialsLimit * TENTHS;
  good.reserveTenths = COMMAND_STORE.materialsReserve * TENTHS;
  if (const std::uint32_t depot = LevelOf(ModuleKind::Depot); depot > 0)
  {
    good.limitTenths += DEPOT_STORE[depot - 1].materialsLimit * TENTHS;
    good.reserveTenths += DEPOT_STORE[depot - 1].materialsReserve * TENTHS;
  }
  if (const std::uint32_t mine = LevelOf(ModuleKind::Mine); mine > 0)
  {
    good.ratePerDayTenths = MINE_MATERIALS_PER_DAY[mine - 1] * TENTHS;
  }
  return good;
}

GoodReading BaseFixture::Propellant() const noexcept
{
  GoodReading good;
  good.amountTenths = m_propellantTenths;
  good.limitTenths = COMMAND_STORE.propellantLimit * TENTHS;
  good.reserveTenths = COMMAND_STORE.propellantReserve * TENTHS;
  if (const std::uint32_t depot = LevelOf(ModuleKind::Depot); depot > 0)
  {
    good.limitTenths += DEPOT_STORE[depot - 1].propellantLimit * TENTHS;
    good.reserveTenths += DEPOT_STORE[depot - 1].propellantReserve * TENTHS;
  }
  if (const std::uint32_t ice = LevelOf(ModuleKind::IceWorks); ice > 0)
  {
    good.ratePerDayTenths = ICE_WORKS_PROPELLANT_PER_DAY[ice - 1] * TENTHS;
  }
  good.ratePerDayTenths -= SETTLEMENT_PROPELLANT_USE_PER_DAY * TENTHS * (m_veil ? 2 : 1);
  return good;
}

std::vector<SimTime> BaseFixture::Schedule() const
{
  std::vector<SimTime> lanes;
  for (const Entry& entry : m_queue)
  {
    if (entry.end.has_value())
    {
      lanes.push_back(*entry.end);
    }
  }
  while (lanes.size() < Crews())
  {
    lanes.push_back(m_now);
  }
  std::vector<SimTime> ends;
  for (const Entry& entry : m_queue)
  {
    if (entry.end.has_value())
    {
      ends.push_back(*entry.end);
      continue;
    }
    std::ranges::sort(lanes);
    lanes.front() = lanes.front() + entry.duration;
    ends.push_back(lanes.front());
  }
  return ends;
}

BaseSnapshot BaseFixture::Snapshot() const
{
  // The stores as they stand at m_now, without settling the fixture itself.
  BaseFixture settled = *this;
  settled.Settle(m_now);

  BaseSnapshot snapshot;
  snapshot.place = L"Cradle";
  snapshot.placeLine = L"Home base · moon of Hollin · home group";
  snapshot.now = m_now;
  snapshot.startSinceMonday = SimDuration::Hours(7); // the run starts on Monday 07:00 (MvpPlan 3.2)
  snapshot.commandLevel = LevelOf(ModuleKind::Command);
  snapshot.sites.assign(m_sites.begin(), m_sites.begin() + SiteCount());
  const std::vector<SimTime> ends = Schedule();
  for (std::size_t i = 0; i < m_queue.size(); ++i)
  {
    const Entry& entry = m_queue[i];
    BaseQueueEntry shown;
    shown.site = entry.site;
    shown.module = entry.module;
    shown.level = entry.level;
    shown.end = ends[i];
    if (entry.end.has_value())
    {
      shown.start = *entry.end - entry.duration;
    }
    snapshot.queue.push_back(shown);
  }
  snapshot.queueSlots = Slots();
  snapshot.staffUsed = StaffUsed(std::nullopt);
  snapshot.staffHoused = StaffHoused();
  snapshot.pool.materials = settled.Materials();
  snapshot.pool.propellant = settled.Propellant();
  snapshot.nearPlaces.push_back({L"Veil", LightTime(CRADLE_VEIL_METERS), std::nullopt});
  snapshot.rail = Rail();
  return snapshot;
}

std::vector<RailItem> BaseFixture::Rail() const
{
  std::vector<RailItem> rail;

  // The first decision (D106): what goes on the free sites. It is the rules' count of sites with
  // nothing on them and nothing queued, and it goes when there are none.
  std::uint32_t free = 0;
  std::optional<std::uint32_t> firstFree;
  for (std::uint32_t site = 0; site < SiteCount(); ++site)
  {
    const bool queued = std::ranges::find(m_queue, site, &Entry::site) != m_queue.end();
    if (!m_sites[site].module.has_value() && !queued)
    {
      ++free;
      firstFree = firstFree.value_or(site);
    }
  }
  if (free > 0)
  {
    RailItem choice;
    choice.section = RailSection::Decision;
    choice.title = free == 1 ? std::wstring(L"One free site: what to build next?")
                             : std::format(L"{} free sites: what to build next?", free == 2   ? L"Two"
                                                                                  : free == 3 ? L"Three"
                                                                                              : L"Several");
    choice.detail = LevelOf(ModuleKind::Lab) == 0 ? L"A Lab opens research." : L"Tap a site to see what it can hold.";
    choice.jump = {RailJump::Kind::Site, *firstFree};
    rail.push_back(std::move(choice));
  }

  if (m_moment == Moment::WeekOne)
  {
    // The raider scout of D122: launched half an AU out at 10:00 on day 3, at 1 g, and held by
    // Command's own sensor since. Its arrival and the age of its light are the flight rules'.
    const SimTime launch = SimTime{} + SimDuration::Days(2) + SimDuration::Hours(3);
    const SimDuration flight = FlightTime(RAIDER_BASE_METERS, 1.0);
    const SimTime arrival = launch + flight;
    const SimDuration age = LightTime(RemainingMeters(RAIDER_BASE_METERS, 1.0, m_now - launch));
    if (m_now < arrival)
    {
      RailItem scout;
      scout.section = RailSection::Decision;
      scout.title = L"Raider scout inbound";
      scout.detail = std::format(L"Burning hard towards Hollin. Earliest at Cradle {}.",
                                 Widen(CommonLogic::FormatClock(arrival, SimDuration::Hours(7))));
      scout.decideBy = arrival;
      scout.lightLeft = m_now - age;
      scout.at = launch + LightTime(RAIDER_BASE_METERS);
      rail.push_back(std::move(scout));
    }

    // The survey ship's arrival at Veil, as Veil's light brought it.
    const SimTime atVeil = SimTime{} + SimDuration::Hours(4) + FlightTime(CRADLE_VEIL_METERS, 1.0);
    RailItem surveyed;
    surveyed.section = RailSection::News;
    surveyed.title = L"Survey ship at Veil";
    surveyed.detail = L"Veil is surveyed: two fewer sites than Cradle.";
    surveyed.at = atVeil;
    surveyed.lightLeft = atVeil;
    surveyed.jump = {RailJump::Kind::Place, 0};
    rail.push_back(std::move(surveyed));
  }

  for (const RailItem& news : m_news)
  {
    rail.push_back(news);
  }
  return rail;
}

SiteOffer BaseFixture::OfferFor(std::uint32_t _site, ModuleKind _module) const
{
  SiteOffer offer;
  offer.module = _module;
  offer.level = ProjectedLevel(_module) + 1;
  offer.staffHoused = StaffHoused();
  const ModuleRules& rules = RulesOf(_module);
  const std::uint32_t command = LevelOf(ModuleKind::Command);
  const bool queued = std::ranges::find(m_queue, _module, &Entry::module) != m_queue.end();

  // The figures of the level the offer is for, where there is such a level.
  const std::uint32_t top = MaximumLevel(_module);
  const std::uint32_t shownLevel = std::min(offer.level, top);
  if (shownLevel >= 1)
  {
    const Cost cost = CostOf(_module, shownLevel);
    offer.materialsTenths = cost.materials * TENTHS;
    offer.propellantTenths = cost.propellant * TENTHS;
    offer.buildTime = BuildTimeOf(_module, shownLevel);
    offer.gives = GivesOf(_module, shownLevel);
  }
  offer.staffAfter = StaffUsed(rules.staffed ? std::optional<ModuleKind>{_module} : std::nullopt);

  const bool siteHolds = m_sites[_site].module.has_value();
  if (!siteHolds && LevelOf(_module) > 0)
  {
    offer.blockedBecause = std::format(L"Cradle has its {}: upgrade it on its own site.", ModuleName(_module));
  }
  else if (queued)
  {
    offer.blockedBecause = std::format(L"{} is already in the queue.", ModuleLevelName(_module, ProjectedLevel(_module)));
  }
  else if (offer.level > top)
  {
    offer.blockedBecause = L"At its top level.";
  }
  else if (_module != ModuleKind::Command && offer.level > command + MODULE_LEVELS_ABOVE_COMMAND)
  {
    offer.blockedBecause = std::format(L"Needs Command {}.", offer.level - MODULE_LEVELS_ABOVE_COMMAND);
  }
  else if (offer.level == 1 && command < rules.commandLevel)
  {
    offer.blockedBecause = std::format(L"Needs Command {}.", rules.commandLevel);
  }
  else if (offer.level == 1 && rules.needsDugInDefenses && !m_dugInDefenses)
  {
    offer.blockedBecause = L"Needs the research Dug-in defences.";
  }
  else if (_module == ModuleKind::Array && offer.level >= ARRAY_LEVEL_NEEDING_DEEP_ARRAY && !m_deepArray)
  {
    offer.blockedBecause = L"Needs the research Deep array.";
  }
  else if (_module == ModuleKind::Shipyard && offer.level == 3)
  {
    offer.blockedBecause = L"Needs the research Freighter.";
  }
  else if (rules.staffed && offer.staffAfter > offer.staffHoused)
  {
    offer.blockedBecause = std::format(L"Needs staff: {} of {} housed. A Habitat houses more.", offer.staffAfter, offer.staffHoused);
  }
  else if (m_queue.size() >= Slots())
  {
    offer.blockedBecause = std::format(L"The queue is full: {} of {} slots.", m_queue.size(), Slots());
  }
  else
  {
    const GoodReading materials = Materials();
    const GoodReading propellant = Propellant();
    BaseFixture settled = *this;
    settled.Settle(m_now);
    const std::int64_t spareMaterials = settled.m_materialsTenths - materials.reserveTenths;
    const std::int64_t sparePropellant = settled.m_propellantTenths - propellant.reserveTenths;
    if (spareMaterials < offer.materialsTenths)
    {
      offer.blockedBecause = std::format(L"Needs {} materials above the reserve; {} spare.", UnitsText(offer.materialsTenths),
                                         UnitsText(std::max<std::int64_t>(0, spareMaterials)));
    }
    else if (sparePropellant < offer.propellantTenths)
    {
      offer.blockedBecause = std::format(L"Needs {} propellant above the reserve; {} spare.", UnitsText(offer.propellantTenths),
                                         UnitsText(std::max<std::int64_t>(0, sparePropellant)));
    }
  }

  if (offer.Allowed())
  {
    // When it would finish, queued now behind what is there.
    BaseFixture trial = *this;
    trial.m_queue.push_back({_site, _module, offer.level, offer.buildTime, std::nullopt});
    trial.StartWaiting();
    offer.startsNow = trial.m_queue.back().end.has_value();
    offer.doneAt = trial.Schedule().back();
  }
  return offer;
}

std::vector<SiteOffer> BaseFixture::Offers(std::uint32_t _site) const
{
  std::vector<SiteOffer> offers;
  if (_site >= SiteCount())
  {
    return offers;
  }
  if (const std::optional<ModuleKind> held = m_sites[_site].module; held.has_value())
  {
    offers.push_back(OfferFor(_site, *held));
    return offers;
  }
  if (const auto queued = std::ranges::find(m_queue, _site, &Entry::site); queued != m_queue.end())
  {
    offers.push_back(OfferFor(_site, queued->module));
    return offers;
  }
  for (const ModuleKind kind : ALL_MODULE_KINDS)
  {
    if (kind != ModuleKind::Command)
    {
      offers.push_back(OfferFor(_site, kind));
    }
  }
  // What can be built first, in the order of D97; what cannot after it.
  std::ranges::stable_partition(offers, &SiteOffer::Allowed);
  return offers;
}

bool BaseFixture::Enqueue(std::uint32_t _site, ModuleKind _module)
{
  if (_site >= SiteCount())
  {
    return false;
  }
  const bool siteHolds = m_sites[_site].module.has_value();
  if (siteHolds && m_sites[_site].module != _module)
  {
    return false;
  }
  if (!siteHolds && std::ranges::find(m_queue, _site, &Entry::site) != m_queue.end())
  {
    return false;
  }
  const SiteOffer offer = OfferFor(_site, _module);
  if (!offer.Allowed())
  {
    return false;
  }
  Settle(m_now);
  m_materialsTenths -= offer.materialsTenths;
  m_propellantTenths -= offer.propellantTenths;
  m_queue.push_back({_site, _module, offer.level, offer.buildTime, std::nullopt});
  StartWaiting();
  return true;
}

BaseOrders BaseFixture::Orders()
{
  BaseOrders orders;
  orders.offers = [this](std::uint32_t _site) { return Offers(_site); };
  orders.enqueue = [this](std::uint32_t _site, ModuleKind _module) { return Enqueue(_site, _module); };
  return orders;
}

} // namespace GameApp
