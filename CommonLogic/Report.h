#pragma once

#include "Flight.h"
#include "Ids.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What a force's plan is, as its own side knows it: enough to plan the same flight again and
/// follow it (MvpPlan 3.5: "extrapolated along the plan the seat last heard of").
struct FlightPlan
{
  BodyId to;
  SimTime departure;
  FlightProfile profile;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// One of the player's own forces, as a report gives it.
struct ForceReport
{
  ForceId force;
  std::int32_t strengthPoints = 0;
  BodyId body; // where it is docked; with a flight, where the flight left from
  std::optional<FlightPlan> flight;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// One of the player's pools, as a report gives it.
struct PoolReport
{
  std::uint32_t pool = 0;
  std::int64_t amountTenths = 0;
  std::int64_t ratePerDayTenths = 0;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The answer to an order that has landed: "received".
struct Acknowledgement
{
  std::uint64_t order = 0;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The answer to a request for detail: the recipient's forces and stores as they were when it was
/// done.
struct DetailReport
{
  std::uint64_t order = 0;
  SimTime asOf;
  std::vector<ForceReport> forces;
  std::vector<PoolReport> pools;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What a settlement sends as it falls (section 13): what it saw, and what was lost. Sent from
/// the settlement to its region's governor, who passes it on to every seat of the empire.
struct LastTransmission
{
  BodyId settlement;
  SimTime fell;
  std::int32_t attackerPoints = 0; // as the settlement counted them
  std::int64_t materialsTakenTenths = 0;
  std::int64_t propellantTakenTenths = 0;
  std::int32_t garrisonLostPoints = 0; // a guard taken inside the walls, lost with them
  bool plundered = false;              // a home: it did not fall, and its clock restarts

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
