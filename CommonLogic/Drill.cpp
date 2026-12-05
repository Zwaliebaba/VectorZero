#include "pch.h"

#include "Drill.h"

#include "Catalogue.h"
#include "Order.h"
#include "Situation.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

namespace
{

/// Whether _view holds a situation of _region of _kind for which _holds is true.
template <typename Fn> [[nodiscard]] bool AnySituation(const PlaceView& _view, PlaceId _region, SituationKind _kind, Fn _holds)
{
  return std::ranges::any_of(
    _view.Situations(), [&](const SituationReading& _reading)
    { return _reading.report.region == _region && _reading.report.situation.about.kind == _kind && _holds(_reading.report.situation); });
}

} // namespace

Drill::Drill(PlaceId _region, SimTime _start) noexcept
  : m_region(_region),
    m_now(_start),
    m_stepStarted(_start)
{
}

std::optional<DrillStep> Drill::Step() const noexcept
{
  if (Ended())
  {
    return std::nullopt;
  }
  return DRILL_STEPS[m_index].step;
}

bool Drill::Update(const DrillEvents& _events, const DrillWorld& _world)
{
  if (Ended() || !_world.view || !Passed(_events, _world.view()))
  {
    return false;
  }
  Enter(m_index + 1, _world);
  return true;
}

bool Drill::Passed(const DrillEvents& _events, const PlaceView& _view)
{
  // An order counts when it was sent to the drill's region since the step was shown.
  const auto sent = [&](auto _isKind) -> std::optional<std::uint64_t>
  {
    for (const OrderRecord& record : _view.Orders())
    {
      if (record.order.recipient == m_region && record.order.sent >= m_stepStarted && _isKind(record.order))
      {
        return record.order.id;
      }
    }
    return std::nullopt;
  };

  switch (DRILL_STEPS[m_index].act)
  {
  case DrillAct::Next:
    return _events.next;
  case DrillAct::OpenRaidCard:
    return _events.raidCardOpened;
  case DrillAct::SendAnswer:
    // An answer with a premise, so that it lapses on its own if what it answers is gone (D41).
    m_answer =
      sent([](const Order& _order) { return _order.kind == OrderKind::Answer && SituationOf(_order.response) == _order.premise.kind; });
    return m_answer.has_value();
  case DrillAct::OpenSiegeReport:
    return _events.siegeReportOpened;
  case DrillAct::SendStandingChange:
    return sent([](const Order& _order)
                { return _order.kind == OrderKind::SetStandingAnswer || _order.kind == OrderKind::SetAcceptedOdds; })
      .has_value();
  case DrillAct::DoneForNow:
    return _events.visitEnded;
  }
  return false;
}

bool Drill::Waited(DrillWait _wait, const PlaceView& _view) const
{
  switch (_wait)
  {
  case DrillWait::None:
    return true;
  case DrillWait::RaidHeard:
    return AnySituation(_view, m_region, SituationKind::UnknownContactInbound,
                        [](const Situation& _situation) { return !_situation.ended.has_value(); });
  case DrillWait::AnswerConfirmed:
  {
    const OrderRecord* record = m_answer.has_value() ? _view.FindOrder(*m_answer) : nullptr;
    return record != nullptr && record->acknowledged.has_value();
  }
  case DrillWait::SiegeHeard:
    return AnySituation(_view, m_region, SituationKind::SettlementUnderAssault,
                        [](const Situation& _situation) { return _situation.applied.has_value(); });
  case DrillWait::RaidOver:
  {
    const bool besieged = AnySituation(_view, m_region, SituationKind::SettlementUnderAssault, [](const Situation&) { return true; });
    if (besieged)
    {
      return AnySituation(_view, m_region, SituationKind::SettlementUnderAssault,
                          [](const Situation& _situation) { return _situation.ended.has_value(); });
    }
    return !AnySituation(_view, m_region, SituationKind::UnknownContactInbound,
                         [](const Situation& _situation) { return !_situation.ended.has_value(); });
  }
  }
  return false;
}

void Drill::Enter(std::size_t _index, const DrillWorld& _world)
{
  m_index = _index;
  m_ranAhead = SimDuration();
  while (!Ended())
  {
    const DrillStepDesc& step = DRILL_STEPS[m_index];
    const SimTime from = m_now;
    bool waited = Waited(step.wait, _world.view());
    while (!waited && m_now - from < step.longest && _world.catchUp)
    {
      m_now += DRILL_CLOCK_STEP;
      _world.catchUp(m_now);
      waited = Waited(step.wait, _world.view());
    }
    m_ranAhead = m_now - from;
    m_stepStarted = m_now;
    if (waited)
    {
      return;
    }
    // What it waits for did not happen in time: the step is passed over, and says so.
    m_passedOver.push_back(step.step);
    ++m_index;
  }
}

} // namespace CommonLogic
