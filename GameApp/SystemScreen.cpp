#include "pch.h"

#include "SystemScreen.h"

#include "ChamberlainRail.h"
#include "EventRail.h"
#include "OpportunityRail.h"
#include "RaidRail.h"
#include "LightDelay.h"
#include "RunLog.h"
#include "SeatText.h"
#include "Tuning.h"
#include "MapMarks.h"

#include <algorithm>
#include <array>
#include <cwctype>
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
constexpr double CARD_PADDING_MILLIMETERS = 3.0;
constexpr NeuronClient::WidgetId FRAMING_POPOVER = NeuronClient::MakeId("system-framing-menu");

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
    // The outpost's body is lit from the star exactly as the map lights it (D189, D193): the world's
    // direction from it to the star, seen through the map's tilt and turn.
    if (body.index < system.BodyCount())
    {
      const NeuronClient::ViewVector light = m_map.LightAt(system.BodyPositionAt(body, _feed.now.InSeconds()));
      pane->screen.FaceStar(static_cast<float>(light.right), static_cast<float>(light.up), static_cast<float>(light.toward));
    }
    pane->screen.OfferBriefing(m_offersBriefing);
    std::wstring place = L"Outpost";
    std::wstring placeLine = index == 0 ? L"Home base" : L"Base";
    if (body.index < system.BodyCount())
    {
      place = Widen(system.BodyAt(body).name);
      placeLine += L" · " + Widen(system.GroupAt(system.BodyAt(body).group).name);
    }
    // The other bodies of its group, nearest first, with the light between: the client's own system,
    // not a report (D179).
    std::vector<NearPlace> nearby;
    if (body.index < system.BodyCount())
    {
      const double seconds = _feed.now.InSeconds();
      const CommonLogic::Vec2 here = system.BodyPositionAt(body, seconds);
      for (std::size_t other = 0; other < system.BodyCount(); ++other)
      {
        const CommonLogic::BodyId there{static_cast<std::uint16_t>(other)};
        if (there != body && system.BodyAt(there).group == system.BodyAt(body).group)
        {
          const double meters = CommonLogic::Distance(here, system.BodyPositionAt(there, seconds));
          nearby.push_back({Widen(system.BodyAt(there).name), CommonLogic::LightDelay(meters, _feed.delayScaleHundredths), std::nullopt});
        }
      }
      std::ranges::sort(nearby, {}, [](const NearPlace& _place) { return _place.light; });
    }
    pane->feed.SetNames({place, placeLine, std::move(nearby), _startSinceMonday, _feed.system});
    pane->feed.Read(reading.report, reading.received);
    pane->feed.ReadOrders(_feed.view->Orders());
    pane->feed.ReadResearch(_feed.view->Research());
    pane->snapshot = pane->feed.Snapshot(_feed.now);
    pane->snapshot.home = index == 0;
    if (body.index < system.BodyCount())
    {
      pane->snapshot.group = Widen(system.GroupAt(system.BodyAt(body).group).name);
    }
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
    for (RailItem& research : ResearchRailItems(pane.snapshot))
    {
      ofThere(std::move(research));
    }
  }
  rail.rail.insert(rail.rail.end(), m_raids.begin(), m_raids.end());
  return rail;
}

Framing SystemScreen::GroupView(CommonLogic::GroupId _group, const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  return FrameGroupFor(_group, _system, _timeSeconds, m_map.PlaneAspect());
}

Framing SystemScreen::BodyView(CommonLogic::BodyId _body, const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  const Framing group = GroupView(_system.BodyAt(_body).group, _system, _timeSeconds);
  const CommonLogic::Vec2 at = _system.BodyPositionAt(_body, _timeSeconds);
  return {{at.x, at.y}, std::max(CommonLogic::MAP_NARROWEST_VIEW_METERS, group.widthMeters / BODY_CLOSE_SHARE)};
}

Framing SystemScreen::MapViewAt(const Framing& _fallback, const CommonLogic::StarSystem& _system, double _timeSeconds) const
{
  if (m_mapPose.has_value())
  {
    // Anchored, so a glide back to a moving body ends on it, wherever it has gone (M27).
    return m_map.ViewOf(*m_mapPose, _system, _timeSeconds);
  }
  return m_openingView.value_or(_fallback);
}

void SystemScreen::Glide(const Frame& _frame, CommonLogic::BodyId _body)
{
  // Only a base of the player's is glided onto: any other body is selected on the map (D177).
  if (_body.index >= _frame.system.BodyCount() || m_zoom.Gliding() || PaneFor(_body) == nullptr)
  {
    return;
  }
  // The glide starts where the camera is: the map as last drawn, its ease ended there (M29), or close
  // on the body it leaves.
  const std::optional<CommonLogic::BodyId> leaving = m_zoom.Subject();
  const bool fromMap = m_zoom.Stage() == ZoomStage::Map || !leaving.has_value();
  if (m_zoom.Stage() == ZoomStage::Map)
  {
    m_mapPose = m_map.HoldPose();
    m_openingView.reset();
  }
  if (m_zoom.ZoomInto(_body, PaneFor(_body) != nullptr, _frame.wallMilliseconds))
  {
    m_glideFromBody = fromMap ? std::nullopt : leaving;
  }
}

void SystemScreen::GlideOut(const Frame& _frame)
{
  if (m_zoom.ZoomOut(_frame.wallMilliseconds) && !m_mapPose.has_value() && m_homeGroup.has_value())
  {
    // The game opened on the base (D91): out to the inner system (D176).
    m_openingView = m_map.HomeFraming(SystemFraming::InnerSystem, _frame.system, _frame.seconds);
  }
}

SystemTab SystemScreen::Tab() const noexcept
{
  return m_zoom.Stage() == ZoomStage::Planet || m_zoom.Stage() == ZoomStage::ZoomingIn ? SystemTab::Outpost : SystemTab::SystemMap;
}

void SystemScreen::Route(const Frame& _frame, const RailJump& _jump, std::optional<CommonLogic::BodyId> _owner)
{
  if (_jump.kind == RailJump::Kind::None)
  {
    return;
  }
  if (_jump.kind == RailJump::Kind::Map)
  {
    if (m_zoom.Stage() != ZoomStage::Map)
    {
      GlideOut(_frame);
    }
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
    if (PaneFor(*_jump.body) != nullptr)
    {
      Glide(_frame, *_jump.body);
    }
    else
    {
      // A place without a base of the player's: selected on the map, its card shown (D177).
      if (m_zoom.Stage() != ZoomStage::Map)
      {
        GlideOut(_frame);
      }
      m_map.Select(_jump.body);
    }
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
  m_card.reset();
  m_layout = {};
  if (!_feed.Ready())
  {
    _ui.Draw().FillRect(_area, _ui.Colors().background);
    _ui.Label(_area.Inflated(-_ui.SpacingPixels()), L"The system has no view to draw yet.", _ui.Body(), _ui.Colors().mutedText);
    return result;
  }
  const CommonLogic::StarSystem& system = *_feed.system;
  // The first week starts at FIRST_WEEK_START_HOUR on its first day, the Ruler's Desk at 07:00: the
  // clock the logs write too.
  const SimDuration start = CommonLogic::RunStartSinceMonday(_feed.brief->system);
  const Frame frame{_feed, system, _feed.now.InSeconds(), _wallMilliseconds};
  // The star animates for a while after any input, and then stands still (ADR-043).
  if (!_ui.Input().empty() || !m_starAwakeUntil.has_value())
  {
    m_starAwakeUntil = _wallMilliseconds + STAR_AWAKE_MILLISECONDS;
  }

  ReadPanes(_feed, _orders, start);
  m_raids = RaidRailItems(_feed, start);
  // The opportunities the seat has heard of (D120, ADR-033), with the raids' items: the seat's, not a base's.
  std::vector<RailItem> offers = OpportunityRailItems(_feed);
  m_raids.insert(m_raids.end(), std::make_move_iterator(offers.begin()), std::make_move_iterator(offers.end()));
  // The chamberlain's hints (D118, SA.7): the seat's, read from its whole view.
  std::vector<RailItem> hints = ChamberlainRailItems(_feed, start);
  m_raids.insert(m_raids.end(), std::make_move_iterator(hints.begin()), std::make_move_iterator(hints.end()));

  // The home group: the home base's group, or, before any base, the seat's.
  if (!m_panes.empty() && m_panes.front().body.index < system.BodyCount())
  {
    m_homeGroup = system.BodyAt(m_panes.front().body).group;
  }
  else if (_feed.location.body.index < system.BodyCount())
  {
    m_homeGroup = system.BodyAt(_feed.location.body).group;
  }
  m_map.SetHome(m_homeGroup, Outposts());
  if (!m_opened && !m_panes.empty())
  {
    m_zoom.Open(m_panes.front().body);
    m_lastOutpost = m_panes.front().body;
    m_opened = true;
  }

  // What was asked between frames, now that the frame can say where things are.
  if (const std::optional<Ask> asked = std::exchange(m_asked, std::nullopt); asked.has_value())
  {
    switch (asked->kind)
    {
    case Ask::Kind::Body:
      // As a tap on its mark: selected on the map, its card shown (D177).
      if (m_zoom.Stage() != ZoomStage::Map)
      {
        GlideOut(frame);
      }
      m_map.Select(asked->body);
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
  if (before == ZoomStage::ZoomingOut && m_zoom.Stage() == ZoomStage::Map)
  {
    // The glide out ends exactly where the player left the map (M27, M29), or on the inner system
    // the first time.
    if (m_mapPose.has_value())
    {
      m_map.PlacePose(*m_mapPose);
    }
    else if (std::exchange(m_openingView, std::nullopt).has_value())
    {
      m_map.FrameHome(SystemFraming::InnerSystem);
    }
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

  // The top bar both tabs share (D175, D178): two rows on a phone or a portrait tablet.
  const bool landscape = _ui.Class() != NeuronClient::SizeClass::OneColumn && _area.Width() >= _area.Height();
  m_layout.landscape = landscape;
  const Rect bar = {_area.left, _area.top, _area.right, _area.top + TopBar::Height(_ui, !landscape)};
  const Rect content = {_area.left, bar.bottom, _area.right, _area.bottom};
  m_layout.topBar = bar;
  Pane* shown = nullptr;

  if (m_zoom.Stage() == ZoomStage::Planet)
  {
    shown = m_zoom.Subject().has_value() ? PaneFor(*m_zoom.Subject()) : nullptr;
    if (shown == nullptr)
    {
      // The outpost is no longer reported: back to the map, with no glide.
      m_zoom = SystemZoom{};
    }
  }
  if (shown != nullptr)
  {
    m_lastOutpost = shown->body;
    const BaseSnapshot rail = RailOver(shown, _feed, start);
    // The footer along the foot of the outpost too (D179), under its rail.
    const Rect footer = {content.left, content.bottom - _ui.TargetPixels() * 0.8f, content.right, content.bottom};
    // LIVE and the job being built pulse while the screen is awake, as the star moves, and rest after (D201).
    const bool awake = _wallMilliseconds < m_starAwakeUntil.value_or(_wallMilliseconds);
    shown->screen.SetPulseClock(awake ? std::optional<double>{static_cast<double>(_wallMilliseconds) / 1000.0} : std::nullopt);
    shown->screen.SetRailCollapsed(landscape && m_railCollapsed);
    const BaseScreenResult planet = shown->screen.Show(_ui, {content.left, content.top, content.right, footer.top}, rail, shown->orders);
    if (landscape)
    {
      m_railCollapsed = shown->screen.RailCollapsed();
    }
    if (planet.pulsing && awake)
    {
      result.redrawAfterWallMilliseconds =
        std::min(result.redrawAfterWallMilliseconds.value_or(STAR_FRAME_MILLISECONDS), STAR_FRAME_MILLISECONDS);
    }
    m_footerTab = ShowFooter(_ui, footer, true);
    result.queued = planet.queued;
    if (planet.jump.has_value())
    {
      Route(frame, *planet.jump, shown->body);
    }
    else if (planet.system)
    {
      GlideOut(frame);
    }
    // The clock reads to the minute, and a build's arc moves with it.
    const std::int64_t milliseconds = rail.now.InMilliseconds();
    const std::int64_t toNextMinute =
      CommonLogic::MILLISECONDS_PER_MINUTE -
      ((milliseconds % CommonLogic::MILLISECONDS_PER_MINUTE) + CommonLogic::MILLISECONDS_PER_MINUTE) % CommonLogic::MILLISECONDS_PER_MINUTE;
    result.redrawAfterSimSeconds = static_cast<double>(toNextMinute) / 1000.0;
  }
  else
  {
    ShowMap(_ui, content, frame, start, result);
  }

  // The bar last, so that its tabs read what this frame did. Its stores are the outpost's on screen,
  // or the home's.
  TopBarFacts facts;
  facts.tab = Tab();
  const Pane* stores = shown != nullptr ? shown : m_panes.empty() ? nullptr : &m_panes.front();
  if (stores != nullptr)
  {
    facts.pool = stores->snapshot.pool;
    facts.staff = StaffReading{stores->snapshot.staffNeeded, stores->snapshot.staffHoused};
  }
  // A changed figure is lit while the screen is awake, as LIVE pulses, and not after (ADR-047).
  const bool barAwake = _wallMilliseconds < m_starAwakeUntil.value_or(_wallMilliseconds);
  facts.wallSeconds = barAwake ? std::optional<double>{static_cast<double>(_wallMilliseconds) / 1000.0} : std::nullopt;
  facts.now = _feed.now;
  facts.startSinceMonday = start;
  facts.offersBriefing = m_offersBriefing;
  TopBarResult chosen = m_bar.Show(_ui, bar, facts);
  if (m_bar.Layout().flashing)
  {
    result.redrawAfterWallMilliseconds =
      std::min(result.redrawAfterWallMilliseconds.value_or(STAR_FRAME_MILLISECONDS), STAR_FRAME_MILLISECONDS);
  }
  if (const std::optional<SystemTab> footer = std::exchange(m_footerTab, std::nullopt); footer.has_value() && *footer != facts.tab)
  {
    chosen.chosen = footer;
  }
  result.briefing = result.briefing || chosen.briefing;
  if (chosen.chosen == SystemTab::SystemMap)
  {
    GlideOut(frame);
  }
  else if (chosen.chosen == SystemTab::Outpost)
  {
    const std::optional<CommonLogic::BodyId> back = m_lastOutpost.has_value() && PaneFor(*m_lastOutpost) != nullptr ? m_lastOutpost
                                                    : m_panes.empty()                                               ? std::nullopt
                                                                      : std::optional<CommonLogic::BodyId>{m_panes.front().body};
    if (back.has_value())
    {
      Glide(frame, *back);
    }
  }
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
  _ui.Draw().FillRect(_area, theme.background);
  const bool landscape = m_layout.landscape;
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();

  // Landscape: the rail a column on the right and the footer along the foot. Portrait: the rail a
  // strip along the bottom, the footer above it (D103, D178).
  const float footerHeight = target * 0.8f;
  Rect railArea;
  Rect railBar;
  Rect footer;
  Rect mapArea = _area;
  // The Operations panel is folded or open on every tab alike (ADR-047); read before the layout, since it
  // opens by itself when something new requires attention.
  const Pane* home = m_panes.empty() ? nullptr : &m_panes.front();
  const BaseSnapshot rail = RailOver(home, _frame.feed, _startSinceMonday);
  m_rail.SetCollapsed(landscape && m_railCollapsed);
  m_rail.Prepare(rail);
  const bool railAwake = _frame.wallMilliseconds < m_starAwakeUntil.value_or(_frame.wallMilliseconds);
  m_rail.SetClock(railAwake ? std::optional<double>{static_cast<double>(_frame.wallMilliseconds) / 1000.0} : std::nullopt);
  if (landscape)
  {
    footer = {_area.left, _area.bottom - footerHeight, _area.right, _area.bottom};
    railArea = {_area.right - m_rail.Width(_ui, _area.Width()), _area.top, _area.right, footer.top};
    mapArea = {_area.left, _area.top, railArea.left, footer.top};
    if (m_rail.Collapsed())
    {
      railArea.bottom = std::min(railArea.bottom, railArea.top + target * 6.0f);
    }
  }
  else
  {
    // The rail is a sheet: a bar at the foot that says how much requires attention, which opens it over
    // the lower map (D178).
    railBar = {_area.left, _area.bottom - target, _area.right, _area.bottom};
    footer = {_area.left, railBar.top - footerHeight, _area.right, railBar.top};
    mapArea = {_area.left, _area.top, _area.right, footer.top};
    railArea = {_area.left, std::max(mapArea.top, footer.top - EventRail::StripHeight(_ui)), _area.right, footer.top};
  }
  m_layout.rail = railArea;
  m_layout.footer = footer;
  m_layout.map = mapArea;

  // Where the glide has reached.
  if (const std::optional<CommonLogic::BodyId> subject = m_zoom.Subject(); subject.has_value())
  {
    const Framing close = BodyView(*subject, _frame.system, _frame.seconds);
    const double closeness = m_zoom.Closeness(_frame.wallMilliseconds);
    if (m_zoom.Stage() == ZoomStage::ZoomingIn)
    {
      const Framing from = m_glideFromBody.has_value() ? BodyView(*m_glideFromBody, _frame.system, _frame.seconds)
                                                       : MapViewAt(close, _frame.system, _frame.seconds);
      m_map.Place(ViewBetween(from, close, closeness));
    }
    else if (m_zoom.Stage() == ZoomStage::ZoomingOut)
    {
      m_map.Place(ViewBetween(MapViewAt(close, _frame.system, _frame.seconds), close, closeness));
    }
  }

  // The selected body's card, from what the seat was told (D177).
  const auto readCard = [&]
  {
    m_card.reset();
    const std::optional<CommonLogic::BodyId> selected = m_map.SelectedBody();
    if (selected.has_value() && selected->index < _frame.system.BodyCount() && m_homeGroup.has_value() && !m_zoom.Gliding())
    {
      m_card = ReadBodyCard(_frame.system, *selected, *_frame.feed.view, *_frame.feed.brief, _frame.feed.location, _frame.feed.now,
                            _frame.feed.delayScaleHundredths, *m_homeGroup, Outposts(), _startSinceMonday);
    }
  };
  readCard();

  // What is drawn over the map, laid out first so that the map leaves it alone.
  const float inset = spacing;
  const float titleHeight = landscape ? _ui.Body().emPixels * 6.2f : _ui.Body().emPixels * 3.6f;
  const float titleWidth = std::min(mapArea.Width() * (landscape ? 0.4f : 0.5f), _ui.Pixels(landscape ? 80.0 : 40.0));
  m_layout.title = {mapArea.left + inset, mapArea.top + inset, mapArea.left + inset + titleWidth, mapArea.top + inset + titleHeight};
  // Two rows: the framing menu, then zoom and recenter (D186). In landscape the menu is as wide as it
  // was beside the Tilted and Flat switch; in portrait it takes the row.
  const float controlsWidth = std::min(mapArea.Width() * (landscape ? 0.2f : 0.52f), target * (landscape ? 3.6f : 6.6f));
  const float controlRows = 2.0f;
  m_layout.controls = {mapArea.right - inset - controlsWidth, mapArea.top + inset, mapArea.right - inset,
                       mapArea.top + inset + target * controlRows + spacing * 0.5f * (controlRows - 1.0f)};
  if (landscape && m_layout.title.right > m_layout.controls.left - spacing)
  {
    m_layout.title.right = m_layout.controls.left - spacing;
  }
  else if (!landscape)
  {
    m_layout.title.right = std::min(m_layout.title.right, m_layout.controls.left - spacing);
  }
  const float legendWidth = std::max(target * 2.4f, _ui.Measure(L"Legend", BoldBody(_ui), mapArea.Width()).width + spacing * 3.0f);
  // In portrait the grid's line stands beside the legend button, not under it.
  const float gridLine = landscape ? _ui.Body().emPixels * 1.3f : 0.0f;
  const auto placeCard = [&]
  {
    m_layout.legend = {mapArea.right - inset - legendWidth, mapArea.bottom - inset - gridLine - target, mapArea.right - inset,
                       mapArea.bottom - inset - gridLine};
    m_layout.card.reset();
    if (!m_card.has_value())
    {
      return;
    }
    const float width = landscape ? std::min(_ui.Pixels(78.0), mapArea.Width() * 0.42f) : mapArea.Width() - inset * 2.0f;
    const float height = CardHeight(_ui, *m_card, width);
    m_layout.card = Rect{mapArea.left + inset, mapArea.bottom - inset - height, mapArea.left + inset + width, mapArea.bottom - inset};
    if (!landscape)
    {
      // Above the footer in portrait, with the legend above it.
      m_layout.legend.top = m_layout.card->top - spacing - target;
      m_layout.legend.bottom = m_layout.card->top - spacing;
    }
  };
  placeCard();
  if (m_send.Request().has_value())
  {
    const float width = std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), mapArea.Width() * SHEET_SHARE_OF_MAP);
    m_layout.sheet = landscape
                       ? Rect{mapArea.right - spacing - width, mapArea.top + spacing, mapArea.right - spacing, mapArea.bottom - spacing}
                       : mapArea.Inflated(-spacing * 0.5f);
  }
  std::vector<Rect> covered = {m_layout.title,
                               m_layout.controls,
                               {m_layout.legend.left, m_layout.legend.top, m_layout.legend.right, m_layout.legend.bottom + gridLine}};
  if (!landscape)
  {
    // In portrait the scale's line stands beside the legend button, across the foot of the map.
    covered.push_back({mapArea.left, m_layout.legend.top, m_layout.legend.left, m_layout.legend.bottom});
  }
  if (m_layout.card.has_value())
  {
    covered.push_back(*m_layout.card);
  }
  if (m_layout.sheet.has_value())
  {
    covered.push_back(*m_layout.sheet);
  }
  const bool railSheet = !landscape && m_railOpen;
  if (railSheet)
  {
    covered.push_back(railArea);
  }
  if (_ui.PopoverOpen(FRAMING_POPOVER))
  {
    covered.push_back({m_layout.controls.left, m_layout.controls.top, m_layout.controls.right, m_layout.controls.bottom + target * 3.0f});
  }
  m_map.SetCovered(std::move(covered));

  // Under a sheet that covers it, the map is neither drawn nor touched.
  const std::optional<CommonLogic::BodyId> before = m_card.has_value() ? std::optional<CommonLogic::BodyId>{m_card->body} : std::nullopt;
  if (!m_layout.sheet.has_value() || landscape)
  {
    SeatFeed feed = _frame.feed;
    feed.startSinceMonday = _startSinceMonday;
    const std::int64_t awakeUntil = m_starAwakeUntil.value_or(_frame.wallMilliseconds);
    m_map.SetStarClock(static_cast<double>(std::min(_frame.wallMilliseconds, awakeUntil)) / 1000.0);
    m_map.SetClock(_frame.wallMilliseconds);
    const MapResult map = m_map.Show(_ui, mapArea, feed);
    _result.redrawAfterSimSeconds = map.redrawAfterSimSeconds;
    if (map.moving)
    {
      // A frame each GLIDE_FRAME_MILLISECONDS while the view eases (M34).
      _result.redrawAfterWallMilliseconds =
        std::min(_result.redrawAfterWallMilliseconds.value_or(GLIDE_FRAME_MILLISECONDS), GLIDE_FRAME_MILLISECONDS);
    }
    if (map.starShown && _frame.wallMilliseconds < awakeUntil)
    {
      _result.redrawAfterWallMilliseconds =
        std::min(_result.redrawAfterWallMilliseconds.value_or(STAR_FRAME_MILLISECONDS), STAR_FRAME_MILLISECONDS);
    }
    // A second tap on the selected base views it, as "View base" does (D177).
    if (map.chosen.has_value() && map.chosen->kind == MapSubject::Kind::Body && before.has_value() && map.chosen->index == before->index &&
        PaneFor(*before) != nullptr)
    {
      Glide(_frame, *before);
    }
  }
  // A tap on the map may have selected another body, or none: the card follows it in the same frame.
  if (m_map.SelectedBody() != before)
  {
    readCard();
    placeCard();
  }
  // Escape puts the card away, once it has closed a popover or given the focus back to the map (D202).
  if (_ui.EscapePressed() && m_card.has_value() && !m_send.Request().has_value())
  {
    m_map.Select(std::nullopt);
  }

  ShowTitle(_ui, m_layout.title, _frame);
  ShowControls(_ui, m_layout.controls);
  if (_ui.Button(NeuronClient::MakeId("system-legend"), m_layout.legend, L"Legend", NeuronClient::Emphasis::Secondary))
  {
    m_map.OpenLegend(m_layout.legend);
  }
  {
    // What a centimetre is at the middle of the view, under the legend button: the grid is gone (2.18).
    TextStyle grid = _ui.Body();
    grid.emPixels *= 0.72f;
    grid.singleLine = true;
    grid.align = NeuronClient::TextAlign::Trailing;
    std::wstring text = m_map.ScaleLabel();
    std::ranges::transform(text, text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
    const float width = std::min(mapArea.Width() - inset * 2.0f, _ui.Pixels(90.0));
    if (landscape)
    {
      _ui.LabelLine(
        {m_layout.legend.right - width, m_layout.legend.bottom + spacing * 0.3f, m_layout.legend.right, m_layout.legend.bottom + gridLine},
        text, grid, theme.mutedText);
    }
    else
    {
      const float height = _ui.Measure(L"0", grid, width).height;
      const float middle = m_layout.legend.Center().y;
      _ui.LabelLine({mapArea.left + inset, middle - height * 0.5f, m_layout.legend.left - spacing, middle + height * 0.5f}, text, grid,
                    theme.mutedText);
    }
  }
  if (m_card.has_value() && m_layout.card.has_value())
  {
    ShowCard(_ui, *m_layout.card, _frame, *m_card);
  }
  if (m_viewBase && m_card.has_value())
  {
    Glide(_frame, m_card->body);
  }
  m_viewBase = false;
  if (m_layout.sheet.has_value())
  {
    ShowSend(_ui, *m_layout.sheet, _frame, _startSinceMonday, _result);
  }

  if (landscape || railSheet)
  {
    if (const std::optional<RailJump> jump = m_rail.Show(_ui, railArea, rail, landscape ? RailForm::Column : RailForm::Strip);
        jump.has_value())
    {
      m_railOpen = false;
      Route(_frame, *jump, home != nullptr ? std::optional<CommonLogic::BodyId>{home->body} : std::nullopt);
    }
    if (landscape)
    {
      m_railCollapsed = m_rail.Collapsed();
    }
    if (m_rail.Marking())
    {
      _result.redrawAfterWallMilliseconds =
        std::min(_result.redrawAfterWallMilliseconds.value_or(STAR_FRAME_MILLISECONDS), STAR_FRAME_MILLISECONDS);
    }
  }
  if (!landscape)
  {
    // The sheet's bar: what requires attention, counted as the panel's header counts it (D208), and which
    // way it opens.
    const std::vector<RailCard> cards = RailCards(rail);
    const std::size_t attention = AttentionCount(cards);
    const std::wstring word = std::format(L"OPERATIONS · {}   {}", AttentionText(attention), m_railOpen ? L"▾" : L"▴");
    m_layout.rail = railSheet ? Rect{railArea.left, railArea.top, railBar.right, railBar.bottom} : railBar;
    if (_ui.Button(NeuronClient::MakeId("system-rail-sheet"), railBar, word,
                   attention > 0 ? NeuronClient::Emphasis::Secondary : NeuronClient::Emphasis::Quiet))
    {
      m_railOpen = !m_railOpen;
    }
  }
  m_footerTab = ShowFooter(_ui, footer, false);
}

void SystemScreen::ShowTitle(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const bool large = m_layout.landscape;
  TextStyle small = _ui.Body();
  small.emPixels *= 0.72f;
  small.weight = NeuronClient::FontWeight::Bold;
  small.singleLine = true;
  TextStyle title = _ui.Body();
  title.emPixels *= large ? 3.4f : 1.9f;
  title.weight = NeuronClient::FontWeight::Bold;
  title.singleLine = true;
  TextStyle line = _ui.Body();
  line.singleLine = true;

  // Where the map is: the home group, then what this view is for; the system's name; what it is.
  std::wstring crumb = L"NAVIGATION";
  if (m_homeGroup.has_value())
  {
    crumb = Widen(_frame.system.GroupAt(*m_homeGroup).name) + L" / NAVIGATION";
  }
  std::ranges::transform(crumb, crumb.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
  const bool valen = CommonLogic::IsValen(_frame.feed.brief->system);
  const std::wstring name = valen ? L"VALEN" : L"ARDEN";
  float y = _area.top;
  const float smallHeight = _ui.Measure(L"0", small, _area.Width()).height;
  const float bar = smallHeight * 1.2f;
  _ui.Draw().FillRect({_area.left, y + smallHeight * 0.45f, _area.left + bar, y + smallHeight * 0.6f}, theme.needs);
  _ui.LabelLine({_area.left + bar + smallHeight * 0.5f, y, _area.right, y + smallHeight}, crumb, small, theme.mutedText);
  y += smallHeight * 1.2f;
  const float titleHeight = _ui.Measure(name, title, _area.Width()).height;
  _ui.LabelLine({_area.left, y, _area.right, y + titleHeight}, name, title, theme.text);
  y += titleHeight;
  if (large)
  {
    _ui.LabelLine({_area.left, y, _area.right, _area.bottom}, L"System map", line, theme.text);
  }
}

void SystemScreen::ShowControls(NeuronClient::Ui& _ui, const Rect& _area)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const float half = spacing * 0.25f;
  // The first row: the framing menu (D178, D200). The tilt is a gesture, and recenter levels it (2.18).
  const Rect menu = {_area.left, _area.top, _area.right, _area.top + target};
  const std::optional<SystemFraming> view = m_map.ShownFraming();
  const std::wstring menuWord = !view.has_value()                     ? L"Free view ▾"
                                : *view == SystemFraming::FullSystem  ? L"Full system ▾"
                                : *view == SystemFraming::InnerSystem ? L"Inner system ▾"
                                                                      : L"Home group ▾";
  if (_ui.Button(NeuronClient::MakeId("system-framing"), menu, menuWord, NeuronClient::Emphasis::Secondary))
  {
    _ui.OpenPopover(FRAMING_POPOVER);
  }
  const float rowStep = target + spacing * 0.5f;
  const float menuWidth = std::max(menu.Width(), target * 4.0f);
  _ui.Popover(
    FRAMING_POPOVER, menu, {menuWidth, rowStep * 3.0f},
    [&](NeuronClient::Ui& _inner, const Rect& _content)
    {
      const std::array<std::pair<std::wstring_view, SystemFraming>, 3> options = {std::pair{L"Full system", SystemFraming::FullSystem},
                                                                                  std::pair{L"Inner system", SystemFraming::InnerSystem},
                                                                                  std::pair{L"Home group", SystemFraming::HomeGroup}};
      for (std::size_t index = 0; index < options.size(); ++index)
      {
        const float top = _content.top + rowStep * static_cast<float>(index);
        if (_inner.Button(NeuronClient::MakeId("system-framing-option", index), {_content.left, top, _content.right, top + target},
                          options[index].first, NeuronClient::Emphasis::Quiet))
        {
          m_map.FrameHome(options[index].second);
          _inner.ClosePopover();
        }
      }
    });

  // The second row, at the right: zoom in, zoom out, and recenter.
  const float side = target;
  const float rowTop = menu.bottom + spacing * 0.5f;
  const Rect recenter = {_area.right - side, rowTop, _area.right, rowTop + side};
  const Rect zoomOut = {recenter.left - side - half, rowTop, recenter.left - half, rowTop + side};
  const Rect zoomIn = {zoomOut.left - side - half, rowTop, zoomOut.left - half, rowTop + side};
  if (_ui.Button(NeuronClient::MakeId("system-zoom-in"), zoomIn, L"+", NeuronClient::Emphasis::Secondary))
  {
    m_map.ZoomStep(true);
  }
  if (_ui.Button(NeuronClient::MakeId("system-zoom-out"), zoomOut, L"−", NeuronClient::Emphasis::Secondary))
  {
    m_map.ZoomStep(false);
  }
  if (_ui.Button(NeuronClient::MakeId("system-recenter"), recenter, L"", NeuronClient::Emphasis::Secondary))
  {
    m_map.Recenter();
  }
  // Recenter: a ring with a dot and four ticks.
  const NeuronClient::Point at = recenter.Center();
  const float ring = side * 0.18f;
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.StrokeCircle(at, ring, 1.5f, theme.text);
  draw.FillCircle(at, 1.5f, theme.text);
  draw.Line({at.x - ring * 1.7f, at.y}, {at.x - ring * 0.6f, at.y}, 1.5f, theme.text);
  draw.Line({at.x + ring * 0.6f, at.y}, {at.x + ring * 1.7f, at.y}, 1.5f, theme.text);
  draw.Line({at.x, at.y - ring * 1.7f}, {at.x, at.y - ring * 0.6f}, 1.5f, theme.text);
  draw.Line({at.x, at.y + ring * 0.6f}, {at.x, at.y + ring * 1.7f}, 1.5f, theme.text);
}

float SystemScreen::CardHeight(const NeuronClient::Ui& _ui, const BodyCard& _card, float _width) const
{
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float line = _ui.Measure(L"0", _ui.Body(), _width).height;
  if (!m_layout.landscape)
  {
    // Portrait: the name and the age on one row, what it is, and the distance and light on one line.
    const bool actions = _card.hasBase || (_card.canSend && !m_panes.empty());
    return padding * 2.0f + line * 1.4f + line * 2.0f + (_card.sitesLine.empty() ? 0.0f : line) +
           (actions ? padding * 0.5f + _ui.TargetPixels() : 0.0f);
  }
  float height = padding * 2.0f + line * 0.9f /* LAST REPORT */ + line * 1.9f /* the name */ + line /* the kind */ + padding + line * 0.9f +
                 line /* distance and light */;
  if (!_card.sitesLine.empty())
  {
    height += padding * 0.5f + line * 1.6f; // what the survey found, two small lines
  }
  const bool actions = _card.hasBase || (_card.canSend && !m_panes.empty());
  if (actions)
  {
    height += padding + _ui.TargetPixels() + padding * 0.5f;
  }
  else if (_card.isFar)
  {
    height +=
      padding * 0.5f +
      _ui.Measure(L"Far place: shown as last reported. You can look, not act, until stage B.", _ui.Body(), _width - padding * 2.0f).height;
  }
  return height;
}

void SystemScreen::ShowCard(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, const BodyCard& _card)
{
  static_cast<void>(_frame);
  const NeuronClient::Theme& theme = _ui.Colors();
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.FillRect(_area, theme.panel.WithAlpha(0.94f));
  draw.StrokeRect(_area, theme.mutedText.WithAlpha(0.3f), 1.0f);
  const Rect inner = _area.Inflated(-padding);
  TextStyle small = _ui.Body();
  small.emPixels *= 0.72f;
  small.weight = NeuronClient::FontWeight::Bold;
  small.singleLine = true;
  TextStyle smallRight = small;
  smallRight.align = NeuronClient::TextAlign::Trailing;
  TextStyle name = _ui.Body();
  name.emPixels *= 1.6f;
  name.weight = NeuronClient::FontWeight::Bold;
  name.singleLine = true;
  TextStyle regular = _ui.Body();
  regular.singleLine = true;
  const float line = _ui.Measure(L"0", _ui.Body(), inner.Width()).height;
  const auto upper = [](std::wstring _text)
  {
    std::ranges::transform(_text, _text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
    return _text;
  };

  float y = inner.top;
  const bool send = _card.canSend && !m_panes.empty();
  // The card's View base is the screen's one Primary, until the send sheet opens beside it (Interface.md 3.3).
  const NeuronClient::Emphasis viewBase =
    m_send.Request().has_value() ? NeuronClient::Emphasis::Secondary : NeuronClient::Emphasis::Primary;
  if (!m_layout.landscape)
  {
    TextStyle compactName = name;
    compactName.emPixels = _ui.Body().emPixels * 1.25f;
    _ui.LabelLine({inner.left, y, inner.right, y + line * 1.4f}, upper(_card.name), compactName,
                  _card.isFar ? theme.mutedText : theme.text);
    _ui.LabelLine({inner.left, y, inner.right, y + line * 1.4f}, upper(_card.report), smallRight,
                  _card.live ? theme.accent : theme.mutedText);
    y += line * 1.4f;
    _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.isFar ? _card.kind + L" · inspect only" : _card.kind, regular,
                  theme.mutedText);
    y += line;
    _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.distance + L" · " + _card.light + L" light", regular, theme.text);
    y += line;
    if (!_card.sitesLine.empty())
    {
      _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.sitesLine, regular, theme.mutedText);
      y += line;
    }
    y += padding * 0.5f;
    const float gap = padding * 0.5f;
    const float split = _card.hasBase && send ? inner.left + inner.Width() * 0.45f : inner.right;
    if (_card.hasBase && _ui.Button(NeuronClient::MakeId("card-view-base"), {inner.left, y, split - (send ? gap * 0.5f : 0.0f), y + target},
                                    L"View base ↗", viewBase))
    {
      m_viewBase = true;
    }
    if (send && _ui.Button(NeuronClient::MakeId("card-send"), {_card.hasBase ? split + gap * 0.5f : inner.left, y, inner.right, y + target},
                           L"Send a ship here", NeuronClient::Emphasis::Secondary))
    {
      m_send.Open({std::nullopt, _card.body});
    }
    return;
  }
  _ui.LabelLine({inner.left, y, inner.right, y + line * 0.9f}, L"LAST REPORT", small, theme.mutedText);
  _ui.LabelLine({inner.left, y, inner.right, y + line * 0.9f}, upper(_card.report), smallRight,
                _card.live ? theme.accent : theme.mutedText);
  y += line * 0.9f;
  _ui.LabelLine({inner.left, y, inner.right, y + line * 1.9f}, upper(_card.name), name, _card.isFar ? theme.mutedText : theme.text);
  y += line * 1.9f;
  _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.kind, regular, theme.mutedText);
  y += line + padding * 0.5f;
  draw.FillRect({inner.left, y, inner.right, y + 1.0f}, theme.mutedText.WithAlpha(0.25f));
  y += padding * 0.5f;
  const float column = inner.Width() * 0.5f;
  _ui.LabelLine({inner.left, y, inner.left + column, y + line * 0.9f}, L"DISTANCE", small, theme.mutedText);
  _ui.LabelLine({inner.left + column, y, inner.right, y + line * 0.9f}, L"LIGHT DELAY", small, theme.mutedText);
  y += line * 0.9f;
  _ui.LabelLine({inner.left, y, inner.left + column, y + line}, _card.distance, regular, theme.text);
  _ui.LabelLine({inner.left + column, y, inner.right, y + line}, _card.light, regular, theme.text);
  y += line;
  if (!_card.sitesLine.empty())
  {
    // What the survey found, as a compact block under the distance (ADR-040).
    TextStyle note = regular;
    note.emPixels *= 0.8f;
    y += padding * 0.5f;
    _ui.LabelLine({inner.left, y, inner.right, y + line * 0.8f}, _card.sitesLine, note, theme.text);
    y += line * 0.8f;
    _ui.LabelLine({inner.left, y, inner.right, y + line * 0.8f}, _card.surveyLine, note, theme.mutedText);
    y += line * 0.8f;
  }
  y += padding;

  if (_card.hasBase || send)
  {
    const float gap = padding * 0.5f;
    Rect first = {inner.left, y, inner.right, y + target};
    Rect second = first;
    if (_card.hasBase && send)
    {
      first.right = inner.left + inner.Width() * 0.45f - gap * 0.5f;
      second = {first.right + gap, y, inner.right, y + target};
    }
    if (_card.hasBase && _ui.Button(NeuronClient::MakeId("card-view-base"), first, L"View base ↗", viewBase))
    {
      m_viewBase = true;
    }
    if (send && _ui.Button(NeuronClient::MakeId("card-send"), _card.hasBase ? second : first, L"Send a ship here",
                           NeuronClient::Emphasis::Secondary))
    {
      m_send.Open({std::nullopt, _card.body});
    }
  }
  else if (_card.isFar)
  {
    _ui.Label({inner.left, y - padding * 0.5f, inner.right, inner.bottom},
              L"Far place: shown as last reported. You can look, not act, until stage B.", _ui.Body(), theme.mutedText);
  }
}

void SystemScreen::ShowSend(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, SimDuration _startSinceMonday,
                            SystemScreenResult& _result)
{
  const std::optional<SendRequest> sending = m_send.Request();
  if (!sending.has_value())
  {
    return;
  }
  // D166: the send sheet on this body. Every base's docked ships are offered, and each is sent through
  // the orders of the base that holds it.
  std::vector<SendOption> options;
  for (const Pane& pane : m_panes)
  {
    const std::vector<SendOption> own = pane.orders.SendOptions(*sending);
    options.insert(options.end(), own.begin(), own.end());
  }
  BaseSnapshot shown;
  shown.now = _frame.feed.now;
  shown.startSinceMonday = _startSinceMonday;
  const SendSheetResult sheet = m_send.Show(_ui, _area, shown, options);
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

std::optional<SystemTab> SystemScreen::ShowFooter(NeuronClient::Ui& _ui, const Rect& _area, bool _outpost)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.FillRect(_area, theme.background);
  draw.FillRect({_area.left, _area.top, _area.right, _area.top + 1.0f}, theme.mutedText.WithAlpha(0.22f));
  TextStyle small = _ui.Body();
  small.emPixels *= 0.8f;
  small.singleLine = true;
  const float height = _ui.Measure(L"0", small, _area.Width()).height;
  const float middle = _area.Center().y;
  // What a touch does, at the left; on a keyboard, the tabs' keys in the middle.
  const float icon = height * 0.8f;
  const NeuronClient::Point at = {_area.left + spacing + icon * 0.5f, middle};
  draw.StrokeCircle(at, icon * 0.45f, 1.2f, theme.mutedText);
  draw.FillCircle(at, icon * 0.15f, theme.mutedText);
  const bool phone = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  const std::wstring hint = _outpost             ? (phone ? L"Tap a site to build" : L"Select a site to manage construction")
                            : phone              ? L"Tap a body · drag to pan"
                            : m_card.has_value() ? L"Tap the map to put the card away · Drag to pan"
                                                 : L"Select a body to inspect · Drag to pan";
  _ui.LabelLine({_area.left + spacing * 1.5f + icon, middle - height * 0.5f, phone ? _area.right - spacing : _area.Center().x - spacing,
                 middle + height * 0.5f},
                hint, small, theme.mutedText);
  if (phone)
  {
    return std::nullopt;
  }
  std::optional<SystemTab> chosen;
  float x = _area.Center().x;
  for (const auto& [key, word] : std::array{std::pair{L"1", L"Outpost"}, std::pair{L"2", L"System map"}})
  {
    const float keyWidth = height * 1.1f;
    const Rect box = {x, middle - height * 0.6f, x + keyWidth, middle + height * 0.6f};
    draw.StrokeRect(box, theme.mutedText.WithAlpha(0.6f), 1.0f);
    TextStyle centered = small;
    centered.align = NeuronClient::TextAlign::Center;
    _ui.LabelLine(box, key, centered, theme.mutedText);
    x = box.right + spacing * 0.5f;
    const float wordWidth = _ui.Measure(word, small, _area.Width()).width + 2.0f;
    _ui.LabelLine({x, middle - height * 0.5f, x + wordWidth, middle + height * 0.5f}, word, small, theme.mutedText);
    const SystemTab tab = key[0] == L'1' ? SystemTab::Outpost : SystemTab::SystemMap;
    if (_ui.Area(NeuronClient::MakeId("system-footer-tab", static_cast<std::size_t>(tab)),
                 {box.left, _area.top, x + wordWidth, _area.bottom}))
    {
      chosen = tab;
    }
    x += wordWidth + spacing * 1.5f;
  }
  return chosen;
}

} // namespace GameApp
