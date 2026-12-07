#pragma once

#include "Ids.h"
#include "Settlement.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>

namespace GameLogic
{

class Universe;

/// What AddStartingOutpost made: the region, its two stores, the home settlement and its outpost.
struct StartingOutpost
{
  CommonLogic::PlaceId region;
  std::uint32_t materials = 0;
  std::uint32_t propellant = 0;
  SettlementId settlement;
  std::uint32_t outpost = 0;
};

/// The outpost a run starts from (D94; SA.1, ADR-029), added to _universe now for _empire on
/// _body: a region with a store of materials and one of propellant, about two-thirds full (D128)
/// (START_MATERIALS, START_PROPELLANT); a home settlement there; and its outpost, on a body the size
/// of Cradle, with Command, Mine and Ice works at their starting levels on three of its six sites.
///
/// This is the outpost's half of the start, for SA.4's scenario to place on Cradle in Valen's layout
/// (D107), with whatever else that scenario adds. Nothing when _body is not one or already holds a
/// settlement.
[[nodiscard]] std::optional<StartingOutpost> AddStartingOutpost(Universe& _universe, CommonLogic::EmpireId _empire,
                                                                CommonLogic::BodyId _body);

} // namespace GameLogic
