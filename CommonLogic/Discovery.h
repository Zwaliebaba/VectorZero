#pragma once

#include "Ids.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Report.h"

#include <optional>

namespace CommonLogic
{

// The rules of the missing radio's sites, as a seat reads them from what it has heard: where a survey
// ship may be sent to inspect, and which ship may go. The server decides by what is true (ShipErrand::
// Inspect), and refuses what the seat could not know.

/// The record an inspection at _body would find, as _view knows it: the mount at _home, the body the seat
/// is told its run starts on, until it is heard; the crate at the body the signal was heard at, once the
/// signal is heard and until the crate is; and the hull at the body the pad was seen on, what the door
/// opens on at the body the door was seen at, and the notebook at the body the shelter was seen on, in the
/// same way.
/// Nothing anywhere else, and nothing for a record already heard.
[[nodiscard]] std::optional<DiscoveryRecord> SiteToInspect(const PlaceView& _view, BodyId _body, BodyId _home) noexcept;

/// Whether _ship, as its base's report has it, can be sent to inspect the site at _body now: a survey
/// ship docked there. One that is flying, founding or inspecting cannot.
[[nodiscard]] bool CanInspectFrom(const ShipReport& _ship, BodyId _body) noexcept;

} // namespace CommonLogic
