#include "pch.h"

#include "BaseScreen.h"

#include "BaseArt.h"
#include "DesignTokens.h"
#include "OutpostCues.h"
#include "SeatText.h"
#include "StationParts.h"
#include "TopBar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::SimTime;
using NeuronClient::Color;
using NeuronClient::Point;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

// Where each site stands on the body, by index (ADR-030): Command in the middle of the face, the next
// five on an inner ring on the surface, and the four that Command 2 to 5 open on an outer ring by the
// rim, in the gaps of the inner one. A site never moves as the base grows, and the rule is the same
// in every layout. Angles are in degrees from the right, clockwise (the screen's y runs down).
struct SitePlace
{
  float angleDegrees = 0.0f;
  float radiusShare = 0.0f; // of the body's radius
};
constexpr std::array<SitePlace, 10> SITE_PLACES = {{{0.0f, 0.0f},
                                                    {234.0f, 0.56f},
                                                    {306.0f, 0.56f},
                                                    {180.0f, 0.56f},
                                                    {0.0f, 0.56f},
                                                    {90.0f, 0.56f},
                                                    {270.0f, 0.87f},
                                                    {135.0f, 0.87f},
                                                    {45.0f, 0.87f},
                                                    {207.0f, 0.87f}}};

// The walls (D131): a ring just outside the body, and their badge on it in the one gap the sites
// leave on the rim, to the upper right.
constexpr float WALLS_RING_SHARE = 1.05f;
constexpr float WALLS_BADGE_ANGLE_DEGREES = 315.0f;

constexpr float SITE_MARK_SHARE = 0.125f; // a site's disc, against the body's radius
constexpr double SITE_MARK_LARGEST_MILLIMETERS = 7.5;
constexpr double SITE_MARK_SMALLEST_MILLIMETERS = 4.5; // a disc as wide as the smallest target
constexpr double PANEL_PADDING_MILLIMETERS = NeuronClient::PANEL_PADDING_MILLIMETERS;
constexpr double QUEUE_WIDTH_MILLIMETERS = 80.0;
constexpr double SHEET_WIDTH_MILLIMETERS = 105.0;
constexpr float SHEET_SHARE_OF_MAIN = 0.58f;
constexpr float BODY_SHARE_OF_SQUARE = 0.45f;            // the body's radius against the side of the square it has
constexpr double BODY_LARGEST_RADIUS_MILLIMETERS = 85.0; // on a large desktop the body stops growing
constexpr float DOCKED_ORBIT_SHARE = 1.16f;              // the docked ships' orbit, the outermost thing drawn round the body
constexpr int BODY_CLEARING_STEPS = 24;                  // halvings of the search for the body's left edge beside the title

// The light falls from the upper left and a little towards the viewer, as on the map's spheres. Inside
// the system screen it falls from the star instead, exactly as the map has it (D189, D193).
constexpr float LIGHT_RIGHT = -0.55f;
constexpr float LIGHT_UP = 0.45f;
constexpr float LIGHT_TOWARD = 0.70f;
constexpr NeuronClient::WidgetId UPGRADE_PICKER = NeuronClient::MakeId("base-upgrade-picker");

// The base as its station (D296, D303, Design/3DPlan.md section 3). The body's limb fills the foot of the area, its
// disc far larger than the area and its centre below it.
constexpr float LIMB_SHARE = 0.17f;                      // of the area's height, kept under the station for the limb and its works
constexpr float LIMB_LARGEST_RADIUS_PIXELS = 1.0e6f;     // a limb flatter than this is drawn as this
constexpr double STATION_MARK_MILLIMETERS = 5.0;         // a callout's mark, half its size: a full target and a little more
constexpr double STATION_CALLOUT_GAP_MILLIMETERS = 1.2;  // between a mark, its label, the station and the next mark
constexpr double STATION_LEAST_WIDTH_MILLIMETERS = 14.0; // the narrowest the station is drawn between its callouts
constexpr float STATION_MARK_DRAWN_SHARE = 1.25f;        // how far a mark's shape and halo reach, of its half-size
constexpr double STATION_HAIRLINE_MILLIMETERS = 0.18;    // a callout's line to what it names
constexpr std::size_t STATION_MOST_COLUMNS = 4;          // of marks on one side of the station
constexpr float SURFACE_WORK_SHARE = 0.32f;              // how far a work on the surface stands from the axis, of the station's box
// A work on the surface is a point of light some 850 km off: these are pixels, not millimetres, so it does not grow with
// the screen's density.
constexpr float SURFACE_WORK_BELOW_PIXELS = 2.0f;
constexpr float SURFACE_WORK_LAMP_PIXELS = 1.5f;
constexpr float SURFACE_WORK_GLOW_PIXELS = 5.0f;
constexpr double STATION_REST_RADIANS = 20.0 * std::numbers::pi / 180.0; // turned a little at rest, so its depth shows
// The station's light, as the bench lights it (ADR-072): the star, the fill from the body below, and what reaches every
// face, as much as the planets' night side keeps (ADR-041).
constexpr std::array<float, 4> STATION_STAR_COLOR = {1.00f, 0.96f, 0.90f, 0.0f};
constexpr std::array<float, 4> STATION_FILL_COLOR = {0.14f, 0.18f, 0.24f, 0.0f};
constexpr std::array<float, 4> STATION_AMBIENT = {0.035f, 0.035f, 0.04f, 0.0f};

[[nodiscard]] Point SiteCenter(std::size_t _site, Point _center, float _radius) noexcept
{
  const SitePlace& place = SITE_PLACES[std::min(_site, SITE_PLACES.size() - 1)];
  const float angle = place.angleDegrees * std::numbers::pi_v<float> / 180.0f;
  return {_center.x + place.radiusShare * _radius * std::cos(angle), _center.y + place.radiusShare * _radius * std::sin(angle)};
}

[[nodiscard]] bool Overlaps(const Rect& _a, const Rect& _b) noexcept
{
  return _a.left < _b.right && _b.left < _a.right && _a.top < _b.bottom && _b.top < _a.bottom;
}

/// The body's radius in the area it is given, as ShowBody draws it.
[[nodiscard]] float BodyRadius(const NeuronClient::Ui& _ui, const Rect& _area) noexcept
{
  const float side = std::max(1.0f, std::min(_area.Width(), _area.Height()));
  return std::min(side * BODY_SHARE_OF_SQUARE, _ui.Pixels(BODY_LARGEST_RADIUS_MILLIMETERS));
}

/// How far the docked ships' orbit, drawn round the body in _area, stands clear of _keep: negative where it
/// reaches into it.
[[nodiscard]] float Clearance(const NeuronClient::Ui& _ui, const Rect& _area, const Rect& _keep) noexcept
{
  const Point center = _area.Center();
  const float dx = std::max({_keep.left - center.x, 0.0f, center.x - _keep.right});
  const float dy = std::max({_keep.top - center.y, 0.0f, center.y - _keep.bottom});
  return std::hypot(dx, dy) - BodyRadius(_ui, _area) * DOCKED_ORBIT_SHARE;
}

/// The left edge for the body's area that keeps what is drawn round the body _gap clear of _keep, moving it
/// right from _area.left no further than it must. The body is centred in its area and never grows as the area
/// narrows, so the clearance only grows as the edge moves right, and halving finds the least move. Where the
/// body already stands clear, the edge does not move.
[[nodiscard]] float LeftClearOf(const NeuronClient::Ui& _ui, const Rect& _area, const Rect& _keep, float _gap) noexcept
{
  if (Clearance(_ui, _area, _keep) >= _gap)
  {
    return _area.left;
  }
  float blocked = _area.left;
  float clear = std::max(_area.left, _area.right - 1.0f);
  for (int step = 0; step < BODY_CLEARING_STEPS; ++step)
  {
    const float middle = 0.5f * (blocked + clear);
    if (Clearance(_ui, {middle, _area.top, _area.right, _area.bottom}, _keep) >= _gap)
    {
      clear = middle;
    }
    else
    {
      blocked = middle;
    }
  }
  return clear;
}

[[nodiscard]] TextStyle BoldBody(const NeuronClient::Ui& _ui)
{
  return {_ui.Body().emPixels, NeuronClient::FontWeight::Bold, NeuronClient::TextAlign::Leading, true};
}

[[nodiscard]] TextStyle OneLine(const NeuronClient::Ui& _ui)
{
  TextStyle style = _ui.Body();
  style.singleLine = true;
  return style;
}

/// "+6/day", as the rules compute the rate (per day, not per hour).
[[nodiscard]] std::wstring RateText(std::int64_t _ratePerDayTenths)
{
  return std::format(L"{}{}/day", _ratePerDayTenths >= 0 ? L"+" : L"", UnitsText(_ratePerDayTenths));
}

/// How far along a build is, from 0 to 1.
[[nodiscard]] float Progress(const BaseQueueEntry& _entry, SimTime _now) noexcept
{
  const std::optional<SimTime> start = _entry.Start();
  if (!start.has_value() || _entry.finishes <= *start)
  {
    return 0.0f;
  }
  const double done = (_now - *start).InSeconds() / (_entry.finishes - *start).InSeconds();
  return static_cast<float>(std::clamp(done, 0.0, 1.0));
}

/// How far along an item of the Lab's queue is, from 0 to 1.
[[nodiscard]] float Progress(const BaseResearchEntry& _entry, SimTime _now) noexcept
{
  const std::optional<SimTime> start = _entry.Start();
  if (!start.has_value() || _entry.finishes <= *start)
  {
    return 0.0f;
  }
  const double done = (_now - *start).InSeconds() / (_entry.finishes - *start).InSeconds();
  return static_cast<float>(std::clamp(done, 0.0, 1.0));
}

// The job under way (D201): its arc twice the old 3 pixels at the least, and heavier with the mark on a
// dense screen, over a dim full track; its head a bright dot in a soft glow that pulses with LIVE.
constexpr float ACTIVE_ARC_LEAST_PIXELS = 6.0f;
// LIVE's dot in the outpost's title, as large as the top bar chip's (D201): 1.6 mm across, and never under
// the word's x-height, about half its em.
constexpr double LIVE_DOT_MILLIMETERS = 1.6;
constexpr float LIVE_DOT_LEAST_EM = 0.55f;
constexpr float ACTIVE_ARC_SHARE = 0.14f; // of the mark's radius

/// The ring of the job under way just outside a mark of _mark radius about _center, _progress of the way
/// round from the top, its head at _pulse of its full brightness.
void DrawActiveRing(NeuronClient::DrawList& _draw, Point _center, float _mark, Color _color, Color _head, Color _shade, float _progress,
                    float _pulse)
{
  const float width = std::max(ACTIVE_ARC_LEAST_PIXELS, _mark * ACTIVE_ARC_SHARE);
  const float radius = _mark + width;
  // The track is dark under the arc, so that the ring reads on a bright surface as on space.
  _draw.StrokeCircle(_center, radius, width, _shade.WithAlpha(0.6f));
  _draw.StrokeCircle(_center, radius, width * 0.3f, _color.WithAlpha(0.35f));
  DrawArc(_draw, _center, radius, width, _color, _progress);
  const float angle = (std::clamp(_progress, 0.0f, 1.0f) - 0.25f) * 2.0f * std::numbers::pi_v<float>;
  const Point head = {_center.x + radius * std::cos(angle), _center.y + radius * std::sin(angle)};
  _draw.FillGlow(head, width * 2.6f, _color.WithAlpha(0.6f * _pulse));
  _draw.FillCircle(head, width * 0.95f, _shade);
  _draw.FillCircle(head, width * 0.7f, _head.WithAlpha(0.55f + 0.45f * _pulse));
}

/// A job's place in the queue on a small pill: at the lower right of its mark, or, in a row of the
/// queue, under its sign (D201).
void DrawQueuePlace(NeuronClient::Ui& _ui, Point _at, float _mark, std::size_t _place, bool _under = false)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  TextStyle style = {_ui.Body().emPixels * 0.72f, NeuronClient::FontWeight::Bold, NeuronClient::TextAlign::Center, true};
  const std::wstring text = QueuePlaceText(_place);
  const NeuronClient::Size size = _ui.Measure(text, style, _mark * 4.0f);
  const float width = size.width + _ui.Pixels(1.2);
  const float height = size.height + _ui.Pixels(0.3);
  const Point center = _under ? Point{_at.x, _at.y + _mark * 0.95f} : Point{_at.x + _mark * 0.74f, _at.y + _mark * 0.74f};
  const Rect pill = {center.x - width * 0.5f, center.y - height * 0.5f, center.x + width * 0.5f, center.y + height * 0.5f};
  _ui.Draw().FillRect(pill, theme.raised, height * 0.5f);
  _ui.Draw().StrokeRect(pill, theme.mutedText.WithAlpha(0.7f), 1.0f, height * 0.5f);
  _ui.LabelLine(pill, text, style, theme.text);
}

/// What a row of the queue builds: "Upgrading Mine 1", or a new module on its site.
[[nodiscard]] std::wstring QueueLine(const BaseQueueEntry& _entry)
{
  std::wstring what = _entry.level > 1       ? std::format(L"Upgrading {}", ModuleLevelName(_entry.kind, _entry.level - 1))
                      : _entry.site == WALLS ? std::wstring(L"New, round the base")
                                             : std::format(L"New, on site {}", _entry.site + 1);
  return what;
}

/// Sends _plan to the colony's governor: with the answer to _request when the sheet was opened from it
/// and it is still unanswered (SB.9), or else alone.
[[nodiscard]] bool SendPlan(const BaseOrders& _orders, const CommonLogic::GovernorPlan& _plan, std::optional<std::uint32_t> _request)
{
  if (_request.has_value())
  {
    if (const std::optional<RequestCard> card = _orders.RequestCardFor(*_request);
        card.has_value() && card->answerable && card->drafted.has_value() && card->drafted->kind == CommonLogic::OrderKind::SetPlan)
    {
      CommonLogic::OrderRequest order = *card->drafted;
      order.plan = _plan;
      return _orders.SendForRequest(*_request, order);
    }
  }
  return _orders.SetPlan(_plan);
}
} // namespace

std::vector<BaseScreen::QueueRow> BaseScreen::QueueRows(const BaseSnapshot& _base, bool _landscape)
{
  std::vector<QueueRow> rows;
  // The builds, up to three in landscape (D180).
  const std::size_t builds = std::min<std::size_t>(_base.queue.size(), 3);
  for (std::size_t index = 0; index < builds; ++index)
  {
    const BaseQueueEntry& entry = _base.queue[index];
    const BaseSite* held = entry.site < _base.sites.size() ? &_base.sites[entry.site] : nullptr;
    QueueRow row;
    row.sign = entry.kind;
    row.title = ModuleLevelName(entry.kind, entry.level);
    row.state = !entry.UnderWay()                           ? std::wstring(L"Waiting")
                : held != nullptr && held->kind.has_value() ? std::wstring(L"Upgrade in progress")
                                                            : std::wstring(L"Construction in progress");
    row.underWay = entry.UnderWay();
    row.finishes = entry.finishes;
    row.progress = Progress(entry, _base.now);
    row.site = entry.site;
    rows.push_back(std::move(row));
  }
  // The Lab's queue, a row an item, after the builds (ADR-031). Its slots are the Lab's, not the
  // build queue's, so the row names its own and the heading does not count it (on a phone, the slot alone, which is all its strip holds); a tap opens the Lab's sheet on its research.
  std::optional<std::uint32_t> lab;
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (_base.sites[site].kind == ModuleKind::Lab)
    {
      lab = site;
    }
  }
  for (std::size_t place = 0; place < _base.research.size(); ++place)
  {
    const BaseResearchEntry& entry = _base.research[place];
    QueueRow row;
    row.sign = ModuleKind::Lab;
    row.title = ResearchLabel(entry.item);
    row.state = _landscape ? std::format(L"Lab {} of {} · {}", place + 1, CommonLogic::RESEARCH_QUEUE_SLOTS,
                                         entry.UnderWay() ? L"in progress" : L"waiting")
                           : std::format(L"Lab {} of {}", place + 1, CommonLogic::RESEARCH_QUEUE_SLOTS);
    row.underWay = entry.UnderWay();
    row.finishes = entry.finishes;
    row.progress = Progress(entry, _base.now);
    row.site = lab;
    row.research = true;
    rows.push_back(std::move(row));
  }
  // The phone's strip has room for one: what finishes first, of the builds and the research.
  if (!_landscape && rows.size() > 1)
  {
    const auto first = std::ranges::min_element(rows, {}, &QueueRow::finishes);
    rows = {*first};
  }
  return rows;
}

void BaseScreen::OpenSend(const SendRequest& _request) noexcept
{
  m_sheet.Close();
  m_answer.Close();
  m_offer.Close();
  m_request.Close();
  m_plan.Close();
  m_supply.Close();
  m_selected.reset();
  m_send.Open(_request);
  m_sendAnswers.reset();
}

void BaseScreen::FaceStar(float _right, float _up, float _toward) noexcept
{
  const float length = std::sqrt(_right * _right + _up * _up + _toward * _toward);
  if (length > 0.0f)
  {
    m_starLight = std::array<float, 3>{_right / length, _up / length, _toward / length};
  }
}

void BaseScreen::Jump(const RailJump& _jump) noexcept
{
  m_markQueue = false;
  m_markPlace.reset();
  m_hintSheet = _jump.fromHint ? std::optional<RailJump>{_jump} : std::nullopt;
  switch (_jump.kind)
  {
  case RailJump::Kind::Site:
    m_selected = _jump.index;
    m_answer.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_send.Close();
    m_sheet.Open(_jump.index, _jump.module);
    break;
  case RailJump::Kind::Answer:
    // A decision opens its answer sheet where the site sheet would stand (ADR-036).
    m_selected.reset();
    m_sheet.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_send.Close();
    m_answer.Open(_jump.index);
    break;
  case RailJump::Kind::Opportunity:
    // An offer opens its sheet where the site sheet would stand (D120, ADR-033).
    m_selected.reset();
    m_sheet.Close();
    m_answer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_send.Close();
    m_offer.Open(_jump.index);
    break;
  case RailJump::Kind::Request:
    // A governor's request opens its sheet where the site sheet would stand (SB.6, ADR-062).
    m_selected.reset();
    m_sheet.Close();
    m_answer.Close();
    m_offer.Close();
    m_send.Close();
    m_plan.Close();
    m_supply.Close();
    m_request.Open(_jump.index);
    break;
  case RailJump::Kind::Queue:
    m_markQueue = true;
    break;
  case RailJump::Kind::Ship:
    // A hint's ship: its send sheet, where the sheet would stand (SA.7), its sends to the body the hint
    // names first (C-04).
    m_selected.reset();
    OpenSend({_jump.index, std::nullopt, _jump.to});
    break;
  case RailJump::Kind::Standing:
    // A hint's standing answer, alone on the answer sheet (SA.7).
    m_selected.reset();
    m_sheet.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_send.Close();
    m_answer.OpenStanding(static_cast<CommonLogic::SituationKind>(_jump.index));
    break;
  case RailJump::Kind::Map:
    // The system screen takes the map; the base on its own has none.
    break;
  case RailJump::Kind::Place:
    // Another body of the group has no planet screen until the zoom of SA.8; the chip that names it
    // is marked instead.
    m_markPlace = _jump.index;
    break;
  case RailJump::Kind::None:
    break;
  }
}

bool BaseScreen::HintPrompts() const noexcept
{
  if (!m_hintSheet.has_value())
  {
    return false;
  }
  // The three sheets a hint opens to act on: a site's, a ship's send and a standing answer (SA.7). A hint
  // that opens a card's sheet, a decision's or a request's, leaves its orders the card's.
  switch (m_hintSheet->kind)
  {
  case RailJump::Kind::Site:
    return m_sheet.Site() == m_hintSheet->index;
  case RailJump::Kind::Ship:
  {
    const std::optional<SendRequest>& sending = m_send.Request();
    return sending.has_value() && sending->ship == m_hintSheet->index;
  }
  case RailJump::Kind::Standing:
    return m_answer.StandingKind() == static_cast<CommonLogic::SituationKind>(m_hintSheet->index);
  case RailJump::Kind::None:
  case RailJump::Kind::Queue:
  case RailJump::Kind::Place:
  case RailJump::Kind::Answer:
  case RailJump::Kind::Opportunity:
  case RailJump::Kind::Map:
  case RailJump::Kind::Request:
    break;
  }
  return false;
}

BaseScreenResult BaseScreen::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const BaseOrders& _orders)
{
  // A sheet the hint opened that has since closed, or opened on something else, is no longer the hint's.
  if (!HintPrompts())
  {
    m_hintSheet.reset();
  }
  BaseScreenResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  m_layout = {};
  m_pulsing = false;

  // Landscape: two panes or more and wider than tall. Otherwise the phone's, or a portrait tablet's.
  const bool landscape = _ui.Class() != NeuronClient::SizeClass::OneColumn && _area.Width() >= _area.Height();
  m_layout.landscape = landscape;

  _ui.Draw().FillRect(_area, theme.background);
  DrawStarField(_ui.Draw(), _area, 0.00012f, 7u);

  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  // Inside the system screen its top bar is the system screen's, which both tabs share (D175).
  const float topHeight = m_offersSystem ? 0.0f : landscape ? target + spacing * 1.5f : 2.0f * target + spacing;
  const Rect topBar = {_area.left, _area.top, _area.right, _area.top + topHeight};
  Rect main = {_area.left, topBar.bottom, _area.right, _area.bottom};
  // The Operations panel (ADR-047): read first, since it opens by itself when something new requires
  // attention, and folded it gives the world its room.
  m_rail.Prepare(_base);
  m_rail.SetClock(m_pulseSeconds);
  Rect railArea;
  if (landscape)
  {
    railArea = {_area.right - m_rail.Width(_ui, _area.Width()), topBar.bottom, _area.right, _area.bottom};
    main.right = railArea.left;
    if (m_rail.Collapsed())
    {
      railArea.bottom = std::min(railArea.bottom, railArea.top + _ui.TargetPixels() * 6.0f);
    }
  }
  else
  {
    // On a phone the strip keeps its own height while the station is drawn: the first hint shows its title and its
    // instruction without the premise, which moves to the arrival (D309), so the station keeps its room.
    float railHeight = m_rail.Height(_ui, _area.Width());
    if (m_station != nullptr && _ui.Class() == NeuronClient::SizeClass::OneColumn && !m_rail.Collapsed())
    {
      railHeight = std::min(railHeight, EventRail::StripHeight(_ui));
    }
    railArea = {_area.left, _area.bottom - railHeight, _area.right, _area.bottom};
    main.bottom = railArea.top;
  }
  m_layout.topBar = topBar;
  m_layout.rail = railArea;

  // The build queue: the lower left in landscape, a band above the rail in portrait.
  const float rowHeight = target + spacing * 0.5f;
  const float headingHeight = _ui.Measure(L"0", BoldBody(_ui), main.Width()).height * 1.5f;
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  // The phone's queue shows the build that ends first; the heading counts the rest.
  const std::size_t rows = std::min<std::size_t>(_base.queue.size(), landscape ? 4 : 1);
  const float emptyLine = _ui.Measure(L"0", _ui.Body(), main.Width()).height;
  const float queueHeight = 2.0f * padding + headingHeight + (rows == 0 ? emptyLine : static_cast<float>(rows) * rowHeight);
  Rect queueArea;
  Rect bodyArea = main;
  if (landscape)
  {
    const float width = std::min(_ui.Pixels(QUEUE_WIDTH_MILLIMETERS), main.Width() * 0.4f);
    queueArea = {main.left + spacing, main.bottom - spacing - queueHeight, main.left + spacing + width, main.bottom - spacing};
  }
  else
  {
    queueArea = {main.left + spacing, main.bottom - spacing - queueHeight, main.right - spacing, main.bottom - spacing * 0.5f};
    bodyArea.bottom = queueArea.top - spacing * 0.5f;
  }
  m_layout.queue = queueArea;

  // The ships strip (SA.3), while the base has a ship: above the queue, a row a ship in landscape
  // and one row in portrait, whose heading counts the rest.
  std::optional<Rect> shipsArea;
  if (!_base.ships.empty())
  {
    const std::size_t shipRows = std::min<std::size_t>(_base.ships.size(), landscape ? 3 : 1);
    const float height = 2.0f * padding + headingHeight + static_cast<float>(shipRows) * rowHeight;
    shipsArea = Rect{queueArea.left, queueArea.top - spacing * 0.5f - height, queueArea.right, queueArea.top - spacing * 0.5f};
    if (!landscape)
    {
      bodyArea.bottom = shipsArea->top - spacing * 0.5f;
    }
  }
  m_layout.ships = shipsArea;

  // The sheet: beside the body in landscape, over the lower screen in portrait. A site's sheet and a
  // decision's answer sheet share the place, and a site tapped closes the answer sheet.
  if (m_sheet.Site().has_value())
  {
    m_answer.Close();
    m_offer.Close();
    m_request.Close();
    m_plan.Close();
    m_supply.Close();
    m_send.Close();
  }
  std::optional<Rect> sheetArea;
  if (m_sheet.Site().has_value() || m_answer.IsOpen() || m_offer.Opportunity().has_value() || m_request.Request().has_value() ||
      m_send.Request().has_value() || m_plan.IsOpen() || m_supply.IsOpen())
  {
    if (landscape)
    {
      const float width = std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), main.Width() * SHEET_SHARE_OF_MAIN);
      sheetArea = Rect{main.right - spacing - width, main.top + spacing, main.right - spacing, main.bottom - spacing};
      bodyArea.right = sheetArea->left;
    }
    else
    {
      sheetArea =
        Rect{_area.left + spacing * 0.5f, topBar.bottom + spacing * 0.5f, _area.right - spacing * 0.5f, _area.bottom - spacing * 0.5f};
    }
  }
  m_layout.sheet = sheetArea;

  // The summary of the outpost: a panel at the upper left in landscape, a line under the bar otherwise.
  Rect summaryArea;
  if (landscape)
  {
    const float lineHeight = _ui.Measure(L"0", _ui.Body(), main.Width()).height;
    summaryArea = {main.left + spacing, main.top + spacing,
                   main.left + spacing + std::min(_ui.Pixels(QUEUE_WIDTH_MILLIMETERS), main.Width() * 0.4f),
                   main.top + spacing + 2.0f * padding + headingHeight + 4.0f * lineHeight};
  }
  else
  {
    const float lineHeight = _ui.Measure(L"0", _ui.Body(), main.Width()).height;
    summaryArea = {main.left + spacing, main.top + spacing * 0.5f, main.right - spacing, main.top + spacing * 0.5f + lineHeight};
    bodyArea.top = summaryArea.bottom;
  }

  // Standing orders at rest (P-12, C-09): on the home base, one line names the standing answer to
  // unknown ships and opens it alone on the answer sheet, with no threat needed.
  std::wstring standing;
  if (m_offersSystem && _base.home)
  {
    if (const std::optional<AnswerOffer> offer = _orders.StandingOfferFor(CommonLogic::SituationKind::UnknownContactInbound);
        offer.has_value())
    {
      const auto chosen = std::ranges::find_if(offer->choices, [](const AnswerChoice& _choice) { return _choice.standing; });
      standing = chosen != offer->choices.end() ? chosen->name : std::wstring{};
    }
  }
  std::optional<Rect> standingArea;
  if (!standing.empty() && !landscape)
  {
    standingArea = Rect{summaryArea.left, summaryArea.bottom, summaryArea.right, summaryArea.bottom + target};
    bodyArea.top = standingArea->bottom;
  }

  // Inside the system screen, the owner's frame (D179, D180): the name and its stats at the upper
  // left, the queue and the ships as panels at the lower left, and the body between them and the rail.
  // In portrait the stats are the one line under the bar, and the panels a band above the rail.
  if (m_offersSystem)
  {
    const float queuePanel = QueuePanelHeight(_ui, _base, landscape);
    const float shipsPanel = ShipsPanelHeight(_ui, _base, landscape);
    if (landscape)
    {
      const float width = std::min(_ui.Pixels(QUEUE_WIDTH_MILLIMETERS), main.Width() * 0.3f);
      summaryArea = {main.left + spacing * 1.5f, main.top + spacing, main.left + spacing * 1.5f + width,
                     main.top + spacing + TitleHeight(_ui)};
      if (!standing.empty())
      {
        standingArea = Rect{summaryArea.left, summaryArea.bottom, summaryArea.right, summaryArea.bottom + target};
      }
      queueArea = {main.left + spacing, main.bottom - spacing - queuePanel, main.left + spacing + width, main.bottom - spacing};
      shipsArea = Rect{queueArea.left, queueArea.top - spacing * 0.5f - shipsPanel, queueArea.right, queueArea.top - spacing * 0.5f};
      bodyArea.left = std::min(main.left + width * 0.6f, bodyArea.right - 1.0f);
      // The body reaches under the panels at the lower left, which are drawn over it, but never under the stats,
      // which are not: on a tablet's two panes it would hide their values.
      bodyArea.left = LeftClearOf(
        _ui, bodyArea,
        standingArea.has_value() ? Rect{summaryArea.left, summaryArea.top, summaryArea.right, standingArea->bottom} : summaryArea, spacing);
    }
    else
    {
      // One strip: the queue, and the ships beside it.
      const float strip = std::max(queuePanel, shipsPanel);
      const float split = main.left + (main.Width() - spacing) * 0.62f;
      queueArea = {main.left + spacing * 0.5f, main.bottom - spacing * 0.5f - strip, split, main.bottom - spacing * 0.5f};
      shipsArea = Rect{split + spacing * 0.5f, queueArea.top, main.right - spacing * 0.5f, queueArea.bottom};
      bodyArea.bottom = std::max(bodyArea.top + 1.0f, queueArea.top - spacing * 0.5f);
    }
    m_layout.queue = queueArea;
    m_layout.ships = shipsArea;
    m_layout.title = landscape ? std::optional<Rect>{summaryArea} : std::nullopt;
  }

  if (m_station != nullptr)
  {
    // In landscape the station stands to the right of the panels at the left: the stats, the queue and the ships.
    float clearRight = bodyArea.left;
    if (landscape)
    {
      clearRight = std::max({clearRight, summaryArea.right, queueArea.right, shipsArea.has_value() ? shipsArea->right : clearRight,
                             standingArea.has_value() ? standingArea->right : clearRight});
    }
    ShowStation(_ui, bodyArea, clearRight, _base);
    result.redrawAfterMilliseconds = m_turn.NextFrameMilliseconds(m_clockMilliseconds);
    // D306: while a built Shield's glow is in view the screen draws fifteen frames a second for its drift, and every
    // frame while a strike on it is seen; neither without a clock to drift or age by.
    if (m_clockMilliseconds.has_value())
    {
      const std::optional<double> shield = SecondsToNextFrame(PaceOf(m_shieldStruck, true, m_shieldOnScreen));
      if (shield.has_value())
      {
        const std::int64_t due = std::max(STATION_FRAME_MILLISECONDS, static_cast<std::int64_t>(std::llround(*shield * 1000.0)));
        result.redrawAfterMilliseconds = std::min(result.redrawAfterMilliseconds.value_or(due), due);
      }
    }
    if (bodyArea.bottom < _area.bottom)
    {
      // The limb goes no lower than the body's area: below it, under the queue and the rail, space as before.
      const Rect below = {_area.left, bodyArea.bottom, _area.right, _area.bottom};
      _ui.Draw().FillRect(below, theme.background);
      DrawStarField(_ui.Draw(), below, 0.00012f, 7u);
    }
  }
  else
  {
    ShowBody(_ui, bodyArea, _base);
  }
  if (m_offersSystem)
  {
    if (landscape)
    {
      ShowTitle(_ui, summaryArea, _base);
    }
    else
    {
      ShowSummary(_ui, summaryArea, _base, true);
    }
    ShowShipsPanel(_ui, *shipsArea, _base);
    ShowQueuePanel(_ui, queueArea, _base);
    if (standingArea.has_value() && ShowStandingLine(_ui, *standingArea, standing))
    {
      Jump({RailJump::Kind::Standing, static_cast<std::uint32_t>(CommonLogic::SituationKind::UnknownContactInbound)});
    }
  }
  else
  {
    ShowSummary(_ui, summaryArea, _base, !landscape);
    ShowQueue(_ui, queueArea, _base);
    if (shipsArea.has_value())
    {
      ShowShips(_ui, *shipsArea, _base);
    }
  }
  if (const std::optional<RailJump> jump = m_rail.Show(_ui, railArea, _base, landscape ? RailForm::Column : RailForm::Strip);
      jump.has_value())
  {
    // On a planet screen of the system screen, a jump may land elsewhere: the system screen routes it.
    if (m_offersSystem)
    {
      result.jump = jump;
    }
    else
    {
      Jump(*jump);
    }
  }
  if (!m_offersSystem)
  {
    ShowTopBar(_ui, topBar, _base);
  }

  const std::optional<std::uint32_t> sheetSite = m_sheet.Site();
  const std::optional<std::uint32_t> answering = m_answer.Situation();
  const std::optional<CommonLogic::SituationKind> standingKind = m_answer.StandingKind();
  const std::optional<std::uint32_t> offering = m_offer.Opportunity();
  const std::optional<SendRequest> sending = m_send.Request();
  const std::optional<std::uint32_t> requesting = m_request.Request();
  if (sheetArea.has_value() && sheetSite.has_value())
  {
    const std::uint32_t site = *sheetSite;
    const std::vector<SiteOffer> offers = _orders.Offers(site);
    // A built Shipyard's sheet offers its ships too (SA.3).
    const bool shipyard = site < _base.sites.size() && _base.sites[site].kind == ModuleKind::Shipyard;
    const std::vector<ShipOffer> ships = shipyard ? _orders.ShipOffers() : std::vector<ShipOffer>{};
    // And a built Lab's, its research (ADR-031).
    const bool lab = site < _base.sites.size() && _base.sites[site].kind == ModuleKind::Lab;
    const std::vector<ResearchOffer> research = lab ? _orders.ResearchOffers() : std::vector<ResearchOffer>{};
    const SiteSheetResult sheet = m_sheet.Show(_ui, *sheetArea, _base, offers, ships, research);
    if (sheet.startResearch.has_value() && _orders.StartResearch(*sheet.startResearch))
    {
      result.queued = true;
    }
    if (sheet.cancelResearch.has_value() && _orders.CancelResearch(*sheet.cancelResearch))
    {
      result.queued = true;
    }
    if (sheet.orderShip.has_value() && _orders.OrderShip(*sheet.orderShip))
    {
      result.queued = true;
    }
    if (sheet.cancelShip.has_value() && _orders.CancelShip(*sheet.cancelShip))
    {
      result.queued = true;
    }
    if (sheet.enqueue.has_value())
    {
      result.queued = _orders.Enqueue(site, *sheet.enqueue);
      if (result.queued)
      {
        m_sheet.Close();
        m_selected.reset();
        m_markQueue = true;
      }
    }
    if (sheet.cancel.has_value() && _orders.Cancel(*sheet.cancel))
    {
      result.queued = true;
      m_sheet.Close();
      m_selected.reset();
    }
    if (sheet.close)
    {
      m_sheet.Close();
      m_selected.reset();
    }
  }
  else if (sheetArea.has_value() && answering.has_value())
  {
    const std::uint32_t situation = *answering;
    const std::optional<AnswerOffer> offer = _orders.AnswerOfferFor(situation);
    if (!offer.has_value())
    {
      // Answered, ended, or no longer the seat's to answer: the sheet has nothing to ask.
      m_answer.Close();
    }
    else
    {
      const AnswerSheetResult sheet = m_answer.Show(_ui, *sheetArea, _base, *offer);
      if (sheet.answer.has_value() && _orders.Answer(situation, *sheet.answer))
      {
        result.queued = true;
        m_answer.Close();
      }
      if (sheet.standing.has_value() && _orders.Standing(situation, *sheet.standing))
      {
        result.queued = true;
      }
      if (sheet.close)
      {
        m_answer.Close();
      }
    }
  }
  else if (sheetArea.has_value() && standingKind.has_value())
  {
    const std::optional<AnswerOffer> offer = _orders.StandingOfferFor(*standingKind);
    if (!offer.has_value())
    {
      m_answer.Close();
    }
    else
    {
      const AnswerSheetResult sheet = m_answer.Show(_ui, *sheetArea, _base, *offer);
      if (sheet.standing.has_value() && _orders.SetStanding(*sheet.standing))
      {
        result.queued = true;
        m_answer.Close();
      }
      if (sheet.close)
      {
        m_answer.Close();
      }
    }
  }
  else if (sheetArea.has_value() && offering.has_value())
  {
    const std::uint32_t opportunity = *offering;
    const std::optional<OpportunityCard> card = _orders.OpportunityCardFor(opportunity);
    if (!card.has_value())
    {
      m_offer.Close();
    }
    else
    {
      const OfferSheetResult sheet = m_offer.Show(_ui, *sheetArea, _base, *card);
      if (sheet.answer.has_value() && _orders.AnswerOpportunity(opportunity, *sheet.answer))
      {
        result.queued = true;
        m_offer.Close();
      }
      if (sheet.close)
      {
        m_offer.Close();
      }
    }
  }
  else if (sheetArea.has_value() && requesting.has_value())
  {
    const std::uint32_t request = *requesting;
    const std::optional<RequestCard> card = _orders.RequestCardFor(request);
    if (!card.has_value())
    {
      m_request.Close();
    }
    else
    {
      const RequestSheetResult sheet = m_request.Show(_ui, *sheetArea, _base, *card);
      if ((sheet.send.has_value() && _orders.SendForRequest(request, *sheet.send)) ||
          (sheet.refuse && _orders.AnswerRequest(request, CommonLogic::RequestAnswer::Refused)) ||
          (sheet.grant && _orders.AnswerRequest(request, CommonLogic::RequestAnswer::Granted)))
      {
        result.queued = true;
        m_request.Close();
      }
      else if (sheet.alterShip.has_value())
      {
        // Alter opens the drafted ship's send sheet; what it sends answers the request (D243).
        OpenSend(*sheet.alterShip);
        m_sendAnswers = request;
      }
      else if (sheet.alterPlan.has_value() && _base.plan.has_value())
      {
        // Alter on a project opens the colony's plan sheet with it; the plan it sends answers the request (SB.9).
        m_request.Close();
        m_plan.OpenAnswering(*_base.plan, *sheet.alterPlan, request);
      }
      if (sheet.close)
      {
        m_request.Close();
      }
    }
  }
  else if (sheetArea.has_value() && m_plan.IsOpen())
  {
    // A governed colony's plan (SB.9): sent whole to its governor.
    if (!_base.plan.has_value())
    {
      m_plan.Close();
    }
    else
    {
      const PlanSheetResult sheet = m_plan.Show(_ui, *sheetArea, *_base.plan, _orders.PlanLands());
      if (sheet.send.has_value() && SendPlan(_orders, *sheet.send, m_plan.Answering()))
      {
        result.queued = true;
        m_plan.Close();
      }
      if (sheet.close)
      {
        m_plan.Close();
      }
    }
  }
  else if (sheetArea.has_value() && m_supply.IsOpen())
  {
    // Home's supply rule (SB.4, ADR-057): sent to its own region.
    if (!_base.supply.has_value())
    {
      m_supply.Close();
    }
    else
    {
      const SupplySheetResult sheet = m_supply.Show(_ui, *sheetArea, *_base.supply, _orders.SupplyRuleLands());
      if (sheet.send.has_value() && _orders.SetSupplyRule(sheet.send->keepDays, sheet.send->sendTo))
      {
        result.queued = true;
        m_supply.Close();
      }
      if (sheet.close)
      {
        m_supply.Close();
      }
    }
  }
  else if (sheetArea.has_value() && sending.has_value())
  {
    const std::vector<SendOption> options = _orders.SendOptions(*sending);
    const SendSheetResult sheet = m_send.Show(_ui, *sheetArea, _base, options);
    if (sheet.send.has_value() && _orders.SendShip(sheet.send->ship, sheet.send->to, sheet.send->errand,
                                                   sheet.send->temperament.value_or(CommonLogic::Temperament::Steady)))
    {
      result.queued = true;
      m_send.Close();
      if (m_sendAnswers.has_value())
      {
        static_cast<void>(_orders.AnswerRequest(*m_sendAnswers, CommonLogic::RequestAnswer::Sent));
        m_sendAnswers.reset();
      }
    }
    if (sheet.close)
    {
      m_send.Close();
    }
  }
  result.sheetOpen = m_sheet.Site().has_value() || m_answer.IsOpen() || m_offer.Opportunity().has_value() ||
                     m_request.Request().has_value() || m_send.Request().has_value() || m_plan.IsOpen() || m_supply.IsOpen();
  if (m_offersSystem)
  {
    result.system = WentOut(_ui);
  }
  result.pulsing = m_pulsing || m_rail.Marking();
  return result;
}

std::optional<OutToSystem> BaseScreen::WentOut(const NeuronClient::Ui& _ui) noexcept
{
  // D165: the base has one zoom, so a pinch that closes past PINCH_OUT_TO_SYSTEM_SHARE of where it
  // started, or the wheel turned towards the player, is a pinch out past its widest. It goes out once
  // a gesture, and never scales the base on the way.
  std::optional<OutToSystem> out;
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::PanEnd:
    case NeuronClient::InputKind::Cancel:
      m_pinchShare = 1.0f;
      m_wentOut = false;
      break;
    case NeuronClient::InputKind::Pinch:
      m_pinchShare *= event.pinchScale > 0.0f ? event.pinchScale : 1.0f;
      if (!m_wentOut && m_pinchShare <= PINCH_OUT_TO_SYSTEM_SHARE)
      {
        m_wentOut = true;
        out = OutToSystem{OutGesture::Pinch, event.timeMilliseconds};
      }
      break;
    case NeuronClient::InputKind::Wheel:
      // Notches count within one turn of the wheel: after WHEEL_GESTURE_QUIET_MILLISECONDS with none,
      // the count starts again (M32). A notch whose time is not known is taken as the same turn.
      if (event.timeMilliseconds > 0 && m_wheelMilliseconds > 0 &&
          event.timeMilliseconds - m_wheelMilliseconds > NeuronClient::WHEEL_GESTURE_QUIET_MILLISECONDS)
      {
        m_wheelNotches = 0.0f;
      }
      m_wheelMilliseconds = event.timeMilliseconds;
      if (event.wheelNotches > 0.0f)
      {
        m_wheelNotches = 0.0f;
        break;
      }
      m_wheelNotches -= event.wheelNotches;
      if (m_wheelNotches >= WHEEL_OUT_TO_SYSTEM_NOTCHES)
      {
        m_wheelNotches = 0.0f;
        out = OutToSystem{OutGesture::Wheel, event.timeMilliseconds};
      }
      break;
    case NeuronClient::InputKind::Tap:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::PanStart:
    case NeuronClient::InputKind::Pan:
    case NeuronClient::InputKind::Twist:
    case NeuronClient::InputKind::Tilt:
    case NeuronClient::InputKind::TwoFingersUp:
    case NeuronClient::InputKind::KeyDown:
    case NeuronClient::InputKind::KeyUp:
      break;
    }
  }
  return out;
}

void BaseScreen::ShowTopBar(NeuronClient::Ui& _ui, const Rect& _bar, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  _ui.Draw().FillGradient(_bar, theme.panel, 0.7f);
  _ui.Draw().FillRect({_bar.left, _bar.bottom - 1.0f, _bar.right, _bar.bottom}, theme.mutedText.WithAlpha(0.28f));

  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, _bar.Width()).height;
  const bool twoRows = _bar.Height() > 1.8f * target;
  const Rect firstRow = {_bar.left + spacing, _bar.top, _bar.right - spacing, twoRows ? _bar.top + target : _bar.bottom};

  // The time alone, with the day of the run under it, as the top bar counts it.
  const std::wstring clock = ClockTimeText(_base.now, _base.startSinceMonday);
  const std::wstring dayText = std::format(L"day {}", RunDay(_base.now, _base.startSinceMonday));
  // A pixel or two over the measure, so that trailing text is never cut to "…" by rounding.
  const float clockWidth = std::max(_ui.Measure(clock, bold, _bar.Width()).width, _ui.Measure(dayText, regular, _bar.Width()).width) + 2.0f;
  const float clockRight = firstRow.right;
  const float textTop = firstRow.Center().y - lineHeight;
  TextStyle boldRight = bold;
  boldRight.align = NeuronClient::TextAlign::Trailing;
  TextStyle regularRight = regular;
  regularRight.align = NeuronClient::TextAlign::Trailing;
  _ui.LabelLine({clockRight - clockWidth, textTop, clockRight, textTop + lineHeight}, clock, boldRight, theme.text);
  _ui.LabelLine({clockRight - clockWidth, textTop + lineHeight, clockRight, textTop + 2.0f * lineHeight}, dayText, regularRight,
                theme.mutedText);

  // The place, and what it is.
  const float placeRight = clockRight - clockWidth - spacing;
  Rect poolArea;
  if (twoRows)
  {
    _ui.LabelLine({firstRow.left, textTop, placeRight, textTop + lineHeight}, _base.place, bold, theme.text);
    _ui.LabelLine({firstRow.left, textTop + lineHeight, placeRight, textTop + 2.0f * lineHeight}, _base.placeLine, regular,
                  theme.mutedText);
    poolArea = {_bar.left + spacing, firstRow.bottom, _bar.right - spacing, _bar.bottom - spacing * 0.5f};
  }
  else
  {
    const float placeWidth = std::min(placeRight - firstRow.left, std::max(_ui.Measure(_base.place, bold, _bar.Width()).width,
                                                                           _ui.Measure(_base.placeLine, regular, _bar.Width()).width));
    _ui.LabelLine({firstRow.left, textTop, firstRow.left + placeWidth, textTop + lineHeight}, _base.place, bold, theme.text);
    _ui.LabelLine({firstRow.left, textTop + lineHeight, firstRow.left + placeWidth, textTop + 2.0f * lineHeight}, _base.placeLine, regular,
                  theme.mutedText);
    poolArea = {firstRow.left + placeWidth + spacing * 2.0f, firstRow.Center().y - target * 0.5f, placeRight,
                firstRow.Center().y + target * 0.5f};
  }
  ShowPool(_ui, poolArea, _base);
}

void BaseScreen::ShowPool(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  // The pool (D21, D45), right-aligned in _area: each good's amount, its limit and its rate, then
  // whether it is live or how old the report is (D81). Pieces that do not fit are left out from the
  // rate inwards, never the age.
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, _area.Width()).height;
  const float top = _area.Center().y - lineHeight * 0.5f;
  const float sign = lineHeight * 0.75f;

  const bool live = !_base.pool.reportedAt.has_value();
  const std::wstring ageWord =
    live ? std::wstring(L"LIVE") : std::format(L"Reported {} ago", DurationText(_base.now - *_base.pool.reportedAt));
  const float ageWidth = _ui.Measure(ageWord, bold, _area.Width()).width + sign * 1.6f + spacing;

  struct Piece
  {
    std::wstring amount;
    std::wstring limit;
    std::wstring rate;
    bool materials = true;
  };
  const std::array<Piece, 2> pieces = {
    Piece{UnitsText(_base.pool.materials.amountTenths), L"/ " + UnitsText(_base.pool.materials.limitTenths),
          RateText(_base.pool.materials.ratePerDayTenths), true},
    Piece{UnitsText(_base.pool.propellant.amountTenths), L"/ " + UnitsText(_base.pool.propellant.limitTenths),
          RateText(_base.pool.propellant.ratePerDayTenths), false}};
  const auto widthOf = [&](const Piece& _piece, bool _withRate)
  {
    float width = sign + spacing * 0.5f + _ui.Measure(_piece.amount, bold, _area.Width()).width + spacing * 0.5f +
                  _ui.Measure(_piece.limit, regular, _area.Width()).width;
    if (_withRate)
    {
      width += spacing * 0.5f + _ui.Measure(_piece.rate, regular, _area.Width()).width;
    }
    return width + spacing * 1.5f;
  };
  bool withRate = true;
  float total = ageWidth + widthOf(pieces[0], true) + widthOf(pieces[1], true);
  if (total > _area.Width())
  {
    withRate = false;
    total = ageWidth + widthOf(pieces[0], false) + widthOf(pieces[1], false);
  }

  float x = std::max(_area.left, _area.right - total);
  for (const Piece& piece : pieces)
  {
    const Point center = {x + sign * 0.5f, top + lineHeight * 0.5f};
    if (piece.materials)
    {
      DrawMaterialsSign(_ui.Draw(), center, sign, theme.text);
    }
    else
    {
      DrawPropellantSign(_ui.Draw(), center, sign, theme.text);
    }
    x += sign + spacing * 0.5f;
    const float amountWidth = _ui.Measure(piece.amount, bold, _area.Width()).width;
    _ui.LabelLine({x, top, x + amountWidth + 1.0f, top + lineHeight}, piece.amount, bold, theme.text);
    x += amountWidth + spacing * 0.5f;
    const float limitWidth = _ui.Measure(piece.limit, regular, _area.Width()).width;
    _ui.LabelLine({x, top, x + limitWidth + 1.0f, top + lineHeight}, piece.limit, regular, theme.mutedText);
    x += limitWidth;
    if (withRate)
    {
      x += spacing * 0.5f;
      const float rateWidth = _ui.Measure(piece.rate, regular, _area.Width()).width;
      _ui.LabelLine({x, top, x + rateWidth + 1.0f, top + lineHeight}, piece.rate, regular, theme.mutedText);
      x += rateWidth;
    }
    x += spacing * 1.5f;
  }

  // Live: a filled disc and the word, in the accent. Reported: a ring and the age, muted.
  const Color ageColor = live ? theme.accent : theme.mutedText;
  const Rect chip = {x - spacing * 0.5f, top - lineHeight * 0.2f, x + ageWidth - spacing * 0.5f, top + lineHeight * 1.2f};
  _ui.Draw().StrokeRect(chip, ageColor.WithAlpha(0.6f), 1.0f, chip.Height() * 0.5f);
  // LIVE's dot is yellow and pulses slowly (D201); the word and the chip stay as they were.
  _ui.DrawGlyph(live ? NeuronClient::Glyph::Disc : NeuronClient::Glyph::Ring,
                {x + spacing * 0.2f, top + (lineHeight - sign) * 0.5f, x + spacing * 0.2f + sign * 0.8f, top + (lineHeight + sign) * 0.5f},
                live ? theme.needs.WithAlpha(PulseOpacity(m_pulseSeconds)) : ageColor);
  m_pulsing = m_pulsing || live;
  _ui.LabelLine({x + sign * 1.4f, top, chip.right, top + lineHeight}, ageWord, bold, ageColor);
}

void BaseScreen::ShowSummary(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, bool _oneLine)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::wstring sites = std::format(L"{} of {} used", _base.SitesUsed(), _base.sites.size());
  const std::wstring staff = std::format(L"{} of {}", _base.staffNeeded, _base.staffHoused);
  std::wstring light;
  std::wstring lightLabel;
  if (!_base.nearPlaces.empty())
  {
    lightLabel = L"Light to " + _base.nearPlaces.front().name;
    light = DurationText(_base.nearPlaces.front().light);
  }
  const bool placeMarked = m_markPlace.has_value() && *m_markPlace == 0;

  if (_oneLine)
  {
    // Under the system screen's bar, which names no place, the line starts with the outpost's. Where the line is wider
    // than its room, it gives up its last parts whole rather than end in a cut word.
    std::vector<std::wstring> parts;
    if (m_offersSystem)
    {
      parts.push_back(_base.place);
    }
    parts.push_back(std::format(L"Command {}", _base.commandLevel));
    parts.push_back(std::format(L"sites {}/{}", _base.SitesUsed(), _base.sites.size()));
    parts.push_back(std::format(L"staff {}/{}", _base.staffNeeded, _base.staffHoused));
    if (!light.empty())
    {
      parts.push_back(std::format(L"{} {}", _base.nearPlaces.front().name, light));
    }
    const auto join = [&parts]()
    {
      std::wstring line;
      for (const std::wstring& part : parts)
      {
        line += line.empty() ? part : L" · " + part;
      }
      return line;
    };
    std::wstring line = join();
    while (parts.size() > 1 && _ui.Measure(line, OneLine(_ui), std::numeric_limits<float>::max()).width > _area.Width())
    {
      parts.pop_back();
      line = join();
    }
    _ui.LabelLine(_area, line, OneLine(_ui), placeMarked ? theme.accent : theme.mutedText);
    return;
  }

  _ui.Panel(_area, false);
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, inner.Width()).height;
  float y = inner.top;
  std::wstring heading = _base.place + L" outpost";
  std::ranges::transform(heading, heading.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
  _ui.LabelLine({inner.left, y, inner.right, y + lineHeight * 1.5f}, heading, bold, theme.mutedText);
  y += lineHeight * 1.5f;
  TextStyle right = bold;
  right.align = NeuronClient::TextAlign::Trailing;
  const auto row = [&](std::wstring_view _label, std::wstring_view _value, bool _marked)
  {
    if (_marked)
    {
      _ui.Draw().StrokeRect({inner.left - padding * 0.5f, y, inner.right + padding * 0.5f, y + lineHeight}, theme.accent, 2.0f,
                            _ui.Pixels(0.5));
    }
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, _label, regular, theme.mutedText);
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, _value, right, theme.text);
    y += lineHeight;
  };
  row(L"Command", std::format(L"level {}", _base.commandLevel), false);
  row(L"Build sites", sites, false);
  row(L"Staffing", staff, false);
  if (!light.empty())
  {
    row(lightLabel, light, placeMarked);
  }
}

void BaseScreen::ShowBody(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const Point center = _area.Center();
  const float radius = BodyRadius(_ui, _area);
  m_layout.body = {center.x - radius, center.y - radius, center.x + radius, center.y + radius};
  const std::array<float, 3> light = m_starLight.value_or(std::array<float, 3>{LIGHT_RIGHT, LIGHT_UP, LIGHT_TOWARD});
  const float lightRight = light[0];
  const float lightUp = light[1];
  const float lightToward = light[2];

  // Hollin, the gas giant the moon goes round, large and dim behind it to the upper right, banded (D196);
  // then the moon itself, lit, with a faint halo of the light its air scatters, where it has air (D194).
  // Inside the system screen the body stands alone against the stars, as the owner's mockup has it
  // (D179); the giant is the map's to show.
  if (!m_offersSystem)
  {
    const float giant = radius * 1.6f;
    const Point giantCenter = {center.x + radius * 1.45f, center.y - radius * 1.25f};
    const SurfaceLook hollin = SurfaceFor(L"Hollin");
    _ui.Draw().FillSurface(giantCenter, giant, hollin.palette, hollin.seed, Color{0.55f, 0.55f, 0.55f, 0.55f}, lightRight, lightUp,
                           lightToward);
  }
  // The body's procedural surface (D181), with its own palette and seed. A faint halo of the light its
  // air scatters, where it has air (D194): none round an ice shell such as Cradle's, or bare rock.
  const SurfaceLook look = SurfaceFor(_base.place);
  if (look.palette == NeuronClient::SurfacePalette::Rust || look.palette == NeuronClient::SurfacePalette::Ice)
  {
    _ui.Draw().FillGlow(center, radius * 1.12f, theme.accent.WithAlpha(0.12f));
  }
  _ui.Draw().FillSurface(center, radius, look.palette, look.seed, Color{1.0f, 1.0f, 1.0f, 1.0f}, lightRight, lightUp, lightToward);

  // The walls round the base (D131): dashed until Defences stand, then a solid ring, heavier with
  // each level. They take no site.
  if (_base.walls > 0)
  {
    _ui.Draw().StrokeCircle(center, radius * WALLS_RING_SHARE, 1.5f + static_cast<float>(_base.walls), theme.accent.WithAlpha(0.8f));
  }
  else
  {
    DrawDashedRing(_ui.Draw(), center, radius * WALLS_RING_SHARE, 1.5f, theme.mutedText.WithAlpha(0.6f), 48);
  }

  const float mark =
    std::clamp(radius * SITE_MARK_SHARE, _ui.Pixels(SITE_MARK_SMALLEST_MILLIMETERS), _ui.Pixels(SITE_MARK_LARGEST_MILLIMETERS));
  const TextStyle bold = BoldBody(_ui);
  TextStyle boldCenter = bold;
  boldCenter.align = NeuronClient::TextAlign::Center;
  TextStyle regularCenter = OneLine(_ui);
  regularCenter.align = NeuronClient::TextAlign::Center;
  const float lineHeight = _ui.Measure(L"0", bold, _area.Width()).height;
  const float labelPad = _ui.Pixels(1.0);

  // The links from Command to each site, faint, under everything else; not in the owner's frame.
  for (std::size_t site = 1; site < _base.sites.size() && !m_offersSystem; ++site)
  {
    _ui.Draw().Line(center, SiteCenter(site, center, radius), 1.5f, theme.accent.WithAlpha(0.25f));
  }

  // First every mark, so that the labels are placed clear of all of them.
  std::vector<Rect> taken;
  taken.reserve(2 * _base.sites.size()); // every mark, then every label
  for (std::size_t site = 0; site < _base.sites.size(); ++site)
  {
    const Point at = SiteCenter(site, center, radius);
    taken.push_back({at.x - mark, at.y - mark, at.x + mark, at.y + mark});
  }
  m_layout.siteMarks = taken;

  // The walls' badge: a mark like a site's, on the walls' ring, so the labels keep clear of it.
  const float wallsAngle = WALLS_BADGE_ANGLE_DEGREES * std::numbers::pi_v<float> / 180.0f;
  const Point wallsAt = {center.x + radius * WALLS_RING_SHARE * std::cos(wallsAngle),
                         center.y + radius * WALLS_RING_SHARE * std::sin(wallsAngle)};
  m_layout.walls = {wallsAt.x - mark, wallsAt.y - mark, wallsAt.x + mark, wallsAt.y + mark};
  taken.push_back(m_layout.walls);

  if (m_offersSystem)
  {
    // The lights of what stands, where the ground under it is in night (ADR-047): a few warm points round
    // each standing module, more with its level, fading in across the terminator. They follow the
    // snapshot alone; a free or planned site has none.
    const Color lamp = {1.0f, 0.88f, 0.66f, 1.0f};
    for (std::size_t site = 0; site < _base.sites.size(); ++site)
    {
      const auto index = static_cast<std::uint32_t>(site);
      const FacilityState state = FacilityStateOf(_base, index);
      if (state != FacilityState::Operational && state != FacilityState::OutputLost)
      {
        continue;
      }
      const Point at = SiteCenter(site, center, radius);
      for (const Point& offset : SiteLightOffsets(index, _base.sites[site].level))
      {
        const Point point = {at.x + offset.x * mark, at.y + offset.y * mark};
        const float fromCenter = std::hypot(point.x - center.x, point.y - center.y);
        const float night = NightShareAt(point, center, radius, light);
        if (night < 0.05f || fromCenter > radius * 0.97f)
        {
          continue;
        }
        _ui.Draw().FillGlow(point, std::max(3.0f, mark * 0.28f), lamp.WithAlpha(0.35f * night));
        _ui.Draw().FillCircle(point, std::max(1.0f, mark * 0.06f), lamp.WithAlpha(0.95f * night));
      }
    }

    // The ships docked here, riding an orbit just outside the walls (ADR-047), each a small dart along its
    // path; a tap on one opens its send sheet, as its row in the ships panel does.
    std::vector<std::size_t> docked;
    for (std::size_t ship = 0; ship < _base.ships.size(); ++ship)
    {
      if (_base.ships[ship].status == CommonLogic::ShipStatus::Docked && _base.ships[ship].place == _base.place)
      {
        docked.push_back(ship);
      }
    }
    // No ring of its own: the walls' ring is just inside it, and a second dashed ring is clutter.
    const float orbit = radius * DOCKED_ORBIT_SHARE;
    for (std::size_t i = 0; i < docked.size(); ++i)
    {
      const float angle = DockedShipAngle(i, docked.size(), _base.now);
      const Point at = {center.x + orbit * std::cos(angle), center.y + orbit * std::sin(angle)};
      const Point along = {-std::sin(angle), std::cos(angle)};
      const Point out = {std::cos(angle), std::sin(angle)};
      const float size = std::max(4.0f, mark * 0.42f);
      const std::array<Point, 3> dart = {
        Point{at.x + along.x * size, at.y + along.y * size},
        Point{at.x - along.x * size * 0.7f + out.x * size * 0.6f, at.y - along.y * size * 0.7f + out.y * size * 0.6f},
        Point{at.x - along.x * size * 0.7f - out.x * size * 0.6f, at.y - along.y * size * 0.7f - out.y * size * 0.6f}};
      _ui.Draw().FillCircle(at, size * 1.1f, theme.background.WithAlpha(0.6f));
      _ui.FillPolygon(dart, theme.text);
      const Rect target = {at.x - mark, at.y - mark, at.x + mark, at.y + mark};
      if (_ui.Area(NeuronClient::MakeId("base-orbit-ship", i), target))
      {
        OpenSend({_base.ships[docked[i]].ship, std::nullopt});
      }
    }
  }

  for (std::size_t site = 0; site < _base.sites.size(); ++site)
  {
    const auto index = static_cast<std::uint32_t>(site);
    const Point at = SiteCenter(site, center, radius);
    const bool selected = m_selected == index;
    DrawSiteMark(_ui, _base, index, at, mark, lineHeight, false);
    const SiteWords words = WordsOf(_ui, _base, index);
    const std::wstring& name = words.name;
    const std::wstring& status = words.status;
    const Color statusColor = words.statusColor;

    // On one column there is no room for a label a site at body size (MvpPlan 3.9): the mark's sign,
    // its level and its arc say what it is, and its sheet names it.
    if (!m_layout.landscape)
    {
      m_layout.siteLabels.push_back({});
      if (_ui.Area(NeuronClient::MakeId("base-site", site), {at.x - mark, at.y - mark, at.x + mark, at.y + mark}))
      {
        m_selected = index;
        m_sheet.Open(index);
        m_markQueue = false;
        m_markPlace.reset();
      }
      continue;
    }

    // The label: a pill of the name and, under it, what is happening there. Below the mark if that is
    // clear of every mark and label placed so far, else above it, else to the side away from the middle.
    const float width = std::max(_ui.Measure(name, bold, _area.Width()).width,
                                 status.empty() ? 0.0f : _ui.Measure(status, regularCenter, _area.Width()).width) +
                        2.0f * labelPad + _ui.Pixels(1.0);
    const float height = (status.empty() ? 1.0f : 2.0f) * lineHeight + labelPad;
    const float gap = _ui.Pixels(0.8);
    const float outward = at.x >= center.x ? 1.0f : -1.0f;
    const Rect below = {at.x - width * 0.5f, at.y + mark + gap, at.x + width * 0.5f, at.y + mark + gap + height};
    const Rect above = {at.x - width * 0.5f, at.y - mark - gap - height, at.x + width * 0.5f, at.y - mark - gap};
    const Rect outside = outward > 0.0f ? Rect{at.x + mark + gap, at.y - height * 0.5f, at.x + mark + gap + width, at.y + height * 0.5f}
                                        : Rect{at.x - mark - gap - width, at.y - height * 0.5f, at.x - mark - gap, at.y + height * 0.5f};
    const Rect inside = outward > 0.0f ? Rect{at.x - mark - gap - width, at.y - height * 0.5f, at.x - mark - gap, at.y + height * 0.5f}
                                       : Rect{at.x + mark + gap, at.y - height * 0.5f, at.x + mark + gap + width, at.y + height * 0.5f};
    // In the owner's frame a label stands beside its diamond (D179); otherwise under its disc.
    const std::array<Rect, 4> tries =
      m_offersSystem ? std::array<Rect, 4>{outside, inside, below, above} : std::array<Rect, 4>{below, above, outside, inside};
    // The first place clear of everything; failing that, the one that covers least. Each is first
    // moved inside the view, so that it is judged where it would be drawn.
    Rect label = tries[0];
    float leastCovered = std::numeric_limits<float>::max();
    for (Rect candidate : tries)
    {
      const float shiftX = std::max(0.0f, _area.left - candidate.left) - std::max(0.0f, candidate.right - _area.right);
      candidate = {candidate.left + shiftX, candidate.top, candidate.right + shiftX, candidate.bottom};
      float covered = 0.0f;
      for (std::size_t other = 0; other < taken.size(); ++other)
      {
        if (Overlaps(candidate, taken[other])) // its own mark too: a label moved inside the view may land on it
        {
          covered += (std::min(candidate.right, taken[other].right) - std::max(candidate.left, taken[other].left)) *
                     (std::min(candidate.bottom, taken[other].bottom) - std::max(candidate.top, taken[other].top));
        }
      }
      if (covered < leastCovered)
      {
        leastCovered = covered;
        label = candidate;
      }
      if (covered <= 0.0f)
      {
        break;
      }
    }
    taken.push_back(label);
    m_layout.siteLabels.push_back(label);
    _ui.Draw().FillRect(label, theme.background.WithAlpha(0.82f), _ui.Pixels(0.8));
    _ui.Draw().StrokeRect(label, theme.mutedText.WithAlpha(selected ? 0.0f : 0.3f), 1.0f, _ui.Pixels(0.8));
    _ui.LabelLine({label.left, label.top + labelPad * 0.5f, label.right, label.top + labelPad * 0.5f + lineHeight}, name, boldCenter,
                  name == L"+ Build" || name.starts_with(L"Build site") ? theme.accent : theme.text);
    if (!status.empty())
    {
      _ui.LabelLine({label.left, label.top + labelPad * 0.5f + lineHeight, label.right, label.bottom}, status, regularCenter, statusColor);
    }

    // The mark and its label each take a touch, so a finger on either opens the sheet.
    if (_ui.Area(NeuronClient::MakeId("base-site", site), {at.x - mark, at.y - mark, at.x + mark, at.y + mark}) ||
        _ui.Area(NeuronClient::MakeId("base-site-label", site), label))
    {
      m_selected = index;
      m_sheet.Open(index);
      m_markQueue = false;
      m_markPlace.reset();
    }
  }

  // The walls' badge, drawn last so it sits over the ring: the sign of Defences, its level, and
  // a build's arc while one is under way.
  DrawWallsMark(_ui, _base, wallsAt, mark, lineHeight, false);
  const bool wallsBuilt = MarkStateOf(_base.walls) == ModuleMarkState::Built;
  if (m_layout.landscape)
  {
    // Its name beside it, outside the body, as a site's is under it. Where an open sheet leaves no
    // room to the right, it goes above the badge instead, kept inside the body's area.
    const std::wstring name = WallsName(_base);
    const float width = _ui.Measure(name, bold, _area.Width()).width + 2.0f * labelPad + _ui.Pixels(1.0);
    const float height = lineHeight + labelPad;
    Rect label = {wallsAt.x + mark + _ui.Pixels(0.8), wallsAt.y - height * 0.5f, wallsAt.x + mark + _ui.Pixels(0.8) + width,
                  wallsAt.y + height * 0.5f};
    if (label.right > _area.right)
    {
      const float left = std::clamp(wallsAt.x - width * 0.5f, _area.left, std::max(_area.left, _area.right - width));
      const float bottom = wallsAt.y - mark - _ui.Pixels(0.8);
      label = {left, bottom - height, left + width, bottom};
    }
    _ui.Draw().FillRect(label, theme.background.WithAlpha(0.82f), _ui.Pixels(0.8));
    _ui.LabelLine(label, name, boldCenter, wallsBuilt ? theme.text : theme.mutedText);
    if (_ui.Area(NeuronClient::MakeId("base-walls-label"), label))
    {
      m_selected = WALLS;
      m_sheet.Open(WALLS);
      m_markQueue = false;
      m_markPlace.reset();
    }
  }
  DrawWallsQueue(_ui, _base, wallsAt, mark);
  if (_ui.Area(NeuronClient::MakeId("base-walls"), m_layout.walls))
  {
    m_selected = WALLS;
    m_sheet.Open(WALLS);
    m_markQueue = false;
    m_markPlace.reset();
  }
}

BaseScreen::SiteWords BaseScreen::WordsOf(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site) const
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const BaseSite& held = _base.sites[_site];
  const BaseQueueEntry* queued = _base.QueuedOn(_site);
  SiteWords words{{}, {}, theme.mutedText};
  if (m_offersSystem)
  {
    // The owner's mockup (D179): the label beside the mark says its name and level; a free site "Build site 04".
    const FacilityState state = FacilityStateOf(_base, _site);
    if (queued == nullptr && state == FacilityState::OutputLost)
    {
      words.status = FacilityStatusText(state);
      words.statusColor = theme.warning;
    }
    if (held.kind.has_value())
    {
      words.name = std::format(L"{}  LV {}", ModuleLabel(*held.kind), held.level);
    }
    else if (queued != nullptr)
    {
      words.name = std::format(L"{}  LV {}", ModuleLabel(queued->kind), queued->level);
    }
    else
    {
      words.name = std::format(L"Build site {:02}", _site + 1);
    }
  }
  else if (held.kind.has_value() && MarkStateOf(held.level) == ModuleMarkState::NotBuilt)
  {
    words.name = NotBuiltText(*held.kind);
  }
  else if (held.kind.has_value())
  {
    words.name = ModuleLevelName(*held.kind, held.level);
  }
  else
  {
    words.name = queued != nullptr ? ModuleLevelName(queued->kind, queued->level) : std::wstring(L"+ Build");
  }
  if (queued != nullptr)
  {
    // Only the job under way has the time it has left under its label; one that waits says it is queued (D201).
    if (QueueMarkOn(_base, _site).ring)
    {
      const std::optional<std::wstring> upgradeTo =
        held.kind.has_value() ? std::optional<std::wstring>{ModuleLevelName(queued->kind, queued->level)} : std::nullopt;
      words.status = TimeLeftText(upgradeTo, queued->finishes - _base.now);
      words.statusColor = theme.accent;
    }
    else
    {
      words.status =
        held.kind.has_value() ? std::format(L"{} queued", ModuleLevelName(queued->kind, queued->level)) : std::wstring(L"Queued");
    }
  }
  return words;
}

void BaseScreen::DrawSiteMark(NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site, Point _at, float _mark,
                              float _lineHeight, bool _badge)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const BaseSite& held = _base.sites[_site];
  const BaseQueueEntry* queued = _base.QueuedOn(_site);
  TextStyle boldCenter = BoldBody(_ui);
  boldCenter.align = NeuronClient::TextAlign::Center;

  // The mark: a dark disc in an accent ring for a module, a dashed ring with a "+" for a free site.
  if (m_selected == _site)
  {
    _ui.Draw().FillGlow(_at, _mark * 1.8f, theme.accent.WithAlpha(0.35f));
    _ui.Draw().StrokeCircle(_at, _mark * 1.35f, 2.0f, theme.accent);
  }
  if (m_offersSystem)
  {
    // The owner's mockup (D179), its marks shaped by family (ADR-047): the shape says what stands on the
    // site, its fill and edge what state it is in; a free site a faint dashed outline with a "+".
    const FacilityState state = FacilityStateOf(_base, _site);
    const std::optional<ModuleKind> shown = held.kind.has_value() ? held.kind
                                            : queued != nullptr   ? std::optional<ModuleKind>{queued->kind}
                                                                  : std::nullopt;
    DrawFacilityMark(_ui, shown, state, _at, _mark * 1.05f);
    if (_badge && held.kind.has_value() && MarkStateOf(held.level) == ModuleMarkState::Built)
    {
      // With no label to say "LV 2", the level in a small disc at the upper right, as the developer's view has it (D304).
      const float badge = std::max(_mark * 0.36f, _lineHeight * 0.5f);
      const Point badgeAt = {_at.x + _mark * 0.82f, _at.y - _mark * 0.82f};
      _ui.Draw().FillCircle(badgeAt, badge, theme.accent);
      _ui.LabelLine({badgeAt.x - badge, badgeAt.y - _lineHeight * 0.5f, badgeAt.x + badge, badgeAt.y + _lineHeight * 0.5f},
                    std::to_wstring(held.level), boldCenter, theme.accentText);
    }
  }
  else if (held.kind.has_value() && MarkStateOf(held.level) == ModuleMarkState::NotBuilt)
  {
    // A module that is not built (D201): a dashed circle, its sign faint, a small "+".
    _ui.Draw().FillCircle(_at, _mark, theme.background.WithAlpha(0.55f));
    DrawDashedRing(_ui.Draw(), _at, _mark, 2.0f, theme.mutedText, 14);
    DrawModuleSign(_ui.Draw(), *held.kind, _at, _mark * 0.95f, theme.text.WithAlpha(NOT_BUILT_SIGN_OPACITY));
    const float plus = std::max(_mark * 0.3f, _lineHeight * 0.4f);
    const Point plusAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(plusAt, plus, theme.raised);
    _ui.Draw().StrokeCircle(plusAt, plus, 1.0f, theme.accent);
    DrawPlus(_ui.Draw(), plusAt, plus * 1.1f, 1.5f, theme.accent);
  }
  else if (held.kind.has_value())
  {
    _ui.Draw().FillCircle({_at.x, _at.y + _mark * 0.18f}, _mark * 1.05f, Color{0.0f, 0.0f, 0.0f, 0.35f});
    _ui.Draw().FillCircle(_at, _mark, theme.background);
    _ui.Draw().StrokeCircle(_at, _mark, 2.0f, theme.accent);
    DrawModuleSign(_ui.Draw(), *held.kind, _at, _mark * 0.95f, theme.text);
    // The level, in a small disc at the upper right.
    const float badge = std::max(_mark * 0.36f, _lineHeight * 0.5f);
    const Point badgeAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(badgeAt, badge, theme.accent);
    _ui.LabelLine({badgeAt.x - badge, badgeAt.y - _lineHeight * 0.5f, badgeAt.x + badge, badgeAt.y + _lineHeight * 0.5f},
                  std::to_wstring(held.level), boldCenter, theme.accentText);
  }
  else
  {
    _ui.Draw().FillCircle(_at, _mark, theme.background.WithAlpha(0.55f));
    DrawDashedRing(_ui.Draw(), _at, _mark, 2.0f, theme.accent, 14);
    if (queued != nullptr)
    {
      DrawModuleSign(_ui.Draw(), queued->kind, _at, _mark * 0.95f, theme.mutedText);
    }
    else
    {
      DrawPlus(_ui.Draw(), _at, _mark * 0.7f, 2.5f, theme.accent);
    }
  }
  if (queued != nullptr)
  {
    // Only the job under way has a ring; one that waits shows its place in the queue instead (D201).
    const QueueMark queueMark = QueueMarkOn(_base, _site);
    if (queueMark.ring)
    {
      DrawActiveRing(_ui.Draw(), _at, _mark, theme.accent, theme.text, theme.background, Progress(*queued, _base.now),
                     PulseOpacity(m_pulseSeconds));
      m_pulsing = true;
    }
    else if (queueMark.place.has_value())
    {
      DrawQueuePlace(_ui, _at, _mark, *queueMark.place);
    }
  }
}

std::wstring BaseScreen::WallsName(const BaseSnapshot& _base) const
{
  const bool wallsBuilt = MarkStateOf(_base.walls) == ModuleMarkState::Built;
  return !wallsBuilt      ? NotBuiltText(ModuleKind::Defenses)
         : m_offersSystem ? std::format(L"{}  LV {}", ModuleLabel(ModuleKind::Defenses), _base.walls)
                          : ModuleLevelName(ModuleKind::Defenses, _base.walls);
}

void BaseScreen::DrawWallsMark(NeuronClient::Ui& _ui, const BaseSnapshot& _base, Point _at, float _mark, float _lineHeight, bool _badge)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  TextStyle boldCenter = BoldBody(_ui);
  boldCenter.align = NeuronClient::TextAlign::Center;
  if (m_selected == WALLS)
  {
    _ui.Draw().StrokeCircle(_at, _mark * 1.35f, 2.0f, theme.accent);
  }
  const bool wallsBuilt = MarkStateOf(_base.walls) == ModuleMarkState::Built;
  if (m_offersSystem)
  {
    // The Shield's dome (ADR-047), its level in the label beside it as a site's is.
    DrawFacilityMark(_ui, ModuleKind::Defenses, FacilityStateOf(_base, WALLS), _at, _mark * 1.05f);
    if (!wallsBuilt)
    {
      // D201's small "+" of a module that is not built, on the dome's shoulder.
      const float plus = std::max(_mark * 0.3f, _lineHeight * 0.4f);
      const Point plusAt = {_at.x + _mark * 0.9f, _at.y - _mark * 0.6f};
      _ui.Draw().FillCircle(plusAt, plus, theme.raised);
      _ui.Draw().StrokeCircle(plusAt, plus, 1.0f, theme.accent);
      DrawPlus(_ui.Draw(), plusAt, plus * 1.1f, 1.5f, theme.accent);
    }
  }
  else if (wallsBuilt)
  {
    _ui.Draw().FillCircle(_at, _mark, theme.background);
    _ui.Draw().StrokeCircle(_at, _mark, 2.0f, theme.accent);
    DrawModuleSign(_ui.Draw(), ModuleKind::Defenses, _at, _mark * 0.95f, theme.text);
  }
  else
  {
    // Not built (D201): a dashed circle, the sign faint, and a small "+" where a level's badge would be.
    _ui.Draw().FillCircle(_at, _mark, theme.background.WithAlpha(0.55f));
    DrawDashedRing(_ui.Draw(), _at, _mark, 2.0f, theme.mutedText, 14);
    DrawModuleSign(_ui.Draw(), ModuleKind::Defenses, _at, _mark * 0.95f, theme.text.WithAlpha(NOT_BUILT_SIGN_OPACITY));
    const float plus = std::max(_mark * 0.3f, _lineHeight * 0.4f);
    const Point plusAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(plusAt, plus, theme.raised);
    _ui.Draw().StrokeCircle(plusAt, plus, 1.0f, theme.accent);
    DrawPlus(_ui.Draw(), plusAt, plus * 1.1f, 1.5f, theme.accent);
  }
  if (wallsBuilt && (!m_offersSystem || _badge))
  {
    const float badge = std::max(_mark * 0.36f, _lineHeight * 0.5f);
    const Point badgeAt = {_at.x + _mark * 0.74f, _at.y - _mark * 0.74f};
    _ui.Draw().FillCircle(badgeAt, badge, theme.accent);
    _ui.LabelLine({badgeAt.x - badge, badgeAt.y - _lineHeight * 0.5f, badgeAt.x + badge, badgeAt.y + _lineHeight * 0.5f},
                  std::to_wstring(_base.walls), boldCenter, theme.accentText);
  }
}

void BaseScreen::DrawWallsQueue(NeuronClient::Ui& _ui, const BaseSnapshot& _base, Point _at, float _mark)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const BaseQueueEntry* wallsQueued = _base.QueuedOn(WALLS);
  const QueueMark wallsMark = QueueMarkOn(_base, WALLS);
  if (wallsQueued != nullptr && wallsMark.ring)
  {
    DrawActiveRing(_ui.Draw(), _at, _mark, theme.accent, theme.text, theme.background, Progress(*wallsQueued, _base.now),
                   PulseOpacity(m_pulseSeconds));
    m_pulsing = true;
  }
  else if (wallsMark.place.has_value())
  {
    DrawQueuePlace(_ui, _at, _mark, *wallsMark.place);
  }
}

void BaseScreen::ReadStationDrag(const NeuronClient::Ui& _ui, const Rect& _region)
{
  // A drag that starts on the station turns it, and only one that starts there: not one on a sheet, a panel or the
  // rail, which scroll or are dragged themselves. A pinch and the wheel are WentOut's, and a tap is a mark's.
  const auto onPanel = [&](Point _at)
  {
    const auto inside = [_at](const Rect& _rect) { return _rect.Contains(_at); };
    return (m_layout.sheet.has_value() && inside(*m_layout.sheet)) || inside(m_layout.queue) ||
           (m_layout.ships.has_value() && inside(*m_layout.ships)) || inside(m_layout.rail) || inside(m_layout.topBar) ||
           (m_layout.title.has_value() && inside(*m_layout.title));
  };
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::PanStart:
      m_stationDrag = _region.Contains(event.position) && !onPanel(event.position);
      break;
    case NeuronClient::InputKind::Pan:
      if (m_stationDrag && _region.Width() > 0.0f)
      {
        // A drag across the station's whole region is half a turn, and the near side goes with the finger.
        m_turn.Drag(static_cast<double>(event.delta.x) / static_cast<double>(_region.Width()) * std::numbers::pi);
      }
      break;
    case NeuronClient::InputKind::PanEnd:
    case NeuronClient::InputKind::Cancel:
    case NeuronClient::InputKind::Pinch:
      if (m_stationDrag || m_turn.Dragging())
      {
        m_turn.Release(m_clockMilliseconds);
      }
      m_stationDrag = false;
      break;
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::Tap:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::Wheel:
    case NeuronClient::InputKind::Twist:
    case NeuronClient::InputKind::Tilt:
    case NeuronClient::InputKind::TwoFingersUp:
    case NeuronClient::InputKind::KeyDown:
    case NeuronClient::InputKind::KeyUp:
      break;
    }
  }
}

void BaseScreen::ShowShield(const BaseSnapshot& _base, const StationPlan& _plan, const StationCamera& _camera, double _turnRadians,
                            NeuronClient::MeshScene& _scene, std::vector<NeuronClient::MeshInstance>& _instances)
{
  // The Shield, once built (C-21, D305): its field's glow round the station and a coil a level, which keep out of the
  // Dock's band, where the docked ships stand out past them. The level shown is the highest the coils count.
  m_shieldOnScreen = false;
  m_shieldStruck = false;
  if (_base.walls <= 0)
  {
    return;
  }
  const int level = std::min(_base.walls, SHIELD_TOP_LEVEL);
  std::optional<std::array<float, 2>> dock;
  for (const StationSection& section : _plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Dock)
    {
      dock = std::array<float, 2>{section.footMeters - SHIELD_DOCK_CLEARANCE_METERS,
                                  section.footMeters + section.heightMeters + SHIELD_DOCK_CLEARANCE_METERS};
    }
  }
  const NeuronClient::MeshTransform turned = NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, _turnRadians);
  for (NeuronClient::MeshInstance instance : PlaceShield(*m_station, _plan.heightMeters, level, dock))
  {
    instance.world = NeuronClient::MeshThen(instance.world, turned);
    const NeuronClient::ModelPart& part = m_station->parts[instance.part];
    const bool field = part.partId == static_cast<std::uint32_t>(NeuronClient::StationPart::ShieldField);
    m_shieldOnScreen = m_shieldOnScreen || (field && PartInView(_scene.clip, instance.world, part));
    _instances.push_back(instance);
  }

  // Its plasma drifts by the clock and a strike ages by it; without a clock it stands still, as the station's ease does.
  const double seconds = static_cast<double>(m_clockMilliseconds.value_or(0)) / 1000.0;
  std::optional<ShieldStrike> strike;
  if (m_strike.has_value() && m_clockMilliseconds.has_value())
  {
    const double since = static_cast<double>(*m_clockMilliseconds - m_strike->atMilliseconds) / 1000.0;
    strike = ShieldStrike{ShieldPointAt(_plan.heightMeters, m_strike->aroundRadians, m_strike->heightShare), since};
    m_shieldStruck = since >= 0.0 && since < SHIELD_STRIKE_SECONDS;
  }
  SetShieldGlow(_scene, _camera.Eye(), _plan.heightMeters, level, seconds, strike);
}

void BaseScreen::ShowStation(NeuronClient::Ui& _ui, const Rect& _area, float _clearRight, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const std::array<float, 3> light = m_starLight.value_or(std::array<float, 3>{LIGHT_RIGHT, LIGHT_UP, LIGHT_TOWARD});
  const StationPlan plan = PlanStation(_base);

  // The callouts, from the top of the station down, and to one side and the other in turn (Design/3DPlan.md section
  // 3): each site's, at its section, its collar or its work on the surface, and the walls', at the keel. The works on
  // the surface are lowest.
  struct Callout
  {
    std::uint32_t site = 0; // or WALLS
    std::optional<std::size_t> section;
    std::optional<std::size_t> work;
    bool left = false;
    bool ships = false; // the docked ships wait beside it
    SiteWords words;
    float slot = 0.0f; // its height in its column
    Point target;
    Point at;
    Rect label;
  };
  std::vector<Callout> callouts;
  for (std::size_t section = plan.sections.size(); section-- > 0;)
  {
    if (plan.sections[section].site.has_value())
    {
      callouts.push_back({*plan.sections[section].site, section, std::nullopt});
    }
    else
    {
      // The keel, which is no site's: the walls' callout stands there, the Shield round the station's foot.
      callouts.push_back({WALLS, section, std::nullopt});
    }
  }
  for (std::size_t work = 0; work < plan.works.size(); ++work)
  {
    callouts.push_back({plan.works[work].site, std::nullopt, work});
  }
  for (std::size_t index = 0; index < callouts.size(); ++index)
  {
    callouts[index].left = index % 2 == 0;
  }

  // The docked ships wait beside the Dock's callout, or Command's while there is no Dock (C-18 brings them to the arms).
  std::vector<std::size_t> docked;
  if (m_offersSystem)
  {
    for (std::size_t ship = 0; ship < _base.ships.size(); ++ship)
    {
      if (_base.ships[ship].status == CommonLogic::ShipStatus::Docked && _base.ships[ship].place == _base.place)
      {
        docked.push_back(ship);
      }
    }
  }
  if (!docked.empty())
  {
    const auto onModule = [&](ModuleKind _kind)
    {
      return std::ranges::find_if(callouts,
                                  [&](const Callout& _callout)
                                  {
                                    return _callout.section.has_value() &&
                                           plan.sections[*_callout.section].kind == StationSectionKind::Module &&
                                           plan.sections[*_callout.section].module == _kind;
                                  });
    };
    auto host = onModule(ModuleKind::Dock);
    if (host == callouts.end())
    {
      host = onModule(ModuleKind::Command);
    }
    if (host != callouts.end())
    {
      host->ships = true;
    }
  }

  // A mark is a full target (MINIMUM_TARGET_MILLIMETERS). On the desktop its label stands beside it, on the side away
  // from the station. On a tablet and a phone there are no columns of labels, so the station is drawn larger: the mark's
  // shape, its level's badge and its arc say what it is, its label shows while it is selected, and its sheet names it
  // (D304, MvpPlan 3.9).
  const bool labelColumns = _ui.Class() == NeuronClient::SizeClass::ThreePanes;
  const float mark = std::max(_ui.TargetPixels() * 0.5f, _ui.Pixels(STATION_MARK_MILLIMETERS));
  const TextStyle bold = BoldBody(_ui);
  TextStyle boldCenter = bold;
  boldCenter.align = NeuronClient::TextAlign::Center;
  TextStyle regularCenter = OneLine(_ui);
  regularCenter.align = NeuronClient::TextAlign::Center;
  const float lineHeight = _ui.Measure(L"0", bold, _area.Width()).height;
  const float labelPad = _ui.Pixels(1.0);
  const float gap = _ui.Pixels(STATION_CALLOUT_GAP_MILLIMETERS);
  std::array<float, 2> labelWidths = {0.0f, 0.0f}; // left, right
  for (Callout& callout : callouts)
  {
    callout.words = callout.site == WALLS ? SiteWords{WallsName(_base), {}, theme.mutedText} : WordsOf(_ui, _base, callout.site);
    const float width =
      std::max(_ui.Measure(callout.words.name, bold, _area.Width()).width,
               callout.words.status.empty() ? 0.0f : _ui.Measure(callout.words.status, regularCenter, _area.Width()).width) +
      2.0f * labelPad + _ui.Pixels(1.0);
    float& widest = labelWidths[callout.left ? 0 : 1];
    widest = std::max(widest, width);
  }

  // Where the station and its callouts stand: in landscape to the right of the panels at the left, where that leaves
  // the station room, and otherwise the whole area, under the panels. A side whose marks do not fit one above the other
  // takes a second column, and a third, outward from the station; its labels then give way, as on one column, and so
  // do they where there is no room for them beside the station.
  const float limbTop = _area.bottom - _area.Height() * LIMB_SHARE;
  const float leastSpire = _ui.Pixels(STATION_LEAST_WIDTH_MILLIMETERS);
  const float labelHeight = 2.0f * lineHeight + labelPad;
  const float shipRow = 2.0f * mark + gap;
  // A family's shape and its halo reach past the mark's square (DrawFacilityMark), so marks are spaced by what is drawn.
  const float drawn = mark * STATION_MARK_DRAWN_SHARE;
  const float step = 2.0f * drawn + gap; // from one column of marks to the next
  const auto core = [&](bool _labels) { return std::max(2.0f * drawn, _labels ? labelHeight : 0.0f); };
  // The height _columns columns of one side take at the most, the side's callouts dealt to them in turn from the top.
  const auto stackHeight = [&](bool _left, std::size_t _columns, bool _labels)
  {
    std::vector<float> heights(_columns, -gap);
    std::size_t dealt = 0;
    for (const Callout& callout : callouts)
    {
      if (callout.left == _left)
      {
        heights[dealt++ % _columns] += core(_labels) + (callout.ships ? shipRow : 0.0f) + gap;
      }
    }
    return *std::ranges::max_element(heights);
  };
  const auto columnWidth = [&](bool _left, std::size_t _columns, bool _labels)
  { return static_cast<float>(_columns) * step + gap + (_labels ? labelWidths[_left ? 0 : 1] + gap : 0.0f); };
  Rect region = _area.Inflated(-spacing * 0.5f);
  bool labels = false;
  std::array<std::size_t, 2> columns = {1, 1}; // left, right
  bool oneSide = false;                        // every mark to the left of the station
  {
    const Rect clear = {std::max(region.left, _clearRight + spacing), region.top, region.right, region.bottom};
    // Each way in turn: the clear region with labels, without, and with every mark on one side of the station, as when
    // a sheet leaves a narrow room; then the whole area.
    struct Try
    {
      Rect region;
      bool labels = false;
      bool oneSide = false;
    };
    const std::array<Try, 5> tries = {
      {{clear, labelColumns, false}, {clear, false, false}, {clear, false, true}, {region, labelColumns, false}, {region, false, false}}};
    bool found = false;
    const auto sides = [&](bool _oneSide)
    {
      for (std::size_t index = 0; index < callouts.size(); ++index)
      {
        callouts[index].left = _oneSide || index % 2 == 0;
      }
    };
    for (const Try& attempt : tries)
    {
      sides(attempt.oneSide);
      const Rect& candidate = attempt.region;
      const bool withLabels = attempt.labels;
      std::array<std::size_t, 2> wanted = {1, 1};
      bool stacks = true;
      for (const bool left : {true, false})
      {
        std::size_t& count = wanted[left ? 0 : 1];
        while (count < STATION_MOST_COLUMNS && stackHeight(left, count, withLabels) > candidate.Height())
        {
          ++count;
        }
        stacks = stacks && stackHeight(left, count, withLabels) <= candidate.Height() && (!withLabels || count == 1);
      }
      const float right = attempt.oneSide ? gap : columnWidth(false, wanted[1], withLabels);
      // With every mark on one side, as beside an open sheet, the station may be a quarter as narrow.
      const float least = attempt.oneSide ? leastSpire * 0.25f : leastSpire;
      if (stacks && candidate.Width() - columnWidth(true, wanted[0], withLabels) - right >= least)
      {
        region = candidate;
        labels = withLabels;
        columns = wanted;
        oneSide = attempt.oneSide;
        found = true;
        break;
      }
    }
    if (!found)
    {
      sides(false);
      // No way fits with the station at its least width: the whole area, no labels, and as many columns as the marks
      // need, the station as narrow as they leave it. Marks never stand on one another.
      for (const bool left : {true, false})
      {
        std::size_t& count = columns[left ? 0 : 1];
        while (count < STATION_MOST_COLUMNS && stackHeight(left, count, false) > region.Height())
        {
          ++count;
        }
      }
    }
  }
  ReadStationDrag(_ui, region);
  m_turn.Advance(m_clockMilliseconds);

  const float leftColumns = columnWidth(true, columns[0], labels);
  const Rect spireBox = {
    region.left + leftColumns, region.top + mark,
    std::max(region.left + leftColumns + 1.0f, region.right - (oneSide ? gap : columnWidth(false, columns[1], labels))),
    std::max(region.top + mark + 1.0f, limbTop - spacing)};
  const StationCamera camera(plan, spireBox, _ui.Bounds());
  m_layout.station = camera.Bounds();
  const float axisX = camera.ScreenAt({0.0f, 0.0f, 0.0f}).x;

  // Hollin, as the body view draws it, where there is no system map to show it (D196).
  const Point bodyCenter = _area.Center();
  const float bodyRadius = BodyRadius(_ui, _area);
  if (!m_offersSystem)
  {
    const SurfaceLook hollin = SurfaceFor(L"Hollin");
    _ui.Draw().FillSurface({bodyCenter.x + bodyRadius * 1.45f, bodyCenter.y - bodyRadius * 1.25f}, bodyRadius * 1.6f, hollin.palette,
                           hollin.seed, Color{0.55f, 0.55f, 0.55f, 0.55f}, light[0], light[1], light[2]);
  }

  // The body below, lit from the star as the map lights it (D189, ADR-041), with its halo where it has air (D194). Its
  // limb is where the orbit's geometry puts it (D193): from 200 km above a moon of 1,700 km the horizon lies 26.5 degrees
  // below the level and the disc spans 127 degrees, so across the screen the limb is a gentle curve. The shader draws a
  // disc, so the disc is the circle through the horizon at the axis and at the area's farther edge.
  const float horizonTop = camera.HorizonAt(axisX);
  const float edge = std::max(axisX - _area.left, _area.right - axisX);
  const float sag = std::max(0.5f, camera.HorizonAt(axisX + edge) - horizonTop);
  const float limbRadius = std::min((edge * edge + sag * sag) / (2.0f * sag), LIMB_LARGEST_RADIUS_PIXELS);
  const Point limbCenter = {axisX, horizonTop + limbRadius};
  m_layout.body = {limbCenter.x - limbRadius, limbCenter.y - limbRadius, limbCenter.x + limbRadius, limbCenter.y + limbRadius};
  const SurfaceLook look = SurfaceFor(_base.place);
  if (look.palette == NeuronClient::SurfacePalette::Rust || look.palette == NeuronClient::SurfacePalette::Ice)
  {
    _ui.Draw().FillGlow(limbCenter, limbRadius * 1.04f, theme.accent.WithAlpha(0.12f));
  }
  _ui.Draw().FillSurface(limbCenter, limbRadius, look.palette, look.seed, Color{1.0f, 1.0f, 1.0f, 1.0f}, light[0], light[1], light[2]);

  // The station over it, from the baked table (ADR-072): lit by the same star, a little light given back from the body
  // below, and as much everywhere as the planets' night side keeps (ADR-041).
  NeuronClient::MeshScene scene;
  scene.clip = camera.Clip();
  scene.starToward = camera.WorldToward(light);
  scene.starColor = STATION_STAR_COLOR;
  scene.fillToward = camera.WorldToward({0.0f, -0.98f, 0.20f});
  scene.fillColor = STATION_FILL_COLOR;
  scene.ambient = STATION_AMBIENT;
  // The six materials from the theme's colours (Ui.h), as the bench has them (ADR-072).
  const auto shade = [](const Color& _color, float _share)
  { return std::array<float, 4>{_color.red * _share, _color.green * _share, _color.blue * _share, 1.0f}; };
  scene.materials = {shade(theme.standing, 0.62f), shade(theme.mutedText, 0.42f), shade(theme.background, 1.0f),
                     shade(theme.needs, 1.0f),     shade(theme.standing, 0.80f),  shade(theme.accent, 0.85f)};
  const double turnRadians = STATION_REST_RADIANS + m_turn.Radians();
  std::vector<NeuronClient::MeshInstance> instances = StationInstances(*m_station, plan, turnRadians);
  ShowShield(_base, plan, camera, turnRadians, scene, instances);
  _ui.Draw().DrawMeshes(scene, instances);

  // The works on the surface (D296), small and lit on the limb below the station, each to the side of its callout and
  // clear of the marks beside the station.
  std::vector<Point> works(plan.works.size());
  for (const Callout& callout : callouts)
  {
    if (!callout.work.has_value())
    {
      continue;
    }
    const float x = axisX + (callout.left ? -1.0f : 1.0f) * spireBox.Width() * SURFACE_WORK_SHARE;
    works[*callout.work] = {x, camera.HorizonAt(x) + SURFACE_WORK_BELOW_PIXELS};
  }
  const Color lamp = {1.0f, 0.88f, 0.66f, 1.0f};
  for (const Point& work : works)
  {
    // A work on the limb is some 850 km away: its lamps are a point of light and their glow, the same few pixels at
    // every size class, whatever the screen's density.
    _ui.Draw().FillGlow(work, SURFACE_WORK_GLOW_PIXELS, lamp.WithAlpha(0.45f));
    _ui.Draw().FillCircle(work, SURFACE_WORK_LAMP_PIXELS, lamp);
  }

  // Each callout's target, which turning does not move: a section's is on the axis at its middle, out by its body on
  // the callout's side; a work's is the work.
  for (Callout& callout : callouts)
  {
    if (callout.work.has_value())
    {
      callout.target = works[*callout.work];
      continue;
    }
    const StationSection& section = plan.sections[*callout.section];
    const float middle = section.footMeters + section.heightMeters * 0.5f;
    const Point axis = camera.ScreenAt({0.0f, middle, 0.0f});
    const float out = camera.ScreenAt({section.coreMeters, middle, 0.0f}).x - axis.x;
    callout.target = {axis.x + (callout.left ? -out : out), axis.y};
  }

  // The marks in columns beside the station, each as near its target's height as the marks above and below it let it
  // be, and none outside the region.
  const float coreHeight = core(labels); // the mark and its label, without the ships
  for (Callout& callout : callouts)
  {
    callout.slot = coreHeight + (callout.ships ? shipRow : 0.0f);
  }
  for (const bool left : {true, false})
  {
    std::vector<Callout*> side;
    for (Callout& callout : callouts)
    {
      if (callout.left == left)
      {
        side.push_back(&callout);
      }
    }
    std::ranges::stable_sort(side, {}, [](const Callout* _callout) { return _callout->target.y; });
    const std::size_t count = columns[left ? 0 : 1];
    for (std::size_t columnIndex = 0; columnIndex < count; ++columnIndex)
    {
      std::vector<Callout*> column;
      for (std::size_t index = columnIndex; index < side.size(); index += count)
      {
        column.push_back(side[index]);
      }
      if (column.empty())
      {
        continue;
      }
      // The top of each slot: first pushed down below the one above, then pulled up above the one below and the foot,
      // and never above the region's top: a column too tall for the region runs on below it rather than over itself.
      std::vector<float> tops(column.size());
      float floor = region.top;
      for (std::size_t index = 0; index < column.size(); ++index)
      {
        tops[index] = std::max(column[index]->target.y - coreHeight * 0.5f, floor);
        floor = tops[index] + column[index]->slot + gap;
      }
      float ceiling = region.bottom;
      for (std::size_t index = column.size(); index-- > 0;)
      {
        tops[index] = std::min(tops[index], ceiling - column[index]->slot);
        ceiling = tops[index] - gap;
      }
      floor = region.top;
      for (std::size_t index = 0; index < column.size(); ++index)
      {
        tops[index] = std::max(tops[index], floor);
        floor = tops[index] + column[index]->slot + gap;
      }
      const float out = static_cast<float>(columnIndex) * step;
      const float markX = left ? spireBox.left - gap - drawn - out : spireBox.right + gap + drawn + out;
      for (std::size_t index = 0; index < column.size(); ++index)
      {
        Callout& callout = *column[index];
        callout.at = {markX, tops[index] + coreHeight * 0.5f};
        if (labels)
        {
          const float width = labelWidths[left ? 0 : 1];
          const float height = (callout.words.status.empty() ? 1.0f : 2.0f) * lineHeight + labelPad;
          const float right = left ? callout.at.x - drawn - gap : callout.at.x + drawn + gap + width;
          callout.label = {right - width, callout.at.y - height * 0.5f, right, callout.at.y + height * 0.5f};
        }
      }
    }
  }

  // The hairlines, over the station: from each mark's edge to what it names, with a dot where it ends.
  const float hairline = std::max(1.0f, _ui.Pixels(STATION_HAIRLINE_MILLIMETERS));
  for (const Callout& callout : callouts)
  {
    const Point from = {callout.at.x + (callout.left ? mark : -mark), callout.at.y};
    _ui.Draw().Line(from, callout.target, hairline, theme.mutedText.WithAlpha(0.75f));
    _ui.Draw().FillCircle(callout.target, hairline * 2.0f, theme.text.WithAlpha(0.85f));
  }

  m_layout.siteMarks.assign(_base.sites.size(), Rect{});
  m_layout.siteLabels.assign(_base.sites.size(), Rect{});
  m_layout.siteTargets.assign(_base.sites.size(), Point{});
  for (const Callout& callout : callouts)
  {
    const Point at = callout.at;
    const Rect markRect = {at.x - mark, at.y - mark, at.x + mark, at.y + mark};
    const bool walls = callout.site == WALLS;
    if (walls)
    {
      m_layout.walls = markRect;
      DrawWallsMark(_ui, _base, at, mark, lineHeight, !labels);
    }
    else
    {
      m_layout.siteMarks[callout.site] = markRect;
      m_layout.siteTargets[callout.site] = callout.target;
      DrawSiteMark(_ui, _base, callout.site, at, mark, lineHeight, !labels);
    }
    // Without columns of labels, a selected mark's label stands beside it, toward the station (D304).
    Rect label = callout.label;
    const bool selected = m_selected == callout.site;
    if (!labels && selected)
    {
      const float width =
        std::max(_ui.Measure(callout.words.name, bold, _area.Width()).width,
                 callout.words.status.empty() ? 0.0f : _ui.Measure(callout.words.status, regularCenter, _area.Width()).width) +
        2.0f * labelPad + _ui.Pixels(1.0);
      const float height = (callout.words.status.empty() ? 1.0f : 2.0f) * lineHeight + labelPad;
      const float left = callout.left ? at.x + mark * 1.5f + gap : at.x - mark * 1.5f - gap - width;
      label = {left, at.y - height * 0.5f, left + width, at.y + height * 0.5f};
      if (label.left < region.left || label.right > region.right)
      {
        // No room beside it: above it, kept inside the body's area, which reaches past the region beside the stats.
        const float x = std::clamp(at.x - width * 0.5f, _area.left, std::max(_area.left, _area.right - width));
        const float bottom = at.y - drawn - gap;
        label = {x, bottom - height, x + width, bottom};
      }
    }
    if (labels || selected)
    {
      const bool muted = walls && MarkStateOf(_base.walls) != ModuleMarkState::Built;
      _ui.Draw().FillRect(label, theme.background.WithAlpha(0.82f), _ui.Pixels(0.8));
      _ui.Draw().StrokeRect(label, theme.mutedText.WithAlpha(selected ? 0.0f : 0.3f), 1.0f, _ui.Pixels(0.8));
      const std::wstring& name = callout.words.name;
      _ui.LabelLine({label.left, label.top + labelPad * 0.5f, label.right, label.top + labelPad * 0.5f + lineHeight}, name, boldCenter,
                    name == L"+ Build" || name.starts_with(L"Build site") ? theme.accent
                    : muted                                               ? theme.mutedText
                                                                          : theme.text);
      if (!callout.words.status.empty())
      {
        _ui.LabelLine({label.left, label.top + labelPad * 0.5f + lineHeight, label.right, label.bottom}, callout.words.status,
                      regularCenter, callout.words.statusColor);
      }
      if (!walls)
      {
        m_layout.siteLabels[callout.site] = label;
      }
    }
    if (walls)
    {
      DrawWallsQueue(_ui, _base, at, mark);
    }

    // The mark and its label each take a touch, so a finger on either opens the sheet.
    const bool hasLabel = label.Width() > 0.0f;
    const bool tapped = walls ? _ui.Area(NeuronClient::MakeId("base-walls"), markRect) ||
                                  (hasLabel && _ui.Area(NeuronClient::MakeId("base-walls-label"), label))
                              : _ui.Area(NeuronClient::MakeId("base-site", callout.site), markRect) ||
                                  (hasLabel && _ui.Area(NeuronClient::MakeId("base-site-label", callout.site), label));
    if (tapped)
    {
      m_selected = callout.site;
      m_sheet.Open(callout.site);
      m_markQueue = false;
      m_markPlace.reset();
    }

    // The ships docked here, beside it in a row toward the station, each a small dart; a tap on one opens its send
    // sheet, as its row in the ships panel does.
    if (callout.ships)
    {
      const float rowY = at.y + coreHeight * 0.5f + gap + mark;
      const float shipStep = 2.0f * mark + gap * 0.5f;
      const float room = std::max(0.0f, std::abs(axisX - at.x) - mark);
      const std::size_t fits = std::max<std::size_t>(1, static_cast<std::size_t>(room / shipStep) + 1);
      for (std::size_t i = 0; i < std::min(docked.size(), fits); ++i)
      {
        const float x = at.x + (callout.left ? 1.0f : -1.0f) * shipStep * static_cast<float>(i);
        const Point shipAt = {x, rowY};
        const float size = std::max(4.0f, mark * 0.42f);
        const std::array<Point, 3> dart = {Point{shipAt.x, shipAt.y - size}, Point{shipAt.x + size * 0.6f, shipAt.y + size * 0.7f},
                                           Point{shipAt.x - size * 0.6f, shipAt.y + size * 0.7f}};
        _ui.Draw().FillCircle(shipAt, size * 1.1f, theme.background.WithAlpha(0.6f));
        _ui.FillPolygon(dart, theme.text);
        if (_ui.Area(NeuronClient::MakeId("base-orbit-ship", i), {shipAt.x - mark, shipAt.y - mark, shipAt.x + mark, shipAt.y + mark}))
        {
          OpenSend({_base.ships[docked[i]].ship, std::nullopt});
        }
      }
    }
  }
}

void BaseScreen::ShowQueue(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Panel(_area, m_markQueue);
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, inner.Width()).height;
  const float headingHeight = lineHeight * 1.5f;

  float y = inner.top + headingHeight;
  const float rowHeight = _ui.TargetPixels() + spacing * 0.5f;
  // The rows the band has room for, as the loop below draws them; the heading says how many it leaves
  // out (D205), which on a phone is all but the first (ADR-030).
  const auto fits = static_cast<std::size_t>(std::max(0.0f, std::floor((inner.bottom + 1.0f - y) / rowHeight)));
  const std::size_t listed = std::min(_base.queue.size(), fits);
  // The longest heading that fits, so that "1 MORE" is never what is cut.
  const std::size_t hidden = _base.queue.size() - listed;
  std::wstring heading = QueueHeadingText(_base.queue.size(), _base.queueSlots, hidden);
  for (const HeadingLength length : {HeadingLength::Short, HeadingLength::Bare})
  {
    if (_ui.Measure(heading, bold, inner.Width() * 4.0f).width <= inner.Width())
    {
      break;
    }
    heading = QueueHeadingText(_base.queue.size(), _base.queueSlots, hidden, length);
  }
  _ui.LabelLine({inner.left, inner.top, inner.right, inner.top + headingHeight}, heading, bold, theme.mutedText);
  if (_base.queue.empty())
  {
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, L"Empty. Tap a site to build.", regular, theme.mutedText);
    return;
  }

  TextStyle boldRight = bold;
  boldRight.align = NeuronClient::TextAlign::Trailing;
  TextStyle regularRight = regular;
  regularRight.align = NeuronClient::TextAlign::Trailing;
  for (std::size_t i = 0; i < _base.queue.size() && y + rowHeight <= inner.bottom + 1.0f; ++i)
  {
    const BaseQueueEntry& entry = _base.queue[i];
    const Rect row = {inner.left, y, inner.right, y + rowHeight - spacing * 0.25f};
    const bool building = entry.UnderWay();
    if (building)
    {
      _ui.Draw().FillRect(row, theme.raised, _ui.Pixels(0.8));
    }
    const float ring = std::min(row.Height() * 0.8f, _ui.TargetPixels() * 0.8f);
    const Point ringAt = {row.left + spacing * 0.5f + ring * 0.5f, row.Center().y};
    if (building)
    {
      // How far along it is, as the ring on its site has it (D201).
      DrawActiveRing(_ui.Draw(), ringAt, ring * 0.42f, theme.accent, theme.text, theme.background, Progress(entry, _base.now),
                     PulseOpacity(m_pulseSeconds));
      m_pulsing = true;
    }
    DrawModuleSign(_ui.Draw(), entry.kind, ringAt, ring * 0.5f, theme.text);
    if (!building)
    {
      // One that waits has no ring, only its place in the queue (D201).
      DrawQueuePlace(_ui, ringAt, ring * 0.5f, i + 1, true);
    }

    const float textLeft = ringAt.x + ring * 0.5f + spacing;
    const std::wstring when = DurationText(entry.finishes - _base.now);
    const std::wstring whenLine =
      building ? std::wstring(L"left") : L"done " + ClockText(entry.finishes, _base.now, _base.startSinceMonday);
    const float whenWidth =
      std::max(_ui.Measure(when, bold, inner.Width()).width, _ui.Measure(whenLine, regular, inner.Width()).width) + 2.0f;
    const float textTop = row.Center().y - lineHeight;
    const float right = row.right - spacing * 0.5f;
    const std::wstring what = QueueLine(entry);
    _ui.LabelLine({textLeft, textTop, right - whenWidth - spacing, textTop + lineHeight}, ModuleLevelName(entry.kind, entry.level), bold,
                  theme.text);
    _ui.LabelLine({textLeft, textTop + lineHeight, right - whenWidth - spacing, textTop + 2.0f * lineHeight}, what, regular,
                  theme.mutedText);
    _ui.LabelLine({right - whenWidth, textTop, right, textTop + lineHeight}, when, boldRight, theme.text);
    _ui.LabelLine({right - whenWidth, textTop + lineHeight, right, textTop + 2.0f * lineHeight}, whenLine, regularRight, theme.mutedText);
    if (_ui.Area(NeuronClient::MakeId("base-queue-row", i), row))
    {
      Jump({RailJump::Kind::Site, entry.site});
    }
    y += rowHeight;
  }
}

void BaseScreen::ShowShips(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Panel(_area, m_send.Request().has_value());
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = BoldBody(_ui);
  const TextStyle regular = OneLine(_ui);
  const float lineHeight = _ui.Measure(L"0", regular, inner.Width()).height;
  const float headingHeight = lineHeight * 1.5f;
  const std::size_t docked = static_cast<std::size_t>(std::ranges::count(_base.ships, CommonLogic::ShipStatus::Docked, &BaseShip::status));
  _ui.LabelLine({inner.left, inner.top, inner.right, inner.top + headingHeight},
                std::format(L"SHIPS · {} OF {} DOCKED", docked, _base.ships.size()), bold, theme.mutedText);
  float y = inner.top + headingHeight;
  const float rowHeight = _ui.TargetPixels() + spacing * 0.5f;
  for (std::size_t i = 0; i < _base.ships.size() && y + rowHeight <= inner.bottom + 1.0f; ++i)
  {
    const BaseShip& ship = _base.ships[i];
    const Rect row = {inner.left, y, inner.right, y + rowHeight - spacing * 0.25f};
    m_layout.shipRows.push_back(row);
    const bool sendable = ship.status == CommonLogic::ShipStatus::Docked;
    std::wstring where;
    switch (ship.status)
    {
    case CommonLogic::ShipStatus::Docked:
      where = L"Docked at " + ship.place + L" · tap to send";
      break;
    case CommonLogic::ShipStatus::Flying:
      where = ship.ends.has_value()
                ? std::format(L"To {} · lands {}", ship.toPlace, ClockText(*ship.ends, _base.now, _base.startSinceMonday))
                : L"To " + ship.toPlace;
      break;
    case CommonLogic::ShipStatus::Founding:
      where = ship.ends.has_value()
                ? std::format(L"Founding on {} · done {}", ship.place, ClockText(*ship.ends, _base.now, _base.startSinceMonday))
                : L"Founding on " + ship.place;
      break;
    }
    const float textTop = row.Center().y - lineHeight;
    const float left = row.left + spacing * 0.5f;
    _ui.LabelLine({left, textTop, row.right, textTop + lineHeight}, ShipLabel(ship.kind), bold, sendable ? theme.text : theme.mutedText);
    _ui.LabelLine({left, textTop + lineHeight, row.right, textTop + 2.0f * lineHeight}, where, regular, theme.mutedText);
    if (sendable && _ui.Area(NeuronClient::MakeId("base-ship-row", i), row))
    {
      OpenSend({ship.ship, std::nullopt});
    }
    y += rowHeight;
  }
}

float BaseScreen::TitleHeight(const NeuronClient::Ui& _ui) const
{
  const float line = _ui.Measure(L"0", _ui.Body(), 1000.0f).height;
  // The breadcrumb, the name, what it is, a rule, and four stats.
  return line * 0.9f + line * 3.2f + line * 1.6f + line * 0.6f + line * 4.4f;
}

void BaseScreen::ShowTitle(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float line = _ui.Measure(L"0", _ui.Body(), _area.Width()).height;
  TextStyle small = OneLine(_ui);
  small.emPixels *= 0.72f;
  small.weight = NeuronClient::FontWeight::Bold;
  TextStyle big = BoldBody(_ui);
  big.emPixels *= 3.8f;
  TextStyle regular = OneLine(_ui);
  TextStyle right = regular;
  right.align = NeuronClient::TextAlign::Trailing;
  const auto upper = [](std::wstring _text)
  {
    std::ranges::transform(_text, _text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
    return _text;
  };

  // Where it is: its group, and that it is the home group.
  float y = _area.top;
  const float bar = line * 0.8f;
  _ui.Draw().FillRect({_area.left, y + line * 0.38f, _area.left + bar, y + line * 0.5f}, theme.needs);
  const std::wstring crumb =
    upper(_base.group.empty() ? std::wstring(L"Outpost") : _base.group + (_base.home ? L" / Home group" : L" / Outpost"));
  _ui.LabelLine({_area.left + bar + spacing * 0.5f, y, _area.right, y + line * 0.9f}, crumb, small, theme.mutedText);
  y += line * 0.9f;
  const float nameHeight = _ui.Measure(L"0", big, _area.Width()).height;
  _ui.LabelLine({_area.left, y, _area.right, y + nameHeight}, upper(_base.place), big, theme.text);
  y += std::max(nameHeight, line * 3.2f);

  // What it is, and LIVE while the seat is there: its pool is as it stands, not a report (D81).
  const std::wstring kind = _base.home ? L"Home outpost" : L"Outpost";
  const float kindWidth = _ui.Measure(kind, regular, _area.Width()).width + 2.0f;
  _ui.LabelLine({_area.left, y, _area.left + kindWidth, y + line * 1.6f}, kind, regular, theme.text);
  if (!_base.pool.reportedAt.has_value())
  {
    // Its dot is yellow and pulses slowly (D201), as large as the top bar's: LIVE_DOT_MILLIMETERS across, and
    // never under the word's x-height. The word and the border stay as they were.
    const float dot = std::max(_ui.Pixels(LIVE_DOT_MILLIMETERS) * 0.5f, small.emPixels * LIVE_DOT_LEAST_EM * 0.5f);
    const float pad = spacing * 0.45f;
    const float wordLeft = pad + 2.0f * dot + pad * 0.8f;
    const float width = wordLeft + _ui.Measure(L"LIVE", small, _area.Width()).width + pad * 1.5f;
    const Rect badge = {_area.left + kindWidth + spacing, y + line * 0.25f, _area.left + kindWidth + spacing + width, y + line * 1.35f};
    _ui.Draw().FillRect(badge, theme.accent.WithAlpha(0.12f));
    _ui.Draw().StrokeRect(badge, theme.accent.WithAlpha(0.7f), 1.0f);
    _ui.Draw().FillCircle({badge.left + pad + dot, badge.Center().y}, dot, theme.needs.WithAlpha(PulseOpacity(m_pulseSeconds)));
    m_pulsing = true;
    _ui.LabelLine({badge.left + wordLeft, badge.top, badge.right, badge.bottom}, L"LIVE", small, theme.accent);
  }
  y += line * 1.6f;
  _ui.Draw().FillRect({_area.left, y + line * 0.2f, _area.right, y + line * 0.2f + 1.0f}, theme.mutedText.WithAlpha(0.3f));
  y += line * 0.6f;

  // The stats (D179): Command, the sites, the staff, and the light to the nearest place of the group.
  const auto row = [&](std::wstring_view _label, const std::wstring& _value)
  {
    _ui.LabelLine({_area.left, y, _area.right, y + line * 1.1f}, _label, regular, theme.mutedText);
    _ui.LabelLine({_area.left, y, _area.right, y + line * 1.1f}, _value, right, theme.text);
    y += line * 1.1f;
  };
  row(L"Command level", std::to_wstring(_base.commandLevel));
  row(L"Build sites", std::format(L"{} / {}", _base.SitesUsed(), _base.sites.size()));
  row(L"Staff assigned", std::format(L"{} / {}", _base.staffNeeded, _base.staffHoused));
  if (!_base.nearPlaces.empty())
  {
    row(L"Light to " + _base.nearPlaces.front().name, DurationText(_base.nearPlaces.front().light));
  }
}

bool BaseScreen::ShowStandingLine(NeuronClient::Ui& _ui, const Rect& _row, std::wstring_view _answer)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  TextStyle regular = OneLine(_ui);
  TextStyle right = regular;
  right.align = NeuronClient::TextAlign::Trailing;
  _ui.LabelLine(_row, L"Standing orders", regular, theme.mutedText);
  _ui.LabelLine(_row, std::wstring(_answer) + L" ›", right, theme.accent);
  return _ui.Area(NeuronClient::MakeId("base-standing-orders"), _row);
}

float BaseScreen::QueuePanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const
{
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (_landscape ? 1.0f : 0.5f);
  const float line = _ui.Measure(L"0", _ui.Body(), 1000.0f).height;
  const float target = _ui.TargetPixels();
  const std::size_t rows = QueueRows(_base, _landscape).size();
  return padding * 2.0f + line * (_landscape ? 1.8f : 1.3f) + static_cast<float>(rows) * (target * 1.25f + padding * 0.5f) + target +
         padding * 0.5f;
}

void BaseScreen::ShowQueuePanel(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const bool compact = !m_layout.landscape;
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (compact ? 0.5f : 1.0f);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.FillRect(_area, theme.panel.WithAlpha(0.9f));
  draw.StrokeRect(_area, m_markQueue ? theme.accent : theme.mutedText.WithAlpha(0.3f), m_markQueue ? 2.0f : 1.0f);
  const Rect inner = _area.Inflated(-padding);
  const float line = _ui.Measure(L"0", _ui.Body(), inner.Width()).height;
  TextStyle title = BoldBody(_ui);
  title.emPixels *= compact ? 0.9f : 1.2f;
  TextStyle small = OneLine(_ui);
  small.emPixels *= 0.8f;
  TextStyle smallRight = small;
  smallRight.align = NeuronClient::TextAlign::Trailing;
  const TextStyle bold = BoldBody(_ui);
  TextStyle boldRight = bold;
  boldRight.align = NeuronClient::TextAlign::Trailing;

  // The heading: the queue, and its slots used of all it has.
  float y = inner.top;
  const float heading = line * (compact ? 1.3f : 1.6f);
  // The rows listed: on a phone one, of the builds and the research; the heading says how many more
  // (D205). Where the name and the count do not both fit, the name shortens, then "SLOTS" goes, and the
  // count of the rest stays.
  const std::size_t listed = QueueRows(_base, m_layout.landscape).size();
  const std::size_t jobs = _base.queue.size() + _base.research.size();
  const std::wstring more = HiddenJobsText(jobs - std::min(jobs, listed));
  std::wstring name = L"BUILD QUEUE";
  std::wstring count = std::format(L"{} / {} SLOTS", _base.queue.size(), _base.queueSlots) + more;
  const auto fits = [&]
  {
    return _ui.Measure(name, title, inner.Width() * 4.0f).width + spacing + _ui.Measure(count, smallRight, inner.Width() * 4.0f).width <=
           inner.Width();
  };
  if (!fits())
  {
    name = L"QUEUE";
  }
  if (!fits())
  {
    count = std::format(L"{} / {}", _base.queue.size(), _base.queueSlots) + more;
  }
  _ui.LabelLine({inner.left, y, inner.right, y + heading}, name, title, theme.text);
  _ui.LabelLine({inner.left, y, inner.right, y + heading}, count, smallRight, theme.mutedText);
  y += heading + (compact ? 0.0f : line * 0.2f);

  // Each build: its sign, its name and level, its state, the time left, and how far along it is. A
  // tap opens its site's sheet, which has Cancel (D180). After the builds, the Lab's queue, a row an
  // item, whose tap opens the Lab's sheet on its research, which has Cancel (ADR-031).
  const std::vector<QueueRow> queueRows = QueueRows(_base, m_layout.landscape);
  for (std::size_t index = 0; index < queueRows.size(); ++index)
  {
    const QueueRow& entry = queueRows[index];
    const Rect row = {inner.left, y, inner.right, y + target * 1.25f};
    const bool building = entry.underWay;
    draw.FillRect(row, building ? theme.needs.WithAlpha(0.08f) : theme.background.WithAlpha(0.4f));
    draw.StrokeRect(row, building ? theme.needs.WithAlpha(0.5f) : theme.mutedText.WithAlpha(0.25f), 1.0f);
    draw.FillRect({row.left, row.top, row.left + 2.0f, row.bottom}, building ? theme.needs : theme.mutedText);
    const float icon = row.Height() * 0.62f;
    const Rect box = {row.left + spacing, row.Center().y - icon * 0.5f, row.left + spacing + icon, row.Center().y + icon * 0.5f};
    draw.StrokeRect(box, theme.mutedText.WithAlpha(0.5f), 1.0f);
    DrawModuleSign(draw, entry.sign, box.Center(), icon * 0.6f, building ? theme.needs : theme.text);
    const float textLeft = box.right + spacing;
    const std::wstring left =
      building ? DurationText(entry.finishes - _base.now) : L"done " + ClockText(entry.finishes, _base.now, _base.startSinceMonday);
    const float top = row.top + spacing * 0.4f;
    _ui.LabelLine({textLeft, top, row.right - spacing, top + line}, entry.title, bold, theme.text);
    _ui.LabelLine({textLeft, top, row.right - spacing, top + line}, left, building ? boldRight : smallRight,
                  building ? theme.needs : theme.mutedText);
    _ui.LabelLine({textLeft, top + line, row.right - spacing, top + line * 1.9f}, entry.state, small, theme.mutedText);
    if (building)
    {
      const float barTop = row.bottom - spacing * 0.6f;
      draw.FillRect({textLeft, barTop, row.right - spacing, barTop + 2.0f}, theme.mutedText.WithAlpha(0.3f));
      draw.FillRect({textLeft, barTop, textLeft + (row.right - spacing - textLeft) * entry.progress, barTop + 2.0f}, theme.needs);
    }
    if (_ui.Area(NeuronClient::MakeId(entry.research ? "base-queue-research-row" : "base-queue-row", index), row) && entry.site.has_value())
    {
      Jump({RailJump::Kind::Site, *entry.site});
    }
    y = row.bottom + padding * 0.5f;
  }

  const Rect button = {inner.left, y, inner.right, std::min(y + target, inner.bottom)};
  if (_base.plan.has_value())
  {
    // A governed colony's builds are its governor's (D101): in place of "+ Queue construction", its plan
    // in a line, as confirmed or, while a change is on its way, as sent, and a tap opens it (SB.9).
    const ColonyPlan& plan = *_base.plan;
    const CommonLogic::GovernorPlan& shown = plan.sent.value_or(plan.inForce);
    const std::wstring label =
      std::format(L"Plan: {} · {} {} · keep {} d{}", shown.dial == CommonLogic::Dial::Arm ? L"Arm" : L"Grow", ModuleLabel(shown.project),
                  shown.projectLevel, shown.keepDays, plan.sent.has_value() ? L" · sent" : L"");
    m_layout.plan = button;
    if (_ui.Button(NeuronClient::MakeId("base-plan"), button, label, NeuronClient::Emphasis::Secondary))
    {
      m_selected.reset();
      m_sheet.Close();
      m_answer.Close();
      m_offer.Close();
      m_request.Close();
      m_send.Close();
      m_supply.Close();
      m_plan.Open(plan);
    }
    return;
  }
  // "+ Queue construction", dashed (D180).
  m_layout.queueConstruction = button;
  for (int dash = 0; dash < 24; ++dash)
  {
    const float a = static_cast<float>(dash) / 24.0f;
    const float b = a + 0.025f;
    draw.Line({button.left + button.Width() * a, button.top}, {button.left + button.Width() * b, button.top}, 1.0f,
              theme.mutedText.WithAlpha(0.6f));
    draw.Line({button.left + button.Width() * a, button.bottom}, {button.left + button.Width() * b, button.bottom}, 1.0f,
              theme.mutedText.WithAlpha(0.6f));
  }
  DrawPlus(draw, {button.left + spacing * 1.5f, button.Center().y}, line * 0.6f, 2.0f, theme.text);
  _ui.LabelLine({button.left + spacing * 3.0f, button.Center().y - line * 0.5f, button.right, button.Center().y + line * 0.5f},
                L"Queue construction", OneLine(_ui), theme.text);
  if (_ui.Area(NeuronClient::MakeId("base-queue-construction"), button))
  {
    QueueConstruction(_ui, _base);
  }
  // The picker of upgrades, when no site is free.
  const float rowStep = target + spacing * 0.5f;
  std::vector<std::uint32_t> built;
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (_base.sites[site].kind.has_value())
    {
      built.push_back(site);
    }
  }
  const float width = std::max(button.Width(), _ui.Pixels(50.0));
  _ui.Popover(UPGRADE_PICKER, button, {width, rowStep * static_cast<float>(std::max<std::size_t>(built.size(), 1))},
              [&](NeuronClient::Ui& _inner, const Rect& _content)
              {
                for (std::size_t index = 0; index < built.size(); ++index)
                {
                  const BaseSite& held = _base.sites[built[index]];
                  const float top = _content.top + rowStep * static_cast<float>(index);
                  const ModuleKind kind = held.kind.value_or(ModuleKind::Command);
                  if (_inner.Button(NeuronClient::MakeId("base-upgrade-option", index), {_content.left, top, _content.right, top + target},
                                    std::format(L"{} → {}", ModuleLevelName(kind, held.level), held.level + 1),
                                    NeuronClient::Emphasis::Quiet))
                  {
                    m_selected = built[index];
                    m_sheet.Open(built[index]);
                    _inner.ClosePopover();
                  }
                }
              });
}

void BaseScreen::QueueConstruction(NeuronClient::Ui& _ui, const BaseSnapshot& _base)
{
  for (std::uint32_t site = 0; site < _base.sites.size(); ++site)
  {
    if (!_base.sites[site].kind.has_value() && _base.QueuedOn(site) == nullptr)
    {
      m_selected = site;
      m_sheet.Open(site);
      m_markQueue = false;
      m_markPlace.reset();
      return;
    }
  }
  _ui.OpenPopover(UPGRADE_PICKER);
}

float BaseScreen::ShipsPanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const
{
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (_landscape ? 1.0f : 0.5f);
  const float line = _ui.Measure(L"0", _ui.Body(), 1000.0f).height;
  // With no ship it is its heading alone, a count of none (D180).
  const std::size_t rows = std::min<std::size_t>(_base.ships.size(), _landscape ? 2 : 1) + (SupplyRow(_base) ? 1 : 0);
  return padding * 2.0f + line * 1.4f + static_cast<float>(rows) * (_ui.TargetPixels() + padding * 0.25f);
}

void BaseScreen::ShowShipsPanel(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float padding = _ui.Pixels(PANEL_PADDING_MILLIMETERS) * (m_layout.landscape ? 1.0f : 0.5f);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.FillRect(_area, theme.panel.WithAlpha(0.9f));
  draw.StrokeRect(_area, m_send.Request().has_value() ? theme.accent : theme.mutedText.WithAlpha(0.3f), 1.0f);
  const Rect inner = _area.Inflated(-padding);
  const float line = _ui.Measure(L"0", _ui.Body(), inner.Width()).height;
  TextStyle title = BoldBody(_ui);
  TextStyle small = OneLine(_ui);
  small.emPixels *= 0.8f;
  TextStyle smallRight = small;
  smallRight.align = NeuronClient::TextAlign::Trailing;
  const std::size_t docked = static_cast<std::size_t>(std::ranges::count(_base.ships, CommonLogic::ShipStatus::Docked, &BaseShip::status));
  _ui.LabelLine({inner.left, inner.top, inner.right, inner.top + line * 1.4f}, L"SHIPS", title, theme.text);
  _ui.LabelLine({inner.left, inner.top, inner.right, inner.top + line * 1.4f},
                _base.ships.empty() ? std::wstring(L"NONE") : std::format(L"{} / {} DOCKED", docked, _base.ships.size()), smallRight,
                theme.mutedText);
  float y = inner.top + line * 1.4f;
  const std::size_t rows = std::min<std::size_t>(_base.ships.size(), m_layout.landscape ? 2 : 1);
  for (std::size_t index = 0; index < rows; ++index)
  {
    const BaseShip& ship = _base.ships[index];
    const Rect row = {inner.left, y, inner.right, y + target};
    m_layout.shipRows.push_back(row);
    const bool sendable = ship.status == CommonLogic::ShipStatus::Docked;
    draw.StrokeRect(row, theme.mutedText.WithAlpha(0.25f), 1.0f);
    const std::wstring where = ship.status == CommonLogic::ShipStatus::Docked   ? L"Docked at " + ship.place + L" · tap to send"
                               : ship.status == CommonLogic::ShipStatus::Flying ? L"To " + ship.toPlace
                                                                                : L"Founding on " + ship.place;
    _ui.LabelLine({row.left + spacing, row.top, row.right - spacing, row.bottom}, ShipLabel(ship.kind), BoldBody(_ui),
                  sendable ? theme.text : theme.mutedText);
    _ui.LabelLine({row.left + spacing, row.top, row.right - spacing, row.bottom}, where, smallRight, theme.mutedText);
    if (sendable && _ui.Area(NeuronClient::MakeId("base-ship-row", index), row))
    {
      OpenSend({ship.ship, std::nullopt});
    }
    y = row.bottom + padding * 0.25f;
  }
  // Home's supply rule, under its ships: its freighters carry what the rule sends (SB.4, ADR-057).
  if (SupplyRow(_base) && _base.supply.has_value())
  {
    const SupplyRuleKnown& supply = *_base.supply;
    // A rule sent to lift it shows none (D260).
    std::optional<CommonLogic::GovernorPlan> shown = supply.sent.has_value() ? supply.sent : supply.inForce;
    if (shown.has_value() && shown->keepDays == CommonLogic::SUPPLY_RULE_LIFTED_DAYS)
    {
      shown.reset();
    }
    const Rect button = {inner.left, y, inner.right, y + target};
    m_layout.supplyRule = button;
    const std::wstring label = shown.has_value()
                                 ? std::format(L"Supply rule: keep {} d{}", shown->keepDays, supply.sent.has_value() ? L" · sent" : L"")
                                 : std::format(L"Supply rule: none{}", supply.sent.has_value() ? L" · sent" : L"");
    if (_ui.Button(NeuronClient::MakeId("base-supply-rule"), button, label, NeuronClient::Emphasis::Secondary))
    {
      m_selected.reset();
      m_sheet.Close();
      m_answer.Close();
      m_offer.Close();
      m_request.Close();
      m_send.Close();
      m_plan.Close();
      m_supply.Open(supply);
    }
  }
}

bool BaseScreen::SupplyRow(const BaseSnapshot& _base) noexcept
{
  return _base.home && _base.supply.has_value();
}

} // namespace GameApp
