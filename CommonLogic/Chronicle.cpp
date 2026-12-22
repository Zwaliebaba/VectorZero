#include "pch.h"

#include "Chronicle.h"

#include "Catalogue.h"
#include "Module.h"
#include "OperationPlan.h"
#include "OutpostReport.h"
#include "Report.h"
#include "ResearchReport.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "ShipKind.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace CommonLogic
{

namespace
{

/// The level of the works of _kind on _site beyond the first of its kind; 0 where none stands.
[[nodiscard]] std::int32_t ExtraLevel(const OutpostState& _state, ModuleKind _kind, std::int32_t _site)
{
  for (const ExtraWorks& works : _state.Extras())
  {
    if (works.kind == _kind && works.site == _site)
    {
      return works.level;
    }
  }
  return 0;
}

[[nodiscard]] std::uint8_t Byte(std::int64_t _value) noexcept
{
  return static_cast<std::uint8_t>(std::clamp<std::int64_t>(_value, 0, UINT8_MAX));
}

[[nodiscard]] bool IsWhat(const ChronicleEntry& _entry) noexcept
{
  switch (_entry.kind)
  {
  case ChronicleKind::Built:
    return _entry.what < MODULE_KIND_COUNT;
  case ChronicleKind::ShipBuilt:
    return _entry.what < SHIP_KIND_COUNT;
  case ChronicleKind::Researched:
    return _entry.what < RESEARCH_ITEM_COUNT;
  case ChronicleKind::Found:
    return _entry.what >= static_cast<std::uint8_t>(DiscoveryRecord::Mount) &&
           _entry.what <= static_cast<std::uint8_t>(DiscoveryRecord::Threshold);
  case ChronicleKind::Fought:
    return _entry.what <= (FOUGHT_BATTLE | FOUGHT_HELD | FOUGHT_LOST);
  case ChronicleKind::Fell:
    return _entry.what <= static_cast<std::uint8_t>(ChronicleFall::Scuttled);
  default:
    return _entry.what == 0;
  }
}

} // namespace

void ChronicleEntry::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(kind);
  _archive.Value(what);
  _archive.Value(amount);
  _archive.Value(body.index);
  at.Serialize(_archive);
  heard.Serialize(_archive);
  if (static_cast<std::uint8_t>(kind) >= CHRONICLE_KIND_COUNT || !IsWhat(*this) || at > heard)
  {
    _archive.Fail();
  }
}

void Chronicle::Add(const ChronicleEntry& _entry)
{
  m_entries.push_back(_entry);
}

void Chronicle::Compare(const OutpostReport& _before, const OutpostReport& _report, SimTime _heard, std::span<const std::uint32_t> _known)
{
  const auto built = [&](ModuleKind _kind, std::int32_t _level)
  { Add({ChronicleKind::Built, static_cast<std::uint8_t>(_kind), Byte(_level), _report.body, _report.asOf, _heard}); };
  for (std::size_t index = 0; index < _report.state.levels.size(); ++index)
  {
    if (_report.state.levels[index] > _before.state.levels[index])
    {
      built(static_cast<ModuleKind>(index), _report.state.levels[index]);
    }
  }
  for (const ExtraWorks& works : _report.state.Extras())
  {
    if (works.level > ExtraLevel(_before.state, works.kind, works.site))
    {
      built(works.kind, works.level);
    }
  }
  for (const ShipReport& ship : _report.fleet)
  {
    if (ship.kind != ShipKind::Trader && std::ranges::find(_known, ship.ship) == _known.end())
    {
      Add({ChronicleKind::ShipBuilt, static_cast<std::uint8_t>(ship.kind), 0, _report.body, _report.asOf, _heard});
    }
  }
}

void Chronicle::Compare(const ResearchReport& _before, const ResearchReport& _report, BodyId _lab, SimTime _heard)
{
  for (std::size_t index = 0; index < _report.researched.size(); ++index)
  {
    if (_report.researched[index] && !_before.researched[index])
    {
      Add({ChronicleKind::Researched, static_cast<std::uint8_t>(index), 0, _lab, _report.asOf, _heard});
    }
  }
}

void Chronicle::Compare(const SituationReport* _before, const SituationReport& _report, SimTime _heard)
{
  const Situation& situation = _report.situation;
  const bool ends = situation.ended.has_value() && (_before == nullptr || !_before->situation.ended.has_value());
  const BodyId body{static_cast<std::uint16_t>(situation.about.subject)};
  if (situation.about.kind == SituationKind::UnknownContactInbound)
  {
    if (ends && situation.endedBecause == SituationEnd::Arrived)
    {
      Add({ChronicleKind::RaidArrived, 0, 0, body, *situation.ended, _heard});
    }
    return;
  }
  if (situation.about.kind != SituationKind::SettlementUnderAssault)
  {
    return;
  }
  if (_before == nullptr)
  {
    Add({ChronicleKind::Besieged, 0, 0, body, situation.opened, _heard});
  }
  // A siege that ended as its settlement fell is that entry's to tell.
  const auto fell = [&](const ChronicleEntry& _entry)
  { return _entry.kind == ChronicleKind::Fell && _entry.body == body && _entry.at >= situation.opened; };
  if (ends && std::ranges::none_of(m_entries, fell))
  {
    Add({ChronicleKind::SiegeEnded, 0, 0, body, *situation.ended, _heard});
  }
}

void Chronicle::Hear(const OperationReport& _report, SimTime _heard)
{
  if (_report.moment != OperationMoment::Acts || (!_report.battle.has_value() && !_report.lost))
  {
    return;
  }
  ChronicleEntry entry{ChronicleKind::Fought, 0, 0, _report.body, _report.at, _heard};
  if (_report.lost)
  {
    entry.what = FOUGHT_LOST;
  }
  else if (_report.battle.has_value())
  {
    const BattleReport& battle = *_report.battle;
    entry.what = static_cast<std::uint8_t>((battle.fought ? FOUGHT_BATTLE : 0) | (battle.held ? FOUGHT_HELD : 0));
    entry.amount = Byte(battle.ownPoints - battle.ownLeft);
  }
  Add(entry);
}

void Chronicle::Hear(BodyId _settlement, const SettlementFight& _fight, SimTime _heard)
{
  Add({ChronicleKind::Fought, static_cast<std::uint8_t>((_fight.fought ? FOUGHT_BATTLE : 0) | (_fight.held ? FOUGHT_HELD : 0)),
       Byte(static_cast<std::int64_t>(_fight.guardPoints) - _fight.guardLeft), _settlement, _fight.at, _heard});
}

void Chronicle::Hear(const LastTransmission& _transmission, SimTime _heard)
{
  std::erase_if(
    m_entries, [&](const ChronicleEntry& _entry)
    { return _entry.kind == ChronicleKind::SiegeEnded && _entry.body == _transmission.settlement && _entry.at == _transmission.fell; });
  const ChronicleFall how = _transmission.plundered  ? ChronicleFall::Sacked
                            : _transmission.scuttled ? ChronicleFall::Scuttled
                                                     : ChronicleFall::Taken;
  Add({ChronicleKind::Fell, static_cast<std::uint8_t>(how), 0, _transmission.settlement, _transmission.fell, _heard});
}

void Chronicle::Order()
{
  std::ranges::stable_sort(m_entries, {}, [](const ChronicleEntry& _entry) { return std::pair{_entry.heard, _entry.at}; });
}

void Chronicle::Serialize(NeuronCore::SaveArchive& _archive)
{
  std::uint64_t count = m_entries.size();
  _archive.Count(count, CHRONICLE_ENTRY_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_entries.assign(static_cast<std::size_t>(count), ChronicleEntry{});
  }
  for (ChronicleEntry& entry : m_entries)
  {
    entry.Serialize(_archive);
  }
  if (_archive.IsReading() && !std::ranges::is_sorted(m_entries, {}, &ChronicleEntry::heard))
  {
    _archive.Fail();
  }
}

} // namespace CommonLogic
