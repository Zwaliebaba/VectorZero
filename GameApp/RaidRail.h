#pragma once

#include "BaseModel.h"
#include "SeatFeed.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

// The rail's threats and answers, read from the seat's Briefing (ADR-036): the model the old
// Briefing reads (ADR-013), worked out from the seat's view and nothing else, so that the rail shows
// no number the rules do not compute and says only what the seat knows (D49). Its clocks read from
// the run's own start, which the base view passes in.

/// The rail's items from the Briefing of _feed:
/// - "Needs you" and "Yours to change": decisions, each jumping to its answer sheet;
/// - "In motion": orders in flight, due when their word is heard;
/// - "Handled for you", a raid that is over and a last transmission: news.
/// "Worth a look" is not on the rail yet (ADR-036).
[[nodiscard]] std::vector<RailItem> RaidRailItems(const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday);

/// A raid told in words on the system map (C-06): its contact's tag.
struct RaidTag
{
  std::wstring name;  // "RAIDERS"
  std::wstring line;  // "inbound for Cradle · Day 4 09:42", "besieging Cradle"; once over, "leaving Cradle" (D413)
  bool spent = false; // the raid is over: its course and corridor are no longer drawn
  // The story's one planted line (C-11, Game/Story.md section 6), on the first inbound raid the seat
  // heard of and no other: "It answers with the call sign of a ship of the first expedition."
  std::wstring planted;
};

/// The words the system map tells _contact's raid in, if it raised one the seat heard of: the one
/// place they are made, with the story's planted line for the first inbound raid (C-11). Nothing for
/// a contact that raised no raid.
[[nodiscard]] std::optional<RaidTag> RaidWords(const SeatFeed& _feed, CommonLogic::ForceId _contact);

/// The raids on their way to _settlement, the first to arrive first: those whose governor still counts them
/// inbound.
[[nodiscard]] std::vector<InboundRaid> InboundRaidsAt(const SeatFeed& _feed, CommonLogic::BodyId _settlement);

/// "Raid on Cradle beaten off": how a fight of a settlement's own went (D427), for the Log and the chronicle.
[[nodiscard]] std::wstring FightTitle(bool _fought, bool _held, const std::wstring& _place);

/// "News" for the last fight each of the seat's settlements told of: who won it, and what each side lost.
/// Above the offers for its first day.
void AppendFightNews(std::vector<RailItem>& _items, const SeatFeed& _feed);

/// The home base's line on the system map (C-06): "home base · live", "home base · under siege since
/// Day 5 09:42" while a siege stands, then "home base · recovering until Day 19 09:42".
[[nodiscard]] std::wstring HomeBaseLine(const SeatFeed& _feed, CommonLogic::BodyId _home);

/// What buying off the raiders besieging _settlement costs now, in whole materials: the price the
/// answer sheet's "Pay them to leave" is compared at (CommonLogic::CompareAnswers), from the open
/// siege's last report. None where no siege stands or no price is reported.
[[nodiscard]] std::optional<std::int64_t> BuyOffPriceMaterials(const SeatFeed& _feed, CommonLogic::BodyId _settlement);

/// The answer sheet of the _situation-th situation of _feed's view: open while unanswered and not
/// ended; nothing otherwise.
[[nodiscard]] std::optional<AnswerOffer> AnswerOfferFor(const SeatFeed& _feed, const SeatOrders& _orders, std::uint32_t _situation,
                                                        CommonLogic::SimDuration _startSinceMonday);

/// Fills the answer half of _base: the sheet, the answer and the standing answer, sent as the seat's
/// orders through _orders. _feed's view, brief and system must outlive _base.
void AddAnswerOrders(BaseOrders& _base, const SeatFeed& _feed, const SeatOrders& _orders, CommonLogic::SimDuration _startSinceMonday);

} // namespace GameApp
