#pragma once

#include "GovernorRequest.h"
#include "Order.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>

namespace CommonLogic
{

/// The order a request drafts (D51, D114, SB.6), for the seat to send or open in its editor (D243),
/// worked out from what the seat holds and nothing else (ADR-061): the request's report, its view's
/// outpost reports, which at home are live, and the system.
///
/// - Reinforcements: the first guard docked at a base of the empire outside the colony, sent to the
///   colony.
/// - Project: the colony's plan as the seat last sent it, or else as it last heard it taken, or else
///   as the governor sent it, with the project asked for (ADR-071).
/// - Goods: the first freighter docked at its own base outside the colony, with up to half a hold of
///   each good from above that base's reserves, the flight's charge kept back from its propellant.
/// - Found: nothing; permission is granted or refused, not drafted (D243).
///
/// Nothing when no ship or goods are there to draft from, or the plan it would send is not one a
/// governor takes.
[[nodiscard]] std::optional<OrderRequest> DraftedOrderFor(const RequestReport& _report, const PlaceView& _view, const StarSystem& _system,
                                                          SimTime _now);

/// The most of each good a cargo may carry, in tenths: what its base spares above its reserves, the
/// flight's charge kept back from the propellant, each no more than a hold (SB.6, ADR-062).
struct CargoLimits
{
  std::int64_t materialsTenths = 0;
  std::int64_t propellantTenths = 0;
};

/// The limits of a cargo from _ship, docked at a base of _base, to _to, by the seat's view: nothing
/// when no flight is planned or its base's stores are not reported.
[[nodiscard]] std::optional<CargoLimits> CargoLimitsFor(const OutpostReport& _base, const ShipReport& _ship, BodyId _to,
                                                        const StarSystem& _system, SimTime _now);

/// The limits of the cargo _order sends, its ship and base as _view reports them.
[[nodiscard]] std::optional<CargoLimits> CargoLimitsFor(const OrderRequest& _order, const PlaceView& _view, const StarSystem& _system,
                                                        SimTime _now);

/// The order that answers _report's request with _answer, to the governor that drafted it (SB.6).
/// Nothing for an answer the request does not take (AnswerFits).
[[nodiscard]] std::optional<OrderRequest> AnswerOrderFor(const RequestReport& _report, RequestAnswer _answer);

/// Where a request stands for the seat, by what it has heard and sent.
enum class RequestStanding : std::uint8_t
{
  Asks,         // it is the seat's to answer
  Answered,     // the seat has answered it, or changed the project it asks about (D431)
  WithGovernor, // the time to answer is over: its governor takes it, and the word of it is on its way
  Taken,        // the governor took it, and the seat has heard so
  Relieved      // home's relief order sent the guards it asked for, and the seat has heard so (D433)
};
[[nodiscard]] RequestStanding StandingOf(const PlaceView& _view, const RequestReport& _report, SimTime _now);

} // namespace CommonLogic
