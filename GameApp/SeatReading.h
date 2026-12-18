#pragma once

#include "Briefing.h"
#include "Desk.h"
#include "Doctrine.h"
#include "Fight.h"
#include "Ids.h"
#include "Order.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

// What the rail and the logs work out from the seat's view and its brief, and from nothing else
// (MvpPlan 3.5): the Briefing, and the doctrine as the seat knows it.

[[nodiscard]] const CommonLogic::BriefRegion* FindRegion(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _region) noexcept;
[[nodiscard]] const CommonLogic::BriefForce* ForceByCommand(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _command) noexcept;

/// Whom an order went to: a region's name, or a force's.
[[nodiscard]] std::wstring RecipientName(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _recipient);

/// A change of a region's doctrine or odds that the seat has sent and not yet heard confirmed: "in
/// force there 12:05, confirmed here 17:05".
struct DoctrineChange
{
  std::uint64_t order = 0;
  CommonLogic::OrderKind kind = CommonLogic::OrderKind::SetStandingAnswer;
  CommonLogic::Response response = CommonLogic::Response::StandTo;     // SetStandingAnswer
  CommonLogic::AcceptedOdds odds = CommonLogic::DEFAULT_ACCEPTED_ODDS; // SetAcceptedOdds
  CommonLogic::SimTime inForceThere;
  CommonLogic::SimTime confirmedHere;
};

/// A region's doctrine and odds as the seat knows them: the run's start, with every change the
/// region has confirmed, in the order they were sent; and the changes still in flight.
struct KnownDoctrine
{
  CommonLogic::Doctrine doctrine;
  CommonLogic::AcceptedOdds odds = CommonLogic::DEFAULT_ACCEPTED_ODDS;
  std::vector<DoctrineChange> inFlight;
};

[[nodiscard]] KnownDoctrine KnownDoctrineOf(const CommonLogic::BriefRegion& _region, const CommonLogic::PlaceView& _view);

/// The Briefing as the seat has it now (UIDesignSystem.md 6.2), read as the desk is.
[[nodiscard]] CommonLogic::Briefing ReadSeatBriefing(const SeatFeed& _feed);

/// How many decisions the seat sent from _from to _upTo, both included: every order it sent but a
/// request for detail, which asks and decides nothing. A visit with none is an empty visit, the
/// measure of D141 and D158 (SB.12).
[[nodiscard]] std::uint32_t DecisionsSent(const CommonLogic::PlaceView& _view, CommonLogic::SimTime _from, CommonLogic::SimTime _upTo);

} // namespace GameApp
