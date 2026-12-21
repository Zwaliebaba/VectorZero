#pragma once

#include "Ground.h"
#include "HostedRun.h"
#include "Order.h"
#include "OutpostReport.h"
#include "OutpostState.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Universe.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace GameLogicTests
{

/// The shortest run that lasts _gap, or the longest when none does (D378).
[[nodiscard]] inline std::int32_t RunLasting(CommonLogic::SimDuration _gap)
{
  const std::int64_t minutes = _gap.InMilliseconds() / 60'000;
  std::size_t run = 0;
  while (run + 1 < CommonLogic::RUN_LENGTHS && CommonLogic::RUN_MINUTES[run] < minutes)
  {
    ++run;
  }
  return static_cast<std::int32_t>(run);
}

/// The runs a player sets at a visit (C-59, D378): every works of _outpost's ground that stands, and
/// whose run ends by _nextVisit, is set on the shortest run that lasts until then, or on the longest. It
/// is what the pacing model's player does (Tools/OverhaulTuning/StationWork.py, SetRuns). How many were
/// set.
inline std::size_t SetRunsUntil(GameLogic::Universe& _universe, std::uint32_t _outpost, CommonLogic::SimTime _nextVisit)
{
  const GameLogic::Ground* const ground = _universe.Outposts()[_outpost].GroundOf();
  if (ground == nullptr)
  {
    return 0;
  }
  const std::vector<GameLogic::WorksPlacement> placements(ground->Placements().begin(), ground->Placements().end());
  const std::int32_t run = RunLasting(_nextVisit - _universe.Now());
  std::size_t set = 0;
  for (const GameLogic::WorksPlacement& placed : placements)
  {
    if (placed.run != CommonLogic::NO_RUN && (!placed.runUntil.has_value() || *placed.runUntil <= _nextVisit) &&
        _universe.SetRun(_outpost, placed.site, run).has_value())
    {
      ++set;
    }
  }
  return set;
}

/// Advances _universe to _until as a player who comes every twelve hours does, and sets the runs of
/// _outpost's works at each visit to last until the next (SetRunsUntil).
inline void TendTo(GameLogic::Universe& _universe, std::uint32_t _outpost, CommonLogic::SimTime _until)
{
  constexpr CommonLogic::SimDuration BETWEEN_VISITS = CommonLogic::SimDuration::Hours(12);
  while (_universe.Now() < _until)
  {
    SetRunsUntil(_universe, _outpost, _universe.Now() + BETWEEN_VISITS);
    static_cast<void>(_universe.AdvanceTo(std::min(_until, _universe.Now() + BETWEEN_VISITS)));
  }
}

/// Whether the seat has sent an order of _kind: what a ground's first hint taught the newcomer, who does it
/// unprompted from then on (C-63).
[[nodiscard]] inline bool Taught(const CommonLogic::PlaceView& _view, CommonLogic::OrderKind _kind)
{
  return std::ranges::any_of(_view.Orders(), [_kind](const CommonLogic::OrderRecord& _record) { return _record.order.kind == _kind; });
}

/// Sets the runs of the works, as the seat's reports have them, as a player does at a visit (C-59,
/// D378): each works whose run ends by _nextVisit goes on the shortest run that lasts until then. Not
/// until the first run's hint has taught it, by a run set (C-63).
inline void SetRunsOfSeat(GameLogic::HostedRun& _run, CommonLogic::SimTime _nextVisit)
{
  if (!Taught(_run.View(), CommonLogic::OrderKind::SetRun))
  {
    return;
  }
  const std::vector<CommonLogic::OutpostReading> bases(_run.View().Outposts().begin(), _run.View().Outposts().end());
  for (const CommonLogic::OutpostReading& base : bases)
  {
    for (const CommonLogic::WorksPlace& works : base.report.state.ground.Works())
    {
      if (works.run == CommonLogic::NO_RUN || (works.runUntil.has_value() && *works.runUntil > _nextVisit))
      {
        continue;
      }
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::SetRun;
      request.recipient = base.report.region;
      request.outpost = base.report.outpost;
      request.outpostSite = works.site;
      request.pool = static_cast<std::uint32_t>(RunLasting(_nextVisit - _run.Now()));
      static_cast<void>(_run.Submit(request));
    }
  }
}

/// The newcomer's looks and moves (ProspectOfSeat): it reads a field again once its reading is this
/// old, and moves a works whose field was read below this share of its plain rate, in thousandths, to
/// one read this much richer, in hundredths.
constexpr std::int64_t READ_AGAIN_DAYS = 2;
constexpr std::int32_t MOVE_BELOW_THOUSANDTHS = 850;
constexpr std::int32_t MOVE_FOR_HUNDREDTHS = 115;

/// What _reading says _kind's good is: ore for a Mine, ice for an Ice works.
[[nodiscard]] inline std::int32_t ReadingOfGood(const CommonLogic::FieldReading& _reading, CommonLogic::ModuleKind _kind)
{
  return _kind == CommonLogic::ModuleKind::IceWorks ? _reading.iceThousandths : _reading.oreThousandths;
}

/// The newcomer's looks and moves at a visit, from nothing but the seat's view, as the first look's and
/// first move's hints taught them (C-63), and as the pacing model's player does (Game/Station-Work.md,
/// section 4): without it no colony is founded by day 28 (ADR-086). It spends the looks its Array holds
/// on the fields of its works first, then on the others, the unread nearest the foot first and then the
/// longest read, each once its reading is READ_AGAIN_DAYS old; and it moves a works read below
/// MOVE_BELOW_THOUSANDTHS to the free field read richest in its good, if that is MOVE_FOR_HUNDREDTHS of
/// its own and the power allows. Looks and moves sent since the home's report are counted as spent. Each
/// not until its first hint has taught it, by a look spent or a works moved.
inline void ProspectOfSeat(GameLogic::HostedRun& _run)
{
  if (_run.View().Outposts().empty())
  {
    return;
  }
  const CommonLogic::OutpostReport home = _run.View().Outposts()[0].report;
  const CommonLogic::GroundState& ground = home.state.ground;
  if (!ground.Has())
  {
    return;
  }
  const CommonLogic::SimTime now = _run.Now();
  std::int32_t looks = 0;
  std::vector<std::int32_t> movedSites;
  std::vector<std::int32_t> takenFields;
  if (const std::int32_t array = home.state.Level(CommonLogic::ModuleKind::Array);
      array >= 1 && Taught(_run.View(), CommonLogic::OrderKind::Prospect))
  {
    looks = CommonLogic::LooksAt(ground.looks, array, std::max(now, ground.looks.since)).held;
  }
  for (const CommonLogic::OrderRecord& record : _run.View().Orders())
  {
    if (record.order.sent < home.asOf)
    {
      continue;
    }
    if (record.order.kind == CommonLogic::OrderKind::Prospect)
    {
      --looks;
    }
    else if (record.order.kind == CommonLogic::OrderKind::MoveWorks)
    {
      movedSites.push_back(record.order.outpostSite);
      takenFields.push_back(static_cast<std::int32_t>(record.order.pool) - 1);
    }
  }

  // The looks: the works' fields first, then the rest, unread nearest the foot, then the longest read.
  const auto stale = [&](std::int32_t _field)
  {
    const std::optional<CommonLogic::FieldReading>& reading = ground.readings[static_cast<std::size_t>(_field)];
    return !reading.has_value() || now - reading->taken >= CommonLogic::SimDuration::Days(READ_AGAIN_DAYS);
  };
  std::vector<std::int32_t> toRead;
  toRead.reserve(static_cast<std::size_t>(ground.fieldCount));
  for (const CommonLogic::WorksPlace& works : ground.Works())
  {
    if (works.field >= 0 && works.field < ground.fieldCount && stale(works.field) && std::ranges::find(toRead, works.field) == toRead.end())
    {
      toRead.push_back(works.field);
    }
  }
  const std::size_t worksFields = toRead.size();
  for (std::int32_t field = 0; field < ground.fieldCount; ++field)
  {
    if (stale(field) && std::ranges::find(toRead, field) == toRead.end())
    {
      toRead.push_back(field);
    }
  }
  const CommonLogic::FieldPlace foot = ground.fields[static_cast<std::size_t>(std::max(0, ground.foot))];
  std::ranges::stable_sort(toRead.begin() + static_cast<std::ptrdiff_t>(worksFields), toRead.end(), {},
                           [&](std::int32_t _field)
                           {
                             const std::optional<CommonLogic::FieldReading>& reading = ground.readings[static_cast<std::size_t>(_field)];
                             const std::int64_t taken = reading.has_value() ? reading->taken.InMilliseconds() + 1 : 0;
                             return std::pair{taken, CommonLogic::FieldDistance(ground.fields[static_cast<std::size_t>(_field)], foot)};
                           });
  for (const std::int32_t field : toRead)
  {
    if (looks < 1)
    {
      break;
    }
    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::Prospect;
    request.recipient = home.region;
    request.outpost = home.outpost;
    request.pool = static_cast<std::uint32_t>(field + 1);
    static_cast<void>(_run.Submit(request));
    --looks;
  }

  // The moves, by the readings the report holds.
  if (!Taught(_run.View(), CommonLogic::OrderKind::MoveWorks))
  {
    return;
  }
  for (const CommonLogic::WorksPlace& works : ground.Works())
  {
    const std::optional<CommonLogic::ModuleKind> kind = home.state.ModuleAt(works.site);
    if (works.moving || !kind.has_value() || home.state.LevelAt(works.site) < 1 || works.field < 0 || works.field >= ground.fieldCount ||
        std::ranges::find(movedSites, works.site) != movedSites.end())
    {
      continue;
    }
    const std::optional<CommonLogic::FieldReading>& own = ground.readings[static_cast<std::size_t>(works.field)];
    if (!own.has_value() || ReadingOfGood(*own, *kind) >= MOVE_BELOW_THOUSANDTHS)
    {
      continue;
    }
    std::int32_t best = CommonLogic::NO_FIELD;
    std::int32_t bestReading = ReadingOfGood(*own, *kind) * MOVE_FOR_HUNDREDTHS / 100;
    for (std::int32_t field = 0; field < ground.fieldCount; ++field)
    {
      const std::optional<CommonLogic::FieldReading>& reading = ground.readings[static_cast<std::size_t>(field)];
      if (reading.has_value() && ReadingOfGood(*reading, *kind) > bestReading &&
          std::ranges::find(takenFields, field) == takenFields.end() &&
          !CommonLogic::MoveRefusalFor(home.state, works.site, field).has_value())
      {
        best = field;
        bestReading = ReadingOfGood(*reading, *kind);
      }
    }
    if (best != CommonLogic::NO_FIELD)
    {
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::MoveWorks;
      request.recipient = home.region;
      request.outpost = home.outpost;
      request.outpostSite = works.site;
      request.pool = static_cast<std::uint32_t>(best + 1);
      static_cast<void>(_run.Submit(request));
      takenFields.push_back(best);
    }
  }
}

} // namespace GameLogicTests
