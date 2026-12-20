#pragma once

#include "Ground.h"
#include "HostedRun.h"
#include "Order.h"
#include "OutpostReport.h"
#include "OutpostState.h"
#include "PlaceView.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Universe.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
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

/// The newcomer's prospecting (Prospect): it moves a works whose field makes less than this share of
/// its plain rate, in thousandths, to one that makes this much more, in hundredths.
constexpr std::int32_t MOVE_BELOW_THOUSANDTHS = 850;
constexpr std::int32_t MOVE_FOR_HUNDREDTHS = 115;

/// Sets the runs of the works, as the seat's reports have them, as a player does at a visit (C-59,
/// D378): each works whose run ends by _nextVisit goes on the shortest run that lasts until then. No
/// hint points at it yet (C-63).
inline void SetRunsOfSeat(GameLogic::HostedRun& _run, CommonLogic::SimTime _nextVisit)
{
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

/// Moves a works off a field that has thinned, or drifted down, below 85% of its plain rate, to the
/// free field the power allows that holds the most of its good, if that is 15% better (C-59). It is
/// what the pacing model's player does with its looks (Game/Station-Work.md, section 4): without it no
/// colony is founded by day 28 (ADR-086). The seat has no reading of the ground until the looks
/// (C-60), so it is read from the run's own save, until a hint points at the move (C-63).
inline void Prospect(GameLogic::HostedRun& _run)
{
  auto reader = NeuronCore::SaveArchive::ForReading(_run.SaveBytes());
  const std::optional<GameLogic::Universe> truth = GameLogic::Universe::Load(reader);
  const GameLogic::Ground* const ground = truth.has_value() ? truth->Outposts()[0].GroundOf() : nullptr;
  if (ground == nullptr || _run.View().Outposts().empty())
  {
    return;
  }
  const CommonLogic::OutpostReport& home = _run.View().Outposts()[0].report;
  for (const GameLogic::WorksPlacement& placed : ground->Placements())
  {
    const std::size_t good = GameLogic::GoodOf(placed.kind);
    const std::int32_t now = ground->SteppedRichnessThousandths(placed.field, good);
    if (placed.run == CommonLogic::NO_RUN || placed.movingUntil.has_value() || now >= MOVE_BELOW_THOUSANDTHS)
    {
      continue;
    }
    std::int32_t best = CommonLogic::NO_FIELD;
    std::int32_t bestRichness = now * MOVE_FOR_HUNDREDTHS / 100;
    for (std::int32_t field = 0; field < static_cast<std::int32_t>(ground->Fields().size()); ++field)
    {
      const std::int32_t richness = ground->SteppedRichnessThousandths(field, good);
      if (richness > bestRichness && !CommonLogic::MoveRefusalFor(home.state, placed.site, field).has_value())
      {
        best = field;
        bestRichness = richness;
      }
    }
    if (best != CommonLogic::NO_FIELD)
    {
      CommonLogic::OrderRequest request;
      request.kind = CommonLogic::OrderKind::MoveWorks;
      request.recipient = home.region;
      request.outpost = home.outpost;
      request.outpostSite = placed.site;
      request.pool = static_cast<std::uint32_t>(best + 1);
      static_cast<void>(_run.Submit(request));
    }
  }
}

} // namespace GameLogicTests
