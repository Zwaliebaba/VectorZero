#include "pch.h"

#include "FirstReport.h"

#include "Flight.h"
#include "Ledger.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "ShipKind.h"
#include "Tuning.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

namespace GameApp
{

std::optional<CommonLogic::SimTime> FoundedAt(const SeatFeed& _feed, CommonLogic::BodyId _body)
{
  if (!_feed.Ready() || _feed.view->Outposts().empty())
  {
    return std::nullopt;
  }
  const CommonLogic::OutpostReport& home = _feed.view->Outposts().front().report;
  const CommonLogic::SimDuration build = CommonLogic::SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
  // The settler as the home's report has it: founding there, or flying there to found.
  for (const CommonLogic::ShipReport& ship : home.fleet)
  {
    if (!ship.ends.has_value())
    {
      continue;
    }
    if (ship.status == CommonLogic::ShipStatus::Founding && ship.body == _body)
    {
      return ship.ends;
    }
    if (ship.status == CommonLogic::ShipStatus::Flying && ship.errand == CommonLogic::ShipErrand::Found && ship.to == _body)
    {
      return *ship.ends + build;
    }
  }
  // Else the seat's own record of the send, the last that was kept: its flight from home, planned from when the order
  // landed, or none where the ship was already sent there before and is told to found where it is docked (D447).
  std::optional<CommonLogic::SimTime> founded;
  std::vector<std::uint32_t> sentThere;
  for (const CommonLogic::OrderRecord& record : _feed.view->Orders())
  {
    const CommonLogic::Order& order = record.order;
    if (order.kind != CommonLogic::OrderKind::SendShip || record.lapsed || record.sendRefusal.has_value())
    {
      continue;
    }
    const bool there = std::erase(sentThere, order.ship) > 0;
    if (order.site != _body)
    {
      continue;
    }
    sentThere.push_back(order.ship);
    if (order.errand != CommonLogic::ShipErrand::Found)
    {
      continue;
    }
    // Docked there by a report made since, its founding was prevented: nothing is on its way (D447).
    if (home.asOf > record.drafted.lands &&
        std::ranges::any_of(home.fleet, [&](const CommonLogic::ShipReport& _ship)
                            { return _ship.ship == order.ship && _ship.status == CommonLogic::ShipStatus::Docked && _ship.body == _body; }))
    {
      founded.reset();
      continue;
    }
    if (there)
    {
      founded = record.drafted.lands + build;
      continue;
    }
    if (const std::optional<CommonLogic::Flight> flight =
          CommonLogic::PlanFlight(*_feed.system, home.body, _body, record.drafted.lands,
                                  {CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Settler), std::nullopt});
        flight.has_value())
    {
      founded = flight->arrival + build;
    }
  }
  return founded;
}

std::optional<CommonLogic::SimTime> FirstReportAt(const SeatFeed& _feed, CommonLogic::BodyId _body)
{
  if (!_feed.Ready() || _feed.view->Outposts().empty() || _body.index >= _feed.system->BodyCount())
  {
    return std::nullopt;
  }
  const CommonLogic::PlaceView& view = *_feed.view;
  const CommonLogic::BodyId home = view.Outposts().front().report.body;
  const bool heard =
    std::ranges::any_of(view.Outposts(), [_body](const CommonLogic::OutpostReading& _base) { return _base.report.body == _body; });
  if (heard || _feed.system->SameGroup(home, _body))
  {
    return std::nullopt;
  }
  const std::optional<CommonLogic::SimTime> founded = FoundedAt(_feed, _body);
  if (!founded.has_value())
  {
    return std::nullopt;
  }
  const CommonLogic::SimTime summary =
    CommonLogic::NextOnTheHour(*founded, CommonLogic::SimDuration::Hours(CommonLogic::SUMMARY_INTERVAL_HOURS));
  // The colony's governor sits on its body, so its summary leaves from there.
  const CommonLogic::SeatLink link{_feed.location, _body, _feed.delayScaleHundredths};
  return link.Heard(*_feed.system, _body, summary);
}

} // namespace GameApp
