#pragma once

#include "EventQueue.h"
#include "Flight.h"
#include "Ids.h"
#include "Module.h"
#include "Report.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

/// What a ship is doing. The values are saved, so they are never renumbered.
enum class ShipState : std::uint8_t
{
  Docked = 0,     // at its body
  Flying = 1,     // on its flight, from its body
  Founding = 2,   // a settler at its body, founding a settlement until its founding is done
  Gone = 3,       // a settler that became a settlement, or a trader's ship that has left: it holds no berth
  Hauling = 4,    // a freighter whose cargo is on its way in its haul's convoys: where it is, is theirs (SB.4)
  Inspecting = 5, // a survey ship at its body, inspecting the site there until its inspection ends (DiscoverySites)
  Watching = 6    // a buoy at its body, watching it until its watch ends: it holds no berth (D432)
};

/// A trader's goods (D125), in tenths: what its ship brings to the outpost, and what it takes away
/// in payment. They change hands when it docks.
struct TraderGoods
{
  CommonLogic::ModuleCost brings;
  CommonLogic::ModuleCost takes;

  [[nodiscard]] friend bool operator==(const TraderGoods&, const TraderGoods&) noexcept = default;
};

/// A ship (SA.3, ADR-032): built at an outpost's Shipyard, whose berth it holds while it lasts, or a
/// trader's ship that calls at an outpost from outside (D125). Its index in the universe's list is
/// its events' subject, given out in order and never reused.
///
/// A guard ship is a force of the world, of one point (D123), which flies and fights by the rules
/// of the world's forces (S1.3, S4.2): where it is and what is left of it are the force's, and the
/// ship records only which force it is. Every other ship has strength 0 and cannot fight, so it is
/// not a force: it flies by the same flight rules, and its flight is held here.
struct Ship
{
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey;
  CommonLogic::EmpireId empire;
  std::uint32_t outpost = 0; // its base, whose berth it holds; for a trader's ship, the outpost it calls at
  CommonLogic::BodyId body;  // where it is docked; while it flies, where its flight left from
  std::optional<CommonLogic::Flight> flight;
  ShipState state = ShipState::Docked;
  CommonLogic::ShipErrand errand = CommonLogic::ShipErrand::Move; // what it does where its flight lands

  /// A settler's founding is done then, or a buoy's watch ends.
  std::optional<CommonLogic::SimTime> foundingDone;

  /// The force a guard ship is. A trader's ship flies with a force of the trader empire beside it,
  /// which the sensors see (D140, ADR-037); its flight is the ship's own, and the force's the same.
  std::optional<CommonLogic::ForceId> force;

  /// A trader's ship: where it came from and goes back to, its goods, and whether they changed hands.
  CommonLogic::BodyId origin;
  TraderGoods goods;
  bool traded = false;

  /// A ship's flight is saved as what planned it, and planned again from _system when it is read
  /// (ADR-005), as a force's is.
  void Serialize(NeuronCore::SaveArchive& _archive, const CommonLogic::StarSystem& _system);
};

/// A ship in a Shipyard's queue (SA.3): the one being built carries its completion, the others wait.
struct ShipOrder
{
  CommonLogic::ShipKind kind = CommonLogic::ShipKind::Survey; // a ship's; Survey for a batch
  std::optional<EventHandle> completion;
  std::int32_t parts = 0; // a batch of parts, when more than none, which takes no berth (D389; C-66)

  [[nodiscard]] bool IsBatch() const noexcept
  {
    return parts > 0;
  }

  [[nodiscard]] friend bool operator==(const ShipOrder&, const ShipOrder&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// The ship queue of one outpost's Shipyard (SA.3): it builds one ship at a time, the first, and
/// holds up to SHIPYARD_QUEUE_SLOTS. Every outpost has one, built or not, in the order of the
/// outposts.
struct Shipyard
{
  std::vector<ShipOrder> queue;

  [[nodiscard]] friend bool operator==(const Shipyard&, const Shipyard&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A survey made (SA.3): what was found, by which ship, and when the first seat heard of it. A
/// survey is heard when its report reaches a seat by light, and not before.
struct SurveyRecord
{
  CommonLogic::SurveyReport report;
  std::uint32_t ship = 0;
  std::optional<CommonLogic::SimTime> heard;

  [[nodiscard]] friend bool operator==(const SurveyRecord&, const SurveyRecord&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace GameLogic
