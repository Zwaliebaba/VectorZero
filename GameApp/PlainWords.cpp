#include "pch.h"

#include "PlainWords.h"

#include "SeatText.h"

#include <format>
#include <string>
#include <string_view>

namespace GameApp
{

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
