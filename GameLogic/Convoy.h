#pragma once

#include "Ids.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

/// Where a convoy is in its life. The values are saved.
enum class ConvoyState : std::uint8_t
{
  Waiting = 0,   // in port: not yet due, or held there by a settlement standing to or by an order
  InFlight = 1,  // loaded and on its way
  Delivered = 2, // its cargo is in the store it was bound for, or back in its own
  Raided = 3     // a hostile force at one end of its flight took its cargo
};

/// Freighters carrying one cargo between two settlements (section 12, S4.5). A convoy is met only
/// at the ends of its flight: a hostile force docked where it leaves or where it arrives takes its
/// cargo (the owner's answer of 5 December 2026). It is not a contact: no sensor sees it.
struct Convoy
{
  CommonLogic::EmpireId empire;
  CommonLogic::BodyId from;
  CommonLogic::BodyId to;
  std::uint32_t fromPool = 0;    // where its cargo is loaded from, and goes back to if it turns back
  std::uint32_t toPool = 0;      // where its cargo is delivered
  std::int64_t loadedTenths = 0; // taken from fromPool as it leaves
  std::int64_t cargoTenths = 0;  // what it delivers: less than it loaded, for an emergency run
  std::int32_t thrustMilliG = CommonLogic::FREIGHTER_THRUST_MILLI_G;

  CommonLogic::SimTime departure;     // when it is due to leave, or when it left
  CommonLogic::SimTime flightArrival; // when its flight arrives, before any standing off
  CommonLogic::SimTime arrival;       // when it arrives: later for standing off, home for turning back

  ConvoyState state = ConvoyState::Waiting;
  bool stoodOff = false;
  bool turnedBack = false;
  bool consignment = false;                    // P-2 carries the Farpoint consignment
  std::optional<CommonLogic::PlaceId> spareOf; // the region whose spare freighter flies it: an emergency run, or an order
  bool held = false;                           // held in port by an order until an order lets it go (section 12)

  /// Where it arrives: home, once it has turned back.
  [[nodiscard]] CommonLogic::BodyId Destination() const noexcept
  {
    return turnedBack ? from : to;
  }

  /// The middle of its flight: it can turn back only before this (section 13).
  [[nodiscard]] CommonLogic::SimTime Midpoint() const noexcept
  {
    return departure + CommonLogic::SimDuration::Milliseconds((flightArrival - departure).InMilliseconds() / 2);
  }

  /// When it enters the approach of its destination: APPROACH_DURATION_HOURS before it arrives.
  [[nodiscard]] CommonLogic::SimTime EntersApproach() const noexcept
  {
    return arrival - CommonLogic::SimDuration::Hours(CommonLogic::APPROACH_DURATION_HOURS);
  }

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A convoy that sails on a schedule: Vesper's to Halla, every Tuesday (section 12).
struct ConvoyRoute
{
  Convoy pattern; // everything but its times
  CommonLogic::SimTime next;
  std::int64_t intervalDays = 7;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace GameLogic
