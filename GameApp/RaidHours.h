#pragma once

#include "BaseModel.h"
#include "Ids.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <optional>
#include <vector>

namespace GameApp
{

// The hours a raid's siege and its aftermath turn on, worked out from what the seat was told and the
// rules the client shares, never from the world (D49, D163, D167; Plan C-06). Neither needs a report
// of its own: the sack follows from when the siege began and the settlement's clock, and output's
// return from the hour the settlement fell.

/// A siege the seat last heard standing at one of its settlements: when it began, and when the
/// raiders take the stores if nothing breaks it first, the siege's start and the settlement's clock
/// (section 13; a home's 7 days).
struct StandingSiege
{
  CommonLogic::BodyId settlement;
  CommonLogic::SimTime since;
  CommonLogic::SimTime sack;
};

/// The siege at _settlement, as last heard, if one stands.
[[nodiscard]] std::optional<StandingSiege> StandingSiegeAt(const SeatFeed& _feed, CommonLogic::BodyId _settlement);

/// Every siege the seat last heard standing, in the order of the settlements' bodies.
[[nodiscard]] std::vector<StandingSiege> StandingSieges(const SeatFeed& _feed);

/// A settlement that was sacked, plundered or scuttled and makes nothing until output returns,
/// SACK_OUTPUT_STOP_DAYS after it fell (D43).
struct Recovery
{
  CommonLogic::BodyId settlement;
  CommonLogic::SimTime fell;
  CommonLogic::SimTime returns;
  bool scuttled = false; // its own garrison burned the stores, rather than raiders taking them
};

/// The recovery at _settlement, if the seat has heard it fall and the seat's clock is before output
/// returns: its last transmission's hour.
[[nodiscard]] std::optional<Recovery> RecoveryAt(const SeatFeed& _feed, CommonLogic::BodyId _settlement);

/// Every recovery under way at the seat's clock, in the order the seat heard the falls.
[[nodiscard]] std::vector<Recovery> Recoveries(const SeatFeed& _feed);

/// Tells _base of the siege standing at _settlement and the recovery under way there, as the seat last heard them, so
/// that its station shows them (C-17).
void ReadRaid(const SeatFeed& _feed, CommonLogic::BodyId _settlement, BaseSnapshot& _base);

} // namespace GameApp
