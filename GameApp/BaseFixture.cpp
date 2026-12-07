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
  std::int32_t commandLevel = 1;
};

// In the order of ModuleKind.
constexpr std::array<ModuleRules, MODULE_KIND_COUNT> MODULE_RULES = {{
  {{4, 6, 7, 7, 8}, 6, 1, false, 1},         // Command
  {{1, 2, 3, 4, 5, 6, 7, 8}, 3, 0, true, 1}, // Mine
  {{1, 2, 3, 4, 5, 6, 7, 8}, 3, 0, true, 1}, // Ice works
  {{2, 3, 4, 5, 6, 7}, 4, 0, true, 1},       // Depot
  {{2, 3, 4, 5, 6, 7}, 3, 0, false, 1},      // Habitat
  {{1, 3, 6}, 4, 1, true, 1},                // Lab
  {{1, 4, 7}, 4, 1, true, 1},                // Shipyard
  {{1, 3, 5, 7}, 3, 0, true, 1},             // Array
  {{3, 4, 5, 6, 7}, 4, 0, true, 2},          // Defences
  {{3, 4, 5, 6, 7}, 3, 0, true, 2},          // Dock
}};

constexpr std::array<std::uint32_t, 5> COMMAND_SITES = {6, 7, 8, 9, 10};
constexpr std::array<std::int32_t, 5> COMMAND_STAFF = {6, 7, 8, 9, 10};
constexpr std::array<std::int32_t, 5> COMMAND_QUEUE_SLOTS = {2, 3, 4, 4, 5};
constexpr std::array<std::int32_t, 5> COMMAND_CREWS = {1, 1, 2, 2, 2};
constexpr std::int32_t MODULE_LEVELS_ABOVE_COMMAND = 3;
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
constexpr std::array<std::int32_t, 6> HABITAT_STAFF = {4, 8, 13, 19, 26, 34};
constexpr std::array<std::uint32_t, 5> DEFENCES_DUG_IN_POINTS = {1, 2, 3, 4, 5};
constexpr std::uint32_t COMMAND_BERTHS = 2;
constexpr std::array<std::uint32_t, 5> DOCK_BERTHS = {2, 4, 6, 8, 10};

// The start (D94, D128): below Command 1's store of 150 and 60, so that nothing is lost at first.
constexpr std::int64_t START_MATERIALS = 100;
constexpr std::int64_t START_PROPELLANT = 40;

// The layout (3.1): Cradle to Veil, and the raider's base half an AU out at 1 g (D122).
constexpr double CRADLE_VEIL_METERS = 400'000.0 * CommonLogic::METERS_PER_KILOMETER;
constexpr double RAIDER_BASE_METERS = 0.5 * CommonLogic::METERS_PER_AU;

constexpr std::int64_t TENTHS = 10;

[[nodiscard]] const ModuleRules& RulesOf(ModuleKind _kind) noexcept
{
  return MODULE_RULES[static_cast<std::size_t>(_kind)];
}

[[nodiscard]] std::int32_t HighestLevel(ModuleKind _kind) noexcept
{
  const ModuleRules& rules = RulesOf(_kind);
  return static_cast<std::int32_t>(std::ranges::count_if(rules.steps, [](std::uint8_t _step) { return _step != 0; }));
}

[[nodiscard]] std::size_t StepIndex(ModuleKind _kind, std::int32_t _level) noexcept
{
  return static_cast<std::size_t>(RulesOf(_kind).steps[_level - 1]) - 1;
}

/// Half of _twice, with a tie going to the even number, as Python's round() does in Tables.py.
[[nodiscard]] std::int64_t HalfRoundedEven(std::int64_t _twice) noexcept
{
  const std::int64_t half = _twice / 2;
  return (_twice % 2 != 0 && half % 2 != 0) ? half + 1 : half;
}

[[nodiscard]] ModuleCost CostOf(ModuleKind _kind, std::int32_t _level) noexcept
{
  const ModuleRules& rules = RulesOf(_kind);
  const std::int64_t units = STEP_COST_UNITS[StepIndex(_kind, _level)];
  const std::int64_t materials =
    rules.materialsShareHalves == 0 ? 0 : std::max<std::int64_t>(1, HalfRoundedEven(units * rules.materialsShareHalves));
  return {materials * TENTHS, HalfRoundedEven(units * rules.propellantShareHalves) * TENTHS};
}

[[nodiscard]] SimDuration BuildTimeOf(ModuleKind _kind, std::int32_t _level) noexcept
{
  return SimDuration::Minutes(STEP_MINUTES[StepIndex(_kind, _level)]);
}

[[nodiscard]] std::int32_t StaffFor(std::int32_t _level) noexcept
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
[[nodiscard]] std::vector<std::wstring> GivesOf(ModuleKind _kind, std::int32_t _level)
{
  const auto index = static_cast<std::size_t>(_level - 1);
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
      return {L"Sees hard burns to 100 AU, low burns to 3 AU", L"Sees coasting ships to 300,000 km", L"Needs the research Deep array"};
    }
    return {L"Sees hard burns to 100 AU, low burns to 10 AU", L"Sees coasting ships to 400,000 km", L"Needs the research Deep array"};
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
    // D94: Command on site 0, Mine 1 and Ice works 1 on sites 1 and 2, of six; the stores of D128.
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

  // Habitat 1 on the last free site, under way for nine minutes; Mine 4 waits behind it.
  const SimDuration habitat = BuildTimeOf(ModuleKind::Habitat, 1);
  m_queue.push_back({6, ModuleKind::Habitat, 1, habitat, CostOf(ModuleKind::Habitat, 1), m_now - SimDuration::Minutes(9) + habitat});
  m_queue.push_back({1, ModuleKind::Mine, 4, BuildTimeOf(ModuleKind::Mine, 4), CostOf(ModuleKind::Mine, 4), std::nullopt});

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
    const auto done = std::ranges::find(m_queue, next, &Entry::done);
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
    if (entry.done.has_value() && (!next.has_value() || *entry.done < *next))
    {
      next = entry.done;
    }
  }
  return next;
}

void BaseFixture::Finish(const Entry& _entry)
{
  Settle(m_now);
  m_sites[_entry.site] = {_entry.kind, _entry.level};
  RailItem news;
  news.section = RailSection::News;
  news.title = ModuleLevelName(_entry.kind, _entry.level) + L" finished";
  const std::vector<std::wstring> gives = GivesOf(_entry.kind, _entry.level);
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
      static_cast<std::int32_t>(std::ranges::count_if(m_queue, [](const Entry& _entry) { return _entry.done.has_value(); }));
    if (running >= Crews())
    {
      break;
    }
    if (!entry.done.has_value())
    {
      entry.done = m_now + entry.duration;
    }
  }
}

void BaseFixture::Settle(SimTime _time)
{
  if (_time <= m_storesSince)
  {
    return;
  }
  // Output above a store's limit is lost (D127).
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

std::int32_t BaseFixture::LevelOf(ModuleKind _kind) const noexcept
{
  const auto found = std::ranges::find(m_sites, std::optional<ModuleKind>{_kind}, &BaseSite::kind);
  return found == m_sites.end() ? 0 : found->level;
}

std::int32_t BaseFixture::ProjectedLevel(ModuleKind _kind) const noexcept
{
  return LevelOf(_kind) + static_cast<std::int32_t>(std::ranges::count(m_queue, _kind, &Entry::kind));
}

std::uint32_t BaseFixture::SiteCount() const noexcept
{
  return COMMAND_SITES[static_cast<std::size_t>(LevelOf(ModuleKind::Command) - 1)];
}

std::int32_t BaseFixture::SitesUsed() const noexcept
{
  std::int32_t used = 0;
  for (std::uint32_t site = 0; site < SiteCount(); ++site)
  {
    if (m_sites[site].kind.has_value() || std::ranges::find(m_queue, site, &Entry::site) != m_queue.end())
    {
      ++used;
    }
  }
  return used;
}

std::int32_t BaseFixture::Crews() const noexcept
{
  return COMMAND_CREWS[static_cast<std::size_t>(LevelOf(ModuleKind::Command) - 1)];
}

std::int32_t BaseFixture::Slots() const noexcept
{
  return COMMAND_QUEUE_SLOTS[static_cast<std::size_t>(LevelOf(ModuleKind::Command) - 1)];
}

std::int32_t BaseFixture::StaffHoused() const noexcept
{
  std::int32_t housed = COMMAND_STAFF[static_cast<std::size_t>(LevelOf(ModuleKind::Command) - 1)];
  if (const std::int32_t habitat = LevelOf(ModuleKind::Habitat); habitat > 0)
  {
    housed += HABITAT_STAFF[static_cast<std::size_t>(habitat - 1)];
  }
  return housed;
}

std::int32_t BaseFixture::StaffNeeded(std::optional<ModuleKind> _adding) const noexcept
{
  std::int32_t staff = 0;
  for (const ModuleKind kind : ALL_MODULE_KINDS)
  {
    const std::int32_t level = ProjectedLevel(kind) + (_adding == kind ? 1 : 0);
    if (RulesOf(kind).staffed && level > 0)
    {
      staff += StaffFor(level);
    }
  }
  return staff;
}

ModuleCost BaseFixture::RefundOf(const Entry& _entry) const noexcept
{
  // D126: all of it while the build waits, half once a crew has it, to the tenth below.
  if (!_entry.done.has_value())
  {
    return _entry.paid;
  }
  return {_entry.paid.materialsTenths / 2, _entry.paid.propellantTenths / 2};
}

GoodReading BaseFixture::Materials() const noexcept
{
  GoodReading good;
  good.amountTenths = m_materialsTenths;
  good.limitTenths = COMMAND_STORE.materialsLimit * TENTHS;
  good.reserveTenths = COMMAND_STORE.materialsReserve * TENTHS;
  if (const std::int32_t depot = LevelOf(ModuleKind::Depot); depot > 0)
  {
    good.limitTenths += DEPOT_STORE[static_cast<std::size_t>(depot - 1)].materialsLimit * TENTHS;
    good.reserveTenths += DEPOT_STORE[static_cast<std::size_t>(depot - 1)].materialsReserve * TENTHS;
  }
  if (const std::int32_t mine = LevelOf(ModuleKind::Mine); mine > 0)
  {
    good.ratePerDayTenths = MINE_MATERIALS_PER_DAY[static_cast<std::size_t>(mine - 1)] * TENTHS;
  }
  return good;
}

GoodReading BaseFixture::Propellant() const noexcept
{
  GoodReading good;
  good.amountTenths = m_propellantTenths;
  good.limitTenths = COMMAND_STORE.propellantLimit * TENTHS;
  good.reserveTenths = COMMAND_STORE.propellantReserve * TENTHS;
  if (const std::int32_t depot = LevelOf(ModuleKind::Depot); depot > 0)
  {
    good.limitTenths += DEPOT_STORE[static_cast<std::size_t>(depot - 1)].propellantLimit * TENTHS;
    good.reserveTenths += DEPOT_STORE[static_cast<std::size_t>(depot - 1)].propellantReserve * TENTHS;
  }
  if (const std::int32_t ice = LevelOf(ModuleKind::IceWorks); ice > 0)
  {
    good.ratePerDayTenths = ICE_WORKS_PROPELLANT_PER_DAY[static_cast<std::size_t>(ice - 1)] * TENTHS;
  }
  good.ratePerDayTenths -= SETTLEMENT_PROPELLANT_USE_PER_DAY * TENTHS;
  return good;
}

std::vector<SimTime> BaseFixture::Schedule() const
{
  std::vector<SimTime> lanes;
  for (const Entry& entry : m_queue)
  {
    if (entry.done.has_value())
    {
      lanes.push_back(*entry.done);
    }
  }
  while (static_cast<std::int32_t>(lanes.size()) < Crews())
  {
    lanes.push_back(m_now);
  }
  std::vector<SimTime> ends;
  ends.reserve(m_queue.size());
  for (const Entry& entry : m_queue)
  {
    if (entry.done.has_value())
    {
      ends.push_back(*entry.done);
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
  snapshot.queue.reserve(m_queue.size());
  for (std::size_t i = 0; i < m_queue.size(); ++i)
  {
    const Entry& entry = m_queue[i];
    snapshot.queue.push_back({entry.site, entry.kind, entry.level, entry.duration, entry.done, ends[i], RefundOf(entry)});
  }
  snapshot.queueSlots = Slots();
  snapshot.staffNeeded = StaffNeeded(std::nullopt);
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
    if (!m_sites[site].kind.has_value() && !queued)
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
    const SimTime arrival = launch + FlightTime(RAIDER_BASE_METERS, 1.0);
    const SimDuration age = LightTime(RemainingMeters(RAIDER_BASE_METERS, 1.0, m_now - launch));
    if (m_now < arrival)
    {
      RailItem scout;
      scout.section = RailSection::Decision;
      scout.title = L"Raider scout inbound";
      scout.detail = std::format(L"Burning hard towards Hollin. Earliest at Cradle {}.", DayClockText(arrival));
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

SiteOffer BaseFixture::OfferFor(std::uint32_t _site, ModuleKind _kind) const
{
  SiteOffer offer;
  offer.kind = _kind;
  offer.level = ProjectedLevel(_kind) + 1;
  offer.staffHoused = StaffHoused();
  const ModuleRules& rules = RulesOf(_kind);
  const std::int32_t command = LevelOf(ModuleKind::Command);
  const std::int32_t highest = HighestLevel(_kind);
  const std::int32_t shownLevel = std::min(offer.level, highest);
  offer.cost = CostOf(_kind, shownLevel);
  offer.duration = BuildTimeOf(_kind, shownLevel);
  offer.gives = GivesOf(_kind, shownLevel);
  offer.staffAfter = StaffNeeded(rules.staffed ? std::optional<ModuleKind>{_kind} : std::nullopt);

  // One module of each kind: on a free site, a kind that stands elsewhere is upgraded there.
  if (!m_sites[_site].kind.has_value() && LevelOf(_kind) > 0)
  {
    const auto stands = std::ranges::find(m_sites, std::optional<ModuleKind>{_kind}, &BaseSite::kind);
    offer.standsOnSite = static_cast<std::uint32_t>(stands - m_sites.begin());
    return offer;
  }

  // SA.1's refusals, the first that applies, in BuildRefusal's order.
  BaseFixture settled = *this;
  settled.Settle(m_now);
  const bool queued = std::ranges::find(m_queue, _kind, &Entry::kind) != m_queue.end();
  const bool isNew = LevelOf(_kind) == 0 && !queued;
  if (offer.level > highest)
  {
    offer.refusal = BuildRefusal::HighestLevel;
  }
  else if (offer.level == 1 && command < rules.commandLevel)
  {
    offer.refusal = BuildRefusal::NotAllowedYet;
    offer.commandLevelNeeded = rules.commandLevel;
  }
  else if (_kind != ModuleKind::Command && offer.level > command + MODULE_LEVELS_ABOVE_COMMAND)
  {
    offer.refusal = BuildRefusal::TooFarAboveCommand;
    offer.commandLevelNeeded = offer.level - MODULE_LEVELS_ABOVE_COMMAND;
  }
  else if (queued)
  {
    offer.refusal = BuildRefusal::AlreadyQueued;
  }
  else if (static_cast<std::int32_t>(m_queue.size()) >= Slots())
  {
    offer.refusal = BuildRefusal::QueueFull;
  }
  else if (isNew && SitesUsed() >= static_cast<std::int32_t>(SiteCount()))
  {
    offer.refusal = BuildRefusal::NoFreeSite;
  }
  else if (rules.staffed && offer.staffAfter > offer.staffHoused)
  {
    offer.refusal = BuildRefusal::StaffShort;
  }
  else if (settled.m_materialsTenths - Materials().reserveTenths < offer.cost.materialsTenths ||
           settled.m_propellantTenths - Propellant().reserveTenths < offer.cost.propellantTenths)
  {
    offer.refusal = BuildRefusal::GoodsShort;
  }

  if (offer.Allowed())
  {
    // When it would finish, queued now behind what is there.
    BaseFixture trial = *this;
    trial.m_queue.push_back({_site, _kind, offer.level, offer.duration, offer.cost, std::nullopt});
    trial.StartWaiting();
    offer.startsNow = trial.m_queue.back().done.has_value();
    offer.finishes = trial.Schedule().back();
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
  if (const std::optional<ModuleKind> held = m_sites[_site].kind; held.has_value())
  {
    offers.push_back(OfferFor(_site, *held));
    return offers;
  }
  if (const auto queued = std::ranges::find(m_queue, _site, &Entry::site); queued != m_queue.end())
  {
    offers.push_back(OfferFor(_site, queued->kind));
    return offers;
  }
  for (const ModuleKind kind : ALL_MODULE_KINDS)
  {
    if (kind != ModuleKind::Command)
    {
      offers.push_back(OfferFor(_site, kind));
    }
  }
  // What can be built first, in the order of ModuleKind; what cannot after it.
  std::ranges::stable_partition(offers, &SiteOffer::Allowed);
  return offers;
}

bool BaseFixture::Enqueue(std::uint32_t _site, ModuleKind _kind)
{
  if (_site >= SiteCount())
  {
    return false;
  }
  const bool siteHolds = m_sites[_site].kind.has_value();
  if (siteHolds && m_sites[_site].kind != _kind)
  {
    return false;
  }
  if (!siteHolds && std::ranges::find(m_queue, _site, &Entry::site) != m_queue.end())
  {
    return false;
  }
  const SiteOffer offer = OfferFor(_site, _kind);
  if (!offer.Allowed())
  {
    return false;
  }
  Settle(m_now);
  m_materialsTenths -= offer.cost.materialsTenths;
  m_propellantTenths -= offer.cost.propellantTenths;
  m_queue.push_back({_site, _kind, offer.level, offer.duration, offer.cost, std::nullopt});
  StartWaiting();
  return true;
}

bool BaseFixture::Cancel(ModuleKind _kind)
{
  const auto found = std::ranges::find(m_queue, _kind, &Entry::kind);
  if (found == m_queue.end())
  {
    return false;
  }
  Settle(m_now);
  const ModuleCost refund = RefundOf(*found);
  // A refund over the store's limit is lost with the rest (D127).
  m_materialsTenths = std::min(m_materialsTenths + refund.materialsTenths, std::max(m_materialsTenths, Materials().limitTenths));
  m_propellantTenths = std::min(m_propellantTenths + refund.propellantTenths, std::max(m_propellantTenths, Propellant().limitTenths));
  m_queue.erase(found);
  StartWaiting();
  return true;
}

BaseOrders BaseFixture::Orders()
{
  BaseOrders orders;
  orders.offers = [this](std::uint32_t _site) { return Offers(_site); };
  orders.enqueue = [this](std::uint32_t _site, ModuleKind _kind) { return Enqueue(_site, _kind); };
  orders.cancel = [this](ModuleKind _kind) { return Cancel(_kind); };
  return orders;
}

} // namespace GameApp
