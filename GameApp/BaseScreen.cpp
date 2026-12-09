#include "pch.h"

#include "BaseScreen.h"

#include "BaseArt.h"
#include "OutpostCues.h"
#include "SeatText.h"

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
constexpr double SHEET_WIDTH_MILLIMETERS = 105.0;
constexpr float BODY_SHARE_OF_SQUARE = 0.45f;             // the body's radius against the side of the square it has
constexpr double BODY_LARGEST_RADIUS_MILLIMETERS = 150.0; // on a large desktop the body stops growing

// The light falls from the upper left and a little towards the viewer, as on the map's spheres. Inside
// the system screen it falls from the star instead, exactly as the map has it (D189, D193).
constexpr float LIGHT_RIGHT = -0.55f;
constexpr float LIGHT_UP = 0.45f;
constexpr float LIGHT_TOWARD = 0.70f;
constexpr NeuronClient::WidgetId UPGRADE_PICKER = NeuronClient::MakeId("base-upgrade-picker");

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

// The job under way (D201): its arc twice the old 3 pixels at the least, and heavier with the mark on a
// dense screen, over a dim full track; its head a bright dot in a soft glow that pulses with LIVE.
constexpr float ACTIVE_ARC_LEAST_PIXELS = 6.0f;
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

} // namespace

void BaseScreen::OpenSend(const SendRequest& _request) noexcept
{
  m_sheet.Close();
  m_answer.Close();
  m_offer.Close();
  m_selected.reset();
  m_send.Open(_request);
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
  switch (_jump.kind)
  {
  case RailJump::Kind::Site:
    m_selected = _jump.index;
    m_answer.Close();
    m_offer.Close();
    m_send.Close();
    m_sheet.Open(_jump.index);
    break;
  case RailJump::Kind::Answer:
    // A decision opens its answer sheet where the site sheet would stand (ADR-036).
    m_selected.reset();
    m_sheet.Close();
    m_offer.Close();
    m_send.Close();
    m_answer.Open(_jump.index);
    break;
  case RailJump::Kind::Opportunity:
    // An offer opens its sheet where the site sheet would stand (D120, ADR-033).
    m_selected.reset();
    m_sheet.Close();
    m_answer.Close();
    m_send.Close();
    m_offer.Open(_jump.index);
    break;
  case RailJump::Kind::Queue:
    m_rail.Reveal();
    break;
  case RailJump::Kind::Ship:
    // A hint's ship: its send sheet, where the sheet would stand (SA.7).
    m_selected.reset();
    OpenSend({_jump.index, std::nullopt});
    break;
  case RailJump::Kind::Standing:
    // A hint's standing answer, alone on the answer sheet (SA.7).
    m_selected.reset();
    m_sheet.Close();
    m_offer.Close();
    m_send.Close();
    m_answer.OpenStanding(static_cast<CommonLogic::SituationKind>(_jump.index));
    break;
  case RailJump::Kind::Map:
    // The system screen takes the map; the base on its own has none.
    break;
  case RailJump::Kind::Place:
    // Another body of the group has no planet screen until the zoom of SA.8; the chip that names it
    // is marked instead.
    m_rail.Reveal();
    break;
  case RailJump::Kind::None:
    break;
  }
}

BaseScreenResult BaseScreen::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const BaseOrders& _orders)
{
  BaseScreenResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  m_layout = {};
  m_pulsing = false;
  m_fleetJump.reset();

  // The world owns the canvas. Operations is a bounded overlay on its right edge, or a
  // strip below it on touch layouts. A contextual sheet takes that edge only while selected.
  const bool landscape = _ui.Class() != NeuronClient::SizeClass::OneColumn && _area.Width() >= _area.Height();
  m_layout.landscape = landscape;
  _ui.Draw().FillRect(_area, theme.background);
  DrawStarField(_ui.Draw(), _area, 0.00012f, 7u);

  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const float topHeight = m_offersSystem ? 0.0f : landscape ? target + spacing * 1.5f : 2.0f * target + spacing;
  const Rect topBar = {_area.left, _area.top, _area.right, _area.top + topHeight};
  const Rect content = {_area.left, topBar.bottom, _area.right, _area.bottom};
  m_layout.topBar = topBar;

  if (m_sheet.Site().has_value())
  {
    m_answer.Close();
    m_offer.Close();
    m_send.Close();
  }
  const bool context = m_sheet.Site().has_value() || m_answer.IsOpen() || m_offer.Opportunity().has_value() || m_send.Request().has_value();
  m_rail.Prepare(_base);
  const float railWidth = EventRail::ColumnWidth(_ui, content.Width());
  const RailForm form = landscape ? RailForm::Column : RailForm::Strip;
  const float railHeight = m_rail.Height(_ui, _base, form, landscape ? railWidth : content.Width(), content.Height());
  Rect railArea = landscape ? Rect{content.right - railWidth, content.top, content.right, content.top + railHeight}
                            : Rect{content.left, content.bottom - railHeight, content.right, content.bottom};
  Rect world = content;
  if (landscape)
  {
    world.right = m_rail.Collapsed() ? content.right : railArea.left - spacing;
  }
  else
  {
    world.bottom = railArea.top - spacing * 0.5f;
  }
  std::optional<Rect> sheetArea;
  if (context)
  {
    if (landscape)
    {
      const float width = std::min(_ui.Pixels(SHEET_WIDTH_MILLIMETERS), content.Width() * 0.42f);
      sheetArea = Rect{content.right - width - spacing, content.top + spacing, content.right - spacing, content.bottom - spacing};
      world.right = sheetArea->left - spacing;
    }
    else
    {
      // A bottom sheet keeps the outpost's identity and a band of the world in view.
      const float top = std::min(content.top + content.Height() * 0.20f, content.top + target * 2.5f);
      sheetArea = Rect{content.left + spacing * 0.5f, top, content.right - spacing * 0.5f, content.bottom - spacing * 0.5f};
    }
  }
  m_layout.sheet = sheetArea;
  m_layout.rail = context ? Rect{} : railArea;
  m_layout.world = world;

  const float titleWidth = landscape ? std::min(world.Width() * 0.65f, _ui.Pixels(110.0)) : world.Width() - spacing * 2.0f;
  const Rect titleArea = {world.left + spacing * 1.5f, world.top + spacing, world.left + spacing * 1.5f + titleWidth,
                          world.top + spacing + TitleHeight(_ui)};
  m_layout.title = titleArea;
  Rect bodyArea = world;
  bodyArea.top = titleArea.bottom + spacing * 0.5f;

  // No permanent queue: this control opens a free site or the upgrade picker. Operations owns
  // all progress rows, and its cards open the same site's sheet for inspection and cancellation.
  const float buildWidth =
    std::min(world.Width() - spacing * 2.0f,
             std::max(target * 3.2f, _ui.Measure(L"Build / upgrade", BoldBody(_ui), world.Width()).width + spacing * 2.0f));
  const float fleetHeight = _base.ships.empty() ? 0.0f : ShipsPanelHeight(_ui, _base, landscape);
  const Rect buildArea = {world.left + spacing, world.bottom - spacing - target, world.left + spacing + buildWidth, world.bottom - spacing};
  m_layout.queue = buildArea;
  m_layout.queueConstruction = buildArea;
  if (!context && !_base.ships.empty())
  {
    const float width = std::min(world.Width() - spacing * 2.0f, _ui.Pixels(105.0));
    m_layout.ships =
      Rect{world.left + spacing, buildArea.top - spacing - fleetHeight, world.left + spacing + width, buildArea.top - spacing};
    bodyArea.bottom = m_layout.ships->top - spacing;
  }
  else
  {
    bodyArea.bottom = buildArea.top - spacing;
  }
  // Only short touch layouts use controls as overlays, rather than reducing the planet to a thumbnail.
  if (bodyArea.Height() < target * 4.0f)
  {
    bodyArea.bottom = world.bottom - spacing;
  }
  ShowBody(_ui, bodyArea, _base);
  ShowTitle(_ui, titleArea, _base);
  if (!context)
  {
    if (m_layout.ships.has_value())
    {
      ShowShipsPanel(_ui, *m_layout.ships, _base);
      result.jump = m_fleetJump;
    }
    ShowBuildAction(_ui, buildArea, _base);
    if (const std::optional<RailJump> jump = m_rail.Show(_ui, railArea, _base, form); jump.has_value())
    {
      if (m_offersSystem)
      {
        result.jump = jump;
      }
      else
      {
        Jump(*jump);
      }
    }
  }
  if (!m_offersSystem)
  {
    ShowTopBar(_ui, topBar, _base, result);
  }

  const std::optional<std::uint32_t> sheetSite = m_sheet.Site();
  const std::optional<std::uint32_t> answering = m_answer.Situation();
  const std::optional<CommonLogic::SituationKind> standingKind = m_answer.StandingKind();
  const std::optional<std::uint32_t> offering = m_offer.Opportunity();
  const std::optional<SendRequest> sending = m_send.Request();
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
        m_rail.Reveal();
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
  else if (sheetArea.has_value() && sending.has_value())
  {
    const std::vector<SendOption> options = _orders.SendOptions(*sending);
    const SendSheetResult sheet = m_send.Show(_ui, *sheetArea, _base, options);
    if (sheet.send.has_value() && _orders.SendShip(sheet.send->ship, sheet.send->to, sheet.send->errand))
    {
      result.queued = true;
      m_send.Close();
    }
    if (sheet.close)
    {
      m_send.Close();
    }
  }
  result.sheetOpen = m_sheet.Site().has_value() || m_answer.IsOpen() || m_offer.Opportunity().has_value() || m_send.Request().has_value();
  if (m_offersSystem && WentOut(_ui))
  {
    result.system = true;
  }
  if (result.queued)
  {
    m_rail.Reveal();
  }
  result.pulsing = m_pulsing;
  return result;
}

bool BaseScreen::WentOut(const NeuronClient::Ui& _ui) noexcept
{
  // D165: the base has one zoom, so a pinch that closes past PINCH_OUT_TO_SYSTEM_SHARE of where it
  // started, or the wheel turned towards the player, is a pinch out past its widest. It goes out once
  // a gesture, and never scales the base on the way.
  bool out = false;
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    if ((event.kind == NeuronClient::InputKind::Wheel || event.kind == NeuronClient::InputKind::Pinch) &&
        (_ui.AnyPopoverOpen() || m_layout.rail.Contains(event.position) ||
         (m_layout.sheet.has_value() && m_layout.sheet->Contains(event.position))))
    {
      continue;
    }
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
        out = true;
      }
      break;
    case NeuronClient::InputKind::Wheel:
      if (event.wheelNotches > 0.0f)
      {
        m_wheelNotches = 0.0f;
        break;
      }
      m_wheelNotches -= event.wheelNotches;
      if (m_wheelNotches >= WHEEL_OUT_TO_SYSTEM_NOTCHES)
      {
        m_wheelNotches = 0.0f;
        out = true;
      }
      break;
    case NeuronClient::InputKind::Hover:
    case NeuronClient::InputKind::Tap:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::PanStart:
    case NeuronClient::InputKind::Pan:
    case NeuronClient::InputKind::Twist:
    case NeuronClient::InputKind::Tilt:
    case NeuronClient::InputKind::KeyDown:
      break;
    }
  }
  return out;
}

void BaseScreen::ShowTopBar(NeuronClient::Ui& _ui, const Rect& _bar, const BaseSnapshot& _base, BaseScreenResult& _result)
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

  // "Briefing" at the far right: the way back to the seat screens while they stand (D117), where
  // they are offered.
  const float buttonWidth =
    m_offersBriefing ? std::max(target * 2.2f, _ui.Measure(L"Briefing", bold, _bar.Width()).width + spacing * 2.0f) : 0.0f;
  const Rect briefing = {firstRow.right - buttonWidth, firstRow.Center().y - target * 0.5f, firstRow.right,
                         firstRow.Center().y + target * 0.5f};
  if (m_offersBriefing && _ui.Button(NeuronClient::MakeId("base-briefing"), briefing, L"Briefing", NeuronClient::Emphasis::Secondary))
  {
    _result.close = true;
  }
  // The clock and the day of the run, left of the button.
  const std::wstring clock = Widen(CommonLogic::FormatClock(_base.now, _base.startSinceMonday));
  // Days are counted from the run's first Monday, as the clock beside them reads.
  const auto day = static_cast<std::int64_t>(((_base.now - SimTime{}) + _base.startSinceMonday).InDays()) + 1;
  const std::wstring dayText = std::format(L"day {}", day);
  // A pixel or two over the measure, so that trailing text is never cut to "…" by rounding.
  const float clockWidth = std::max(_ui.Measure(clock, bold, _bar.Width()).width, _ui.Measure(dayText, regular, _bar.Width()).width) + 2.0f;
  const float clockRight = m_offersBriefing ? briefing.left - spacing : firstRow.right;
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

void BaseScreen::ShowBody(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float side = std::max(1.0f, std::min(_area.Width(), _area.Height()));
  const Point center = _area.Center();
  const float radius = std::min(side * BODY_SHARE_OF_SQUARE, _ui.Pixels(BODY_LARGEST_RADIUS_MILLIMETERS));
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
  const BaseQueueEntry* wallsQueued = _base.QueuedOn(WALLS);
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

  // Schematic infrastructure is tied to actual built sites. These footprints are not physical
  // coordinates or invented roads, and do not animate independently of their marker anchors.
  for (std::size_t site = 0; site < _base.sites.size(); ++site)
  {
    const BaseSite& held = _base.sites[site];
    if (held.kind.has_value() && held.level > 0)
    {
      DrawSurfaceInfrastructure(_ui.Draw(), *held.kind, SiteCenter(site, center, radius), mark, theme.panel.WithAlpha(0.8f),
                                theme.text.WithAlpha(0.7f));
    }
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
  if (m_layout.sheet.has_value())
  {
    taken.push_back(*m_layout.sheet);
  }

  for (std::size_t site = 0; site < _base.sites.size(); ++site)
  {
    const auto index = static_cast<std::uint32_t>(site);
    const BaseSite& held = _base.sites[site];
    const BaseQueueEntry* queued = _base.QueuedOn(index);
    const Point at = SiteCenter(site, center, radius);
    const bool selected = m_selected == index;
    if (m_layout.sheet.has_value() && Overlaps(m_layout.siteMarks[site], *m_layout.sheet))
    {
      m_layout.siteLabels.push_back({});
      continue;
    }

    // Type and state are separate: an upgrade retains its module silhouette. Selection is an
    // amber outer outline; construction has its own amber track, and a free site stays subordinate.
    if (selected)
    {
      _ui.Draw().StrokeCircle(at, mark * 1.40f, 2.0f, theme.needs);
    }
    std::wstring name;
    std::wstring status;
    Color statusColor = theme.mutedText;
    const std::optional<ModuleKind> kind = held.kind.has_value() ? held.kind
                                           : queued != nullptr   ? std::optional<ModuleKind>{queued->kind}
                                                                 : std::nullopt;
    if (kind.has_value())
    {
      const bool built = held.kind.has_value() && held.level > 0;
      DrawFacilityMarker(_ui.Draw(), *kind, at, mark, theme.background.WithAlpha(0.94f), built ? theme.text : theme.mutedText,
                         selected ? theme.needs
                         : built  ? theme.accent
                                  : theme.mutedText.WithAlpha(0.55f));
      name = ModuleLevelName(*kind, built ? held.level : queued != nullptr ? queued->level : 0);
      if (built)
      {
        const float dot = std::max(1.5f, mark * 0.10f);
        _ui.Draw().FillCircle({at.x, at.y + mark * 0.78f}, dot, theme.accent);
        status = L"Built";
      }
      else
      {
        status = L"Not built";
      }
    }
    else
    {
      _ui.Draw().FillCircle(at, mark * 0.8f, theme.background.WithAlpha(0.45f));
      DrawDashedRing(_ui.Draw(), at, mark * 0.8f, 1.0f, theme.mutedText.WithAlpha(0.45f), 12);
      DrawPlus(_ui.Draw(), at, mark * 0.50f, 1.5f, theme.mutedText);
      name = std::format(L"Build site {:02}", site + 1);
      status = L"Available";
    }
    if (queued != nullptr)
    {
      // Only the job under way has a ring, and the time it has left under its label; one that waits
      // shows its place in the queue instead (D201).
      const QueueMark queueMark = QueueMarkOn(_base, index);
      if (queueMark.ring)
      {
        DrawActiveRing(_ui.Draw(), at, mark, theme.needs, theme.text, theme.background, ProgressOf(*queued, _base.now),
                       PulseOpacity(m_pulseSeconds));
        m_pulsing = true;
        const std::optional<std::wstring> upgradeTo =
          held.kind.has_value() ? std::optional<std::wstring>{ModuleLevelName(queued->kind, queued->level)} : std::nullopt;
        status = TimeLeftText(upgradeTo, queued->finishes - _base.now);
        statusColor = theme.needs;
      }
      else
      {
        if (queueMark.place.has_value())
        {
          DrawQueuePlace(_ui, at, mark, *queueMark.place);
        }
        status = held.kind.has_value() ? std::format(L"{} queued", ModuleLevelName(queued->kind, queued->level)) : std::wstring(L"Queued");
      }
    }

    // On one column there is no room for a label a site at body size (MvpPlan 3.9): the mark's sign,
    // its level and its arc say what it is, and its sheet names it.
    const bool focused = _ui.KeyboardFocus() == NeuronClient::MakeId("base-site", site) ||
                         _ui.KeyboardFocus() == NeuronClient::MakeId("base-site-label", site) ||
                         _ui.Hovered() == NeuronClient::MakeId("base-site", site) ||
                         _ui.Hovered() == NeuronClient::MakeId("base-site-label", site);
    const bool disclose = selected || focused || queued != nullptr;
    if (!disclose)
    {
      m_layout.siteLabels.push_back({});
      if (_ui.Area(NeuronClient::MakeId("base-site", site), {at.x - mark, at.y - mark, at.x + mark, at.y + mark}))
      {
        m_selected = index;
        m_sheet.Open(index);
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
      const float shiftY = std::max(0.0f, _area.top - candidate.top) - std::max(0.0f, candidate.bottom - _area.bottom);
      candidate = {candidate.left + shiftX, candidate.top + shiftY, candidate.right + shiftX, candidate.bottom + shiftY};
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
    if (leastCovered > 0.0f)
    {
      m_layout.siteLabels.push_back({});
      if (_ui.Area(NeuronClient::MakeId("base-site", site), m_layout.siteMarks[site]))
      {
        m_selected = index;
        m_sheet.Open(index);
      }
      continue;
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
    }
  }

  // The walls' badge, drawn last so it sits over the ring: the sign of Defences, its level, and
  // a build's arc while one is under way.
  const bool wallsSelected = m_selected == WALLS;
  if (wallsSelected)
  {
    _ui.Draw().StrokeCircle(wallsAt, mark * 1.35f, 2.0f, theme.needs);
  }
  const bool wallsBuilt = MarkStateOf(_base.walls) == ModuleMarkState::Built;
  DrawFacilityMarker(_ui.Draw(), ModuleKind::Defenses, wallsAt, mark, theme.background.WithAlpha(0.9f),
                     wallsBuilt ? theme.text : theme.text.WithAlpha(NOT_BUILT_SIGN_OPACITY),
                     wallsSelected ? theme.needs
                     : wallsBuilt  ? theme.accent
                                   : theme.mutedText.WithAlpha(0.45f));
  if (!wallsBuilt)
  {
    DrawPlus(_ui.Draw(), {wallsAt.x + mark * 0.7f, wallsAt.y - mark * 0.7f}, mark * 0.3f, 1.5f, theme.mutedText);
  }
  if (wallsSelected || wallsQueued != nullptr || _ui.KeyboardFocus() == NeuronClient::MakeId("base-walls") ||
      _ui.KeyboardFocus() == NeuronClient::MakeId("base-walls-label") || _ui.Hovered() == NeuronClient::MakeId("base-walls") ||
      _ui.Hovered() == NeuronClient::MakeId("base-walls-label"))
  {
    // Its name beside it, outside the body, as a site's is under it. Where an open sheet leaves no
    // room to the right, it goes above the badge instead, kept inside the body's area.
    const std::wstring name = wallsBuilt ? ModuleLevelName(ModuleKind::Defenses, _base.walls) : NotBuiltText(ModuleKind::Defenses);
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
    }
  }
  const QueueMark wallsMark = QueueMarkOn(_base, WALLS);
  if (wallsQueued != nullptr && wallsMark.ring)
  {
    DrawActiveRing(_ui.Draw(), wallsAt, mark, theme.needs, theme.text, theme.background, ProgressOf(*wallsQueued, _base.now),
                   PulseOpacity(m_pulseSeconds));
    m_pulsing = true;
  }
  else if (wallsMark.place.has_value())
  {
    DrawQueuePlace(_ui, wallsAt, mark, *wallsMark.place);
  }
  if ((!m_layout.sheet.has_value() || !Overlaps(m_layout.walls, *m_layout.sheet)) &&
      _ui.Area(NeuronClient::MakeId("base-walls"), m_layout.walls))
  {
    m_selected = WALLS;
    m_sheet.Open(WALLS);
  }
}

float BaseScreen::TitleHeight(const NeuronClient::Ui& _ui) const
{
  return _ui.Measure(L"0", _ui.Body(), 1000.0f).height * 3.5f;
}

void BaseScreen::ShowTitle(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float line = _ui.Measure(L"0", _ui.Body(), _area.Width()).height;
  TextStyle heading = BoldBody(_ui);
  heading.emPixels *= 1.65f;
  TextStyle regular = OneLine(_ui);
  _ui.LabelLine({_area.left, _area.top, _area.right, _area.top + line * 1.7f}, _base.place, heading, theme.text);
  const std::wstring source =
    _base.pool.reportedAt.has_value() ? L"Reported " + DurationText(_base.now - *_base.pool.reportedAt) + L" ago" : std::wstring(L"LIVE");
  const float dot = regular.emPixels * 0.18f;
  _ui.Draw().FillCircle({_area.left + dot, _area.top + line * 2.15f}, dot,
                        _base.pool.reportedAt.has_value() ? theme.mutedText : theme.operational.WithAlpha(PulseOpacity(m_pulseSeconds)));
  m_pulsing = m_pulsing || !_base.pool.reportedAt.has_value();
  _ui.LabelLine({_area.left + dot * 3.5f, _area.top + line * 1.7f, _area.right, _area.top + line * 2.6f},
                (_base.home ? L"Home outpost" : L"Outpost") + std::wstring(L" · ") + source, regular, theme.mutedText);
  const std::wstring stats = m_offersSystem
                               ? std::format(L"Command {} · sites {}/{}", _base.commandLevel, _base.SitesUsed(), _base.sites.size())
                               : std::format(L"Command {} · sites {}/{} · staff {}/{} committed", _base.commandLevel, _base.SitesUsed(),
                                             _base.sites.size(), _base.staffNeeded, _base.staffHoused);
  _ui.LabelLine({_area.left, _area.top + line * 2.6f, _area.right, _area.top + line * 3.5f}, stats, regular, theme.mutedText);
}

void BaseScreen::ShowBuildAction(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const Rect button = _area;
  if (_ui.Button(NeuronClient::MakeId("base-queue-construction"), button, L"Build / upgrade", NeuronClient::Emphasis::Secondary))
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
      return;
    }
  }
  _ui.OpenPopover(UPGRADE_PICKER);
}

float BaseScreen::ShipsPanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const
{
  const float padding = _ui.Pixels(NeuronClient::DesignTokens::PANEL_PADDING_MILLIMETERS) * (_landscape ? 1.0f : 0.5f);
  const std::size_t rows = std::min<std::size_t>(_base.ships.size(), _landscape ? 2 : 1);
  return padding * 2.0f + _ui.TargetPixels() * (1.0f + static_cast<float>(rows));
}

void BaseScreen::ShowShipsPanel(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float padding = _ui.Pixels(NeuronClient::DesignTokens::PANEL_PADDING_MILLIMETERS) * (m_layout.landscape ? 1.0f : 0.5f);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const Rect inner = _area.Inflated(-padding);
  const std::size_t rows = std::min<std::size_t>(_base.ships.size(), m_layout.landscape ? 2 : 1);
  m_firstShip = std::min(m_firstShip, _base.ships.empty() ? std::size_t{0} : _base.ships.size() - 1);
  const std::size_t first = m_firstShip;
  const std::size_t end = std::min(_base.ships.size(), first + rows);
  const std::size_t docked = static_cast<std::size_t>(std::ranges::count(_base.ships, CommonLogic::ShipStatus::Docked, &BaseShip::status));
  _ui.Draw().FillRect(_area, theme.background.WithAlpha(0.70f));
  _ui.Draw().FillRect({_area.left, _area.top, _area.right, _area.top + 1.0f}, theme.mutedText.WithAlpha(0.25f));
  const float buttons = _base.ships.size() > rows ? target * 2.0f : 0.0f;
  const Rect header = {inner.left, inner.top, inner.right - buttons, inner.top + target};
  _ui.LabelLine(header, std::format(L"FLEET · {} docked / {}", docked, _base.ships.size()), BoldBody(_ui), theme.mutedText);
  if (buttons > 0.0f)
  {
    if (m_firstShip > 0 &&
        _ui.Button(NeuronClient::MakeId("fleet-previous"), {header.right, header.top, header.right + target, header.bottom}, L"‹",
                   NeuronClient::Emphasis::Quiet))
    {
      m_firstShip = m_firstShip > rows ? m_firstShip - rows : 0;
    }
    if (end < _base.ships.size() &&
        _ui.Button(NeuronClient::MakeId("fleet-next"), {header.right + target, header.top, inner.right, header.bottom}, L"›",
                   NeuronClient::Emphasis::Quiet))
    {
      m_firstShip = end;
    }
  }
  const TextStyle regular = OneLine(_ui);
  const float line = _ui.Measure(L"0", regular, inner.Width()).height;
  float y = header.bottom;
  // The page drawn is the one the input targeted. A paging action is visible on the next frame.
  for (std::size_t index = first; index < end; ++index)
  {
    const BaseShip& ship = _base.ships[index];
    const Rect row = {inner.left, y, inner.right, y + target};
    m_layout.shipRows.push_back(row);
    const bool dockedHere = ship.status == CommonLogic::ShipStatus::Docked;
    std::wstring where = dockedHere                                       ? L"Docked at " + ship.place + L" · send orders"
                         : ship.status == CommonLogic::ShipStatus::Flying ? L"To " + ship.toPlace
                                                                          : L"Founding on " + ship.place;
    if (ship.ends.has_value())
    {
      where += L" · " + DurationText(*ship.ends - _base.now) + L" left";
    }
    _ui.LabelLine({row.left + spacing * 0.5f, row.top, row.right, row.top + line}, ShipLabel(ship.kind), BoldBody(_ui), theme.text);
    _ui.LabelLine({row.left + spacing * 0.5f, row.top + line, row.right, row.bottom}, where, regular, theme.mutedText);
    if (_ui.Area(NeuronClient::MakeId("base-ship-row", index), row))
    {
      if (dockedHere)
      {
        OpenSend({ship.ship, std::nullopt});
      }
      else if (m_offersSystem)
      {
        m_fleetJump = RailJump{RailJump::Kind::Place, 0, ship.status == CommonLogic::ShipStatus::Flying ? ship.to : ship.body};
      }
    }
    y = row.bottom;
  }
}

} // namespace GameApp
