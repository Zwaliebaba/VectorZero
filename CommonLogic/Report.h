#pragma once

#include "Flight.h"
#include "Ids.h"
#include "Module.h"
#include "Orbit.h"
#include "ResearchTree.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Trip.h"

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
  std::optional<Trip> trip; // away shadowing or scouting, on the course planned as it left (D415)

  /// The byte that said whether a flight follows, 0 or 1, has 2 added when a trip follows it too, so
  /// a save from before trips reads unchanged (ADR-006, ADR-088).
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
  bool scuttled = false;               // the garrison left and the stores were destroyed (section 13)

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The answer to an order a governor takes: carried out, or lapsed because its premise had gone
/// (D41).
struct OrderResult
{
  std::uint64_t order = 0;
  bool lapsed = false;
  /// A build order refused when it landed, and why (SA.5, ADR-034): the outpost the seat last heard
  /// of was not the one there when it arrived. Nothing for any other order, or one carried out.
  std::optional<BuildRefusal> refusal;
  /// A ship order refused when it landed, and why (SA.3, ADR-034): a BuildShip's, or a SendShip's.
  std::optional<ShipRefusal> shipRefusal;
  std::optional<SendRefusal> sendRefusal;
  /// A StartResearch refused when it landed, and why (ADR-031, "research orders").
  std::optional<ResearchRefusal> researchRefusal;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A build's refusal and a research order's share one byte on disk, as the two never come together:
/// a presence byte, then the BuildRefusal, or RESEARCH_REFUSAL_BASE plus the ResearchRefusal. Format
/// 12 wrote only the first, so a save from before research orders reads unchanged (ADR-031).
inline constexpr std::uint8_t RESEARCH_REFUSAL_BASE = 128;
void SerializeBuildRefusal(NeuronCore::SaveArchive& _archive, std::optional<BuildRefusal>& _refusal,
                           std::optional<ResearchRefusal>& _researchRefusal);

/// The last time a settlement's own met raiders at it (D427): each side before and after, in points, and
/// who held the field. A side that refused battle left without a fight, or went inside.
struct SettlementFight
{
  SimTime at;
  std::int32_t guardPoints = 0; // the settlement's own forces outside its walls; 0 where its walls stood alone
  std::int32_t guardLeft = 0;
  std::int32_t wallPoints = 0; // what its base's Defences counted; 0 where they took no part
  std::int32_t wallsLeft = 0;
  std::int32_t raiderPoints = 0; // where neither fought, as the settlement counted them
  std::int32_t raidersLeft = 0;
  bool fought = false; // neither side refused battle
  bool held = false;   // the settlement's own held the field

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const SettlementFight&, const SettlementFight&) noexcept = default;
};

/// What a settlement tells its region's governor whenever something happens at it: a fight, the
/// start or end of its siege, or an enemy arriving or leaving. The governor passes it on to the
/// seats at once (D51).
struct SettlementReport
{
  BodyId settlement;
  SimTime at;
  std::optional<SimTime> siegeSince;
  std::vector<ForceId> contacts;   // the forces of other empires there, in the order of their ids
  std::int32_t contactPoints = 0;  // as the settlement counts them
  std::vector<ForceReport> forces; // its own empire's forces there, or that fought there, as they are after it
  bool fought = false;
  // How this fight went; in a view, how the last it told of did. Carried by a flag in the byte of `fought`, so a report
  // without one keeps its bytes.
  std::optional<SettlementFight> fight;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What a shadow saw of a contact as it passed (section 13): whose it is, and how strong.
struct Identification
{
  ForceId contact;
  EmpireId empire;
  std::int32_t strengthPoints = 0;
  SimTime seen;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A situation of a region as its governor last reported it: opened, answered or ended.
struct SituationReport
{
  PlaceId region;
  Situation situation;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What made a survey (D432).
enum class Surveyor : std::uint8_t
{
  Ship,  // a survey ship, which whoever holds the body destroys
  Drone, // it is spent in any case
  Buoy   // it stays, and surveys again as often as the strength there changes
};

/// What a survey ship found at a body (SA.3, ADR-032): the body, when it was surveyed, and whose
/// settlement stands there, if one does. It is sent from the body to every seat of the ship's
/// empire, and reaches each when the light does. What a find is worth is SA.4's.
struct SurveyReport
{
  BodyId body;
  SimTime surveyed;
  std::optional<EmpireId> settledBy;
  /// The strength of the hostile forces that hold a body with no settlement of the ship's empire: they
  /// destroy a survey ship once its report has left (D418). Nothing where none does.
  std::optional<std::int32_t> guardPoints;
  Surveyor by = Surveyor::Ship;

  [[nodiscard]] friend bool operator==(const SurveyReport&, const SurveyReport&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The records of the missing radio, of where the raiders went and of the old war, by their keys; what each
/// says is the client's. The values are saved, so they are never renumbered.
enum class DiscoveryRecord : std::uint8_t
{
  Mount = 1,     // found by a survey ship that inspects the dark wreck at the home body
  Signal = 2,    // heard above the near moon by the first survey of it, or by the first founding there
  Crate = 3,     // found by a survey ship that inspects the service rack the signal comes from
  Pad = 4,       // seen on the far body the crate went to, by the first survey of it or the first founding there
  Hull = 5,      // found by a survey ship that inspects the dark hull beside that pad
  Tally = 6,     // read in the first raiders' base to fall, as it falls
  Door = 7,      // seen at the farthest body, by the first survey of it or the first founding there
  Threshold = 8, // found by a survey ship that inspects that door
  Minute = 9,    // read in the station's archive, with the first research done
  Drill = 10,    // read in the station's drill book, with the first Defenses built at home
  Half = 11,     // told by a trader, with the first trade done at home
  Shelter = 12,  // seen on the moon beside the far body, by the first survey of it or the first founding there
  Notebook = 13  // found by a survey ship that inspects that shelter
};

inline constexpr std::uint8_t DISCOVERY_RECORD_COUNT = 13;

/// Whether _record is one of the records: a value read from a save or a message may be none.
[[nodiscard]] constexpr bool IsDiscoveryRecord(DiscoveryRecord _record) noexcept
{
  return static_cast<std::uint8_t>(_record) >= 1 && static_cast<std::uint8_t>(_record) <= DISCOVERY_RECORD_COUNT;
}

/// A record found: which, at which body, and when. It is sent from the body to every seat of the empire
/// that found it, and reaches each when the light does, as a survey's report.
struct DiscoveryReport
{
  DiscoveryRecord record = DiscoveryRecord::Mount;
  BodyId body;
  SimTime observed;

  [[nodiscard]] friend bool operator==(const DiscoveryReport&, const DiscoveryReport&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// Where raiders fly from, as a region read it from the first light of one of their drives (D418,
/// ADR-090): the body, which is on no map until then, and its orbit round _parent, from the place and
/// the motion the light showed. What it is, only a survey says.
struct RaidSourceReport
{
  BodyId body;
  ForceId contact; // whose drive it was
  SimTime lit;     // when the light that showed it left
  GroupId parent;  // the group it orbits, as Hollin's
  Orbit orbit;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
