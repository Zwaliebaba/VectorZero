#pragma once

#include "FirstWeek.h"
#include "Ids.h"
#include "RaidPlan.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "StartingOutpost.h"
#include "Tuning.h"
#include "Universe.h"

#include <cstdint>
#include <optional>
#include <stdexcept>

namespace GameLogicTests
{

/// The first week as a build from before the raiders' bases were kept made it (D418's last part):
/// MakeFirstWeek's steps, in their order, without the keeping. Its save is one such a build wrote, with no
/// raid after day 24 and none of the bases' bytes. With _keepsBases, as the build after it made it: the bases
/// are kept in their place among those steps, and raid where RAIDS_RECUR says so.
[[nodiscard]] inline GameLogic::FirstWeek MakeWeekBeforeTheBases(std::uint64_t _seed, std::uint64_t _stream, bool _keepsBases = false)
{
  GameLogic::FirstWeek week{GameLogic::Universe(CommonLogic::SystemKind::ValenWithSplint, _seed, _stream)};
  GameLogic::Universe& universe = week.universe;
  const CommonLogic::StarSystem& valen = universe.System();
  const std::optional<CommonLogic::BodyId> cradle = valen.FindBody("Cradle");
  const std::optional<CommonLogic::BodyId> veil = valen.FindBody("Veil");
  const std::optional<CommonLogic::BodyId> marrow = valen.FindBody("Marrow");
  const std::optional<CommonLogic::BodyId> tessalyReach = valen.FindBody("Tessaly Reach");
  if (!cradle.has_value() || !veil.has_value() || !marrow.has_value() || !tessalyReach.has_value())
  {
    throw std::logic_error("Valen has no such body.");
  }
  week.cradle = *cradle;
  week.veil = *veil;
  week.marrow = *marrow;
  week.tessalyReach = *tessalyReach;
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(GameLogic::PLAYER_EMPIRE, week.cradle);
  const std::optional<GameLogic::StartingOutpost> start = GameLogic::AddStartingOutpost(universe, GameLogic::PLAYER_EMPIRE, week.cradle);
  if (!seat.has_value() || !start.has_value())
  {
    throw std::logic_error("Cradle cannot hold the start.");
  }
  week.seat = *seat;
  week.start = *start;
  const std::optional<CommonLogic::SensorId> sensor =
    universe.AddSensor(GameLogic::PLAYER_EMPIRE, week.cradle, week.start.region, GameLogic::PaleHarborReach());
  if (!sensor.has_value())
  {
    throw std::logic_error("Cradle cannot hold its sensor.");
  }
  week.commandSensor = *sensor;
  universe.SetHostile(GameLogic::PLAYER_EMPIRE, GameLogic::RAIDER_EMPIRE);
  universe.SetRaider(GameLogic::RAIDER_EMPIRE);
  week.raiders = GameLogic::ApplyFirstWeekRaids(universe, GameLogic::FirstWeekRaidPlan(valen, _seed));
  if (_keepsBases && !universe.KeepRaiderBases(week.raiders.base, true,
                                               CommonLogic::RAIDS_RECUR ? std::optional{GameLogic::FirstRecurringRaid()} : std::nullopt))
  {
    throw std::logic_error("The bases cannot be kept.");
  }
  const CommonLogic::SimTime firstSessionEnds =
    CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Minutes(CommonLogic::OPPORTUNITY_FIRST_SESSION_MINUTES);
  if (!universe.StartOpportunities(week.seat, week.start.region, week.marrow, firstSessionEnds))
  {
    throw std::logic_error("The opportunity stream cannot start.");
  }
  return week;
}

} // namespace GameLogicTests
