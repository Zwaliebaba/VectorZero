#include "pch.h"

#include "PlainWords.h"

#include "SeatText.h"

#include <cstddef>
#include <cwctype>
#include <format>
#include <iterator>
#include <string>
#include <string_view>

namespace GameApp
{

namespace
{

/// What a chosen answer does and risks, and the answer as standing orders do it (UIDesignSystem.md 11.3,
/// 5.10). {0} is the place, {1} the region.
struct AnswerDeeds
{
  std::wstring_view does;
  std::wstring_view risk;
  std::wstring_view verb;
};

[[nodiscard]] const AnswerDeeds& DeedsOf(CommonLogic::Response _response) noexcept
{
  // Raise the alert takes the words of 5.4's worked example, the owner's phone fix, where 5.9's
  // table is longer.
  static constexpr AnswerDeeds DEEDS[] = {
    {L"Ships stay in port and the guard stays home; {0} makes a quarter less until it is over.", L"You learn nothing more about them.",
     L"raise the alert"}, // StandTo
    {L"One ship of the guard flies past them without stopping and reports who they are and how strong.",
     L"That ship is away for the round trip, and the guard is one smaller meanwhile.", L"send a ship to scout them"}, // Shadow
    {L"The guard goes out and fights them on their way in, if the odds are within your limit. Ships coming in behind it are protected.",
     L"The guard fights outside the shield.", L"send the guard out to meet them"}, // CoverTheApproach
    {L"{0} keeps its people and stores and waits for help.",
     L"If no help comes before the siege can end, raiders take half the store above the reserve, and {0} makes nothing for a week.",
     L"hold out"}, // Hold
    {L"In the siege's last six hours, the crew and any garrison leave and the stores are destroyed. The raiders get the bare site.",
     L"You lose the stores yourself, and {0} makes nothing for a week.", L"evacuate and burn the stores"}, // EvacuateAndScuttle
    {L"Raiders only. {1} pays 20 materials the first time in a region, and double each time after, and they leave at once. The siege ends.",
     L"The price doubles every time in this region, and it can come out of the reserve.", L"pay them to leave"}, // BuyThemOff
    {L"The reserve leaves when a siege begins, if the odds on arrival are within your limit.",
     L"A feint cannot draw it away, but it arrives after the raiders and fights without being dug in.",
     L"send help once the siege starts"}, // RelieveWhenTheClockStarts
    {L"The reserve leaves as soon as the ships are seen, for whichever place would fall first.",
     L"If it gets there first it fights dug in, but a feint at one place can draw it away from the real target.",
     L"send help at once"}, // RelieveAtOnce
    {L"The reserve stays where it is unless you order it out.", L"{0} gets no help unless you send it yourself.",
     L"keep help at home"}, // Stay
    {L"The convoy arrives as planned.", L"If raiders are waiting where it is going, they meet it there.",
     L"keep the convoy going"}, // PressOn
    {L"The convoy holds its braking burn and arrives up to a day late, once the approach is clear.",
     L"Its cargo is late; if the raiders stay longer than a day, it still meets them.", L"hold the convoy outside for a day"}, // StandOff
    {L"Only before the halfway point. The convoy flies home and its cargo goes back into store.", L"Nothing is delivered.",
     L"turn the convoy back"}, // TurnBack
    {L"Use and output in {1} are halved, and its forces fly only at low thrust, until the next delivery lands.",
     L"Half of {1}'s output is lost for as long as it lasts.", L"ration"}, // Ration
    {L"The nearest region with stock sends its spare freighter fast. 20 of its 30 arrive; the rest burns on the way.",
     L"That region's spare freighter is away for the trip.", L"rush a delivery"}, // EmergencyRun
    {L"Only where the trader calls. 30 propellant for 120 materials, paid now, delivered at the trader's next call.",
     L"It is dear: a quarter of what you pay is lost for good.", L"buy from the trader"}, // Buy
  };
  const auto index = static_cast<std::size_t>(_response);
  return DEEDS[index < std::size(DEEDS) ? index : 0];
}

[[nodiscard]] std::wstring Fill(std::wstring_view _pattern, std::wstring_view _place, std::wstring_view _region)
{
  return std::vformat(_pattern, std::make_wformat_args(_place, _region));
}

} // namespace

std::wstring AnswerDoes(CommonLogic::Response _response, std::wstring_view _place, std::wstring_view _region)
{
  return Fill(DeedsOf(_response).does, _place, _region);
}

std::wstring AnswerRisk(CommonLogic::Response _response, std::wstring_view _place, std::wstring_view _region)
{
  return Fill(DeedsOf(_response).risk, _place, _region);
}

std::wstring_view AnswerVerb(CommonLogic::Response _response) noexcept
{
  return DeedsOf(_response).verb;
}

std::wstring FightLimitPhrase(CommonLogic::AcceptedOdds _odds)
{
  std::wstring phrase(FightLimitName(_odds));
  if (!phrase.empty())
  {
    phrase[0] = static_cast<wchar_t>(std::towlower(static_cast<wint_t>(phrase[0])));
  }
  return phrase;
}

std::wstring_view AnswerName(CommonLogic::Response _response) noexcept
{
  switch (_response)
  {
  case CommonLogic::Response::StandTo:
    return L"Raise the alert";
  case CommonLogic::Response::Shadow:
    return L"Scout them";
  case CommonLogic::Response::CoverTheApproach:
    return L"Meet them outside";
  case CommonLogic::Response::Hold:
    return L"Hold out";
  case CommonLogic::Response::EvacuateAndScuttle:
    return L"Evacuate and burn the stores";
  case CommonLogic::Response::BuyThemOff:
    return L"Pay them to leave";
  case CommonLogic::Response::RelieveWhenTheClockStarts:
    return L"Send help once the siege starts";
  case CommonLogic::Response::RelieveAtOnce:
    return L"Send help at once";
  case CommonLogic::Response::Stay:
    return L"Keep help at home";
  case CommonLogic::Response::PressOn:
    return L"Keep going";
  case CommonLogic::Response::StandOff:
    return L"Wait outside a day";
  case CommonLogic::Response::TurnBack:
    return L"Turn back";
  case CommonLogic::Response::Ration:
    return L"Ration";
  case CommonLogic::Response::EmergencyRun:
    return L"Rush a delivery";
  case CommonLogic::Response::Buy:
    return L"Buy from the trader";
  }
  return L"?";
}

std::wstring_view AnswerLine(CommonLogic::Response _response) noexcept
{
  switch (_response)
  {
  case CommonLogic::Response::StandTo:
    return L"Ships stay in port; the guard stays home.";
  case CommonLogic::Response::Shadow:
    return L"One ship flies past and reports back.";
  case CommonLogic::Response::CoverTheApproach:
    return L"The guard goes out to fight on the way in.";
  case CommonLogic::Response::Hold:
    return L"Keep everyone in and wait for help.";
  case CommonLogic::Response::EvacuateAndScuttle:
    return L"Leave in the last six hours; burn the stores.";
  case CommonLogic::Response::BuyThemOff:
    return L"Raiders take a payment and go.";
  case CommonLogic::Response::RelieveWhenTheClockStarts:
    return L"The reserve leaves when a siege begins.";
  case CommonLogic::Response::RelieveAtOnce:
    return L"The reserve leaves as soon as they are seen.";
  case CommonLogic::Response::Stay:
    return L"The reserve moves only on your order.";
  case CommonLogic::Response::PressOn:
    return L"The convoy arrives as planned.";
  case CommonLogic::Response::StandOff:
    return L"Arrive up to a day late, once it is clear.";
  case CommonLogic::Response::TurnBack:
    return L"Fly home with the cargo.";
  case CommonLogic::Response::Ration:
    return L"Halve use and output until the next delivery.";
  case CommonLogic::Response::EmergencyRun:
    return L"Another region sends its spare freighter fast.";
  case CommonLogic::Response::Buy:
    return L"30 propellant for 120 materials.";
  }
  return {};
}

std::wstring_view SituationHeading(CommonLogic::SituationKind _kind) noexcept
{
  switch (_kind)
  {
  case CommonLogic::SituationKind::UnknownContactInbound:
    return L"Unknown ships heading for a place";
  case CommonLogic::SituationKind::SettlementUnderAssault:
    return L"A place under siege";
  case CommonLogic::SituationKind::SettlementThreatened:
    return L"Help for a threatened place";
  case CommonLogic::SituationKind::ConvoyThreatened:
    return L"A convoy in danger";
  case CommonLogic::SituationKind::SupplyLow:
    return L"Running low";
  }
  return L"?";
}

std::wstring SituationWhen(CommonLogic::SituationKind _kind, std::wstring_view _region)
{
  switch (_kind)
  {
  case CommonLogic::SituationKind::UnknownContactInbound:
    return std::format(L"Ships nobody has identified could reach one of {}'s places within a day.", _region);
  case CommonLogic::SituationKind::SettlementUnderAssault:
    return L"Raiders are at a place and its siege clock is running.";
  case CommonLogic::SituationKind::SettlementThreatened:
    return std::format(L"Whether {}'s reserve goes to a threatened place of its own, and when.", _region);
  case CommonLogic::SituationKind::ConvoyThreatened:
    return std::format(L"Something is waiting in the approach a convoy bound for {} is about to enter.", _region);
  case CommonLogic::SituationKind::SupplyLow:
    return std::format(L"One of {}'s stores will run dry within 10 days.", _region);
  }
  return {};
}

std::wstring_view SituationStatus(CommonLogic::SituationKind _kind) noexcept
{
  switch (_kind)
  {
  case CommonLogic::SituationKind::UnknownContactInbound:
  case CommonLogic::SituationKind::SettlementThreatened:
    return L"Raiders heading for it";
  case CommonLogic::SituationKind::SettlementUnderAssault:
    return L"Under siege";
  case CommonLogic::SituationKind::ConvoyThreatened:
    return L"A convoy in danger";
  case CommonLogic::SituationKind::SupplyLow:
    return L"Running low";
  }
  return {};
}

std::wstring_view FightLimitName(CommonLogic::AcceptedOdds _odds) noexcept
{
  switch (_odds)
  {
  case CommonLogic::AcceptedOdds::Evens:
    return L"Even odds or better";
  case CommonLogic::AcceptedOdds::ThreeToTwo:
    return L"Up to 3 to 2 against";
  case CommonLogic::AcceptedOdds::TwoToOne:
    return L"Up to 2 to 1 against";
  case CommonLogic::AcceptedOdds::Any:
    return L"At any odds";
  }
  return L"?";
}

std::wstring_view FightLimitLine(CommonLogic::AcceptedOdds _odds) noexcept
{
  switch (_odds)
  {
  case CommonLogic::AcceptedOdds::Evens:
    return L"Fight only if not outnumbered.";
  case CommonLogic::AcceptedOdds::ThreeToTwo:
    return L"Fight when outnumbered by up to half again.";
  case CommonLogic::AcceptedOdds::TwoToOne:
    return L"Fight when outnumbered by up to twice.";
  case CommonLogic::AcceptedOdds::Any:
    return L"Always fight.";
  }
  return {};
}

std::wstring PlainBudgetText(const CommonLogic::ResponseBudget& _budget)
{
  switch (_budget.line)
  {
  case CommonLogic::ResponseLine::HoldsWithoutYou:
    return L"holds without you";
  case CommonLogic::ResponseLine::InReach:
    return _budget.help.has_value() ? std::format(L"help can reach it: {}", DurationText(*_budget.help))
                                    : std::wstring(L"help can reach it");
  case CommonLogic::ResponseLine::CannotBeRelieved:
    return _budget.help.has_value() ? std::format(L"on its own: help {} away", DurationText(*_budget.help)) : std::wstring(L"on its own");
  }
  return {};
}

} // namespace GameApp
