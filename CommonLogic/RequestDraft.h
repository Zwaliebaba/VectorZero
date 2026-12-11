#pragma once

#include "GovernorRequest.h"
#include "Order.h"
#include "PlaceView.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <optional>

namespace CommonLogic
{

/// The order a request drafts (D51, D114, SB.6), for the seat to send or open in its editor (D243),
/// worked out from what the seat holds and nothing else (ADR-061): the request's report, its view's
/// outpost reports, which at home are live, and the system.
///
/// - Reinforcements: the first guard docked at a base of the empire outside the colony, sent to the
///   colony.
/// - Project: the colony's plan as the governor sent it, with the project asked for.
/// - Goods: the first freighter docked at its own base outside the colony, with up to half a hold of
///   each good from above that base's reserves, the flight's charge kept back from its propellant.
/// - Found: nothing; permission is granted or refused, not drafted (D243).
///
/// Nothing when no ship or goods are there to draft from, or the plan it would send is not one a
/// governor takes.
[[nodiscard]] std::optional<OrderRequest> DraftedOrderFor(const RequestReport& _report, const PlaceView& _view, const StarSystem& _system,
                                                          SimTime _now);

/// The order that answers _report's request with _answer, to the governor that drafted it (SB.6).
/// Nothing for an answer the request does not take (AnswerFits).
[[nodiscard]] std::optional<OrderRequest> AnswerOrderFor(const RequestReport& _report, RequestAnswer _answer);

} // namespace CommonLogic
