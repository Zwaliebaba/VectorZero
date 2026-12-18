#pragma once

#include "Doctrine.h"
#include "Fight.h"
#include "Ids.h"
#include "Pool.h"
#include "ResponseBudget.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace CommonLogic
{

// What a seat knows of its own empire from the start of the run, before any message has reached
// it: the names of its regions and forces, where its governors and settlements are, which stores
// each region keeps, and the doctrine and odds the run began with (ADR-016). The client reads it
// beside the seat's view; nothing in it changes as the run goes on but a colony, added once the seat
// hears of its outpost (C-43), so it is no reading of the truth.

struct BriefSettlement
{
  BodyId body;
  SettlementKind kind = SettlementKind::Outpost;
};

struct BriefPool
{
  std::uint32_t pool = 0;
  Resource resource = Resource::Propellant;
};

/// One of the empire's regions, as the ruler set it up.
struct BriefRegion
{
  PlaceId region;
  std::string name;
  BodyId governor;
  std::vector<BriefSettlement> settlements;
  std::vector<BriefPool> pools;
  Doctrine doctrine; // the standing answers the run began with; changes are orders the seat sent
  AcceptedOdds odds = DEFAULT_ACCEPTED_ODDS;
};

/// One of the empire's forces, and the commander an operation is sent to.
struct BriefForce
{
  ForceId force;
  PlaceId command;
  std::string name;
};

struct SeatBrief
{
  SeatId seat;
  EmpireId empire;
  SystemKind system = SystemKind::Arden; // the star system the run is in, whose map the client draws (ADR-035)
  std::vector<BriefRegion> regions;      // in the order the desk lists them
  std::vector<BriefForce> forces;
  std::optional<ForceId> aboard; // the force the seat rides with, if it rides with one: the court ship
};

} // namespace CommonLogic
