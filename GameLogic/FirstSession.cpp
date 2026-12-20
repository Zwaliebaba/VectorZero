#include "pch.h"

#include "FirstSession.h"

#include "ChamberlainHint.h"
#include "LightDelay.h"
#include "Module.h"
#include "PlaceView.h"
#include "ResearchTree.h"
#include "ShipKind.h"
#include "StarSystem.h"
#include "Universe.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameLogic
{

namespace
{

constexpr std::int64_t MINUTES_PER_HOUR = 60;
constexpr std::int64_t MINUTES_PER_DAY = 24 * MINUTES_PER_HOUR;

/// What a taken opportunity of _kind is called in a thing in flight.
[[nodiscard]] std::string_view OpportunityWord(CommonLogic::OpportunityKind _kind) noexcept
{
  switch (_kind)
  {
  case CommonLogic::OpportunityKind::SurveyFind:
    return "Survey find";
  case CommonLogic::OpportunityKind::TraderOffersPropellant:
    return "Trader's propellant";
  case CommonLogic::OpportunityKind::TraderOffersMaterials:
    return "Trader's materials";
  case CommonLogic::OpportunityKind::Derelict:
    return "Derelict";
  case CommonLogic::OpportunityKind::BodyWorthClaiming:
    return "Claim";
  }
  return "Opportunity";
}

/// "4 h 20 min", "1 d 2 h 0 min": how far off a thing is due.
[[nodiscard]] std::string DueIn(CommonLogic::SimDuration _left)
{
  const std::int64_t minutes = std::max<std::int64_t>(0, _left.InMilliseconds() / CommonLogic::MILLISECONDS_PER_MINUTE);
  const std::int64_t days = minutes / MINUTES_PER_DAY;
  const std::int64_t hours = minutes % MINUTES_PER_DAY / MINUTES_PER_HOUR;
  const std::int64_t rest = minutes % MINUTES_PER_HOUR;
  return days > 0 ? std::format("{} d {} h {} min", days, hours, rest) : std::format("{} h {} min", hours, rest);
}

} // namespace

std::optional<std::string> OnwardSurvey(const Universe& _universe, CommonLogic::SeatId _seat, CommonLogic::EmpireId _empire,
                                        CommonLogic::SimTime _now)
{
  const CommonLogic::PlaceView& view = _universe.View(_seat);
  if (!view.Surveys().empty() || _universe.Outposts().empty())
  {
    return std::nullopt;
  }
  const World& world = _universe.Truth();
  const CommonLogic::BodyId home = world.SettlementAt(_universe.Outposts().front().SettlementOf()).body;
  // The seat's own map, as the client draws it and the hints read it (ADR-014): the world's has bodies,
  // such as the raiders' base, that the seat does not know.
  const CommonLogic::StarSystem system = CommonLogic::MakeSystem(world.SystemOf());
  for (const Ship& ship : _universe.Ships())
  {
    if (ship.empire != _empire || ship.kind != CommonLogic::ShipKind::Survey || ship.errand != CommonLogic::ShipErrand::Survey ||
        ship.state != ShipState::Flying || !ship.flight.has_value() || ship.flight->arrival <= _now)
    {
      continue;
    }
    const CommonLogic::BodyId first = ship.flight->to;
    const std::optional<CommonLogic::BodyId> next = CommonLogic::NextSurveyTarget(view, system, first, home, _now);
    if (next.has_value())
    {
      return std::format("then: survey ship on to {}, after {} is heard", system.BodyAt(*next).name, system.BodyAt(first).name);
    }
  }
  return std::nullopt;
}

std::vector<InFlight> ThingsInFlight(const Universe& _universe, CommonLogic::EmpireId _empire, CommonLogic::SimTime _now)
{
  std::vector<InFlight> things;
  const World& world = _universe.Truth();
  const std::span<const Outpost> outposts = _universe.Outposts();
  for (std::size_t index = 0; index < outposts.size(); ++index)
  {
    if (world.SettlementAt(outposts[index].SettlementOf()).empire != _empire)
    {
      continue;
    }
    for (const QueuedBuild& build : outposts[index].Queue())
    {
      things.push_back({std::format("{} {}", CommonLogic::ModuleName(build.kind), build.level), build.done});
    }
  }
  if (const Research* research = _universe.ResearchOf(_empire); research != nullptr)
  {
    for (const QueuedResearch& item : research->Queue())
    {
      things.push_back({std::format("Research: {}", CommonLogic::ResearchName(item.item)), item.done});
    }
  }
  for (std::size_t index = 0; index < outposts.size(); ++index)
  {
    if (world.SettlementAt(outposts[index].SettlementOf()).empire != _empire)
    {
      continue;
    }
    for (const ShipOrder& order : _universe.ShipQueue(static_cast<std::uint32_t>(index)))
    {
      things.push_back(
        {order.IsBatch() ? std::format("{} parts made", order.parts) : std::format("{} built", CommonLogic::ShipName(order.kind)),
         order.completion.has_value() ? std::optional<CommonLogic::SimTime>{order.completion->time} : std::nullopt});
    }
  }
  for (const Ship& ship : _universe.Ships())
  {
    if (ship.empire != _empire || ship.kind == CommonLogic::ShipKind::Trader || ship.state != ShipState::Flying ||
        !ship.flight.has_value() || ship.flight->arrival <= _now)
    {
      continue;
    }
    const CommonLogic::BodyId to = ship.flight->to;
    const std::string_view where = to.index < _universe.System().BodyCount() ? std::string_view(_universe.System().BodyAt(to).name) : "?";
    things.push_back({std::format("{} flying to {}", CommonLogic::ShipName(ship.kind), where), ship.flight->arrival});
  }
  // The opportunities the empire's seat took whose outcome is still to come (C-41): the answer on its
  // way, due where it lands, as the stream reckons it; or a trader called, due when its ship docks.
  const OpportunityStream& stream = _universe.Stream();
  if (stream.IsRunning() && world.PlaceAt(stream.Region()).empire == _empire)
  {
    for (const CommonLogic::OpportunityOffer& offer : stream.Opportunities())
    {
      const std::string_view word = OpportunityWord(offer.kind);
      if (offer.state == CommonLogic::OpportunityState::Taking && offer.answered.has_value())
      {
        const CommonLogic::SimTime sent = *offer.answered;
        const CommonLogic::Vec2 emitter = world.PlacePositionAt(world.SeatPlace(stream.Seat()), sent.InSeconds());
        const CommonLogic::SimTime lands =
          CommonLogic::ArrivalAtReceiver(
            emitter, sent, [&](double _timeSeconds) { return world.PlacePositionAt(stream.Region(), _timeSeconds); },
            _universe.DelayScaleHundredths())
            .arrival;
        things.push_back({std::format("{} taken", word), lands});
      }
      else if (offer.state == CommonLogic::OpportunityState::Taken && offer.trader.has_value() && *offer.trader < _universe.Ships().size())
      {
        const Ship& trader = _universe.Ships()[*offer.trader];
        if (trader.state == ShipState::Flying && trader.flight.has_value() && trader.flight->arrival > _now)
        {
          things.push_back({std::format("{} on its way", word), trader.flight->arrival});
        }
      }
    }
  }
  return things;
}

std::optional<CommonLogic::SimTime> StandingAnswerFirstSent(const CommonLogic::PlaceView& _view) noexcept
{
  std::optional<CommonLogic::SimTime> first;
  for (const CommonLogic::OrderRecord& record : _view.Orders())
  {
    if (record.order.kind == CommonLogic::OrderKind::SetStandingAnswer && (!first.has_value() || record.order.sent < *first))
    {
      first = record.order.sent;
    }
  }
  return first;
}

std::optional<CommonLogic::MilestoneRecord> FirstSessionAt(const Universe& _universe, CommonLogic::SeatId _seat,
                                                           CommonLogic::EmpireId _empire, CommonLogic::SimTime _now)
{
  const std::optional<CommonLogic::SimTime> standing = StandingAnswerFirstSent(_universe.View(_seat));
  if (!standing.has_value() || *standing > _now)
  {
    return std::nullopt;
  }
  const std::vector<InFlight> things = ThingsInFlight(_universe, _empire, _now);
  if (things.size() < FIRST_SESSION_THINGS_IN_FLIGHT)
  {
    return std::nullopt;
  }
  CommonLogic::MilestoneRecord record;
  record.milestone = CommonLogic::FIRST_SESSION_MILESTONE;
  record.at = _now;
  record.detail = std::format("{} in flight; a standing answer set", things.size());
  for (const InFlight& thing : things)
  {
    record.detail += std::format("; {}, {}", thing.what, thing.due.has_value() ? "due in " + DueIn(*thing.due - _now) : "waiting");
  }
  if (const std::optional<std::string> then = OnwardSurvey(_universe, _seat, _empire, _now); then.has_value())
  {
    record.detail += "; " + *then;
  }
  return record;
}

} // namespace GameLogic
