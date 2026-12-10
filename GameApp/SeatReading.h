#pragma once

#include "Briefing.h"
#include "Desk.h"
#include "Doctrine.h"
#include "Fight.h"
#include "Ids.h"
#include "Order.h"
#include "PlaceView.h"
#include "ResponseBudget.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Timeline.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

// What the seat screens work out from the seat's view and its brief, and from nothing else
// (MvpPlan 3.5): the desk, the doctrine as the seat knows it, the response budgets and the list of
// what is expected.

[[nodiscard]] const CommonLogic::BriefRegion* FindRegion(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _region) noexcept;
[[nodiscard]] const CommonLogic::BriefForce* FindForce(const CommonLogic::SeatBrief& _brief, CommonLogic::ForceId _force) noexcept;
[[nodiscard]] const CommonLogic::BriefForce* ForceByCommand(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _command) noexcept;

/// Whom an order went to: a region's name, or a force's.
[[nodiscard]] std::wstring RecipientName(const CommonLogic::SeatBrief& _brief, CommonLogic::PlaceId _recipient);

/// The desk of 3.5 as the seat has it now: its regions from the brief, its operations from the view.
[[nodiscard]] CommonLogic::Desk ReadSeatDesk(const SeatFeed& _feed);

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

/// "In force there 12:05, confirmed here 17:05", with each time as ClockText draws it at _now.
[[nodiscard]] std::wstring ChangeText(const DoctrineChange& _change, CommonLogic::SimTime _now);

/// Where the seat last heard its own forces docked, leaving out _without: who could be sent.
[[nodiscard]] std::vector<CommonLogic::BodyId> DockedHelpers(const CommonLogic::PlaceView& _view,
                                                             std::optional<CommonLogic::ForceId> _without = std::nullopt);

/// _settlement's response budget now, from what the seat knows (S4.3): its cover, where its forces
/// were last heard docked, among _helpers, and where the seat is.
[[nodiscard]] CommonLogic::ResponseBudget BudgetOf(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region,
                                                   const CommonLogic::BriefSettlement& _settlement,
                                                   std::span<const CommonLogic::BodyId> _helpers);

/// One thing the seat expects to hear, and when.
struct ExpectedItem
{
  CommonLogic::SimTime due;
  std::wstring text;
  bool overdue = false;
  CommonLogic::SimTime lastWord; // the last time anything of its order reached the seat, or when it was sent
};

/// Everything the seat expects to hear of its orders and operations and has not yet heard, by when
/// it is due, the earliest first (MvpPlan 3.10).
[[nodiscard]] std::vector<ExpectedItem> ExpectedItems(const SeatFeed& _feed);

/// The Briefing as the seat has it now (Interface.md 5, 13), read as the desk is.
[[nodiscard]] CommonLogic::Briefing ReadSeatBriefing(const SeatFeed& _feed);

/// The timeline as the seat has it now (Interface.md 7), each moment "there" with when it is heard here.
[[nodiscard]] std::vector<CommonLogic::TimelineItem> ReadSeatTimeline(const SeatFeed& _feed);

/// The day a moment falls on, counted from the run's first Monday: 0 for Monday, 1 for Tuesday.
[[nodiscard]] std::int64_t DayOf(CommonLogic::SimTime _time) noexcept;

/// How many of the marks the seat expected were heard after _after and no later than _upTo: the
/// expected reports that landed between two visits (section 15).
[[nodiscard]] std::uint32_t ReportsLanded(const CommonLogic::PlaceView& _view, CommonLogic::SimTime _after, CommonLogic::SimTime _upTo);

/// How many decisions the seat sent from _from to _upTo, both included: every order it sent but a
/// request for detail, which asks and decides nothing. A visit with none is an empty visit, the
/// measure of D141 and D158 (SB.12).
[[nodiscard]] std::uint32_t DecisionsSent(const CommonLogic::PlaceView& _view, CommonLogic::SimTime _from, CommonLogic::SimTime _upTo);

} // namespace GameApp
