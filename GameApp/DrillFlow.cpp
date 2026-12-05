#include "pch.h"

#include "DrillFlow.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string_view>

namespace GameApp
{

namespace
{

using CommonLogic::DrillStep;

/// How wide a drill card is at most, and the share of the band "Leave the drill" takes.
constexpr double CARD_WIDTH_MILLIMETERS = 110.0;
constexpr float LEAVE_SHARE = 0.22f;

/// A card centred in _area: _title, _text, and _primary beside _secondary beneath them.
DrillChoice ShowCard(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::wstring_view _title, std::wstring_view _text,
                     std::wstring_view _primary, std::wstring_view _secondary, NeuronClient::WidgetId _id)
{
  const float spacing = _ui.SpacingPixels();
  const float width = std::min(_area.Width() - spacing * 2.0f, _ui.Pixels(CARD_WIDTH_MILLIMETERS));
  const float inner = width - spacing * 2.0f;
  const float titleHeight = _ui.Measure(_title, _ui.Heading(), inner).height;
  const float textHeight = _ui.Measure(_text, _ui.Body(), inner).height;
  const float buttonHeight = _ui.TargetPixels();
  const float height = spacing * 4.0f + titleHeight + textHeight + buttonHeight;
  const float left = _area.left + (_area.Width() - width) * 0.5f;
  const float top = _area.top + std::max(0.0f, (_area.Height() - height) * 0.5f);
  const NeuronClient::Rect card = {left, top, left + width, top + height};
  _ui.Panel(card);

  float y = card.top + spacing;
  y += _ui.Label({card.left + spacing, y, card.right - spacing, y + titleHeight}, _title, _ui.Heading(), _ui.Colors().text) + spacing;
  y += _ui.Label({card.left + spacing, y, card.right - spacing, y + textHeight}, _text, _ui.Body(), _ui.Colors().text) + spacing;
  const float half = (inner - spacing) * 0.5f;
  const NeuronClient::Rect primary = {card.left + spacing, y, card.left + spacing + half, y + buttonHeight};
  const NeuronClient::Rect secondary = {primary.right + spacing, y, card.right - spacing, y + buttonHeight};
  if (_ui.Button(NeuronClient::ChildId(_id, 0), primary, _primary, NeuronClient::Emphasis::Primary))
  {
    return DrillChoice::Primary;
  }
  if (_ui.Button(NeuronClient::ChildId(_id, 1), secondary, _secondary, NeuronClient::Emphasis::Quiet))
  {
    return DrillChoice::Secondary;
  }
  return DrillChoice::None;
}

} // namespace

void DrillPause::Begin(const ClockAnchor& _real, std::int64_t _wallMilliseconds) noexcept
{
  if (!m_sim.has_value())
  {
    m_sim = _real.SimAt(_wallMilliseconds);
  }
}

void DrillPause::End(ClockAnchor& _real, std::int64_t _wallMilliseconds) noexcept
{
  if (const std::optional<CommonLogic::SimTime> sim = m_sim; sim.has_value())
  {
    _real = ClockAnchor(_wallMilliseconds, *sim, _real.SpeedFactor());
    m_sim.reset();
  }
}

void DrillFlow::Start(bool _firstLaunch, const std::filesystem::path& _runFolder)
{
  m_runFolder = _runFolder;
  m_written = m_runFolder.empty() ? DrillState::Unseen : ReadDrillState(m_runFolder);
  m_offer.emplace(_firstLaunch, m_written);
  Write();
}

DrillShown DrillFlow::Shown() const noexcept
{
  if (m_finished)
  {
    return DrillShown::Finished;
  }
  if (m_session.Active())
  {
    return DrillShown::Running;
  }
  return m_offer.has_value() && m_offer->Offered() ? DrillShown::Offer : DrillShown::None;
}

bool DrillFlow::Begin(const RunHost& _real, ClockAnchor& _anchor, std::int64_t _wallMilliseconds)
{
  if (m_session.Active())
  {
    m_session.End();
  }
  if (!m_session.Begin(_real))
  {
    // The real run goes on: if a drill was running, its pause ends with it.
    m_finished = false;
    m_pause.End(_anchor, _wallMilliseconds);
    return false;
  }
  m_pause.Begin(_anchor, _wallMilliseconds);
  m_finished = false;
  m_acting = false;
  m_aim.reset();
  if (m_offer.has_value())
  {
    m_offer->Take();
  }
  return true;
}

void DrillFlow::Skip()
{
  if (m_offer.has_value())
  {
    m_offer->Skip();
  }
  Write();
}

void DrillFlow::Leave(ClockAnchor& _anchor, std::int64_t _wallMilliseconds)
{
  m_session.End();
  m_finished = false;
  m_pause.End(_anchor, _wallMilliseconds);
}

bool DrillFlow::Update(const CommonLogic::DrillEvents& _events)
{
  if (!m_session.Update(_events))
  {
    return false;
  }
  m_acting = false;
  m_aim.reset();
  if (const std::optional<CommonLogic::Drill>& drill = m_session.Model(); drill.has_value() && drill->Ended())
  {
    m_finished = true;
    if (m_offer.has_value())
    {
      m_offer->Finish();
    }
    Write();
  }
  return true;
}

void DrillFlow::Touched(NeuronClient::Point _point) noexcept
{
  if (const std::optional<NeuronClient::Rect> aim = m_aim; aim.has_value() && aim->Contains(_point))
  {
    m_acting = true;
  }
}

void DrillFlow::Write()
{
  // The drill's own file, and only it (ADR-023); only a change is written.
  if (m_runFolder.empty() || State() == m_written || State() == DrillState::Unseen)
  {
    return;
  }
  if (WriteDrillState(m_runFolder, State()))
  {
    m_written = State();
  }
}

DrillChoice ShowDrillOffer(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area)
{
  return ShowCard(_ui, _area, DRILL_TITLE, DRILL_INVITATION, DRILL_BEGIN, DRILL_SKIP, NeuronClient::MakeId("DrillOffer"));
}

DrillChoice ShowDrillEnd(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area)
{
  return ShowCard(_ui, _area, DRILL_END_TITLE, DRILL_END, DRILL_TAKE_THE_SEAT, DRILL_AGAIN, NeuronClient::MakeId("DrillEnd"));
}

CommonLogic::DrillEvents ShowDrillCoach(NeuronClient::Ui& _ui, const DrillFlow& _flow, const CommonLogic::StarSystem& _system,
                                        const std::optional<NeuronClient::Rect>& _target, const NeuronClient::Rect& _band)
{
  CommonLogic::DrillEvents events;
  const std::optional<DrillCoach> coach = _flow.Session().Coach(_system);
  const std::optional<CommonLogic::Drill>& drill = _flow.Session().Model();
  if (!coach.has_value() || !drill.has_value())
  {
    return events;
  }
  const std::optional<DrillStep> step = drill->Step();
  if (!step.has_value() || (!coach->next && (!_target.has_value() || _flow.Acting())))
  {
    return events;
  }
  events.next = _ui.CoachMark(NeuronClient::MakeId("DrillCoach", static_cast<std::uint64_t>(*step)), _target.value_or(_band), coach->title,
                              coach->text, coach->stepOf, coach->next ? std::wstring_view(L"Next") : std::wstring_view()) &&
                coach->next;
  return events;
}

bool ShowDrillBandWithLeave(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area)
{
  ShowDrillBand(_ui, _area, false);
  const float width = _area.Width() * LEAVE_SHARE;
  const NeuronClient::Rect leave = {_area.right - width, _area.top, _area.right, _area.bottom};
  return _ui.Button(NeuronClient::MakeId("DrillLeave"), leave, L"Leave the drill", NeuronClient::Emphasis::Quiet);
}

} // namespace GameApp
