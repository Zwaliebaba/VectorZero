#include "pch.h"

#include "SystemScreen.h"

#include "OpportunityRail.h"
#include "RaidRail.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

/// A glide ends this many times narrower than the body's group framed whole: close enough that the
/// body fills the middle of the map, which the planet screen then takes over. A guess.
constexpr double BODY_CLOSE_SHARE = 8.0;

/// While a glide is under way, the next frame is due this soon, in wall milliseconds: about 60 a second.
constexpr std::int64_t GLIDE_FRAME_MILLISECONDS = 16;

constexpr double SHEET_WIDTH_MILLIMETERS = 105.0;
constexpr float SHEET_SHARE_OF_MAP = 0.58f;

[[nodiscard]] TextStyle BoldBody(const NeuronClient::Ui& _ui)
{
  return {_ui.Body().emPixels, NeuronClient::FontWeight::Bold, NeuronClient::TextAlign::Leading, true};
}

/// The body a situation concerns, for the three kinds whose subject is a settlement's body.
[[nodiscard]] std::optional<CommonLogic::BodyId> BodyOf(const CommonLogic::SituationSubject& _about) noexcept
{
  switch (_about.kind)
  {
  case CommonLogic::SituationKind::UnknownContactInbound:
  case CommonLogic::SituationKind::SettlementUnderAssault:
  case CommonLogic::SituationKind::SettlementThreatened:
    return CommonLogic::BodyId{static_cast<std::uint16_t>(_about.subject)};
  default:
    return std::nullopt;
  }
}

} // namespace

SystemScreen::Pane* SystemScreen::PaneFor(CommonLogic::BodyId _body) noexcept
{
  const auto found = std::ranges::find(m_panes, _body, &Pane::body);
  return found != m_panes.end() ? &*found : nullptr;
}

const BaseScreen* SystemScreen::PlanetScreen(CommonLogic::BodyId _body) const noexcept
{
  const auto found = std::ranges::find(m_panes, _body, &Pane::body);
  return found != m_panes.end() ? &found->screen : nullptr;
}

std::vector<CommonLogic::BodyId> SystemScreen::Outposts() const
{
  std::vector<CommonLogic::BodyId> bodies;
  bodies.reserve(m_panes.size());
  for (const Pane& pane : m_panes)
  {
    bodies.push_back(pane.body);
  }
  return bodies;
}

void SystemScreen::ReadPanes(const SeatFeed& _feed, const SeatOrders& _orders, SimDuration _startSinceMonday)
{
  const CommonLogic::StarSystem& system = *_feed.system;
  std::size_t index = 0;
  for (const CommonLogic::OutpostReading& reading : _feed.view->Outposts())
  {
    const CommonLogic::BodyId body = reading.report.body;
    Pane* pane = PaneFor(body);
    if (pane == nullptr)
    {
      pane = &m_panes.emplace_back(Pane{body, BaseFeed{}, BaseScreen{body}, BaseSnapshot{}, BaseOrders{}});
    }
    pane->screen.OfferSystem(true);
    pane->screen.OfferBriefing(m_offersBriefing);
    std::wstring place = L"Outpost";
    std::wstring placeLine = index == 0 ? L"Home base" : L"Base";
    if (body.index < system.BodyCount())
    {
      place = Widen(system.BodyAt(body).name);
      placeLine += L" · " + Widen(system.GroupAt(system.BodyAt(body).group).name);
    }
    pane->feed.SetNames({place, placeLine, {}, _startSinceMonday, _feed.system});
    pane->feed.Read(reading.report, reading.received);
    pane->feed.ReadOrders(_feed.view->Orders());
    pane->snapshot = pane->feed.Snapshot(_feed.now);
    pane->orders = pane->feed.Orders(_orders, _feed.now);
    AddAnswerOrders(pane->orders, _feed, _orders, _startSinceMonday);
    AddOpportunityOrders(pane->orders, _feed, _orders, _startSinceMonday);
    ++index;
  }
}

BaseSnapshot SystemScreen::RailOver(const Pane* _owner, const SeatFeed& _feed, SimDuration _startSinceMonday) const
{
  BaseSnapshot rail;
  if (_owner != nullptr)
  {
    rail = _owner->snapshot;
  }
  else
  {
    rail.now = _feed.now;
    rail.startSinceMonday = _startSinceMonday;
  }
  for (const Pane& pane : m_panes)
  {
    if (&pane == _owner)
    {
      continue;
    }
    // Another outpost's items carry its name, and land on its planet screen.
    const auto ofThere = [&](RailItem _item)
    {
      _item.title = pane.snapshot.place + L" · " + _item.title;
      if (_item.jump.kind != RailJump::Kind::None && _item.jump.kind != RailJump::Kind::Answer && !_item.jump.body.has_value())
      {
        _item.jump.body = pane.body;
      }
      rail.rail.push_back(std::move(_item));
    };
    for (const RailItem& item : pane.snapshot.rail)
    {
      ofThere(item);
    }
    // The rail makes the owner's builds from its queue; another's are made here, as the rail would.
    for (const BaseQueueEntry& entry : pane.snapshot.queue)
    {
      RailItem build;
      build.section = RailSection::ComingUp;
      build.title = ModuleLevelName(entry.kind, entry.level) + L" finished";
      build.detail = entry.UnderWay() ? std::wstring(L"Building now.") : std::wstring(L"Waiting in the queue.");
      build.at = entry.finishes;
      build.jump = {RailJump::Kind::Site, entry.site, {}};
      ofThere(std::move(build));
    }
  }
  rail.rail.insert(rail.rail.end(), m_raids.begin(), m_raids.end());
  return rail;
}

Framing SystemScreen::GroupView(CommonLogic::GroupId _group, const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  const NeuronClient::Size viewport = m_map.Viewport();
  const double aspect =
    viewport.width > 0.0f && viewport.height > 0.0f
      ? static_cast<double>(viewport.width) / static_cast<double>(viewport.height) * std::sin(m_map.View().ElevationRadians())
      : 1.0;
  return FrameGroupFor(_group, _system, _timeSeconds, aspect);
}

Framing SystemScreen::BodyView(CommonLogic::BodyId _body, const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  const Framing group = GroupView(_system.BodyAt(_body).group, _system, _timeSeconds);
  const CommonLogic::Vec2 at = _system.BodyPositionAt(_body, _timeSeconds);
  return {{at.x, at.y}, std::max(CommonLogic::MAP_NARROWEST_VIEW_METERS, group.widthMeters / BODY_CLOSE_SHARE)};
}

Framing SystemScreen::MapViewNow(const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  const CommonLogic::Vec2 center = m_map.View().CenterAt(_system, _timeSeconds);
  return {{center.x, center.y}, m_map.View().WidthMeters()};
}

void SystemScreen::Glide(const Frame& _frame, CommonLogic::BodyId _body)
{
  if (_body.index >= _frame.system.BodyCount() || m_zoom.Gliding())
  {
    return;
  }
  // The glide starts where the camera is: the map's view, or close on the body it leaves.
  const std::optional<CommonLogic::BodyId> leaving = m_zoom.Subject();
  const Framing from = m_zoom.Stage() == ZoomStage::Map || !leaving.has_value() ? MapViewNow(_frame.system, _frame.seconds)
                                                                                : BodyView(*leaving, _frame.system, _frame.seconds);
  if (m_zoom.Stage() == ZoomStage::Map)
  {
    m_mapView = from;
  }
  if (m_zoom.ZoomInto(_body, PaneFor(_body) != nullptr, _frame.wallMilliseconds))
  {
    m_glideFrom = from;
  }
}

void SystemScreen::GlideOut(const Frame& _frame)
{
  if (m_zoom.ZoomOut(_frame.wallMilliseconds) && !m_mapView.has_value() && m_homeGroup.has_value())
  {
    // The game opened on the base (D91): out to the home group framed whole.
    m_mapView = GroupView(*m_homeGroup, _frame.system, _frame.seconds);
  }
}

void SystemScreen::Route(const Frame& _frame, const RailJump& _jump, std::optional<CommonLogic::BodyId> _owner)
{
  if (_jump.kind == RailJump::Kind::None)
  {
    return;
  }
  std::optional<CommonLogic::BodyId> target = _jump.body.has_value() ? _jump.body : _owner;
  if (_jump.kind == RailJump::Kind::Answer)
  {
    // An answer sheet opens on the planet screen of the outpost its situation concerns, or the home's.
    const auto situations = _frame.feed.view->Situations();
    std::optional<CommonLogic::BodyId> concerns;
    if (_jump.index < situations.size())
    {
      concerns = BodyOf(situations[_jump.index].report.situation.about);
    }
    target = concerns.has_value() && PaneFor(*concerns) != nullptr ? concerns
             : !m_panes.empty()                                    ? std::optional<CommonLogic::BodyId>{m_panes.front().body}
                                                                   : std::nullopt;
  }
  else if (_jump.kind == RailJump::Kind::Place)
  {
    if (!_jump.body.has_value())
    {
      // A place the rail cannot name a body for: its chip is marked on the screen it was tapped on.
      if (Pane* pane = _owner.has_value() ? PaneFor(*_owner) : nullptr; pane != nullptr)
      {
        pane->screen.Jump(_jump);
      }
      return;
    }
    Glide(_frame, *_jump.body);
    return;
  }
  else if (!target.has_value() && !m_panes.empty())
  {
    target = m_panes.front().body;
  }
  if (!target.has_value() || PaneFor(*target) == nullptr)
  {
    return;
  }
  RailJump here = _jump;
  here.body.reset();
  if (m_zoom.Stage() == ZoomStage::Planet && m_zoom.Subject() == target)
  {
    PaneFor(*target)->screen.Jump(here);
    return;
  }
  // Another screen is on: glide there first, and jump once its planet screen opens.
  m_pendingJump = PendingJump{here, *target};
  Glide(_frame, *target);
}

SystemScreenResult SystemScreen::Show(NeuronClient::Ui& _ui, const Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders,
                                      std::int64_t _wallMilliseconds)
{
  SystemScreenResult result;
  m_facts.reset();
  if (!_feed.Ready())
  {
    _ui.Draw().FillRect(_area, _ui.Colors().background);
    _ui.Label(_area.Inflated(-_ui.SpacingPixels()), L"The system has no view to draw yet.", _ui.Body(), _ui.Colors().mutedText);
    return result;
  }
  const CommonLogic::StarSystem& system = *_feed.system;
  // The first week starts at FIRST_WEEK_START_HOUR on its first day, the Ruler's Desk at 07:00.
  const SimDuration start =
    SimDuration::Hours(_feed.brief->system == CommonLogic::SystemKind::Valen ? CommonLogic::FIRST_WEEK_START_HOUR : RUN_START_HOUR);
  const Frame frame{_feed, system, _feed.now.InSeconds(), _wallMilliseconds};

  ReadPanes(_feed, _orders, start);
  m_raids = RaidRailItems(_feed, start);
  // The opportunities the seat has heard of (D120, ADR-033), with the raids' items: the seat's, not a base's.
  std::vector<RailItem> offers = OpportunityRailItems(_feed);
  m_raids.insert(m_raids.end(), std::make_move_iterator(offers.begin()), std::make_move_iterator(offers.end()));

  // Stage A's map is the home group's (SA.8): the home base's group, or, before any base, the seat's.
  if (!m_panes.empty() && m_panes.front().body.index < system.BodyCount())
  {
    m_homeGroup = system.BodyAt(m_panes.front().body).group;
  }
  else if (_feed.location.body.index < system.BodyCount())
  {
    m_homeGroup = system.BodyAt(_feed.location.body).group;
  }
  m_map.Confine(m_homeGroup);
  if (!m_opened && !m_panes.empty())
  {
    m_zoom.Open(m_panes.front().body);
    m_opened = true;
  }

  // What was asked between frames, now that the frame can say where things are.
  if (const std::optional<Ask> asked = std::exchange(m_asked, std::nullopt); asked.has_value())
  {
    switch (asked->kind)
    {
    case Ask::Kind::Body:
      Glide(frame, asked->body);
      break;
    case Ask::Kind::Out:
      GlideOut(frame);
      break;
    case Ask::Kind::Jump:
    {
      const std::optional<CommonLogic::BodyId> owner = m_zoom.Stage() == ZoomStage::Planet ? m_zoom.Subject()
                                                       : m_panes.empty()                   ? std::nullopt
                                                                         : std::optional<CommonLogic::BodyId>{m_panes.front().body};
      Route(frame, asked->jump, owner);
      break;
    }
    }
  }

  const ZoomStage before = m_zoom.Stage();
  m_zoom.Tick(_wallMilliseconds);
  if (before == ZoomStage::ZoomingOut && m_zoom.Stage() == ZoomStage::Map && m_mapView.has_value())
  {
    // The glide out ends where the player left the map.
    m_map.Place(*m_mapView);
  }
  if (const std::optional<PendingJump> pending = m_pendingJump; m_zoom.Stage() == ZoomStage::Planet && pending.has_value())
  {
    m_pendingJump.reset();
    if (Pane* pane = pending->body == m_zoom.Subject() ? PaneFor(pending->body) : nullptr; pane != nullptr)
    {
      pane->screen.Jump(pending->jump);
    }
  }
  else if (!m_zoom.Gliding())
  {
    m_pendingJump.reset();
  }

  if (m_zoom.Stage() == ZoomStage::Planet)
  {
    Pane* pane = m_zoom.Subject().has_value() ? PaneFor(*m_zoom.Subject()) : nullptr;
    if (pane == nullptr)
    {
      // The outpost is no longer reported: back to the map, with no glide.
      m_zoom = SystemZoom{};
    }
    else
    {
      const BaseSnapshot shown = RailOver(pane, _feed, start);
      const BaseScreenResult planet = pane->screen.Show(_ui, _area, shown, pane->orders);
      result.briefing = planet.close;
      result.queued = planet.queued;
      if (planet.jump.has_value())
      {
        Route(frame, *planet.jump, pane->body);
      }
      else if (planet.system)
      {
        GlideOut(frame);
      }
      // The clock reads to the minute, and a build's arc moves with it.
      const std::int64_t milliseconds = shown.now.InMilliseconds();
      const std::int64_t toNextMinute = CommonLogic::MILLISECONDS_PER_MINUTE -
                                        ((milliseconds % CommonLogic::MILLISECONDS_PER_MINUTE) + CommonLogic::MILLISECONDS_PER_MINUTE) %
                                          CommonLogic::MILLISECONDS_PER_MINUTE;
      result.redrawAfterSimSeconds = static_cast<double>(toNextMinute) / 1000.0;
      if (m_zoom.Gliding())
      {
        result.redrawAfterWallMilliseconds = 0;
      }
      return result;
    }
  }

  ShowMap(_ui, _area, frame, start, result);
  if (m_zoom.Gliding())
  {
    result.redrawAfterWallMilliseconds = std::min(GLIDE_FRAME_MILLISECONDS, m_zoom.RemainingMilliseconds(_wallMilliseconds).value_or(0));
  }
  return result;
}

void SystemScreen::ShowMap(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, SimDuration _startSinceMonday,
                           SystemScreenResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  m_layout = {};
  _ui.Draw().FillRect(_area, theme.background);

  // As the planet screen lays itself out (D103): the rail a column on the right in landscape, a strip
  // along the bottom on a phone or a tablet in portrait, under a bar with the place and the clock.
  const bool landscape = _ui.Class() != NeuronClient::SizeClass::OneColumn && _area.Width() >= _area.Height();
  m_layout.landscape = landscape;
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const Rect topBar = {_area.left, _area.top, _area.right, _area.top + target + spacing * 1.5f};
  Rect main = {_area.left, topBar.bottom, _area.right, _area.bottom};
  Rect railArea;
  if (landscape)
  {
    railArea = {_area.right - EventRail::ColumnWidth(_ui, _area.Width()), topBar.bottom, _area.right, _area.bottom};
    main.right = railArea.left;
  }
  else
  {
    railArea = {_area.left, _area.bottom - EventRail::StripHeight(_ui), _area.right, _area.bottom};
    main.bottom = railArea.top;
  }
  m_layout.topBar = topBar;
  m_layout.rail = railArea;

  // The body sheet (D164): beside the map in landscape, so the body stays in view; over the whole of
  // it in portrait, as the planet screen's sheets are, since a phone has no room for both.
  Rect mapArea = main;
  if (m_zoom.Stage() == ZoomStage::Body)
  {
    Rect sheet;
    if (landscape)
    {
      const float width = std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), main.Width() * SHEET_SHARE_OF_MAP);
      sheet = {main.right - spacing - width, main.top + spacing, main.right - spacing, main.bottom - spacing};
      mapArea.right = sheet.left - spacing;
    }
    else
    {
      sheet = {main.left + spacing * 0.5f, main.top + spacing * 0.5f, main.right - spacing * 0.5f, main.bottom - spacing * 0.5f};
    }
    m_layout.sheet = sheet;
  }
  m_layout.map = mapArea;

  // Where the glide has reached; close on the body while its sheet is open, so it follows the body.
  if (const std::optional<CommonLogic::BodyId> subject = m_zoom.Subject(); subject.has_value())
  {
    const Framing close = BodyView(*subject, _frame.system, _frame.seconds);
    const double closeness = m_zoom.Closeness(_frame.wallMilliseconds);
    if (m_zoom.Stage() == ZoomStage::ZoomingIn)
    {
      m_map.Place(ViewBetween(m_glideFrom.value_or(close), close, closeness));
    }
    else if (m_zoom.Stage() == ZoomStage::ZoomingOut)
    {
      m_map.Place(ViewBetween(m_mapView.value_or(close), close, closeness));
    }
    else if (m_zoom.Stage() == ZoomStage::Body)
    {
      m_map.Place(close);
    }
  }

  // Under a sheet that covers it, the map is neither drawn nor touched.
  if (!m_layout.sheet.has_value() || landscape)
  {
    SeatFeed feed = _frame.feed;
    feed.startSinceMonday = _startSinceMonday;
    const MapResult map = m_map.Show(_ui, mapArea, feed);
    _result.redrawAfterSimSeconds = map.redrawAfterSimSeconds;
    if (map.chosen.has_value() && map.chosen->kind == MapSubject::Kind::Body && !m_zoom.Gliding())
    {
      Glide(_frame, CommonLogic::BodyId{static_cast<std::uint16_t>(map.chosen->index)});
    }
  }

  if (m_layout.sheet.has_value() && m_zoom.Stage() == ZoomStage::Body && m_zoom.Subject().has_value() && m_homeGroup.has_value())
  {
    const SeatFeed& seat = _frame.feed;
    m_facts = ReadBodyFacts(_frame.system, *m_zoom.Subject(), *seat.view, *seat.brief, seat.location, seat.now, seat.delayScaleHundredths,
                            _startSinceMonday, *m_homeGroup);
    const CommonLogic::BodyId body = m_zoom.Subject().value_or(CommonLogic::BodyId{});
    const std::optional<SendRequest> sending = m_send.Request();
    if (sending.has_value() && sending->to == std::optional<CommonLogic::BodyId>{body})
    {
      // D166: the send sheet on this body, over the body sheet. Every base's docked ships are offered,
      // and each is sent through the orders of the base that holds it.
      std::vector<SendOption> options;
      for (const Pane& pane : m_panes)
      {
        const std::vector<SendOption> own = pane.orders.SendOptions(*sending);
        options.insert(options.end(), own.begin(), own.end());
      }
      BaseSnapshot shown;
      shown.now = seat.now;
      shown.startSinceMonday = _startSinceMonday;
      const SendSheetResult sheet = m_send.Show(_ui, *m_layout.sheet, shown, options);
      if (const std::optional<SendOption> chosen = sheet.send; chosen.has_value())
      {
        const SendOption& send = *chosen;
        for (const Pane& pane : m_panes)
        {
          const bool holds = std::ranges::any_of(pane.snapshot.ships, [&](const BaseShip& _ship) { return _ship.ship == send.ship; });
          if (holds && pane.orders.SendShip(send.ship, send.to, send.errand))
          {
            _result.queued = true;
            m_send.Close();
            break;
          }
        }
      }
      if (sheet.close)
      {
        m_send.Close();
      }
    }
    else
    {
      m_send.Close();
      const BodySheetResult asked = m_bodySheet.Show(_ui, *m_layout.sheet, *m_facts);
      if (asked.sendShip)
      {
        m_send.Open({std::nullopt, body});
      }
      if (asked.close)
      {
        GlideOut(_frame);
      }
    }
  }
  else
  {
    m_send.Close();
  }

  const Pane* home = m_panes.empty() ? nullptr : &m_panes.front();
  const BaseSnapshot rail = RailOver(home, _frame.feed, _startSinceMonday);
  if (const std::optional<RailJump> jump = m_rail.Show(_ui, railArea, rail, landscape ? RailForm::Column : RailForm::Strip);
      jump.has_value())
  {
    Route(_frame, *jump, home != nullptr ? std::optional<CommonLogic::BodyId>{home->body} : std::nullopt);
  }
  ShowTopBar(_ui, topBar, _frame.feed, _startSinceMonday, _result);
}

void SystemScreen::ShowTopBar(NeuronClient::Ui& _ui, const Rect& _bar, const SeatFeed& _feed, SimDuration _startSinceMonday,
                              SystemScreenResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  _ui.Draw().FillGradient(_bar, theme.panel, 0.7f);
  _ui.Draw().FillRect({_bar.left, _bar.bottom - 1.0f, _bar.right, _bar.bottom}, theme.mutedText.WithAlpha(0.28f));
  const TextStyle bold = BoldBody(_ui);
  TextStyle regular = _ui.Body();
  regular.singleLine = true;
  const float lineHeight = _ui.Measure(L"0", regular, _bar.Width()).height;
  const Rect row = {_bar.left + spacing, _bar.top, _bar.right - spacing, _bar.bottom};
  const float middle = row.Center().y;

  float right = row.right;
  if (m_offersBriefing)
  {
    const float width = std::max(target * 2.2f, _ui.Measure(L"Briefing", bold, _bar.Width()).width + spacing * 2.0f);
    if (_ui.Button(NeuronClient::MakeId("system-briefing"), {right - width, middle - target * 0.5f, right, middle + target * 0.5f},
                   L"Briefing", NeuronClient::Emphasis::Secondary))
    {
      _result.briefing = true;
    }
    right -= width + spacing;
  }

  // The clock and the day of the run, as the planet screen reads them.
  const std::wstring clock = Widen(CommonLogic::FormatClock(_feed.now, _startSinceMonday));
  const auto day = static_cast<std::int64_t>(((_feed.now - SimTime{}) + _startSinceMonday).InDays()) + 1;
  const std::wstring dayText = std::format(L"day {}", day);
  const float clockWidth = std::max(_ui.Measure(clock, bold, _bar.Width()).width, _ui.Measure(dayText, regular, _bar.Width()).width) + 2.0f;
  TextStyle boldRight = bold;
  boldRight.align = NeuronClient::TextAlign::Trailing;
  TextStyle regularRight = regular;
  regularRight.align = NeuronClient::TextAlign::Trailing;
  _ui.LabelLine({right - clockWidth, middle - lineHeight, right, middle}, clock, boldRight, theme.text);
  _ui.LabelLine({right - clockWidth, middle, right, middle + lineHeight}, dayText, regularRight, theme.mutedText);

  // The place: the home group, which is all of the map in stage A.
  std::wstring title = L"System";
  if (m_homeGroup.has_value() && _feed.system != nullptr)
  {
    title = Widen(_feed.system->GroupAt(*m_homeGroup).name);
  }
  const float placeRight = right - clockWidth - spacing;
  _ui.LabelLine({row.left, middle - lineHeight, placeRight, middle}, title, bold, theme.text);
  _ui.LabelLine({row.left, middle, placeRight, middle + lineHeight}, L"Home group · tap a body to go to it", regular, theme.mutedText);
}

} // namespace GameApp
