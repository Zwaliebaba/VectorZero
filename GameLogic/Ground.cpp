#include "pch.h"

#include "Ground.h"

#include "Random.h"
#include "SaveArchive.h"
#include "Tuning.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace GameLogic
{

namespace
{

// A field on disk: where it lies, its waves and its thinning in each good.
constexpr std::size_t FIELD_BYTES = 4 + 4 + GROUND_GOODS * (4 + 4 + 4 + 4);
// A works on disk: its kind, its site, its field, the presence byte of its move, its run and the
// presence byte of the run's end.
constexpr std::size_t PLACEMENT_BYTES = 1 + 1 + 1 + 1 + 1 + 1;
// Draws of a place on the disc, before the ground settles for the fields it has.
constexpr std::int32_t PLACE_DRAWS = 10'000;
constexpr std::int64_t THOUSAND = 1000;
constexpr std::int64_t MINUTES_PER_DAY = std::int64_t{24} * 60;
constexpr std::int64_t MILLISECONDS_PER_MINUTE = 60'000;

// The ground's step, thinning and recovery in thousandths a step (D385, D391).
constexpr std::int32_t THIN_PER_STEP = static_cast<std::int32_t>(CommonLogic::GROUND_THIN_PER_DAY_THOUSANDTHS *
                                                                 std::int64_t{CommonLogic::GROUND_STEP_MINUTES} / MINUTES_PER_DAY);
constexpr std::int32_t RECOVER_PER_STEP = static_cast<std::int32_t>(CommonLogic::GROUND_RECOVER_PER_DAY_THOUSANDTHS *
                                                                    std::int64_t{CommonLogic::GROUND_STEP_MINUTES} / MINUTES_PER_DAY);

[[nodiscard]] std::int64_t SquaredFrom(CommonLogic::FieldPlace _from, CommonLogic::FieldPlace _to) noexcept
{
  const std::int64_t dx = std::int64_t{_to.x} - _from.x;
  const std::int64_t dy = std::int64_t{_to.y} - _from.y;
  return dx * dx + dy * dy;
}

[[nodiscard]] std::int32_t Between(NeuronCore::Random& _random, std::int32_t _low, std::int32_t _high) noexcept
{
  return _low + static_cast<std::int32_t>(_random.Below(static_cast<std::uint32_t>(_high - _low + 1)));
}

void SerializeOptionalTime(NeuronCore::SaveArchive& _archive, std::optional<CommonLogic::SimTime>& _time)
{
  bool has = _time.has_value();
  _archive.Value(has);
  if (_archive.IsReading())
  {
    _time.reset();
    if (has && _archive.IsGood())
    {
      _time.emplace();
    }
  }
  if (_time.has_value())
  {
    _time->Serialize(_archive);
  }
}

} // namespace

Ground Ground::Drawn(NeuronCore::Random _random, CommonLogic::SimTime _now)
{
  // Evenly over the disc, by drawing in its square and keeping what falls inside: in integers, so that
  // every build of the game draws the same ground (ADR-005).
  constexpr std::int64_t SPACING = CommonLogic::GROUND_FIELD_SPACING_THOUSANDTHS;
  std::vector<CommonLogic::FieldPlace> places;
  for (std::int32_t draw = 0; draw < PLACE_DRAWS && places.size() < static_cast<std::size_t>(CommonLogic::GROUND_FIELDS); ++draw)
  {
    const CommonLogic::FieldPlace place{Between(_random, -1000, 1000), Between(_random, -1000, 1000)};
    if (SquaredFrom({}, place) <= THOUSAND * THOUSAND &&
        std::ranges::all_of(places, [&](CommonLogic::FieldPlace _other) { return SquaredFrom(_other, place) >= SPACING * SPACING; }))
    {
      places.push_back(place);
    }
  }
  if (places.empty())
  {
    places.push_back({});
  }
  // The foot stands on the field nearest the centre (D391), and the fields are numbered from it.
  const CommonLogic::FieldPlace foot =
    *std::ranges::min_element(places, {}, [](CommonLogic::FieldPlace _place) { return SquaredFrom({}, _place); });
  std::ranges::stable_sort(places, {}, [&](CommonLogic::FieldPlace _place) { return SquaredFrom(foot, _place); });

  Ground ground;
  ground.m_foot = 0;
  ground.m_steppedAt = _now;
  ground.m_looks.since = _now;
  for (std::size_t index = 0; index < places.size(); ++index)
  {
    GroundField field;
    field.place = places[index];
    // A field's mean grows toward the rim, and the disc as a whole is plain (D391).
    const std::int64_t rim =
      THOUSAND * THOUSAND + std::int64_t{CommonLogic::GROUND_RIM_GAIN_THOUSANDTHS} *
                              (CommonLogic::FieldDistance({}, field.place) - CommonLogic::GROUND_PLAIN_DISTANCE_THOUSANDTHS);
    for (std::size_t good = 0; good < GROUND_GOODS; ++good)
    {
      FieldWave& wave = field.waves[good];
      const std::int32_t mean =
        Between(_random, CommonLogic::GROUND_RICHNESS_MEAN_THOUSANDTHS[0], CommonLogic::GROUND_RICHNESS_MEAN_THOUSANDTHS[1]);
      wave.meanThousandths = static_cast<std::int32_t>(mean * rim / (THOUSAND * THOUSAND));
      wave.periodMinutes = Between(_random, CommonLogic::GROUND_DRIFT_PERIOD_DAYS[0] * static_cast<std::int32_t>(MINUTES_PER_DAY),
                                   CommonLogic::GROUND_DRIFT_PERIOD_DAYS[1] * static_cast<std::int32_t>(MINUTES_PER_DAY));
      wave.phaseThousandths = Between(_random, 0, 999);
      // The first expedition's two fields are plain in their goods, at their mean or halfway down
      // from it (Game/Station-Work.md, section 4).
      if (index == good)
      {
        wave.meanThousandths = 1000;
        wave.phaseThousandths = _random.Below(2) == 0 ? 250 : 750;
      }
    }
    ground.m_fields.push_back(field);
  }
  ground.m_readings.assign(ground.m_fields.size(), std::nullopt);
  return ground;
}

std::int32_t Ground::RichnessThousandths(std::int32_t _field, std::size_t _good, CommonLogic::SimTime _now) const noexcept
{
  if (_field < 0 || static_cast<std::size_t>(_field) >= m_fields.size() || _good >= GROUND_GOODS)
  {
    return 0;
  }
  const GroundField& field = m_fields[static_cast<std::size_t>(_field)];
  const FieldWave& wave = field.waves[_good];
  // A triangle of period 1 between -1 and 1, at its mean and rising a quarter of the way in (D385).
  const std::int64_t minutes = std::max<std::int64_t>(0, _now.InMilliseconds() / MILLISECONDS_PER_MINUTE);
  const std::int64_t along = (minutes * THOUSAND / std::max(1, wave.periodMinutes) + wave.phaseThousandths) % THOUSAND;
  const std::int64_t fromWhole = along < THOUSAND / 2 ? along : THOUSAND - along;
  const std::int64_t triangle = 4 * fromWhole - THOUSAND;
  const std::int64_t unworked = wave.meanThousandths + CommonLogic::GROUND_DRIFT_REACH_THOUSANDTHS * triangle / THOUSAND;
  return static_cast<std::int32_t>(unworked * (THOUSAND - field.thinThousandths[_good]) / THOUSAND);
}

std::int32_t Ground::SteppedRichnessThousandths(std::int32_t _field, std::size_t _good) const noexcept
{
  return RichnessThousandths(_field, _good, m_steppedAt);
}

const WorksPlacement* Ground::PlacementAt(std::int32_t _site) const noexcept
{
  const auto found = std::ranges::find(m_works, _site, &WorksPlacement::site);
  return found != m_works.end() ? &*found : nullptr;
}

WorksPlacement* Ground::Find(std::int32_t _site) noexcept
{
  const auto found = std::ranges::find(m_works, _site, &WorksPlacement::site);
  return found != m_works.end() ? &*found : nullptr;
}

bool Ground::MakesNothing(std::int32_t _site) const noexcept
{
  const WorksPlacement* const placed = PlacementAt(_site);
  return m_footUntil.has_value() || placed == nullptr || placed->movingUntil.has_value() || !placed->runUntil.has_value();
}

std::int32_t Ground::RunRateThousandths(std::int32_t _site) const noexcept
{
  const WorksPlacement* const placed = PlacementAt(_site);
  if (MakesNothing(_site) || placed == nullptr || placed->run < 0 || static_cast<std::size_t>(placed->run) >= CommonLogic::RUN_LENGTHS)
  {
    return 0;
  }
  return CommonLogic::RUN_RATE_THOUSANDTHS[static_cast<std::size_t>(placed->run)];
}

bool Ground::Place(CommonLogic::ModuleKind _kind, std::int32_t _site, std::optional<std::int32_t> _field)
{
  const CommonLogic::GroundState state = State();
  const std::int32_t field = _field.value_or(state.DefaultField());
  if (PlacementAt(_site) != nullptr || field < 0 || field >= state.fieldCount || state.IsTaken(field))
  {
    return false;
  }
  const WorksPlacement placed{_kind, _site, field, std::nullopt, CommonLogic::NO_RUN, std::nullopt};
  m_works.insert(std::ranges::upper_bound(m_works, _site, {}, &WorksPlacement::site), placed);
  return true;
}

void Ground::Remove(std::int32_t _site)
{
  std::erase_if(m_works, [_site](const WorksPlacement& _placed) { return _placed.site == _site; });
}

void Ground::Move(std::int32_t _site, std::int32_t _field, CommonLogic::SimTime _until)
{
  if (WorksPlacement* const placed = Find(_site); placed != nullptr)
  {
    placed->field = _field;
    placed->movingUntil = _until;
  }
}

void Ground::MoveFoot(std::int32_t _field, CommonLogic::SimTime _until)
{
  m_foot = _field;
  m_footUntil = _until;
}

bool Ground::EndMoves(CommonLogic::SimTime _now)
{
  bool ended = false;
  if (m_footUntil.has_value() && *m_footUntil <= _now)
  {
    m_footUntil.reset();
    ended = true;
  }
  for (WorksPlacement& placed : m_works)
  {
    if (placed.movingUntil.has_value() && *placed.movingUntil <= _now)
    {
      placed.movingUntil.reset();
      ended = true;
    }
  }
  return ended;
}

void Ground::SetRun(std::int32_t _site, std::int32_t _run, CommonLogic::SimTime _until)
{
  if (WorksPlacement* const placed = Find(_site); placed != nullptr)
  {
    placed->run = _run;
    placed->runUntil = _until;
  }
}

bool Ground::EndRuns(CommonLogic::SimTime _now)
{
  bool ended = false;
  for (WorksPlacement& placed : m_works)
  {
    if (placed.runUntil.has_value() && *placed.runUntil <= _now)
    {
      placed.runUntil.reset();
      ended = true;
    }
  }
  return ended;
}

void Ground::Step(CommonLogic::SimTime _now)
{
  // What each field is worked at in each good: its works' run's rate, in thousandths (C-59, D378).
  std::vector<std::array<std::int32_t, GROUND_GOODS>> worked(m_fields.size(), std::array<std::int32_t, GROUND_GOODS>{});
  for (const WorksPlacement& placed : m_works)
  {
    if (placed.field >= 0 && static_cast<std::size_t>(placed.field) < m_fields.size())
    {
      worked[static_cast<std::size_t>(placed.field)][GoodOf(placed.kind)] = RunRateThousandths(placed.site);
    }
  }
  for (std::size_t index = 0; index < m_fields.size(); ++index)
  {
    for (std::size_t good = 0; good < GROUND_GOODS; ++good)
    {
      std::int32_t& thin = m_fields[index].thinThousandths[good];
      const std::int32_t rate = worked[index][good];
      thin = rate > 0
               ? std::min(CommonLogic::GROUND_THIN_MOST_THOUSANDTHS, thin + THIN_PER_STEP * rate / static_cast<std::int32_t>(THOUSAND))
               : std::max(0, thin - RECOVER_PER_STEP);
    }
  }
  m_steppedAt = _now;
}

CommonLogic::GroundState Ground::State() const noexcept
{
  CommonLogic::GroundState state;
  state.fieldCount = static_cast<std::int32_t>(std::min(m_fields.size(), state.fields.size()));
  for (std::size_t index = 0; index < static_cast<std::size_t>(state.fieldCount); ++index)
  {
    state.fields[index] = m_fields[index].place;
  }
  state.foot = m_foot;
  state.footMoving = m_footUntil.has_value();
  state.worksCount = static_cast<std::int32_t>(std::min(m_works.size(), state.works.size()));
  for (std::size_t index = 0; index < static_cast<std::size_t>(state.worksCount); ++index)
  {
    const WorksPlacement& placed = m_works[index];
    state.works[index] = {placed.site, placed.field, placed.movingUntil.has_value(), placed.run, placed.runUntil};
  }
  state.looks = m_looks;
  for (std::size_t index = 0; index < static_cast<std::size_t>(state.fieldCount) && index < m_readings.size(); ++index)
  {
    state.readings[index] = m_readings[index];
  }
  return state;
}

void Ground::RaiseArray(std::int32_t _from, std::int32_t _to, CommonLogic::SimTime _now)
{
  m_looks = CommonLogic::LooksAt(m_looks, _from, _now);
  if (_from < 1 && _to >= 1)
  {
    m_looks.held = CommonLogic::LooksPerDay(_to) * CommonLogic::LOOKS_AT_FIRST_DAY_THOUSANDTHS / static_cast<std::int32_t>(THOUSAND);
    m_looks.progress = 0;
  }
}

bool Ground::SpendLook(std::int32_t _arrayLevel, CommonLogic::SimTime _now)
{
  m_looks = CommonLogic::LooksAt(m_looks, _arrayLevel, _now);
  if (m_looks.held < 1)
  {
    return false;
  }
  --m_looks.held;
  return true;
}

void Ground::Read(std::int32_t _field, std::int32_t _arrayLevel, CommonLogic::SimTime _now)
{
  if (_field < 0 || static_cast<std::size_t>(_field) >= m_readings.size())
  {
    return;
  }
  m_readings[static_cast<std::size_t>(_field)] = CommonLogic::FieldReading{
    _now, _arrayLevel >= CommonLogic::READING_FIGURE_ARRAY_LEVEL,
    CommonLogic::ReadingOf(SteppedRichnessThousandths(_field, GoodOf(CommonLogic::ModuleKind::Mine)), _arrayLevel),
    CommonLogic::ReadingOf(SteppedRichnessThousandths(_field, GoodOf(CommonLogic::ModuleKind::IceWorks)), _arrayLevel)};
}

void Ground::Serialize(NeuronCore::SaveArchive& _archive)
{
  std::uint64_t fields = m_fields.size();
  _archive.Count(fields, FIELD_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_fields.assign(static_cast<std::size_t>(fields), GroundField{});
  }
  for (GroundField& field : m_fields)
  {
    _archive.Value(field.place.x);
    _archive.Value(field.place.y);
    for (std::size_t good = 0; good < GROUND_GOODS; ++good)
    {
      _archive.Value(field.waves[good].meanThousandths);
      _archive.Value(field.waves[good].periodMinutes);
      _archive.Value(field.waves[good].phaseThousandths);
      _archive.Value(field.thinThousandths[good]);
    }
  }
  auto foot = static_cast<std::int8_t>(m_foot);
  _archive.Value(foot);
  m_foot = std::int32_t{foot};
  SerializeOptionalTime(_archive, m_footUntil);
  m_steppedAt.Serialize(_archive);

  std::uint64_t works = m_works.size();
  _archive.Count(works, PLACEMENT_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_works.assign(static_cast<std::size_t>(works), WorksPlacement{});
  }
  for (WorksPlacement& placed : m_works)
  {
    _archive.Value(placed.kind);
    auto site = static_cast<std::int8_t>(placed.site);
    auto field = static_cast<std::int8_t>(placed.field);
    _archive.Value(site);
    _archive.Value(field);
    placed.site = std::int32_t{site};
    placed.field = std::int32_t{field};
    SerializeOptionalTime(_archive, placed.movingUntil);
    auto run = static_cast<std::int8_t>(placed.run);
    _archive.Value(run);
    placed.run = std::int32_t{run};
    SerializeOptionalTime(_archive, placed.runUntil);
  }

  // The Array's looks, and each field's last reading (C-60, ADR-086).
  auto held = static_cast<std::int8_t>(m_looks.held);
  _archive.Value(held);
  m_looks.held = std::int32_t{held};
  _archive.Value(m_looks.progress);
  m_looks.since.Serialize(_archive);
  if (_archive.IsReading())
  {
    m_readings.assign(m_fields.size(), std::nullopt);
  }
  for (std::optional<CommonLogic::FieldReading>& reading : m_readings)
  {
    bool has = reading.has_value();
    _archive.Value(has);
    if (!has)
    {
      reading.reset();
      continue;
    }
    if (!reading.has_value())
    {
      reading.emplace();
    }
    reading->taken.Serialize(_archive);
    _archive.Value(reading->figure);
    _archive.Value(reading->oreThousandths);
    _archive.Value(reading->iceThousandths);
  }
}

bool Ground::IsConsistent(CommonLogic::SimTime _now) const
{
  const std::int32_t count = static_cast<std::int32_t>(m_fields.size());
  if (count < 1 || m_fields.size() > CommonLogic::GROUND_FIELD_CAPACITY || m_foot < 0 || m_foot >= count ||
      (m_footUntil.has_value() && *m_footUntil < _now) || m_works.size() > CommonLogic::WORKS_CAPACITY || _now < m_steppedAt)
  {
    return false;
  }
  for (const GroundField& field : m_fields)
  {
    if (SquaredFrom({}, field.place) > THOUSAND * THOUSAND)
    {
      return false;
    }
    for (std::size_t good = 0; good < GROUND_GOODS; ++good)
    {
      const FieldWave& wave = field.waves[good];
      const std::int32_t thin = field.thinThousandths[good];
      if (wave.meanThousandths < 1 || wave.periodMinutes < 1 || wave.phaseThousandths < 0 || wave.phaseThousandths >= THOUSAND ||
          thin < 0 || thin > CommonLogic::GROUND_THIN_MOST_THOUSANDTHS)
      {
        return false;
      }
    }
  }
  // Each works on a site of its own, in their order, on a field of its own.
  for (std::size_t index = 0; index < m_works.size(); ++index)
  {
    const WorksPlacement& placed = m_works[index];
    if (!CommonLogic::IsWorks(placed.kind) || placed.site < 0 || placed.field < 0 || placed.field >= count ||
        (index > 0 && m_works[index - 1].site >= placed.site) || (placed.movingUntil.has_value() && *placed.movingUntil < _now) ||
        std::ranges::count(m_works, placed.field, &WorksPlacement::field) != 1 || placed.run < CommonLogic::NO_RUN ||
        placed.run >= static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS) ||
        (placed.runUntil.has_value() && placed.run == CommonLogic::NO_RUN) || (placed.runUntil.has_value() && *placed.runUntil < _now))
    {
      return false;
    }
  }
  // The looks at a time not after now, and a reading for each field at most, each taken by now.
  if (m_looks.held < 0 || m_looks.progress < 0 || m_looks.progress >= CommonLogic::SimDuration::Days(1).InMilliseconds() ||
      _now < m_looks.since || m_readings.size() != m_fields.size())
  {
    return false;
  }
  return std::ranges::all_of(
    m_readings, [_now](const std::optional<CommonLogic::FieldReading>& _reading)
    { return !_reading.has_value() || (_reading->taken <= _now && _reading->oreThousandths >= 0 && _reading->iceThousandths >= 0); });
}

} // namespace GameLogic
