#include "pch.h"

#include "SystemScreen.h"

#include "ChamberlainRail.h"
#include "Cues.h"
#include "DesignTokens.h"
#include "EventRail.h"
#include "FirstReport.h"
#include "OpportunityRail.h"
#include "OutcomeRail.h"
#include "RaidHours.h"
#include "RaidRail.h"
#include "RequestRail.h"
#include "LightDelay.h"
#include "RunLog.h"
#include "SeatReading.h"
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
#include <span>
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

/// While a glide is under way, the next frame is due this soon, in wall milliseconds: about 60 a second.
constexpr std::int64_t GLIDE_FRAME_MILLISECONDS = 16;

constexpr double SHEET_WIDTH_MILLIMETERS = 105.0;
constexpr float SHEET_SHARE_OF_MAP = 0.58f;
constexpr double CARD_PADDING_MILLIMETERS = 3.0;
/// The cluster's targets stand this far apart: + and − do opposite things (Game/System-Map.md 2.19, M47). An
/// assumption until the touch run.
constexpr double CLUSTER_GAP_MILLIMETERS = 1.5;
constexpr std::wstring_view LIGHT_WORD = L"Light"; // the light layer's button (M56)
/// A focus ring on the map has a keyline of the ground this wide outside it (M52); the ring itself
/// stands this far outside what it rings and is as wide, as Ui draws it.
constexpr double FOCUS_KEYLINE_MILLIMETERS = 0.3;
constexpr float FOOTER_KEY_SHARE = 0.85f; // the footer's key hints, as a share of its hint's size (D313)
constexpr float FOCUS_RING_OUTSET_PIXELS = 4.0f;
constexpr double READOUT_BAR_MILLIMETERS = 1.6; // the bar's row, between its two lines (M48)
/// What is drawn over the map's world is backed by the world labels' ground (M48).
constexpr float WORLD_LABEL_BACKING_ALPHA = 0.82f;
constexpr NeuronClient::WidgetId MEMBERS_POPOVER = NeuronClient::MakeId("card-members");

[[nodiscard]] TextStyle BoldBody(const NeuronClient::Ui& _ui)
{
  return {_ui.Body().emPixels, NeuronClient::FontWeight::Bold, NeuronClient::TextAlign::Leading, true};
}

/// The cluster's long side (M47): _count targets, a gap between each two.
[[nodiscard]] float ClusterLength(const NeuronClient::Ui& _ui, int _count)
{
  return _ui.TargetPixels() * static_cast<float>(_count) + _ui.Pixels(CLUSTER_GAP_MILLIMETERS) * static_cast<float>(_count - 1);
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

/// Wider than any line, so that a measure does not wrap.
constexpr float UNWRAPPED_PIXELS = 1.0e7f;

/// What the expedition lacks, in words (C-03): "Short 19 propellant.", "Short 12 materials and 19 propellant.".
[[nodiscard]] std::wstring ShortText(std::int64_t _materialsTenths, std::int64_t _propellantTenths)
{
  std::wstring text = L"Short ";
  if (_materialsTenths > 0)
  {
    text += UnitsText(_materialsTenths) + L" materials";
  }
  if (_materialsTenths > 0 && _propellantTenths > 0)
  {
    text += L" and ";
  }
  if (_propellantTenths > 0)
  {
    text += UnitsText(_propellantTenths) + L" propellant";
  }
  return text + L".";
}

} // namespace

SystemScreen::Pane* SystemScreen::PaneFor(CommonLogic::BodyId _body) noexcept
{
  const auto found = std::ranges::find(m_panes, _body, &Pane::body);
  if (found != m_panes.end())
  {
    return &*found;
  }
  // A body a settler founds on has its planet screen too, dark (C-20).
  const auto founding = std::ranges::find(m_foundings, _body, &Pane::body);
  return founding != m_foundings.end() ? &*founding : nullptr;
}

const BaseScreen* SystemScreen::PlanetScreen(CommonLogic::BodyId _body) const noexcept
{
  const auto found = std::ranges::find(m_panes, _body, &Pane::body);
  if (found != m_panes.end())
  {
    return &found->screen;
  }
  const auto founding = std::ranges::find(m_foundings, _body, &Pane::body);
  return founding != m_foundings.end() ? &founding->screen : nullptr;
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

void SystemScreen::ForgetRun() noexcept
{
  m_panes.clear();
  m_raids.clear();
  m_card.reset();
  m_asked.reset();
  m_pendingJump.reset();
  m_lastOutpost.reset();
  m_noticeAt.reset();
  m_refusals.clear();
  m_queuedOrder.reset();
  m_submitted.reset();
  m_readOrders = false;
  m_stripCollapsed = false;
  m_railOpen = false;
  m_railCollapsed = false;
  m_storeBody.reset();
  m_rail = {};
  m_bar = {};
  m_homeGroup.reset();
  m_chronicle.Close();
  m_readAbsence.reset();
  m_opened = false;
}

void SystemScreen::ReadPanes(const SeatFeed& _feed, const SeatOrders& _orders, SimDuration _startSinceMonday)
{
  const CommonLogic::StarSystem& system = *_feed.system;
  std::size_t index = 0;
  // The first outpost is the home base; one in a region other than its region is a governed colony's
  // (SB.3), whose builds are its governor's (D101).
  const std::span<const CommonLogic::OutpostReading> outposts = _feed.view->Outposts();
  const std::optional<CommonLogic::PlaceId> homeRegion =
    outposts.empty() ? std::nullopt : std::optional<CommonLogic::PlaceId>{outposts.front().report.region};
  for (const CommonLogic::OutpostReading& reading : outposts)
  {
    const CommonLogic::BodyId body = reading.report.body;
    Pane* pane = PaneFor(body);
    if (pane == nullptr)
    {
      pane = &m_panes.emplace_back(Pane{body, BaseFeed{}, BaseScreen{body}, BaseSnapshot{}, BaseOrders{}});
    }
    pane->screen.OfferSystem(true);
    pane->screen.SetStation(m_station);
    // The outpost's body is lit from the star exactly as the map lights it (D189, D193): the world's
    // direction from it to the star, seen through the map's tilt and turn.
    if (body.index < system.BodyCount())
    {
      const NeuronClient::ViewVector light = m_map.LightAt(system.BodyPositionAt(body, _feed.now.InSeconds()));
      pane->screen.FaceStar(static_cast<float>(light.right), static_cast<float>(light.up), static_cast<float>(light.toward));
    }
    std::wstring place = L"Outpost";
    const bool governed = reading.report.region != homeRegion;
    std::wstring placeLine = index == 0 ? L"Home base" : governed ? L"Colony" : L"Base";
    if (body.index < system.BodyCount())
    {
      place = Widen(system.BodyAt(body).name);
      placeLine += L" · " + Widen(system.GroupAt(system.BodyAt(body).group).name);
    }
    // A colony is named as the seat's brief names its region, once the seat has heard of it (C-43).
    if (const CommonLogic::BriefRegion* region = governed ? FindRegion(*_feed.brief, reading.report.region) : nullptr; region != nullptr)
    {
      place = Widen(region->name);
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
    pane->feed.SetNames({place, placeLine, std::move(nearby), _startSinceMonday, _feed.system, _feed.view, governed,
                         homeRegion.value_or(CommonLogic::PlaceId{})});
    pane->feed.Read(reading.report, reading.received);
    pane->feed.ReadOrders(_feed.view->Orders());
    pane->feed.ReadResearch(_feed.view->Research());
    pane->snapshot = pane->feed.Snapshot(_feed.now);
    pane->snapshot.home = index == 0;
    ReadRaid(_feed, body, pane->snapshot);
    pane->snapshot.inbound = InboundRaidsAt(_feed, body);
    ReadTrader(_feed, pane->snapshot.home, pane->snapshot);
    pane->snapshot.seatDocked = !_feed.location.flight.has_value() && _feed.location.body == body;
    if (body.index < system.BodyCount() && system.BodyAt(body).radiusKilometers > 0.0)
    {
      pane->snapshot.bodyRadiusMeters = system.BodyAt(body).radiusKilometers * 1'000.0;
    }
    if (body.index < system.BodyCount())
    {
      pane->snapshot.group = Widen(system.GroupAt(system.BodyAt(body).group).name);
    }
    // What a hint prompted (C-01, D280): all the planet screen on show sends from a sheet the hint
    // opened; the plan sent from the planet screen a hint's Place jump glided to; and a ship sent to the
    // body a hint's Place jump selected.
    const bool shown = m_zoom.Stage() == ZoomStage::Outpost && m_zoom.Subject() == body;
    const bool planet = shown && m_hintPlanet == body;
    const std::optional<CommonLogic::BodyId> selected = m_hintBody;
    SeatOrders orders = _orders;
    if (shown && pane->screen.HintPrompts())
    {
      orders = PromptedByHint(_orders);
    }
    else if (planet || selected.has_value())
    {
      orders =
        PromptedByHint(_orders,
                       [planet, selected](const CommonLogic::OrderRequest& _request)
                       {
                         return (planet && _request.kind == CommonLogic::OrderKind::SetPlan) ||
                                (selected.has_value() && _request.kind == CommonLogic::OrderKind::SendShip && _request.site == *selected);
                       });
    }
    pane->orders = pane->feed.Orders(orders, _feed.now);
    AddAnswerOrders(pane->orders, _feed, orders, _startSinceMonday);
    AddOpportunityOrders(pane->orders, _feed, orders, _startSinceMonday);
    AddRequestOrders(pane->orders, _feed, orders, _startSinceMonday, pane->feed.Report());
    ++index;
  }

  // A settler founding where no outpost stands yet (C-20): its body's planet screen shows the station dark, Command 1
  // alone, the frame's bar and rail, and when the founding ends, and nothing can be ordered there. Client side only.
  std::vector<std::pair<CommonLogic::BodyId, CommonLogic::SimTime>> founding;
  for (const CommonLogic::OutpostReading& reading : outposts)
  {
    for (const CommonLogic::ShipReport& ship : reading.report.fleet)
    {
      if (ship.status == CommonLogic::ShipStatus::Founding && ship.ends.has_value() && ship.body.index < system.BodyCount() &&
          std::ranges::find(m_panes, ship.body, &Pane::body) == m_panes.end())
      {
        founding.emplace_back(ship.body, *ship.ends);
      }
    }
  }
  std::erase_if(
    m_foundings, [&](const Pane& _pane)
    { return std::ranges::find(founding, _pane.body, &std::pair<CommonLogic::BodyId, CommonLogic::SimTime>::first) == founding.end(); });
  for (const auto& [body, ends] : founding)
  {
    Pane* pane = nullptr;
    if (const auto found = std::ranges::find(m_foundings, body, &Pane::body); found != m_foundings.end())
    {
      pane = &*found;
    }
    else
    {
      pane = &m_foundings.emplace_back(Pane{body, BaseFeed{}, BaseScreen{body}, BaseSnapshot{}, BaseOrders{}});
    }
    pane->screen.OfferSystem(true);
    pane->screen.SetStation(m_station);
    const NeuronClient::ViewVector light = m_map.LightAt(system.BodyPositionAt(body, _feed.now.InSeconds()));
    pane->screen.FaceStar(static_cast<float>(light.right), static_cast<float>(light.up), static_cast<float>(light.toward));
    BaseSnapshot& snapshot = pane->snapshot;
    snapshot = BaseSnapshot{};
    snapshot.place = Widen(system.BodyAt(body).name);
    snapshot.group = Widen(system.GroupAt(system.BodyAt(body).group).name);
    snapshot.placeLine = L"Founding · " + snapshot.group;
    snapshot.now = _feed.now;
    snapshot.startSinceMonday = _startSinceMonday;
    snapshot.sites = {BaseSite{ModuleKind::Command, 1}};
    snapshot.foundingEnds = ends;
    if (system.BodyAt(body).radiusKilometers > 0.0)
    {
      snapshot.bodyRadiusMeters = system.BodyAt(body).radiusKilometers * 1'000.0;
    }
    pane->orders = BaseOrders{};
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
      build.title = ModuleLevelName(entry.kind, entry.level) + L" ends";
      build.detail = entry.UnderWay() ? std::wstring(L"Building now.") : std::wstring(L"Queued.");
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

  // The next news takes the ships' landings and a colony's first report too (D50, C-03), from every
  // base, the one on screen included, and on the map, where none is.
  rail.due.clear();
  std::vector<CommonLogic::BodyId> founding;
  for (const Pane& pane : m_panes)
  {
    for (const BaseShip& ship : pane.snapshot.ships)
    {
      if (ship.status == CommonLogic::ShipStatus::Flying && ship.ends.has_value() && _feed.Ready())
      {
        // The news of a landing can reach the seat once the light from there has: the next news is when
        // it is heard, not when the ship lands (D50); the map's tag keeps the landing hour.
        const CommonLogic::SeatLink link{_feed.location, ship.to, _feed.delayScaleHundredths};
        RailItem landing;
        landing.section = RailSection::ComingUp;
        landing.title = std::format(L"{} at {}", ShipLabel(ship.kind), ship.toPlace);
        landing.at = link.Heard(*_feed.system, ship.to, *ship.ends);
        landing.jump = {RailJump::Kind::Place, 0, ship.to};
        rail.due.push_back(std::move(landing));
      }
      if ((ship.status == CommonLogic::ShipStatus::Founding) ||
          (ship.status == CommonLogic::ShipStatus::Flying && ship.errand == CommonLogic::ShipErrand::Found))
      {
        founding.push_back(ship.status == CommonLogic::ShipStatus::Founding ? ship.body : ship.to);
      }
    }
  }
  // A settler's send the seat recorded, whose ship its base's report no longer shows.
  if (_feed.view != nullptr)
  {
    for (const CommonLogic::OrderRecord& record : _feed.view->Orders())
    {
      if (record.order.kind == CommonLogic::OrderKind::SendShip && record.order.errand == CommonLogic::ShipErrand::Found)
      {
        founding.push_back(record.order.site);
      }
    }
  }
  std::ranges::sort(founding, {}, &CommonLogic::BodyId::index);
  const auto [unique, end] = std::ranges::unique(founding);
  founding.erase(unique, end);
  for (const CommonLogic::BodyId body : founding)
  {
    if (const std::optional<SimTime> heard = FirstReportAt(_feed, body); heard.has_value() && body.index < _feed.system->BodyCount())
    {
      RailItem report;
      report.section = RailSection::ComingUp;
      report.title = Widen(_feed.system->BodyAt(body).name) + L"'s first report";
      report.at = heard;
      report.jump = {RailJump::Kind::Place, 0, body};
      rail.due.push_back(std::move(report));
    }
  }

  // The charter's expedition: what it still lacks, while its settler waits at home for the goods, and no
  // date, since no rule gives one (C-03, D49).
  if (_feed.Ready())
  {
    if (const std::optional<CommonLogic::ExpeditionShort> expedition =
          CommonLogic::ExpeditionShortAt(*_feed.view, *_feed.system, _feed.now);
        expedition.has_value() && expedition->to.index < _feed.system->BodyCount())
    {
      RailItem card;
      card.section = RailSection::ComingUp;
      card.title = Widen(_feed.system->BodyAt(expedition->to).name) + L" expedition";
      card.detail = ShortText(expedition->materialsTenths, expedition->propellantTenths);
      card.jump = {RailJump::Kind::Ship, expedition->ship,
                   m_panes.empty() ? std::nullopt : std::optional<CommonLogic::BodyId>{m_panes.front().body}};
      rail.rail.push_back(std::move(card));
    }
  }
  return rail;
}

void SystemScreen::Glide(const Frame& _frame, CommonLogic::BodyId _body)
{
  // Only a base of the player's is entered: any other body is selected on the map (D177).
  if (_body.index >= _frame.system.BodyCount() || PaneFor(_body) == nullptr)
  {
    return;
  }
  // The glide starts where the camera is: the map as last drawn, its ease ended there, and the map's
  // pose is never written by the glide (M29).
  const bool fromMap = m_zoom.Stage() == ZoomStage::Map;
  if (m_zoom.Enter(_body, _frame.wallMilliseconds) && fromMap)
  {
    m_mapPose = m_map.HoldPose();
  }
}

void SystemScreen::GlideOut(const Frame& _frame)
{
  // The first time, the game opened on the base (D91): out to the first visit's composition (M26).
  static_cast<void>(m_zoom.Leave(_frame.wallMilliseconds));
}

SystemTab SystemScreen::Tab() const noexcept
{
  return m_zoom.Stage() == ZoomStage::Outpost || m_zoom.Stage() == ZoomStage::Entering ? SystemTab::Outpost : SystemTab::SystemMap;
}

void SystemScreen::Route(const Frame& _frame, const RailJump& _jump, std::optional<CommonLogic::BodyId> _owner)
{
  if (_jump.kind == RailJump::Kind::None)
  {
    return;
  }
  // Any jump takes the player from where a hint's Place jump landed (C-01).
  m_hintPlanet.reset();
  m_hintBody.reset();
  if (_jump.kind == RailJump::Kind::Map)
  {
    // The old-light hint: out to the map as the player left it, with the contact held most recently
    // selected, and recentered on if off the view (M25).
    if (m_zoom.Stage() != ZoomStage::Map)
    {
      GlideOut(_frame);
    }
    if (_jump.index > 0)
    {
      m_map.SelectMark(MapMark{MapMarkKind::Track, _jump.index - 1, {}}, true);
    }
    else
    {
      m_map.SelectNewestContact();
    }
    return;
  }
  if (_jump.kind == RailJump::Kind::Strike && _jump.body.has_value())
  {
    if (m_zoom.Stage() != ZoomStage::Map)
    {
      GlideOut(_frame);
    }
    m_map.SelectMark(MapMark{MapMarkKind::Body, _jump.body->index, {}}, true);
    m_send.Close();
    m_strike.Close();
    m_discovery.Close();
    m_chronicle.Close();
    m_strikeReport.Open(_jump.index);
    return;
  }
  if (_jump.kind == RailJump::Kind::Chronicle)
  {
    if (m_zoom.Stage() != ZoomStage::Map)
    {
      GlideOut(_frame);
    }
    m_send.Close();
    m_strike.Close();
    m_strikeReport.Close();
    m_discovery.Close();
    m_chronicle.Open();
    m_readAbsence = _frame.feed.absence;
    return;
  }
  if (_jump.kind == RailJump::Kind::Discovery && _jump.body.has_value())
  {
    if (m_zoom.Stage() != ZoomStage::Map)
    {
      GlideOut(_frame);
    }
    m_map.SelectMark(MapMark{MapMarkKind::Body, _jump.body->index, {}}, true);
    m_send.Close();
    m_strike.Close();
    m_strikeReport.Close();
    m_chronicle.Close();
    if (_jump.index == 0)
    {
      m_discovery.Open(*_jump.body);
    }
    else
    {
      m_discovery.OpenRecord(*_jump.body, static_cast<CommonLogic::DiscoveryRecord>(_jump.index));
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
      if (_jump.fromHint)
      {
        m_hintPlanet = _jump.body;
      }
    }
    else
    {
      // A place without a base of the player's: selected on the map, its card shown (D177), and
      // recentered on once the map is as the player left it, if it is off the view (M25).
      if (m_zoom.Stage() != ZoomStage::Map)
      {
        GlideOut(_frame);
      }
      m_map.SelectMark(MapMark{MapMarkKind::Body, _jump.body->index, {}}, true);
      if (_jump.fromHint)
      {
        m_hintBody = _jump.body;
      }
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
  if (m_zoom.Stage() == ZoomStage::Outpost && m_zoom.Subject() == target)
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
  m_baseHearing.reset();
  // While the Settings page is open, Escape closes it and nothing under it (D332).
  if (m_settingsPage.IsOpen() && _ui.TakeEscape())
  {
    result.settingsKeep = m_settingsPage.Close();
  }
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

  // Where a hint's Place jump landed holds until the player leaves that planet screen, or selects
  // something other than that body (C-01, D280).
  if (m_hintPlanet.has_value() &&
      (m_zoom.Subject() != m_hintPlanet || m_zoom.Stage() == ZoomStage::Leaving || m_zoom.Stage() == ZoomStage::Map))
  {
    m_hintPlanet.reset();
  }
  if (const std::optional<MapMark> selected = m_map.Selected();
      m_hintBody.has_value() && !(selected.has_value() && selected->kind == MapMarkKind::Body && selected->index == m_hintBody->index))
  {
    m_hintBody.reset();
  }
  // Observe the existing submit result, including orders prompted by hints. A later report can
  // replace only its own acknowledgement. The presentation never submits an order of its own.
  SeatOrders orders = _orders;
  m_submitted.reset();
  if (orders.submit)
  {
    orders.submit = [this, submit = std::move(orders.submit)](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin _origin)
    {
      const auto id = submit(_request, _origin);
      if (id && !m_submitted)
      {
        m_submitted = id;
      }
      return id;
    };
  }
  ReadPanes(_feed, orders, start);
  for (const CommonLogic::OrderRecord& record : _feed.view->Orders())
  {
    if (record.resultKnown && m_queuedOrder == record.order.id)
    {
      m_queuedOrder.reset();
      if (!m_refused)
      {
        m_noticeAt.reset();
      }
    }
    if (!record.resultKnown || !(record.lapsed || record.refusal || record.shipRefusal || record.sendRefusal || record.researchRefusal) ||
        std::ranges::find(m_refusals, record.order.id) != m_refusals.end())
    {
      continue;
    }
    m_refusals.push_back(record.order.id);
    if (m_readOrders)
    {
      m_noticeAt = _ui.Now();
      m_reported = true;
      m_refused = true;
      m_stroke = _ui.Animating();
    }
  }
  m_readOrders = true;
  m_raids = RaidRailItems(_feed, start);
  // The opportunities the seat has heard of (D120, ADR-033), with the raids' items: the seat's, not a base's.
  std::vector<RailItem> offers = OpportunityRailItems(_feed);
  m_raids.insert(m_raids.end(), std::make_move_iterator(offers.begin()), std::make_move_iterator(offers.end()));
  // The governors' requests the seat has heard (SB.6, ADR-062): the seat's too.
  std::vector<RailItem> requests = RequestRailItems(_feed, start);
  m_raids.insert(m_raids.end(), std::make_move_iterator(requests.begin()), std::make_move_iterator(requests.end()));
  // The chamberlain's hints (D118, SA.7): the seat's, read from its whole view.
  std::vector<RailItem> hints = ChamberlainRailItems(_feed, start);
  m_raids.insert(m_raids.end(), std::make_move_iterator(hints.begin()), std::make_move_iterator(hints.end()));
  // The outcome of the seat's orders: a survey's result and a settler's landing (P-06, C-07).
  std::vector<RailItem> outcomes = OutcomeRailItems(_feed, start);
  m_raids.insert(m_raids.end(), std::make_move_iterator(outcomes.begin()), std::make_move_iterator(outcomes.end()));
  AppendChronicleCard(m_raids, _feed, start, _feed.absence == m_readAbsence);

  // The home group: the home base's group, or, before any base, the seat's.
  if (!m_panes.empty() && m_panes.front().body.index < system.BodyCount())
  {
    m_homeGroup = system.BodyAt(m_panes.front().body).group;
  }
  else if (_feed.location.body.index < system.BodyCount())
  {
    m_homeGroup = system.BodyAt(_feed.location.body).group;
  }
  {
    // The active Outpost first: where Recenter goes when nothing is selected (D219).
    std::vector<CommonLogic::BodyId> outposts = Outposts();
    if (const auto active = m_lastOutpost.has_value() ? std::ranges::find(outposts, *m_lastOutpost) : outposts.end();
        active != outposts.end())
    {
      std::rotate(outposts.begin(), active, active + 1);
    }
    m_map.SetHome(m_homeGroup, std::move(outposts));
  }
  if (!m_opened && !m_panes.empty())
  {
    // On the home base while the empire is one bound group; on the map, at band N, once a far colony is
    // held (D91, D249). Either way the home base is the last outpost, for Recenter and the Outpost tab.
    if (!m_map.HoldsFarBase(system))
    {
      m_zoom.Open(m_panes.front().body);
    }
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
      const std::optional<CommonLogic::BodyId> owner = m_zoom.Stage() == ZoomStage::Outpost ? m_zoom.Subject()
                                                       : m_panes.empty()                    ? std::nullopt
                                                                         : std::optional<CommonLogic::BodyId>{m_panes.front().body};
      Route(frame, asked->jump, owner);
      break;
    }
    }
  }

  const ZoomStage before = m_zoom.Stage();
  m_zoom.Tick(_wallMilliseconds + (_ui.ReducedMotion() ? HANDOFF_MILLISECONDS : 0));
  if (before == ZoomStage::Leaving && m_zoom.Stage() == ZoomStage::Map)
  {
    // The glide out ends exactly where the player left the map (M27, M29), or on the first visit's
    // composition (M26).
    if (m_mapPose.has_value())
    {
      m_map.PlacePose(*m_mapPose);
    }
    else
    {
      m_map.PlaceOpening();
    }
  }
  if (const std::optional<PendingJump> pending = m_pendingJump; m_zoom.Stage() == ZoomStage::Outpost && pending.has_value())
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

  // The glide's legs (C-20): the map's, and each station's camera's, their log-distance speeds met where they hand over.
  m_legs = {};
  if (const std::optional<CommonLogic::BodyId> subject = m_zoom.Subject(); m_zoom.Gliding() && subject.has_value())
  {
    const Rect mapArea = MapAreaIn(_ui, content);
    const auto speedOf = [&](CommonLogic::BodyId _body, const MapHandoff& _view)
    {
      const Pane* pane = PaneFor(_body);
      const double rest = pane != nullptr ? pane->screen.RestDistanceMeters().value_or(STATION_REST_DISTANCE_GUESS_METERS)
                                          : STATION_REST_DISTANCE_GUESS_METERS;
      const double radius = _body.index < frame.system.BodyCount() && frame.system.BodyAt(_body).radiusKilometers > 0.0
                              ? frame.system.BodyAt(_body).radiusKilometers * 1'000.0
                              : STATION_BODY_RADIUS_METERS;
      return ApproachStartSpeed(ApproachLogSpanOf(_view, radius, rest));
    };
    const MapHandoff onto = m_map.HandoffOnto(*subject, m_mapPose, _feed, mapArea, _ui.Pixels(1.0));
    double span = std::abs(onto.poseLogScale - onto.mapLogScale);
    double leave = 0.0;
    if (const std::optional<CommonLogic::BodyId> from = m_zoom.From(); from.has_value())
    {
      const MapHandoff left = m_map.HandoffOnto(*from, m_mapPose, _feed, mapArea, _ui.Pixels(1.0));
      span = std::abs(onto.poseLogScale - left.poseLogScale);
      leave = speedOf(*from, left);
    }
    m_legs = HandoffLegsAt(m_zoom.Progress(_wallMilliseconds), m_zoom.From().has_value(), span, leave, speedOf(*subject, onto));
  }

  // On a glide, the station's leg is drawn by its planet screen, on its camera's way from the map's view (C-20).
  std::optional<double> approach;
  if (m_zoom.Stage() == ZoomStage::Outpost)
  {
    shown = m_zoom.Subject().has_value() ? PaneFor(*m_zoom.Subject()) : nullptr;
    if (shown == nullptr)
    {
      // The outpost is no longer reported: back to the map, with no glide (M28).
      m_zoom.Lose();
    }
  }
  else if (m_zoom.Gliding() && m_zoom.Subject().has_value())
  {
    const HandoffLegs& legs = m_legs;
    const std::optional<CommonLogic::BodyId> on = legs.leaving.has_value()    ? m_zoom.From()
                                                  : legs.arriving.has_value() ? m_zoom.Subject()
                                                                              : std::nullopt;
    shown = on.has_value() ? PaneFor(*on) : nullptr;
    approach = legs.leaving.has_value() ? legs.leaving : legs.arriving;
  }
  if (shown != nullptr)
  {
    // Where the station stands, fixed to the star on the limb of the body as the map sees it where the glide onto it
    // ends, and on a glide how far its camera has come from that view (C-20, ADR-050).
    MapHandoff handoff = m_map.HandoffOnto(shown->body, m_mapPose, _feed, MapAreaIn(_ui, content), _ui.Pixels(1.0));
    shown->screen.SetStationFrame(StationFrameOn(handoff.right, handoff.up, handoff.toward, handoff.star));
    handoff.share = static_cast<float>(approach.value_or(1.0));
    shown->screen.SetHandoff(approach.has_value() ? std::optional<MapHandoff>{handoff} : std::nullopt);
    // The first time this launch draws an outpost founded less than a day ago, its light climbs, once (C-20). Held in
    // memory only.
    if (!shown->snapshot.foundingEnds.has_value() && std::ranges::find(m_climbed, shown->body) == m_climbed.end())
    {
      m_climbed.push_back(shown->body);
      if (const std::optional<CommonLogic::SimTime> founded = FoundedAt(_feed, shown->body);
          founded.has_value() && *founded <= _feed.now && _feed.now - *founded < CommonLogic::SimDuration::Days(1))
      {
        shown->screen.ClimbLight(_wallMilliseconds);
      }
    }
    m_lastOutpost = shown->body;
    const BaseSnapshot rail = RailOver(shown, _feed, start);
    // The footer along the foot of the outpost too (D179), under its rail.
    const Rect footer = {content.left, content.bottom - _ui.TargetPixels() * 0.8f, content.right, content.bottom};
    // LIVE and the job being built pulse while the screen is awake, as the star moves, and rest after (D201).
    const bool awake = !_ui.ReducedMotion() && _wallMilliseconds < m_starAwakeUntil.value_or(_wallMilliseconds);
    shown->screen.SetPulseClock(awake ? std::optional<double>{static_cast<double>(_wallMilliseconds) / 1000.0} : std::nullopt);
    shown->screen.SetRailCollapsed(landscape ? m_railCollapsed : m_stripCollapsed);
    shown->screen.SetClock(_wallMilliseconds);
    const BaseScreenResult planet = shown->screen.Show(_ui, {content.left, content.top, content.right, footer.top}, rail, shown->orders);
    m_baseHearing = shown->screen.Hearing();
    if (landscape)
    {
      m_railCollapsed = shown->screen.RailCollapsed();
    }
    else
    {
      m_stripCollapsed = shown->screen.RailCollapsed();
    }
    if (planet.pulsing && awake)
    {
      result.redrawAfterWallMilliseconds =
        std::min(result.redrawAfterWallMilliseconds.value_or(STAR_FRAME_MILLISECONDS), STAR_FRAME_MILLISECONDS);
    }
    if (planet.redrawAfterMilliseconds.has_value())
    {
      // The station holds a turn, eases back to rest or settles (Design/Game/Station.md section 3).
      result.redrawAfterWallMilliseconds =
        std::min(result.redrawAfterWallMilliseconds.value_or(*planet.redrawAfterMilliseconds), *planet.redrawAfterMilliseconds);
    }
    result.queued = planet.queued;
    if ((result.queued || planet.refused) && !(m_reported && m_noticeAt == _ui.Now()))
    {
      m_noticeAt = _ui.Now();
      m_queuedOrder = m_submitted;
      m_refused = planet.refused;
      m_reported = false;
      m_stroke = _ui.Animating();
    }
    m_footerTab = ShowFooter(_ui, footer, true, shown->screen.GroundOpen());
    if (planet.jump.has_value())
    {
      Route(frame, *planet.jump, shown->body);
    }
    else if (planet.system.has_value())
    {
      // The rest of the gesture that went out is not the map's (M31).
      GlideOut(frame);
      if (planet.system->gesture == OutGesture::Pinch)
      {
        m_map.SwallowTwoFingers();
      }
      else
      {
        m_map.SwallowWheel(planet.system->atMilliseconds > 0 ? planet.system->atMilliseconds : _wallMilliseconds);
      }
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

  // The Settings page (D332), over what is on screen: in the rail's place on a tablet, as a sheet is (D311), a sheet's
  // width at the right on a desktop, and over everything under the bar on a phone or in portrait.
  m_layout.settings.reset();
  if (m_settingsPage.IsOpen())
  {
    const float spacing = _ui.SpacingPixels();
    Rect page = {content.left + spacing * 0.5f, content.top + spacing * 0.5f, content.right - spacing * 0.5f,
                 content.bottom - spacing * 0.5f};
    if (landscape)
    {
      const float width = _ui.Class() == NeuronClient::SizeClass::TwoPanes
                            ? EventRail::ColumnWidth(_ui, _area.Width())
                            : std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), content.Width() * SHEET_SHARE_OF_MAP);
      page = {content.right - spacing * 0.5f - width, content.top + spacing * 0.5f, content.right - spacing * 0.5f,
              content.bottom - spacing * 0.5f};
    }
    m_layout.settings = page;
    const SettingsPageResult settings = m_settingsPage.Show(_ui, page, m_settings);
    result.settingsChanged = settings.changed;
    result.settingsKeep = settings.keep;
    if (settings.close && m_settingsPage.Close())
    {
      result.settingsKeep = true;
    }
  }

  // What the seat now knows that the cues hear (D329): every outpost's cards and the raids', as the map's rail lists them,
  // and each outpost's full stores, whichever screen is shown.
  m_cueCards.clear();
  AddCueCards(m_cueCards, RailOver(nullptr, _feed, start).rail);
  for (const Pane& pane : m_panes)
  {
    AddStoreCueCards(m_cueCards, pane.body.index, pane.snapshot.pool);
  }

  // The bar last, so that its tabs read what this frame did. Its stores are the outpost's on screen,
  // or the home's.
  TopBarFacts facts;
  facts.tab = Tab();
  const Pane* stores = shown != nullptr ? shown : m_panes.empty() ? nullptr : &m_panes.front();
  if (stores != nullptr)
  {
    if (m_storeBody != stores->body)
    {
      m_bar = {};
      m_storeBody = stores->body;
    }
    facts.pool = stores->snapshot.pool;
    facts.staff = StaffReading{stores->snapshot.staffNeeded, stores->snapshot.staffHoused};
  }
  // A changed figure is lit while the screen is awake, as LIVE pulses, and not after (ADR-047).
  const bool barAwake = !_ui.ReducedMotion() && _wallMilliseconds < m_starAwakeUntil.value_or(_wallMilliseconds);
  facts.wallSeconds = barAwake ? std::optional<double>{static_cast<double>(_wallMilliseconds) / 1000.0} : std::nullopt;
  facts.now = _feed.now;
  facts.startSinceMonday = start;
  facts.gear = true;
  facts.settingsOpen = m_settingsPage.IsOpen();
  TopBarResult chosen = m_bar.Show(_ui, bar, facts);
  if (chosen.settings)
  {
    // Settings in the gear's menu opens the page (D439), and the gear closes it again.
    if (m_settingsPage.IsOpen())
    {
      result.settingsKeep = m_settingsPage.Close() || result.settingsKeep;
    }
    else
    {
      m_settingsPage.Open();
    }
  }
  result.quit = chosen.quit;
  if (m_bar.Layout().flashing)
  {
    result.redrawAfterWallMilliseconds =
      std::min(result.redrawAfterWallMilliseconds.value_or(STAR_FRAME_MILLISECONDS), STAR_FRAME_MILLISECONDS);
  }
  if (const std::optional<SystemTab> footer = std::exchange(m_footerTab, std::nullopt); footer.has_value())
  {
    if (*footer != facts.tab)
    {
      chosen.chosen = footer;
    }
    else
    {
      chosen.shownAgain = true;
    }
  }
  if (chosen.shownAgain && facts.tab == SystemTab::Outpost && shown != nullptr && shown->screen.GroundOpen())
  {
    // The planet surface lies over the station: its own tab goes back to it, as the button on the surface does.
    shown->screen.CloseGround();
    result.redrawAfterWallMilliseconds = 0;
  }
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
    const auto due =
      _ui.ReducedMotion() ? 0 : std::min(GLIDE_FRAME_MILLISECONDS, m_zoom.RemainingMilliseconds(_wallMilliseconds).value_or(0));
    result.redrawAfterWallMilliseconds = std::min(result.redrawAfterWallMilliseconds.value_or(due), due);
  }
  return result;
}

Rect SystemScreen::MapAreaIn(const NeuronClient::Ui& _ui, const Rect& _area) const
{
  // As ShowMap lays it out: the rail a column on the right in landscape, the footer along the foot, and in portrait the
  // rail's bar under the footer.
  const float target = _ui.TargetPixels();
  const float footerHeight = target * 0.8f;
  if (m_layout.landscape)
  {
    const float railWidth = m_railCollapsed ? target + _ui.SpacingPixels() : EventRail::ColumnWidth(_ui, _area.Width());
    return {_area.left, _area.top, _area.right - railWidth, _area.bottom - footerHeight};
  }
  return {_area.left, _area.top, _area.right, _area.bottom - target - footerHeight};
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
  m_rail.SetClock(static_cast<double>(_frame.wallMilliseconds) / 1000.0);
  if (landscape)
  {
    footer = {_area.left, _area.bottom - footerHeight, _area.right, _area.bottom};
    railArea = {_area.right - m_rail.Width(_ui, _area.Width(), m_map.Manipulating()), _area.top, _area.right, footer.top};
    mapArea = {_area.left, _area.top, railArea.left, footer.top};
    if (m_rail.Collapsed() && !m_rail.InMotion())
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
  m_layout.footer = footer;
  m_layout.map = mapArea;

  // Where the glide has reached: the map's leg of it (C-20).
  if (const std::optional<CommonLogic::BodyId> subject = m_zoom.Subject(); subject.has_value() && m_zoom.Gliding())
  {
    m_map.Glide({*subject, m_zoom.From(), m_mapPose, m_legs.map});
  }

  // The selection's card, from what the seat was told (D177): a body's, a group's primary's, the
  // star's, a contact's or a ship's (Game/System-Map.md 2.19, M15, M20).
  const auto readCard = [&]
  {
    m_card.reset();
    const std::optional<MapMark> selected = m_map.Selected();
    if (!selected.has_value() || !m_homeGroup.has_value() || m_zoom.Gliding())
    {
      return;
    }
    const SeatFeed& feed = _frame.feed;
    switch (selected->kind)
    {
    case MapMarkKind::Body:
      if (selected->index < _frame.system.BodyCount())
      {
        m_card = ReadBodyCard(_frame.system, CommonLogic::BodyId{static_cast<std::uint16_t>(selected->index)}, *feed.view, *feed.brief,
                              feed.location, feed.now, feed.delayScaleHundredths, *m_homeGroup, Outposts(), _startSinceMonday);
        // A body a settler founds on is viewed as a base is: its station, dark (C-20).
        if (!m_card->hasBase && std::ranges::find(m_foundings, m_card->body, &Pane::body) != m_foundings.end())
        {
          m_card->hasBase = true;
        }
        // Another group's body, which the home's Array can be pointed at for a look (C-63).
        if (!m_panes.empty() && _frame.system.BodyAt(m_card->body).group != *m_homeGroup)
        {
          m_card->skyLooks = m_panes.front().orders.SkyLooks();
        }
      }
      break;
    case MapMarkKind::Primary:
      m_card = ReadPrimaryCard(_frame.system, CommonLogic::GroupId{static_cast<std::uint16_t>(selected->index)}, feed.location, feed.now,
                               feed.delayScaleHundredths, *m_homeGroup);
      m_card->members = m_map.Members();
      break;
    case MapMarkKind::Star:
      m_card = ReadStarCard(CommonLogic::IsValen(feed.brief->system) ? L"Valen" : L"Arden", _frame.system, feed.location, feed.now,
                            feed.delayScaleHundredths);
      break;
    case MapMarkKind::Track:
    case MapMarkKind::OwnForce:
    case MapMarkKind::Fleet:
      if (const std::optional<SystemView::MarkFacts> facts = m_map.SelectedFacts(); facts.has_value())
      {
        const bool contact = selected->kind == MapMarkKind::Track;
        m_card = ReadMarkCard(contact ? CardSubject::Contact : CardSubject::OwnShip, selected->index, facts->name, facts->line,
                              facts->worldMeters, _frame.system, feed.location, feed.now, feed.delayScaleHundredths);
        if (contact)
        {
          // The story's one planted line, on the first inbound raid only (C-11).
          const CommonLogic::ForceId force{static_cast<std::uint16_t>(selected->index)};
          if (const std::optional<RaidTag> raid = RaidWords(feed, force); raid.has_value())
          {
            m_card->planted = raid->planted;
          }
          // The rail's card for its situation, while one is open: its decide-by, and its answer.
          const auto situations = feed.view->Situations();
          for (const RailCard& card : RailCards(rail))
          {
            if (card.jump.kind == RailJump::Kind::Answer && card.jump.index < situations.size() &&
                situations[card.jump.index].report.situation.contact == CommonLogic::ForceId{static_cast<std::uint16_t>(selected->index)})
            {
              m_card->report = card.age.empty() ? m_card->report : card.age;
              m_card->when = card.when;
              m_card->answer = card.jump;
              break;
            }
          }
        }
      }
      break;
    case MapMarkKind::Seat:
      break;
    }
  };
  readCard();

  // What is drawn over the map, laid out first so that the map leaves it alone.
  const float inset = spacing;
  const float titleHeight = landscape ? _ui.Body().emPixels * 6.2f : _ui.Body().emPixels * 3.6f;
  const float titleWidth = std::min(mapArea.Width() * (landscape ? 0.4f : 0.5f), _ui.Pixels(landscape ? 80.0 : 40.0));
  m_layout.title = {mapArea.left + inset, mapArea.top + inset, mapArea.left + inset + titleWidth, mapArea.top + inset + titleHeight};
  // The cluster (M47): +, − and Recenter, 1.5 mm apart on one panel, in a column down the map's right
  // edge, and Level below them while it is offered (M24). On a map too short for the column and Legend
  // under it, as a phone turned to landscape, it is a row, by the map's height alone, so that no
  // button moves when Level comes or goes.
  const float gap = _ui.Pixels(CLUSTER_GAP_MILLIMETERS);
  m_layout.controlsRow = mapArea.Height() < inset * 2.0f + ClusterLength(_ui, landscape ? 5 : 6) + gap;
  const ScaleReadout readout = ReadScaleReadout(m_map.Camera().MetersPerMillimeter(), _frame.feed.delayScaleHundredths);
  const float readoutHeight = _ui.Measure(L"0", _ui.Body(), mapArea.Width()).height * 2.0f + _ui.Pixels(READOUT_BAR_MILLIMETERS);
  const float readoutWidth = std::max({_ui.Measure(readout.distance, BoldBody(_ui), mapArea.Width()).width + gap * 2.0f,
                                       _ui.Measure(readout.light, _ui.Body(), mapArea.Width()).width + gap * 2.0f,
                                       _ui.Pixels(SCALE_BAR_MOST_MILLIMETERS) + gap * 2.0f});
  const float controlsWidth = m_layout.controlsRow ? ClusterLength(_ui, 3) : target;
  const float controlsTop = mapArea.top + inset + (m_layout.controlsRow ? readoutHeight + gap : 0.0f);
  const float controlsHeight = (m_layout.controlsRow ? target : ClusterLength(_ui, 3)) + (m_map.LevelShown() ? gap + target : 0.0f);
  m_layout.controls = {mapArea.right - inset - controlsWidth, controlsTop, mapArea.right - inset, controlsTop + controlsHeight};
  const float clusterLeft = m_layout.controlsRow ? mapArea.right - inset - std::max(controlsWidth, readoutWidth) : m_layout.controls.left;
  // The scale readout (M48): at the map's foot on the left, beside the card or over it; over the row.
  const auto placeReadout = [&]
  {
    NeuronClient::Point corner = {mapArea.left + inset, mapArea.bottom - inset - readoutHeight};
    if (m_layout.controlsRow)
    {
      corner = {mapArea.right - inset - readoutWidth, mapArea.top + inset};
    }
    else if (m_layout.card.has_value() && landscape)
    {
      corner.x = m_layout.card->right + spacing;
    }
    else if (m_layout.card.has_value())
    {
      corner.y = m_layout.card->top - spacing - readoutHeight;
    }
    m_layout.readout = {corner.x, corner.y, corner.x + readoutWidth, corner.y + readoutHeight};
  };
  if (landscape && m_layout.title.right > clusterLeft - spacing)
  {
    m_layout.title.right = clusterLeft - spacing;
  }
  else if (!landscape)
  {
    m_layout.title.right = std::min(m_layout.title.right, clusterLeft - spacing);
  }
  const float legendWidth = std::max(target * 2.4f, _ui.Measure(L"Legend", BoldBody(_ui), mapArea.Width()).width + spacing * 3.0f);
  const float lightWidth = std::max(target * 2.4f, _ui.Measure(LIGHT_WORD, BoldBody(_ui), mapArea.Width()).width + spacing * 3.0f);
  // Light, the light layer's button (M56), stands beside Legend in landscape and over it in portrait. A
  // map too short for them below the cluster, as a phone turned to landscape, has Legend beside the
  // cluster on its row instead, and Light over it (M53).
  const auto placeLight = [&]
  {
    if (m_layout.controlsRow)
    {
      const Rect& controls = m_layout.controls;
      m_layout.legend = {clusterLeft - gap - legendWidth, controls.top, clusterLeft - gap, controls.top + target};
    }
    const Rect& legend = m_layout.legend;
    m_layout.light = landscape && !m_layout.controlsRow
                       ? Rect{legend.left - gap - lightWidth, legend.top, legend.left - gap, legend.bottom}
                       : Rect{legend.right - lightWidth, legend.top - gap - target, legend.right, legend.top - gap};
  };
  const auto placeCard = [&]
  {
    m_layout.legend = {mapArea.right - inset - legendWidth, mapArea.bottom - inset - target, mapArea.right - inset, mapArea.bottom - inset};
    m_layout.card.reset();
    m_layout.cardSheet = false;
    if (!m_card.has_value())
    {
      placeReadout();
      placeLight();
      return;
    }
    const float width = landscape ? std::min(_ui.Pixels(78.0), mapArea.Width() * 0.42f) : mapArea.Width() - inset * 2.0f;
    const float height = CardHeight(_ui, *m_card, width);
    m_layout.card = Rect{mapArea.left + inset, mapArea.bottom - inset - height, mapArea.left + inset + width, mapArea.bottom - inset};
    if (!landscape && m_layout.card->top < std::max(m_layout.title.bottom, m_layout.controls.bottom) + spacing)
    {
      // A map too short for the card below the title and the cluster, as a phone turned to landscape:
      // the card is a sheet up from the foot, beside the cluster, over where the title, Legend and
      // Light stand, which stand aside while it is open. Escape or a tap on the map puts it away (D229). It
      // stands on the map's foot, with no inset below it, so that on the 70 mm turned phone its 30.8 mm
      // fit the map's 31.8 mm.
      const float sheetWidth = std::max(clusterLeft - spacing - (mapArea.left + inset), mapArea.Width() * 0.5f);
      m_layout.cardSheet = true;
      const float sheetHeight = std::min(CardHeight(_ui, *m_card, sheetWidth), mapArea.Height());
      m_layout.card = Rect{mapArea.left + inset, mapArea.bottom - sheetHeight, mapArea.left + inset + sheetWidth, mapArea.bottom};
      placeReadout();
      placeLight();
      return;
    }
    if (!landscape)
    {
      // Above the footer in portrait, with the legend above it.
      m_layout.legend.top = m_layout.card->top - spacing - target;
      m_layout.legend.bottom = m_layout.card->top - spacing;
    }
    placeReadout();
    placeLight();
  };
  placeCard();
  if (HasOrderSheet())
  {
    const float width = std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), mapArea.Width() * SHEET_SHARE_OF_MAP);
    m_layout.sheet = landscape
                       ? Rect{mapArea.right - spacing - width, mapArea.top + spacing, mapArea.right - spacing, mapArea.bottom - spacing}
                       : mapArea.Inflated(-spacing * 0.5f);
  }
  // The scale's line no longer stands across the foot of the map: the strip is the map's (M53).
  std::vector<Rect> covered = {m_layout.readout, m_layout.controls};
  if (!m_layout.cardSheet)
  {
    covered.push_back(m_layout.title);
    covered.push_back(m_layout.legend);
    covered.push_back(m_layout.light);
  }
  if (m_layout.card.has_value())
  {
    covered.push_back(*m_layout.card);
  }
  if (m_layout.sheet.has_value())
  {
    covered.push_back(*m_layout.sheet);
  }
  const float portrait = landscape ? 0.0f : _ui.Openness(NeuronClient::MakeId("map-portrait-rail"), m_railOpen);
  const bool railSheet = !landscape && (m_railOpen || portrait > 0.0f);
  if (railSheet)
  {
    railArea.top = std::lerp(railArea.bottom, railArea.top, portrait);
  }
  m_layout.rail = railArea;
  if (railSheet)
  {
    covered.push_back(railArea);
  }
  m_map.SetCovered(std::move(covered));

  // Under a sheet that covers it, the map is neither drawn nor touched.
  const std::optional<BodyCard> before = m_card;
  if (!m_layout.sheet.has_value() || landscape)
  {
    SeatFeed feed = _frame.feed;
    feed.startSinceMonday = _startSinceMonday;
    const std::int64_t awakeUntil = m_starAwakeUntil.value_or(_frame.wallMilliseconds);
    m_map.SetStarClock(_ui.ReducedMotion() ? 0.0 : static_cast<double>(std::min(_frame.wallMilliseconds, awakeUntil)) / 1000.0);
    m_map.SetClock(_frame.wallMilliseconds);
    const MapResult map = m_map.Show(_ui, mapArea, feed);
    _result.redrawAfterSimSeconds = map.redrawAfterSimSeconds;
    if (map.moving)
    {
      // A frame each GLIDE_FRAME_MILLISECONDS while the view eases (M34).
      _result.redrawAfterWallMilliseconds =
        std::min(_result.redrawAfterWallMilliseconds.value_or(GLIDE_FRAME_MILLISECONDS), GLIDE_FRAME_MILLISECONDS);
    }
    if (!_ui.ReducedMotion() && map.starShown && _frame.wallMilliseconds < awakeUntil)
    {
      _result.redrawAfterWallMilliseconds =
        std::min(_result.redrawAfterWallMilliseconds.value_or(STAR_FRAME_MILLISECONDS), STAR_FRAME_MILLISECONDS);
    }
    // A second tap on the selected base views it, as "View base" does, if the view has not moved
    // since the first (D177, M15).
    if (map.again && before.has_value() && before->subject == CardSubject::Body && before->hasBase && PaneFor(before->body) != nullptr)
    {
      Glide(_frame, before->body);
    }
  }
  // A tap on the map may have selected something else, or nothing: the card follows it in the same
  // frame. A zoom never closes it (M19).
  readCard();
  if (m_card.has_value() != before.has_value() || (m_card.has_value() && !m_card->SameSubject(*before)) ||
      (m_card.has_value() && m_card->members.size() != before->members.size()))
  {
    placeCard();
  }
  // Escape puts the card away, once it has closed a popover or given the focus back to the map (D202).
  if (_ui.EscapePressed() && m_card.has_value() && !HasOrderSheet())
  {
    m_map.Select(std::nullopt);
  }

  // In the order Tab reaches them (M52): +, −, Recenter and Level, the card's actions, Legend, Light, the
  // map's tags nearest the middle first, and its edge pointers; the rail, the footer's tabs and the
  // top bar follow.
  if (!m_layout.cardSheet)
  {
    ShowTitle(_ui, m_layout.title, _frame);
  }
  ShowControls(_ui, m_layout.controls, m_layout.controlsRow);
  // The readout as the view now stands, after this frame's input (M48).
  ShowReadout(_ui, m_layout.readout, ReadScaleReadout(m_map.Camera().MetersPerMillimeter(), _frame.feed.delayScaleHundredths));
  if (m_card.has_value() && m_layout.card.has_value())
  {
    ShowCard(_ui, *m_layout.card, _frame, *m_card);
  }
  if (!m_layout.cardSheet &&
      _ui.Button(NeuronClient::MakeId("system-legend"), m_layout.legend, L"Legend", NeuronClient::Emphasis::Secondary))
  {
    m_map.OpenLegend(m_layout.legend);
  }
  // Light turns the light layer on and off (M56), and is filled while it is on.
  if (!m_layout.cardSheet && _ui.Button(NeuronClient::MakeId("system-light"), m_layout.light, LIGHT_WORD,
                                        m_map.LightLayer() ? NeuronClient::Emphasis::Chosen : NeuronClient::Emphasis::Secondary))
  {
    m_map.SetLightLayer(!m_map.LightLayer());
  }
  if (!m_layout.sheet.has_value() || landscape)
  {
    ShowKeyTargets(_ui, _result);
  }
  if (m_viewBase && m_card.has_value() && m_card->hasBase)
  {
    Glide(_frame, m_card->body);
  }
  m_viewBase = false;
  if (const std::optional<RailJump> jump = std::exchange(m_cardJump, std::nullopt); jump.has_value())
  {
    Route(_frame, *jump, std::nullopt);
  }
  if (const std::optional<MapMark> member = std::exchange(m_chosenMember, std::nullopt); member.has_value())
  {
    m_map.SelectMark(*member);
  }
  if (m_layout.sheet.has_value())
  {
    ShowSend(_ui, *m_layout.sheet, _frame, _startSinceMonday, _result);
    ShowStrike(_ui, *m_layout.sheet, _frame, _startSinceMonday, _result);
    ShowStrikeReport(_ui, *m_layout.sheet, _frame, _startSinceMonday);
    ShowDiscovery(_ui, *m_layout.sheet, _frame, _startSinceMonday, _result);
    ShowChronicle(_ui, *m_layout.sheet, _frame, _startSinceMonday);
  }

  if (railSheet && portrait < 1.0f)
  {
    _ui.Draw().FillRect(railArea, theme.background.WithAlpha(NeuronClient::SURFACE_OVERLAY_ALPHA));
  }
  else if (landscape || railSheet)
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
    else if (m_rail.Collapsed())
    {
      m_railOpen = false;
      static_cast<void>(_ui.Openness(NeuronClient::MakeId("map-portrait-rail"), false));
    }
  }
  if (!landscape)
  {
    // The sheet's bar: what requires attention, counted as the panel's header counts it (D208), and which
    // way it opens.
    const std::vector<RailCard> cards = RailCards(rail);
    const std::size_t attention = AttentionCount(cards);
    // The count, and when the next news is due, as its card gives it (C-03, P-03); the count alone when
    // nothing is due.
    const auto next = std::ranges::find(cards, RailHeading::NextNews, &RailCard::heading);
    const std::wstring due = next != cards.end() && !next->when.empty() ? L" · NEXT NEWS " + next->when : std::wstring();
    // All clear with offers open, how many, where the bar has room for it beside the next news; the bar
    // stays one terse line, and the next news keeps its place first (C-05, D265).
    const std::size_t offers = OfferCount(cards);
    const std::wstring arrow = m_railOpen ? L"▾" : L"▴";
    std::wstring word = std::format(L"{}{}   {}", AttentionText(attention), due, arrow);
    if (attention == 0 && offers > 0)
    {
      const std::wstring withOffers =
        std::format(L"{} · {} OFFER{}{}   {}", AttentionText(attention), offers, offers == 1 ? L"" : L"S", due, arrow);
      if (_ui.Measure(withOffers, _ui.Body(), UNWRAPPED_PIXELS).width <= railBar.Width() - 2.0f * _ui.SpacingPixels())
      {
        word = withOffers;
      }
    }
    m_layout.rail = railSheet ? Rect{railArea.left, railArea.top, railBar.right, railBar.bottom} : railBar;
    if (_ui.Button(NeuronClient::MakeId("system-rail-sheet"), railBar, word,
                   attention > 0 ? NeuronClient::Emphasis::Secondary : NeuronClient::Emphasis::Quiet))
    {
      m_railOpen = !m_railOpen;
      static_cast<void>(_ui.Openness(NeuronClient::MakeId("map-portrait-rail"), m_railOpen));
    }
  }
  m_footerTab = ShowFooter(_ui, footer, false, false);
}

void SystemScreen::ShowTitle(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const bool large = m_layout.landscape;
  TextStyle small = _ui.Body();
  small.emPixels *= large ? 1.0f : 0.72f;
  small.weight = NeuronClient::FontWeight::Bold;
  small.singleLine = true;
  TextStyle title = _ui.Body();
  title.emPixels *= large ? 2.5f : 1.9f;
  // As the outpost's name is set (D459).
  title.weight = NeuronClient::FontWeight::Regular;
  title.trackingEms = NeuronClient::NAME_TRACKING_EMS;
  title.singleLine = true;
  TextStyle line = _ui.Body();
  line.singleLine = true;

  // Where the player is: the group at the focus once its moons stand apart from it, and the system
  // otherwise (M49, D236), then what this view is for; the system's name; what it is.
  const bool valen = CommonLogic::IsValen(_frame.feed.brief->system);
  const std::wstring name = valen ? L"VALEN" : L"ARDEN";
  const std::optional<CommonLogic::GroupId> focus = m_map.FocusGroup();
  std::wstring crumb =
    (focus.has_value() && focus->index < _frame.system.GroupCount() ? Widen(_frame.system.GroupAt(*focus).name) : name) + L" / NAVIGATION";
  std::ranges::transform(crumb, crumb.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
  float y = _area.top;
  const float smallHeight = _ui.Measure(L"0", small, _area.Width()).height;
  const float bar = smallHeight * 1.2f;
  _ui.Draw().FillRect({_area.left, y + smallHeight * 0.45f, _area.left + bar, y + smallHeight * 0.6f}, theme.champagne);
  _ui.LabelLine({_area.left + bar + smallHeight * 0.5f, y, _area.right, y + smallHeight}, crumb, small, theme.mutedText);
  y += smallHeight * 1.2f;
  const float titleHeight = _ui.Measure(name, title, _area.Width()).height;
  _ui.LabelLine({_area.left, y, _area.right, y + titleHeight}, name, title, theme.text);
  y += titleHeight;
  if (large)
  {
    _ui.LabelLine({_area.left, y, _area.right, _area.bottom}, L"System map", line, theme.mutedText);
  }
}

void SystemScreen::ShowControls(NeuronClient::Ui& _ui, const Rect& _area, bool _row)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float side = _ui.TargetPixels();
  const float gap = _ui.Pixels(CLUSTER_GAP_MILLIMETERS);
  // One panel under the three, so that their edges hold over the corona and the nebula (M47).
  const float length = ClusterLength(_ui, 3);
  const Rect panel = {_area.right - (_row ? length : side), _area.top, _area.right, _area.top + (_row ? side : length)};
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.FillRect(panel.Inflated(gap * 0.5f), theme.panel.WithAlpha(NeuronClient::SURFACE_OVERLAY_ALPHA),
                _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
  const auto button = [&](int _index)
  {
    const float along = (side + gap) * static_cast<float>(_index);
    const NeuronClient::Point corner = {panel.left + (_row ? along : 0.0f), panel.top + (_row ? 0.0f : along)};
    return Rect{corner.x, corner.y, corner.x + side, corner.y + side};
  };
  const Rect zoomIn = button(0);
  const Rect zoomOut = button(1);
  const Rect recenter = button(2);
  if (_ui.Button(NeuronClient::MakeId("system-zoom-in"), zoomIn, L"+", NeuronClient::Emphasis::Secondary))
  {
    m_map.ZoomStep(true);
  }
  if (_ui.Button(NeuronClient::MakeId("system-zoom-out"), zoomOut, L"−", NeuronClient::Emphasis::Secondary))
  {
    m_map.ZoomStep(false);
  }
  // Recenter lights up once its target has drifted off the middle, which teaches what it does (M47).
  const NeuronClient::Emphasis emphasis = m_map.OffTarget() ? NeuronClient::Emphasis::Secondary : NeuronClient::Emphasis::Quiet;
  if (_ui.Button(NeuronClient::MakeId("system-recenter"), recenter, L"", emphasis))
  {
    m_map.Recenter();
  }
  {
    // Its mark: a ring with a dot and four ticks.
    const NeuronClient::Point at = {recenter.left + side * 0.5f, recenter.Center().y};
    const float ring = side * 0.18f;
    draw.StrokeCircle(at, ring, 1.5f, theme.text);
    draw.FillCircle(at, 1.5f, theme.text);
    draw.Line({at.x - ring * 1.7f, at.y}, {at.x - ring * 0.6f, at.y}, 1.5f, theme.text);
    draw.Line({at.x + ring * 0.6f, at.y}, {at.x + ring * 1.7f, at.y}, 1.5f, theme.text);
    draw.Line({at.x, at.y - ring * 1.7f}, {at.x, at.y - ring * 0.6f}, 1.5f, theme.text);
    draw.Line({at.x, at.y + ring * 0.6f}, {at.x, at.y + ring * 1.7f}, 1.5f, theme.text);
  }
  if (m_map.LevelShown())
  {
    // Level, below Recenter: the turn and the tilt back to their defaults (M24).
    const Rect level = {_area.right - side, panel.bottom + gap, _area.right, panel.bottom + gap + side};
    draw.FillRect(level.Inflated(gap * 0.5f), theme.panel.WithAlpha(NeuronClient::SURFACE_OVERLAY_ALPHA),
                  _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
    if (_ui.Button(NeuronClient::MakeId("system-level"), level, L"Level", NeuronClient::Emphasis::Secondary))
    {
      m_map.Level();
    }
  }
}

float SystemScreen::CardHeight(const NeuronClient::Ui& _ui, const BodyCard& _card, float _width) const
{
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float line = _ui.Measure(L"0", _ui.Body(), _width).height;
  const bool actions =
    _card.hasBase || _card.lastStrike.has_value() || ((_card.canSend || _card.canStrike) && !m_panes.empty()) || _card.answer.has_value();
  // A contact's decide-by, and a cluster's chips (M18, M20).
  const float planted = _card.planted.empty() ? 0.0f : _ui.Measure(_card.planted, _ui.Body(), _width - padding * 2.0f).height;
  // What it is wraps, so a contact's long line is read whole: one line, or more.
  const float kind = std::max(line, _ui.Measure(_card.kind, _ui.Body(), _width - padding * 2.0f).height);
  const float extra = (_card.when.empty() ? 0.0f : line) + (_card.flight.empty() ? 0.0f : line) + planted +
                      (_card.members.empty() ? 0.0f : padding * 0.5f + _ui.TargetPixels());
  // The row under the actions: the sky look's (C-63), or the missing radio's (D423), which on the turned
  // phone's sheet stands beside the card's lines instead.
  const float sky = (_card.skyLooks.has_value() || ((!_card.look.empty() || !_card.countAgain.empty()) && !m_layout.cardSheet))
                      ? padding * 0.5f + _ui.TargetPixels()
                      : 0.0f;
  if (!m_layout.landscape)
  {
    // Portrait: the name and the age on one row, what it is, and the distance and light on one line.
    return padding * 2.0f + line * 1.4f + kind + line + (_card.sitesLine.empty() ? 0.0f : line) + extra +
           (actions ? padding * 0.5f + _ui.TargetPixels() : 0.0f) + sky;
  }
  float height = padding * 2.0f + line * 0.9f /* LAST REPORT */ + line * 1.9f /* the name */ + kind + padding + line * 0.9f +
                 line /* distance and light */ + extra;
  if (!_card.sitesLine.empty())
  {
    height += padding * 0.5f + line * 1.6f; // what the survey found, two small lines
  }
  if (actions)
  {
    height += padding + _ui.TargetPixels() + padding * 0.5f;
  }
  return height + sky;
}

void SystemScreen::ShowCard(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, const BodyCard& _card)
{
  static_cast<void>(_frame);
  const NeuronClient::Theme& theme = _ui.Colors();
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  _ui.Sheet(NeuronClient::MakeId("map-card"), _area, theme.panel.WithAlpha(NeuronClient::SURFACE_SHEET_ALPHA));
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
  const bool send = (_card.canSend || _card.canStrike) && !m_panes.empty();
  const wchar_t* const sendLabel = _card.canStrike ? L"Plan a strike" : L"Send a ship here";
  // The card's View base is the screen's one Primary, until the send sheet opens beside it (UIDesignSystem.md 6.6).
  const NeuronClient::Emphasis viewBase = HasOrderSheet() ? NeuronClient::Emphasis::Secondary : NeuronClient::Emphasis::Primary;
  if (!m_layout.landscape)
  {
    TextStyle compactName = name;
    compactName.emPixels = _ui.Body().emPixels * 1.25f;
    _ui.LabelLine({inner.left, y, inner.right, y + line * 1.4f}, upper(_card.name), compactName,
                  _card.isFar ? theme.mutedText : theme.text);
    _ui.LabelLine({inner.left, y, inner.right, y + line * 1.4f}, upper(_card.report), smallRight,
                  _card.live ? theme.accent : theme.mutedText);
    y += line * 1.4f;
    if (m_layout.cardSheet)
    {
      // The turned phone's map has no height for one more row, and its card has the width.
      ShowLook(_ui, {inner.Center().x, y, inner.right, y + target}, _card);
    }
    y += std::max(line, _ui.Label({inner.left, y, inner.right, _area.bottom}, _card.kind, _ui.Body(), theme.mutedText));
    if (!_card.planted.empty())
    {
      y += _ui.Label({inner.left, y, inner.right, _area.bottom}, _card.planted, _ui.Body(), theme.text);
    }
    _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.distance + L" · " + _card.light + L" light", regular, theme.text);
    y += line;
    if (!_card.flight.empty())
    {
      _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.flight, regular, theme.text);
      y += line;
    }
    if (!_card.sitesLine.empty())
    {
      _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.sitesLine, regular, theme.mutedText);
      y += line;
    }
    if (!_card.when.empty())
    {
      _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.when, regular, theme.needs);
      y += line;
    }
    if (!_card.members.empty())
    {
      y += padding * 0.5f;
      ShowMembers(_ui, {inner.left, y, inner.right, y + target}, _card);
      y += target;
    }
    y += padding * 0.5f;
    if (_card.answer.has_value() &&
        _ui.Button(NeuronClient::MakeId("card-answer"), {inner.left, y, inner.right, y + target}, L"Answer", viewBase))
    {
      m_cardJump = _card.answer;
    }
    const float gap = padding * 0.5f;
    const bool leading = _card.hasBase || _card.lastStrike.has_value();
    const float split = leading && send ? inner.left + inner.Width() * 0.45f : inner.right;
    if (_card.hasBase && _ui.Button(NeuronClient::MakeId("card-view-base"), {inner.left, y, split - (send ? gap * 0.5f : 0.0f), y + target},
                                    L"View base ↗", viewBase))
    {
      m_viewBase = true;
    }
    ShowLastStrike(_ui, {inner.left, y, split - (send ? gap * 0.5f : 0.0f), y + target}, _card);
    if (send && _ui.Button(NeuronClient::MakeId("card-send"), {leading ? split + gap * 0.5f : inner.left, y, inner.right, y + target},
                           sendLabel, NeuronClient::Emphasis::Secondary))
    {
      OpenOrders(_card);
    }
    if (_card.answer.has_value() || _card.hasBase || _card.lastStrike.has_value() || send)
    {
      y += target + padding * 0.5f;
    }
    ShowSkyLook(_ui, {inner.left, y, inner.right, y + target}, _card);
    if (!m_layout.cardSheet)
    {
      ShowLook(_ui, {inner.left, y, inner.right, y + target}, _card);
    }
    return;
  }
  _ui.LabelLine({inner.left, y, inner.right, y + line * 0.9f}, L"LAST REPORT", small, theme.mutedText);
  _ui.LabelLine({inner.left, y, inner.right, y + line * 0.9f}, upper(_card.report), smallRight,
                _card.live ? theme.accent : theme.mutedText);
  y += line * 0.9f;
  _ui.LabelLine({inner.left, y, inner.right, y + line * 1.9f}, upper(_card.name), name, _card.isFar ? theme.mutedText : theme.text);
  y += line * 1.9f;
  y += std::max(line, _ui.Label({inner.left, y, inner.right, _area.bottom}, _card.kind, _ui.Body(), theme.mutedText));
  if (!_card.planted.empty())
  {
    y += _ui.Label({inner.left, y, inner.right, _area.bottom}, _card.planted, _ui.Body(), theme.text);
  }
  y += padding * 0.5f;
  draw.FillRect({inner.left, y, inner.right, y + 1.0f}, theme.mutedText.WithAlpha(0.25f));
  y += padding * 0.5f;
  const float column = inner.Width() * 0.5f;
  _ui.LabelLine({inner.left, y, inner.left + column, y + line * 0.9f}, L"DISTANCE", small, theme.mutedText);
  _ui.LabelLine({inner.left + column, y, inner.right, y + line * 0.9f}, L"LIGHT DELAY", small, theme.mutedText);
  y += line * 0.9f;
  _ui.LabelLine({inner.left, y, inner.left + column, y + line}, _card.distance, regular, theme.text);
  _ui.LabelLine({inner.left + column, y, inner.right, y + line}, _card.light, regular, theme.text);
  y += line;
  if (!_card.flight.empty())
  {
    _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.flight, regular, theme.text);
    y += line;
  }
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
  if (!_card.when.empty())
  {
    _ui.LabelLine({inner.left, y, inner.right, y + line}, _card.when, regular, theme.needs);
    y += line;
  }
  if (!_card.members.empty())
  {
    y += padding * 0.5f;
    ShowMembers(_ui, {inner.left, y, inner.right, y + target}, _card);
    y += target;
  }
  y += padding;

  if (_card.answer.has_value())
  {
    if (_ui.Button(NeuronClient::MakeId("card-answer"), {inner.left, y, inner.right, y + target}, L"Answer", viewBase))
    {
      m_cardJump = _card.answer;
    }
  }
  else if (_card.hasBase || _card.lastStrike.has_value() || send)
  {
    const float gap = padding * 0.5f;
    Rect first = {inner.left, y, inner.right, y + target};
    Rect second = first;
    const bool leading = _card.hasBase || _card.lastStrike.has_value();
    if (leading && send)
    {
      first.right = inner.left + inner.Width() * 0.45f - gap * 0.5f;
      second = {first.right + gap, y, inner.right, y + target};
    }
    if (_card.hasBase && _ui.Button(NeuronClient::MakeId("card-view-base"), first, L"View base ↗", viewBase))
    {
      m_viewBase = true;
    }
    ShowLastStrike(_ui, first, _card);
    if (send && _ui.Button(NeuronClient::MakeId("card-send"), leading ? second : first, sendLabel, NeuronClient::Emphasis::Secondary))
    {
      OpenOrders(_card);
    }
  }
  if (_card.answer.has_value() || _card.hasBase || _card.lastStrike.has_value() || send)
  {
    y += target + padding * 0.5f;
  }
  ShowSkyLook(_ui, {inner.left, y, inner.right, y + target}, _card);
  ShowLook(_ui, {inner.left, y, inner.right, y + target}, _card);
}

void SystemScreen::ShowLastStrike(NeuronClient::Ui& _ui, const Rect& _row, const BodyCard& _card)
{
  if (!_card.hasBase && _card.lastStrike.has_value() &&
      _ui.Button(NeuronClient::MakeId("card-last-strike"), _row, L"Last strike", NeuronClient::Emphasis::Secondary))
  {
    m_strike.Close();
    m_discovery.Close();
    m_chronicle.Close();
    m_strikeReport.Open(*_card.lastStrike);
  }
}

void SystemScreen::ShowLook(NeuronClient::Ui& _ui, const Rect& _row, const BodyCard& _card)
{
  // Where raiders fly from, a drone or a buoy counts them again, beside the strike (D432).
  if (!_card.countAgain.empty() && !m_panes.empty())
  {
    if (_ui.Button(NeuronClient::MakeId("card-count-again"), _row, _card.countAgain, NeuronClient::Emphasis::Secondary))
    {
      m_discovery.Close();
      m_strike.Close();
      m_strikeReport.Close();
      m_chronicle.Close();
      m_send.Open({std::nullopt, _card.body});
    }
    return;
  }
  // Never beside a sky look: that is of another group's body, and the story's first sites are the home's.
  if (!_card.look.empty() && !_card.skyLooks.has_value() &&
      _ui.Button(NeuronClient::MakeId("card-look"), _row, _card.look, NeuronClient::Emphasis::Secondary))
  {
    m_send.Close();
    m_strike.Close();
    m_strikeReport.Close();
    m_chronicle.Close();
    m_discovery.Open(_card.body);
  }
}

void SystemScreen::ShowDiscovery(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, SimDuration _startSinceMonday,
                                 SystemScreenResult& _result)
{
  const std::optional<CommonLogic::BodyId> body = m_discovery.Body();
  if (!body.has_value())
  {
    return;
  }
  // The first base with a survey ship docked there, unless another's is at work there already.
  InspectOffer offer;
  const Pane* from = nullptr;
  for (const Pane& pane : m_panes)
  {
    const InspectOffer own = pane.orders.inspectOffer ? pane.orders.inspectOffer(*body) : InspectOffer{};
    if (own.ends.has_value() || (own.ship.has_value() && !offer.ship.has_value() && !offer.ends.has_value()))
    {
      offer = own;
      from = &pane;
    }
  }
  const DiscoverySheetResult sheet = m_discovery.Show(_ui, _area, _frame.feed, offer, _startSinceMonday);
  if (sheet.inspect.has_value() && from != nullptr)
  {
    m_noticeAt = _ui.Now();
    m_reported = false;
    m_stroke = _ui.Animating();
    m_refused = !from->orders.SendShip(*sheet.inspect, *body, CommonLogic::ShipErrand::Inspect, CommonLogic::Temperament::Steady);
    if (!m_refused)
    {
      _result.queued = true;
      m_queuedOrder = m_submitted;
      m_discovery.Close();
    }
  }
  if (sheet.show.has_value())
  {
    m_map.SelectMark(MapMark{MapMarkKind::Body, sheet.show->index, {}}, true);
  }
  if (sheet.close || sheet.show.has_value())
  {
    m_discovery.Close();
  }
}

void SystemScreen::ShowSkyLook(NeuronClient::Ui& _ui, const Rect& _row, const BodyCard& _card)
{
  // The sky look (C-63): a look of the home's Array points it at this body's group for a day, where it
  // sees twice as far. With no look held it says so, and offers nothing.
  if (!_card.skyLooks.has_value() || m_panes.empty())
  {
    return;
  }
  const std::int32_t looks = *_card.skyLooks;
  if (looks < 1)
  {
    TextStyle style = _ui.Body();
    style.singleLine = true;
    _ui.LabelLine(_row, L"The Array holds no look now", style, _ui.Colors().mutedText);
    return;
  }
  if (_ui.Button(NeuronClient::MakeId("card-point-array"), _row,
                 std::format(L"Point the Array here · {} {}", looks, looks == 1 ? L"look" : L"looks"), NeuronClient::Emphasis::Secondary))
  {
    static_cast<void>(m_panes.front().orders.PointArray(_card.body));
  }
}

void SystemScreen::ShowKeyTargets(NeuronClient::Ui& _ui, SystemScreenResult& _result)
{
  // The map's tags and pointers as targets the keys reach: Enter on one does what a tap does, and a
  // second Enter on an owned outpost enters it (M52). A tap on one is the map's already.
  const NeuronClient::Theme& theme = _ui.Colors();
  const float keyline = _ui.Pixels(FOCUS_KEYLINE_MILLIMETERS);
  for (const SystemView::KeyTarget& target : m_map.KeyTargets())
  {
    const NeuronClient::WidgetId id =
      NeuronClient::MakeId("map-key-target", static_cast<std::uint64_t>(target.mark.kind) * 65'536U + target.mark.index);
    const bool tapped = std::ranges::any_of(
      _ui.Input(), [&](const NeuronClient::InputEvent& _event)
      { return _event.kind == NeuronClient::InputKind::Tap && target.rect.Inflated(_ui.TargetPixels() * 0.5f).Contains(_event.position); });
    if (_ui.Area(id, target.rect) && !tapped)
    {
      m_map.Activate(target.mark);
      _result.redrawAfterWallMilliseconds =
        std::min(_result.redrawAfterWallMilliseconds.value_or(GLIDE_FRAME_MILLISECONDS), GLIDE_FRAME_MILLISECONDS);
    }
    if (_ui.KeyboardFocus() == id)
    {
      // A keyline of the ground outside the ring, which alone is too faint against the corona (M52).
      _ui.Draw().StrokeRect(target.rect.Inflated(FOCUS_RING_OUTSET_PIXELS + keyline * 0.5f), theme.background, keyline,
                            _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
    }
  }
}

void SystemScreen::ShowReadout(NeuronClient::Ui& _ui, const Rect& _area, const ScaleReadout& _readout)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.FillRect(_area, theme.background.WithAlpha(WORLD_LABEL_BACKING_ALPHA), _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
  const float gap = _ui.Pixels(CLUSTER_GAP_MILLIMETERS);
  const float line = _ui.Measure(L"0", _ui.Body(), _area.Width()).height;
  TextStyle distance = BoldBody(_ui);
  distance.singleLine = true;
  TextStyle light = _ui.Body();
  light.singleLine = true;
  _ui.LabelLine({_area.left + gap, _area.top, _area.right - gap, _area.top + line}, _readout.distance, distance, theme.text);
  // The bar, true at the middle of the view: a level line with a tick at each end.
  const float barTop = _area.top + line;
  const float barMiddle = barTop + _ui.Pixels(READOUT_BAR_MILLIMETERS) * 0.5f;
  const float left = _area.left + gap;
  const float right = left + _ui.Pixels(_readout.barMillimeters);
  const float tick = _ui.Pixels(READOUT_BAR_MILLIMETERS) * 0.5f;
  draw.Line({left, barMiddle}, {right, barMiddle}, 2.0f, theme.text);
  draw.Line({left, barMiddle - tick}, {left, barMiddle + tick}, 2.0f, theme.text);
  draw.Line({right, barMiddle - tick}, {right, barMiddle + tick}, 2.0f, theme.text);
  _ui.LabelLine({_area.left + gap, barTop + _ui.Pixels(READOUT_BAR_MILLIMETERS), _area.right - gap, _area.bottom}, _readout.light, light,
                theme.mutedText);
}

void SystemScreen::ShowMembers(NeuronClient::Ui& _ui, const Rect& _row, const BodyCard& _card)
{
  const float target = _ui.TargetPixels();
  const float gap = _ui.Pixels(CLUSTER_GAP_MILLIMETERS);
  const float padding = _ui.Pixels(CARD_PADDING_MILLIMETERS);
  std::vector<float> widths;
  float total = 0.0f;
  for (const CardMember& member : _card.members)
  {
    widths.push_back(std::max(target, _ui.Measure(member.name, BoldBody(_ui), _row.Width()).width + padding * 2.0f));
    total += widths.back() + (widths.size() > 1 ? gap : 0.0f);
  }
  const auto chip = [&](std::size_t _index, const Rect& _at)
  {
    const CardMember& member = _card.members[_index];
    const NeuronClient::WidgetId id =
      NeuronClient::MakeId("card-member", static_cast<std::uint32_t>(member.mark.kind) * 65'536U + member.mark.index);
    if (_ui.Button(id, _at, member.name, NeuronClient::Emphasis::Quiet))
    {
      m_chosenMember = member.mark;
    }
  };
  if (total <= _row.Width())
  {
    float x = _row.left;
    for (std::size_t index = 0; index < widths.size(); ++index)
    {
      chip(index, {x, _row.top, x + widths[index], _row.bottom});
      x += widths[index] + gap;
    }
    return;
  }
  // Where they do not all fit: "3 moons ▸", and the chips in a popover (M18).
  const bool moons = std::ranges::all_of(_card.members, [](const CardMember& _member) { return _member.mark.kind == MapMarkKind::Body; });
  const std::wstring label = std::format(L"{} {} ▸", _card.members.size(), moons ? L"moons" : L"inside");
  const Rect button = {_row.left, _row.top,
                       std::min(_row.right, _row.left + _ui.Measure(label, BoldBody(_ui), _row.Width()).width + padding * 2.0f),
                       _row.bottom};
  if (_ui.Button(NeuronClient::MakeId("card-members-more"), button, label, NeuronClient::Emphasis::Secondary))
  {
    _ui.OpenPopover(MEMBERS_POPOVER);
  }
  const float width = std::ranges::max(widths);
  const float height = static_cast<float>(widths.size()) * target + static_cast<float>(widths.size() - 1) * gap;
  static_cast<void>(_ui.Popover(MEMBERS_POPOVER, button, {width, height},
                                [&](NeuronClient::Ui& _inner, const Rect& _content)
                                {
                                  static_cast<void>(_inner);
                                  float y = _content.top;
                                  for (std::size_t index = 0; index < widths.size(); ++index)
                                  {
                                    chip(index, {_content.left, y, _content.left + width, y + target});
                                    y += target + gap;
                                  }
                                }));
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
  std::vector<std::int32_t> thrusts;
  for (const Pane& pane : m_panes)
  {
    // The drives are the empire's, so the base that has heard of the most says what there is.
    if (pane.orders.sendThrusts.size() > thrusts.size())
    {
      thrusts = pane.orders.sendThrusts;
    }
    const std::vector<SendOption> own = pane.orders.SendOptions(*sending);
    options.insert(options.end(), own.begin(), own.end());
  }
  BaseSnapshot shown;
  shown.now = _frame.feed.now;
  shown.startSinceMonday = _startSinceMonday;
  const SendSheetResult sheet = m_send.Show(_ui, _area, shown, options, thrusts);
  if (const std::optional<SendOption> chosen = sheet.send; chosen.has_value())
  {
    m_noticeAt = _ui.Now();
    m_reported = false;
    m_stroke = _ui.Animating();
    m_refused = true;
    const SendOption& send = *chosen;
    for (const Pane& pane : m_panes)
    {
      const bool holds = std::ranges::any_of(pane.snapshot.ships, [&](const BaseShip& _ship) { return _ship.ship == send.ship; });
      if (holds && pane.orders.SendShip(send.ship, send.to, send.errand, send.temperament.value_or(CommonLogic::Temperament::Steady),
                                        send.thrustMilliG))
      {
        _result.queued = true;
        m_queuedOrder = m_submitted;
        m_refused = false;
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

void SystemScreen::ShowStrikeReport(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, SimDuration _startSinceMonday)
{
  if (!m_strikeReport.Order().has_value())
  {
    return;
  }
  const CommonLogic::OrderRecord* const record = _frame.feed.view->FindOrder(*m_strikeReport.Order());
  const std::optional<StrikeStory> story =
    record != nullptr ? StrikeStoryOf(*record, *_frame.feed.system, _startSinceMonday) : std::nullopt;
  if (!story.has_value() || m_strikeReport.Show(_ui, _area, *record, *story, _startSinceMonday))
  {
    m_strikeReport.Close();
  }
}

void SystemScreen::ShowChronicle(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, SimDuration _startSinceMonday)
{
  if (!m_chronicle.IsOpen())
  {
    return;
  }
  const ChronicleSheetResult sheet = m_chronicle.Show(_ui, _area, _frame.feed, _startSinceMonday);
  if (sheet.show.has_value())
  {
    // A record of the story opens whole; anything else is shown where it happened.
    const CommonLogic::ChronicleEntry& entry = *sheet.show;
    const bool story = entry.kind == CommonLogic::ChronicleKind::Found;
    Route(_frame, {story ? RailJump::Kind::Discovery : RailJump::Kind::None, story ? entry.what : 0U, entry.body}, std::nullopt);
    m_map.SelectMark(MapMark{MapMarkKind::Body, entry.body.index, {}}, true);
  }
  if (sheet.close || sheet.show.has_value())
  {
    m_chronicle.Close();
  }
}

void SystemScreen::OpenOrders(const BodyCard& _card)
{
  m_discovery.Close();
  m_strikeReport.Close();
  m_chronicle.Close();
  if (_card.canStrike)
  {
    m_strike.Open(_card.body);
    return;
  }
  m_send.Open({std::nullopt, _card.body});
}

void SystemScreen::ShowStrike(NeuronClient::Ui& _ui, const Rect& _area, const Frame& _frame, SimDuration _startSinceMonday,
                              SystemScreenResult& _result)
{
  const std::optional<CommonLogic::BodyId> target = m_strike.Target();
  if (!target.has_value())
  {
    return;
  }
  // The strike sheet on this body (D419): from the first base with a guard ship docked, or the one chosen.
  std::vector<StrikeOffer> offers;
  std::vector<const Pane*> from;
  for (const Pane& pane : m_panes)
  {
    if (const std::optional<StrikeOffer> offer = pane.orders.strikeOffer ? pane.orders.strikeOffer(*target) : std::nullopt;
        offer.has_value())
    {
      offers.push_back(*offer);
      from.push_back(&pane);
    }
  }
  const CommonLogic::SeatLocation& seat = _frame.feed.location;
  const auto preview = [&](std::size_t _offer, const StrikeChoice& _choice)
  {
    // Aboard a ship the seat has no body: the word is dated at the base the strike leaves from.
    const Pane& pane = *from[_offer];
    return pane.orders.strikePreview(offers[_offer], _choice, seat.flight.has_value() ? pane.body : seat.body);
  };
  const StrikeSheetResult sheet = m_strike.Show(_ui, _area, offers, preview, _frame.feed.now, _startSinceMonday);
  if (sheet.send.has_value() && *sheet.send < from.size())
  {
    m_noticeAt = _ui.Now();
    m_reported = false;
    m_stroke = _ui.Animating();
    m_refused = !from[*sheet.send]->orders.sendStrike(offers[*sheet.send], m_strike.Choice());
    if (!m_refused)
    {
      _result.queued = true;
      m_queuedOrder = m_submitted;
      m_strike.Close();
    }
  }
  if (sheet.close)
  {
    m_strike.Close();
  }
}

std::optional<SystemTab> SystemScreen::ShowFooter(NeuronClient::Ui& _ui, const Rect& _area, bool _outpost, bool _ground)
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
  const auto age = _ui.Now() - m_noticeAt.value_or(_ui.Now());
  if (age >= NeuronClient::NOTICE_MILLISECONDS)
  {
    m_noticeAt.reset();
  }
  if (m_noticeAt)
  {
    _ui.WakeAfter(NeuronClient::NOTICE_MILLISECONDS - age);
    const auto ink = m_refused ? theme.warning : theme.accent;
    const float radius = icon * 0.45f;
    _ui.DrawGlyph(m_refused ? NeuronClient::Glyph::Triangle : NeuronClient::Glyph::Arrow,
                  {at.x - radius, at.y - radius, at.x + radius, at.y + radius}, ink);
    m_stroke = m_stroke && _ui.Animating();
    if (m_stroke && !m_refused)
    {
      const float u = _ui.Progress(*m_noticeAt, NeuronClient::CONFIRM_MILLISECONDS);
      if (u < 1.0f)
      {
        draw.StrokeCircle(at, radius + _ui.Pixels(NeuronClient::CONFIRM_OFFSET_MILLIMETERS) * NeuronClient::Respond(u),
                          _ui.Pixels(NeuronClient::STROKE_MILLIMETERS), ink.WithAlpha(0.65f * (1.0f - u) * (1.0f - u)));
      }
    }
    else if (m_stroke && age < NeuronClient::EMPHASIS_MILLISECONDS)
    {
      const float opacity = 1.0f - _ui.Progress(*m_noticeAt + NeuronClient::ERROR_HOLD_MILLISECONDS, NeuronClient::ERROR_FADE_MILLISECONDS);
      draw.StrokeRect(_area.Inflated(-1.0f), ink.WithAlpha(opacity), 1.0f);
    }
  }
  else
  {
    draw.StrokeCircle(at, icon * 0.45f, 1.2f, theme.mutedText);
    draw.FillCircle(at, icon * 0.15f, theme.mutedText);
  }
  const bool phone = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  // On the map it teaches by the way the machine is used, and by what the player has done (M51).
  const bool mouse = _ui.Metrics().interaction == NeuronClient::InteractionMode::Mouse;
  const std::wstring hint = _ground            ? (mouse ? L"Click a field to act on it" : L"Tap a field to act on it")
                            : _outpost         ? (phone ? L"Tap a site to build" : L"Select a site to manage construction")
                            : mouse            ? L"Click a body · drag to pan · wheel to zoom · right-drag to turn and tilt"
                            : m_map.Explored() ? L"Tap a body for its card · twist to turn"
                                               : L"Pinch to zoom · drag to pan";
  _ui.LabelLine({_area.left + spacing * 1.5f + icon, middle - height * 0.5f, phone ? _area.right - spacing : _area.Center().x - spacing,
                 middle + height * 0.5f},
                m_noticeAt ? (m_reported  ? L"Order failed · see Operations"
                              : m_refused ? L"Order could not be queued"
                                          : L"Order queued")
                           : hint,
                small, m_noticeAt ? (m_refused ? theme.warning : theme.text) : theme.mutedText);
  if (phone)
  {
    return std::nullopt;
  }
  std::optional<SystemTab> chosen;
  float x = _area.Center().x;
  // The tabs' keys are secondary to the hint (D313): in the muted colour and smaller than it.
  TextStyle keyStyle = small;
  keyStyle.emPixels *= FOOTER_KEY_SHARE;
  const float keyHeight = height * FOOTER_KEY_SHARE;
  for (const auto& [key, word] : std::array{std::pair{L"1", L"Outpost"}, std::pair{L"2", L"System map"}})
  {
    const float keyWidth = keyHeight * 1.1f;
    const Rect box = {x, middle - keyHeight * 0.6f, x + keyWidth, middle + keyHeight * 0.6f};
    draw.StrokeRect(box, theme.mutedText.WithAlpha(0.5f), 1.0f);
    TextStyle centered = keyStyle;
    centered.align = NeuronClient::TextAlign::Center;
    _ui.LabelLine(box, key, centered, theme.mutedText);
    x = box.right + spacing * 0.5f;
    const float wordWidth = _ui.Measure(word, keyStyle, _area.Width()).width + 2.0f;
    _ui.LabelLine({x, middle - keyHeight * 0.5f, x + wordWidth, middle + keyHeight * 0.5f}, word, keyStyle, theme.mutedText);
    const SystemTab tab = key[0] == L'1' ? SystemTab::Outpost : SystemTab::SystemMap;
    if (_ui.Area(NeuronClient::MakeId("system-footer-tab", static_cast<std::size_t>(tab)),
                 {box.left, _area.top, x + wordWidth, _area.bottom}))
    {
      chosen = tab;
    }
    x += wordWidth + spacing * 1.5f;
  }
  if (mouse && !_outpost)
  {
    // The map's keys, as chips, as far as they fit: "+ − zoom · Q E turn · R F tilt · Home recenter".
    const std::array<std::pair<std::array<std::wstring_view, 2>, std::wstring_view>, 4> keys = {
      {{{L"+", L"−"}, L"zoom"}, {{L"Q", L"E"}, L"turn"}, {{L"R", L"F"}, L"tilt"}, {{L"Home", L""}, L"recenter"}}};
    TextStyle centered = small;
    centered.align = NeuronClient::TextAlign::Center;
    for (const auto& [chips, word] : keys)
    {
      float width = _ui.Measure(word, small, _area.Width()).width + 2.0f;
      for (const std::wstring_view chip : chips)
      {
        width +=
          chip.empty() ? 0.0f : std::max(height * 1.1f, _ui.Measure(chip, small, _area.Width()).width + height * 0.4f) + spacing * 0.3f;
      }
      if (x + width > _area.right - spacing)
      {
        break;
      }
      for (const std::wstring_view chip : chips)
      {
        if (chip.empty())
        {
          continue;
        }
        const float chipWidth = std::max(height * 1.1f, _ui.Measure(chip, small, _area.Width()).width + height * 0.4f);
        const Rect box = {x, middle - height * 0.6f, x + chipWidth, middle + height * 0.6f};
        draw.StrokeRect(box, theme.mutedText.WithAlpha(0.6f), 1.0f);
        _ui.LabelLine(box, chip, centered, theme.mutedText);
        x = box.right + spacing * 0.3f;
      }
      const float wordWidth = _ui.Measure(word, small, _area.Width()).width + 2.0f;
      _ui.LabelLine({x, middle - height * 0.5f, x + wordWidth, middle + height * 0.5f}, word, small, theme.mutedText);
      x += wordWidth + spacing * 1.5f;
    }
  }
  return chosen;
}

} // namespace GameApp
