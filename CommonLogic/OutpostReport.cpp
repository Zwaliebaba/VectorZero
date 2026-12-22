#include "pch.h"

#include "OutpostReport.h"

#include "SaveArchive.h"
#include "Tuning.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace CommonLogic
{

namespace
{

// The least a queued build and a store take on disk.
constexpr std::size_t QUEUED_BUILD_REPORT_BYTES = 1 + 4 + 1 + 8 + 8 + 8;
constexpr std::size_t STORE_REPORT_BYTES = 1 + 8 + 8 + 8 + 8 + 1;
// And a queued ship, and a ship of the base (SA.3).
constexpr std::size_t QUEUED_SHIP_REPORT_BYTES = 1 + 1 + 8 + 8 + 8;
constexpr std::size_t SHIP_REPORT_BYTES = 4 + 1 + 1 + 2 + 2 + 1 + 1;

void SerializeOptionalTime(NeuronCore::SaveArchive& _archive, std::optional<SimTime>& _time)
{
  bool present = _time.has_value();
  _archive.Value(present);
  if (_archive.IsReading())
  {
    _time.reset();
    if (present && _archive.IsGood())
    {
      _time.emplace();
    }
  }
  if (_time.has_value())
  {
    _time->Serialize(_archive);
  }
}

template <typename T> void SerializeItems(NeuronCore::SaveArchive& _archive, std::vector<T>& _items, std::size_t _minimumBytesEach)
{
  std::uint64_t count = _items.size();
  _archive.Count(count, _minimumBytesEach);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    _items.assign(static_cast<std::size_t>(count), T{});
  }
  for (T& item : _items)
  {
    item.Serialize(_archive);
  }
}

// The works beyond the first of their kinds (D392). False when the bytes cannot be one.
bool SerializeExtraWorks(NeuronCore::SaveArchive& _archive, OutpostState& _state)
{
  auto count = static_cast<std::uint8_t>(_state.extraWorksCount);
  _archive.Value(count);
  if (count == 0 || count > _state.extraWorks.size())
  {
    _archive.Fail();
    return false;
  }
  _state.extraWorksCount = count;
  for (std::size_t index = 0; index < count; ++index)
  {
    ExtraWorks& works = _state.extraWorks[index];
    _archive.Value(works.kind);
    _archive.Value(works.level);
    _archive.Value(works.queuedLevel);
    auto site = static_cast<std::int8_t>(works.site);
    _archive.Value(site);
    works.site = std::int32_t{site};
    if (!IsWorks(works.kind) || works.site < 0)
    {
      _archive.Fail();
      return false;
    }
  }
  return true;
}

// The ground as the rules read it: its fields, the foot, and each works' site and field (C-58).
void SerializeGround(NeuronCore::SaveArchive& _archive, GroundState& _ground)
{
  auto fields = static_cast<std::uint8_t>(_ground.fieldCount);
  _archive.Value(fields);
  if (fields == 0 || fields > _ground.fields.size())
  {
    _archive.Fail();
    return;
  }
  _ground.fieldCount = fields;
  for (std::size_t index = 0; index < fields; ++index)
  {
    _archive.Value(_ground.fields[index].x);
    _archive.Value(_ground.fields[index].y);
  }
  auto foot = static_cast<std::int8_t>(_ground.foot);
  _archive.Value(foot);
  _ground.foot = std::int32_t{foot};
  _archive.Value(_ground.footMoving);
  auto works = static_cast<std::uint8_t>(_ground.worksCount);
  _archive.Value(works);
  if (_ground.foot < 0 || _ground.foot >= _ground.fieldCount || works > _ground.works.size())
  {
    _archive.Fail();
    return;
  }
  _ground.worksCount = works;
  for (std::size_t index = 0; index < works; ++index)
  {
    WorksPlace& placed = _ground.works[index];
    auto site = static_cast<std::int8_t>(placed.site);
    auto field = static_cast<std::int8_t>(placed.field);
    _archive.Value(site);
    _archive.Value(field);
    _archive.Value(placed.moving);
    // Its run (C-59, D378): the last one set, and when it ends while it has not.
    auto run = static_cast<std::int8_t>(placed.run);
    _archive.Value(run);
    SerializeOptionalTime(_archive, placed.runUntil);
    placed.site = std::int32_t{site};
    placed.field = std::int32_t{field};
    placed.run = std::int32_t{run};
    if (placed.site < 0 || placed.field < 0 || placed.field >= _ground.fieldCount || placed.run < NO_RUN ||
        placed.run >= static_cast<std::int32_t>(RUN_LENGTHS) || (placed.runUntil.has_value() && placed.run == NO_RUN))
    {
      _archive.Fail();
      return;
    }
  }
  // The Array's looks, and each field's last reading (C-60, D379).
  auto held = static_cast<std::int8_t>(_ground.looks.held);
  _archive.Value(held);
  _ground.looks.held = std::int32_t{held};
  _archive.Value(_ground.looks.progress);
  _ground.looks.since.Serialize(_archive);
  if (_ground.looks.held < 0 || _ground.looks.held > LooksHeldAtMost(static_cast<std::int32_t>(LOOKS_PER_DAY.size())) ||
      _ground.looks.progress < 0 || _ground.looks.progress >= SimDuration::Days(1).InMilliseconds())
  {
    _archive.Fail();
    return;
  }
  for (std::size_t index = 0; index < fields; ++index)
  {
    std::optional<FieldReading>& reading = _ground.readings[index];
    bool has = reading.has_value();
    _archive.Value(has);
    if (has && !reading.has_value())
    {
      reading.emplace();
    }
    else if (!has)
    {
      reading.reset();
      continue;
    }
    reading->taken.Serialize(_archive);
    _archive.Value(reading->figure);
    _archive.Value(reading->oreThousandths);
    _archive.Value(reading->iceThousandths);
    if (reading->oreThousandths < 0 || reading->iceThousandths < 0)
    {
      _archive.Fail();
      return;
    }
  }
}

void SerializeState(NeuronCore::SaveArchive& _archive, OutpostState& _state)
{
  for (std::int32_t& level : _state.levels)
  {
    _archive.Value(level);
  }
  for (std::int32_t& level : _state.queuedLevels)
  {
    _archive.Value(level);
  }
  for (std::int32_t& site : _state.sites)
  {
    _archive.Value(site);
  }
  _archive.Value(_state.queueLength);
  _archive.Value(_state.fewerSites);
  _archive.Value(_state.commandHighestLevel);
  // The gates of research (SA.2, ADR-031): whether at home, and what the empire has researched. A
  // bit of the same byte says the works beyond the first of their kinds follow the state (D392), so
  // that an outpost with one of each is written as it always was.
  std::uint8_t homeByte =
    static_cast<std::uint8_t>((_state.atHome ? std::uint8_t{1} : std::uint8_t{0}) | (_state.extraWorksCount > 0 ? EXTRA_WORKS_FLAG : 0) |
                              (_state.ground.Has() ? GROUND_FLAG : 0) | (_state.parts > 0 ? PARTS_FLAG : 0));
  _archive.Value(homeByte);
  if ((homeByte & ~(std::uint8_t{1} | EXTRA_WORKS_FLAG | GROUND_FLAG | PARTS_FLAG)) != 0)
  {
    _archive.Fail();
  }
  _state.atHome = (homeByte & std::uint8_t{1}) != 0;
  for (bool& researched : _state.researched)
  {
    _archive.Value(researched);
  }
  // What the Shipyard's rules read (SA.3, ADR-034): its queue's length and the berths in use.
  _archive.Value(_state.shipQueueLength);
  _archive.Value(_state.berthsUsed);
  if (_state.shipQueueLength < 0 || _state.berthsUsed < 0)
  {
    _archive.Fail();
  }
  // The works beyond the first of their kinds, when the flag says they follow (D392).
  if (_archive.IsReading())
  {
    _state.extraWorks = {};
    _state.extraWorksCount = 0;
  }
  if ((homeByte & EXTRA_WORKS_FLAG) != 0 && !SerializeExtraWorks(_archive, _state))
  {
    return;
  }
  // The ground below the home station, when the flag says it follows (C-58, ADR-086).
  if (_archive.IsReading())
  {
    _state.ground = {};
  }
  if ((homeByte & GROUND_FLAG) != 0)
  {
    SerializeGround(_archive, _state.ground);
  }
  // The parts the home holds, when the flag says they follow (C-66); none is written as before.
  if (_archive.IsReading())
  {
    _state.parts = 0;
  }
  if ((homeByte & PARTS_FLAG) != 0)
  {
    _archive.Value(_state.parts);
    if (_state.parts < 1)
    {
      _archive.Fail();
    }
  }
}

} // namespace

void QueuedBuildReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  // A build of a works beyond the first of its kind carries its site, behind the kind byte's top bit
  // (D392).
  std::uint8_t kindByte = static_cast<std::uint8_t>(static_cast<std::uint8_t>(kind) | (site != NO_SITE ? BUILD_SITE_FLAG : 0));
  _archive.Value(kindByte);
  kind = static_cast<ModuleKind>(kindByte & static_cast<std::uint8_t>(~BUILD_SITE_FLAG));
  _archive.Value(level);
  SerializeOptionalTime(_archive, done);
  finishes.Serialize(_archive);
  _archive.Value(refund.materialsTenths);
  _archive.Value(refund.propellantTenths);
  if ((kindByte & BUILD_SITE_FLAG) != 0)
  {
    auto onDisk = static_cast<std::int8_t>(site);
    _archive.Value(onDisk);
    site = std::int32_t{onDisk};
  }
  else if (_archive.IsReading())
  {
    site = NO_SITE;
  }
  if (static_cast<std::uint8_t>(kind) >= MODULE_KIND_COUNT || ((kindByte & BUILD_SITE_FLAG) != 0 && (!IsWorks(kind) || site < 0)))
  {
    _archive.Fail();
  }
}

void QueuedShipReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  // A batch of parts rides on the kind byte's top bit, its count after it (C-66); a ship's entry is
  // written byte for byte as before.
  std::uint8_t kindByte = static_cast<std::uint8_t>(static_cast<std::uint8_t>(kind) | (parts > 0 ? PARTS_BATCH_FLAG : 0));
  _archive.Value(kindByte);
  kind = static_cast<ShipKind>(kindByte & static_cast<std::uint8_t>(~PARTS_BATCH_FLAG));
  if ((kindByte & PARTS_BATCH_FLAG) != 0)
  {
    _archive.Value(parts);
  }
  else if (_archive.IsReading())
  {
    parts = 0;
  }
  SerializeOptionalTime(_archive, done);
  finishes.Serialize(_archive);
  _archive.Value(refund.materialsTenths);
  _archive.Value(refund.propellantTenths);
  if (static_cast<std::uint8_t>(kind) >= SHIP_KIND_COUNT || ((kindByte & PARTS_BATCH_FLAG) != 0 && (parts < 1 || kind != ShipKind::Survey)))
  {
    _archive.Fail();
  }
}

void ShipReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(ship);
  _archive.Value(kind);
  // The departure rides on the status byte's top bit: set, its time follows the errand. A report
  // without one is written byte for byte as stage A wrote it (ADR-065).
  std::uint8_t statusByte = static_cast<std::uint8_t>(static_cast<std::uint8_t>(status) | (departs.has_value() ? SHIP_DEPARTS_FLAG : 0));
  _archive.Value(statusByte);
  status = static_cast<ShipStatus>(statusByte & static_cast<std::uint8_t>(~SHIP_DEPARTS_FLAG));
  _archive.Value(body.index);
  _archive.Value(to.index);
  SerializeOptionalTime(_archive, ends);
  _archive.Value(errand);
  if (_archive.IsReading())
  {
    departs.reset();
    if ((statusByte & SHIP_DEPARTS_FLAG) != 0 && _archive.IsGood())
    {
      departs.emplace();
    }
  }
  if (departs.has_value())
  {
    departs->Serialize(_archive);
  }
  if (static_cast<std::uint8_t>(kind) >= SHIP_KIND_COUNT || static_cast<std::uint8_t>(status) >= SHIP_STATUS_COUNT ||
      static_cast<std::uint8_t>(errand) > static_cast<std::uint8_t>(ShipErrand::Inspect))
  {
    _archive.Fail();
  }
}

void StoreReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(resource);
  _archive.Value(amountTenths);
  _archive.Value(limitTenths);
  _archive.Value(reserveTenths);
  _archive.Value(ratePerDayTenths);
  _archive.Value(full);
  if (resource != Resource::Materials && resource != Resource::Propellant)
  {
    _archive.Fail();
  }
}

const StoreReport* OutpostReport::Store(Resource _resource) const noexcept
{
  for (const StoreReport& store : stores)
  {
    if (store.resource == _resource)
    {
      return &store;
    }
  }
  return nullptr;
}

void OutpostReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(outpost);
  _archive.Value(body.index);
  _archive.Value(region.index);
  asOf.Serialize(_archive);
  SerializeState(_archive, state);
  SerializeItems(_archive, queue, QUEUED_BUILD_REPORT_BYTES);
  SerializeItems(_archive, stores, STORE_REPORT_BYTES);
  SerializeItems(_archive, ships, QUEUED_SHIP_REPORT_BYTES);
  SerializeItems(_archive, fleet, SHIP_REPORT_BYTES);
}

} // namespace CommonLogic
