#include "pch.h"

#include "SiteSheet.h"

#include "BaseArt.h"
#include "DesignTokens.h"
#include "OutpostCues.h"
#include "ResearchTree.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Color;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;
constexpr double TILE_HEIGHT_MILLIMETERS = 11.0;
// Narrower than this, the facts stand in rows, one under another, rather than in a grid of four.
constexpr double FACT_GRID_WIDEST_MILLIMETERS = 100.0;
constexpr double TILE_MINIMUM_WIDTH_MILLIMETERS = 15.0;
constexpr double FACT_GAP_MILLIMETERS = 2.0;
constexpr double BUTTON_WIDTH_MILLIMETERS = 22.0; // a ship's Order and Cancel
constexpr double SWIPE_MILLIMETERS = 8.0;         // a swipe up the research tab pages it, as one pages the rail
constexpr double STAFF_CELL_GAP_MILLIMETERS = 0.5;
constexpr std::int32_t STAFF_CELLS_DRAWN_AT_MOST = 16;

[[nodiscard]] TextStyle Small(const NeuronClient::Ui& _ui, NeuronClient::FontWeight _weight)
{
  // Never smaller than body text (MvpPlan 3.9): what is small here is only set apart by weight and case.
  TextStyle style = _ui.Body();
  style.weight = _weight;
  style.singleLine = true;
  return style;
}

[[nodiscard]] TextStyle Bold(const NeuronClient::Ui& _ui)
{
  return {_ui.Body().emPixels, NeuronClient::FontWeight::Bold};
}

[[nodiscard]] std::wstring Upper(std::wstring _text)
{
  std::ranges::transform(_text, _text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
  return _text;
}

/// "Starts now, done 18:41" or "After the queue, done Tue 02:10".
[[nodiscard]] std::wstring WhenText(const SiteOffer& _offer, CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday)
{
  if (!_offer.finishes.has_value())
  {
    return {};
  }
  return std::format(L"{}, ends {}", _offer.startsNow ? L"Starts now" : L"After the queue",
                     ClockText(*_offer.finishes, _now, _startSinceMonday));
}

/// Where a list on a sheet turns this frame: 1 on by a swipe up or the wheel, -1 back, 0 neither.
[[nodiscard]] int SwipedTurn(const NeuronClient::Ui& _ui, const Rect& _area)
{
  int turn = 0;
  const float swipe = _ui.Pixels(SWIPE_MILLIMETERS);
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    if (event.kind == NeuronClient::InputKind::PanEnd &&
        _area.Contains({event.position.x - event.total.x, event.position.y - event.total.y}))
    {
      turn = event.total.y < -swipe ? 1 : event.total.y > swipe ? -1 : turn;
    }
    if (event.kind == NeuronClient::InputKind::Wheel && _area.Contains(event.position))
    {
      turn = event.wheelNotches > 0.0f ? -1 : 1;
    }
  }
  return turn;
}

/// The orders sent for a queue and not heard of yet, a line each, over its jobs (D464); returns where they end.
[[nodiscard]] float ShowSent(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, std::span<const SentWork> _sent)
{
  const TextStyle small = Small(_ui, NeuronClient::FontWeight::Regular);
  const float height = _ui.Measure(L"0", small, _area.Width()).height;
  const float glyph = small.emPixels;
  float y = _area.top;
  for (const SentWork& work : _sent)
  {
    _ui.DrawGlyph(NeuronClient::Glyph::Arrow, {_area.left, y + (height - glyph) * 0.5f, _area.left + glyph, y + (height + glyph) * 0.5f},
                  _ui.Colors().motion);
    _ui.LabelLine({_area.left + glyph * 1.6f, y, _area.right, y + height},
                  std::format(L"{} · sent · {}", work.name, SentText(work.lands, work.known, _base.now, _base.startSinceMonday)), small,
                  _ui.Colors().motion);
    y += height;
  }
  return _sent.empty() ? y : y + _ui.SpacingPixels();
}

} // namespace

void SiteSheet::Open(std::uint32_t _site, std::optional<ModuleKind> _module) noexcept
{
  m_site = _site;
  m_inspectedAt.reset();
  m_choice = 0;
  m_firstBranch = 0;
  m_firstShip = 0;
  m_tab = _module.has_value() ? 1 : 0;
  m_opensOn = _module;
}

SiteSheetResult SiteSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, std::span<const SiteOffer> _offers,
                                std::span<const ShipOffer> _ships, std::span<const ResearchOffer> _research)
{
  SiteSheetResult result;
  if (!m_site.has_value() || (*m_site != WALLS && *m_site >= _base.sites.size()))
  {
    result.close = true;
    return result;
  }
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::uint32_t site = *m_site;
  const bool walls = site == WALLS;
  // The walls take no site (D131): their sheet is Defences', built or not.
  const BaseSite held =
    walls ? BaseSite{_base.walls > 0 ? std::optional<ModuleKind>{ModuleKind::Defenses} : std::nullopt, _base.walls} : _base.sites[site];
  const BaseQueueEntry* queued = _base.QueuedOn(site);
  // An order on its way for this site: what it asks for, and nothing to send again until its result is heard (D464).
  const SentBuild* sent = _base.SentFor(site);
  const bool picking = !walls && !held.kind.has_value() && queued == nullptr && sent == nullptr;
  // The module the sheet was opened on is chosen on its first frame, once its offers are known (C-04).
  if (const std::optional<ModuleKind> opensOn = std::exchange(m_opensOn, std::nullopt); opensOn.has_value())
  {
    if (const auto found = std::ranges::find(_offers, *opensOn, &SiteOffer::kind); found != _offers.end())
    {
      m_choice = static_cast<std::size_t>(found - _offers.begin());
    }
  }
  m_choice = _offers.empty() ? 0 : std::min(m_choice, _offers.size() - 1);

  _ui.Sheet(NeuronClient::MakeId("order-sheet"), _area, _ui.Colors().panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  // The cross closes the sheet, drawn last so that the keyboard reaches it last; the footer, laid out
  // once the tab is known, holds only the sheet's action (D234).
  const auto closed = [&]() -> SiteSheetResult&
  {
    if (_ui.CloseButton(NeuronClient::MakeId("site-sheet-close"), inner) || _ui.EscapePressed())
    {
      result.close = true;
    }
    return result;
  };
  Rect page = inner;
  float y = page.top;

  // The heading: the module's sign in a ring, what the sheet is for, and where.
  const float ring = _ui.TargetPixels();
  const NeuronClient::Point ringCenter = {page.left + ring * 0.5f, y + ring * 0.5f};
  _ui.Draw().FillCircle(ringCenter, ring * 0.5f, theme.background);
  _ui.Draw().StrokeCircle(ringCenter, ring * 0.5f, 1.5f, theme.accent);
  const std::optional<ModuleKind> shownModule = walls                   ? std::optional<ModuleKind>{ModuleKind::Defenses}
                                                : held.kind.has_value() ? held.kind
                                                : queued != nullptr     ? std::optional<ModuleKind>{queued->kind}
                                                : sent != nullptr
                                                  ? std::optional<ModuleKind>{sent->kind}
                                                  : (_offers.empty() ? std::nullopt : std::optional<ModuleKind>{_offers[m_choice].kind});
  if (shownModule.has_value())
  {
    DrawModuleSign(_ui.Draw(), *shownModule, ringCenter, ring * 0.5f, theme.text);
  }
  else
  {
    DrawPlus(_ui.Draw(), ringCenter, ring * 0.35f, 2.0f, theme.accent);
  }
  std::wstring title;
  std::wstring subtitle;
  if (walls)
  {
    title = held.kind.has_value() ? ModuleLevelName(ModuleKind::Defenses, held.level) : std::wstring(L"Shield");
    subtitle = FacilitySubtitle(_base, WALLS);
  }
  else if (held.kind.has_value())
  {
    title = ModuleLevelName(*held.kind, held.level);
    subtitle = FacilitySubtitle(_base, site);
  }
  else if (queued != nullptr)
  {
    title = ModuleLevelName(queued->kind, queued->level);
    subtitle = FacilitySubtitle(_base, site);
  }
  else if (sent != nullptr)
  {
    title = ModuleLevelName(sent->kind, sent->level);
    subtitle = std::format(L"For site {}", site + 1);
  }
  else
  {
    title = std::format(L"Build on site {}", site + 1);
    subtitle = FacilitySubtitle(_base, site);
  }
  const float textLeft = page.left + ring + spacing;
  const TextStyle heading = _ui.Heading();
  const float titleHeight = _ui.Measure(L"0", heading, page.Width()).height;
  const float headingRight = page.right - _ui.TargetPixels() - spacing;
  _ui.LabelLine({textLeft, y, headingRight, y + titleHeight}, title, heading, theme.text);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const float smallHeight = _ui.Measure(L"0", smallRegular, page.Width()).height;
  _ui.LabelLine({textLeft, y + titleHeight, headingRight, y + titleHeight + smallHeight}, subtitle, smallRegular, theme.mutedText);
  y += std::max(ring, titleHeight + smallHeight) + spacing;

  // A built Shipyard's sheet has its ships and its next level, a tab each (SA.3); its ships first.
  if (!walls && held.kind == ModuleKind::Shipyard && queued == nullptr && !_ships.empty())
  {
    const std::array<std::wstring_view, 2> tabs = {L"Ships", L"Upgrade"};
    const Rect tabRow = {page.left, y, page.right, y + _ui.TargetPixels()};
    static_cast<void>(_ui.Choice(NeuronClient::MakeId("site-sheet-tab"), tabRow, tabs, m_tab));
    y = tabRow.bottom + spacing;
    if (m_tab == 0)
    {
      ShowShips(_ui, {page.left, y, page.right, page.bottom}, _base, _ships, result);
      return closed();
    }
  }

  // A built Lab's sheet has its research and its next level, a tab each, as the Shipyard's has
  // (ADR-031); its research first, and it stays while the next level is queued.
  if (!walls && held.kind == ModuleKind::Lab && !_research.empty())
  {
    const std::array<std::wstring_view, 2> tabs = {L"Research", L"Upgrade"};
    const Rect tabRow = {page.left, y, page.right, y + _ui.TargetPixels()};
    static_cast<void>(_ui.Choice(NeuronClient::MakeId("site-sheet-tab"), tabRow, tabs, m_tab));
    y = tabRow.bottom + spacing;
    if (m_tab == 0)
    {
      ShowResearch(_ui, {page.left, y, page.right, page.bottom}, _base, _research, result);
      return closed();
    }
  }

  // A works at home has its run and its next level, a tab each (C-59, D378); its run first, and it stays
  // while the next level is queued, as the Lab's research does. A third tab opens the ground on the works'
  // own field (D417): it holds nothing of its own, so the sheet goes back to the run.
  if (!walls && held.kind.has_value() && CommonLogic::IsWorks(*held.kind) && held.run.has_value())
  {
    const std::array<std::wstring_view, 3> tabs = {L"Run", L"Upgrade", L"Ground"};
    const Rect tabRow = {page.left, y, page.right, y + _ui.TargetPixels()};
    static_cast<void>(_ui.Choice(NeuronClient::MakeId("site-sheet-tab"), tabRow, tabs, m_tab));
    y = tabRow.bottom + spacing;
    if (m_tab == 2)
    {
      m_tab = 0;
      result.ground = true;
      return closed();
    }
    if (m_tab == 0)
    {
      ShowRun(_ui, {page.left, y, page.right, page.bottom}, _base, *held.run, result);
      return closed();
    }
  }

  // The footer, for the sheet's one action: cancelling a queued build, or queueing this one.
  // A governed colony's sites are its governor's (D101, SB.9): the sheet says what stands and is queued,
  // and offers neither a build nor a cancel.
  const bool governed = _base.plan.has_value();
  const bool canQueue = !governed && queued == nullptr && sent == nullptr && !_offers.empty() && _offers[m_choice].Allowed();
  NeuronClient::FooterLayout footer{page, {}};
  const bool canCancel = queued != nullptr && !governed && sent == nullptr;
  if (canCancel || canQueue)
  {
    footer = _ui.PinnedFooter(inner, 1);
    page.bottom = footer.page.bottom;
  }

  if (sent != nullptr)
  {
    _ui.LabelLine({page.left, y, page.right, y + smallHeight},
                  Upper(ModuleLevelName(sent->kind, sent->level)) + (sent->cancels ? L" · CANCEL SENT" : L" · ORDER SENT"), smallBold,
                  theme.motion);
    y += smallHeight * 1.3f;
    // At home the answer is seconds away, and a clock in minutes would only repeat the time it is.
    const std::wstring words =
      sent->SoonHeard(_base.now)
        ? std::wstring(L"You hear the result within a minute.")
        : std::format(L"{} {}. You hear the result from {}.", _base.now < sent->lands ? L"Lands" : L"Landed",
                      ClockText(sent->lands, _base.now, _base.startSinceMonday), ClockText(sent->known, _base.now, _base.startSinceMonday));
    y += _ui.Label({page.left, y, page.right, page.bottom}, words, _ui.Body(), theme.text) + spacing;
  }
  else if (const RefusedBuild* refused = _base.RefusedOn(site); refused != nullptr && queued == nullptr)
  {
    // What the last order for this site came to, before what can be ordered now (D464).
    const float glyph = smallBold.emPixels;
    _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                  {page.left, y + (smallHeight - glyph) * 0.5f, page.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
    y += _ui.Label({page.left + glyph * 1.6f, y, page.right, page.bottom},
                   std::format(L"{} was not built. {}", ModuleLabel(refused->kind), refused->reason), _ui.Body(), theme.text) +
         spacing;
  }

  // On a free site, the choice of module: a tile each, dimmed when it cannot be built.
  if (picking && !_offers.empty())
  {
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"CHOOSE A MODULE", smallBold, theme.mutedText);
    y += smallHeight * 1.3f;
    const float gap = _ui.Pixels(FACT_GAP_MILLIMETERS);
    const auto columns =
      static_cast<std::size_t>(std::clamp((page.Width() + gap) / (_ui.Pixels(TILE_MINIMUM_WIDTH_MILLIMETERS) + gap), 1.0f, 5.0f));
    const std::size_t rows = (_offers.size() + columns - 1) / columns;
    const float tileHeight = std::max(_ui.TargetPixels(), _ui.Pixels(TILE_HEIGHT_MILLIMETERS));
    const Rect grid = {page.left, y, page.right, y + static_cast<float>(rows) * (tileHeight + gap) - gap};
    const std::vector<Rect> cells = NeuronClient::GridCells(grid, columns, rows, gap);
    for (std::size_t i = 0; i < _offers.size(); ++i)
    {
      const SiteOffer& offer = _offers[i];
      const Rect& cell = cells[i];
      const bool chosen = i == m_choice;
      const Color ink = offer.Allowed() ? theme.text : theme.mutedText.WithAlpha(0.55f);
      _ui.Draw().FillRect(cell, chosen ? theme.raised : theme.background.WithAlpha(0.6f), _ui.Pixels(0.8));
      _ui.Draw().StrokeRect(cell, chosen ? theme.accent : theme.mutedText.WithAlpha(0.25f), chosen ? 2.0f : 1.0f, _ui.Pixels(0.8));
      const float sign = std::min(cell.Height() * 0.38f, cell.Width() * 0.3f);
      DrawModuleSign(_ui.Draw(), offer.kind, {cell.Center().x, cell.top + cell.Height() * 0.36f}, sign, ink);
      TextStyle name = chosen ? smallBold : smallRegular;
      name.align = NeuronClient::TextAlign::Center;
      _ui.LabelLine({cell.left + 2.0f, cell.top + cell.Height() * 0.62f, cell.right - 2.0f, cell.bottom - 2.0f}, ModuleLabel(offer.kind),
                    name, ink);
      if (_ui.Area(NeuronClient::MakeId("site-sheet-module", static_cast<std::uint64_t>(offer.kind)), cell))
      {
        m_choice = i;
        m_inspectedAt = !offer.Allowed() && _ui.Animating() ? std::optional<std::int64_t>{_ui.Now()} : std::nullopt;
      }
    }
    y = grid.bottom + spacing;
  }

  if (queued != nullptr)
  {
    // A build of this site is in the queue: when it is done, and what cancelling it gives back (D126).
    const std::wstring state = queued->UnderWay() ? std::wstring(L"BUILDING") : std::wstring(L"WAITING FOR A CREW");
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, Upper(ModuleLevelName(queued->kind, queued->level)) + L" · " + state,
                  smallBold, theme.mutedText);
    y += smallHeight * 1.3f;
    const std::wstring done = std::format(L"Done {}, in {}.", ClockText(queued->finishes, _base.now, _base.startSinceMonday),
                                          DurationText(queued->finishes - _base.now));
    y += _ui.Label({page.left, y, page.right, page.bottom}, done, _ui.Body(), theme.text) + spacing * 0.5f;
    const std::wstring refund = governed
                                  ? std::wstring(L"Its governor queued it, by your plan: you set the plan, not the builds.")
                                  : std::format(L"Cancelling it gives back {} materials and {} propellant: {}.",
                                                UnitsText(queued->refund.materialsTenths), UnitsText(queued->refund.propellantTenths),
                                                queued->UnderWay() ? L"half, since a crew has begun it" : L"all of it, since it waits");
    y += _ui.Label({page.left, y, page.right, page.bottom}, refund, _ui.Body(), theme.mutedText) + spacing;
    if (!_offers.empty())
    {
      _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"WHAT IT GIVES", smallBold, theme.mutedText);
      y += smallHeight * 1.3f;
      for (const std::wstring& line : _offers.front().gives)
      {
        if (y + smallHeight > page.bottom)
        {
          break;
        }
        y += _ui.Label({page.left, y, page.right, page.bottom}, line, _ui.Body(), theme.text);
      }
    }
  }
  else if (sent != nullptr)
  {
    // Said above, and nothing more to choose until its result is heard.
  }
  else if (_offers.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, L"Nothing can be built here.", _ui.Body(), theme.mutedText);
  }
  else
  {
    const SiteOffer& offer = _offers[m_choice];
    if (!offer.Allowed())
    {
      const float reasonTop = y;
      // Why it cannot be built: a caution shape and the words.
      const float glyph = smallBold.emPixels;
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {page.left, y + (smallHeight - glyph) * 0.5f, page.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
      y += _ui.Label({page.left + glyph * 1.6f, y, page.right, page.bottom}, RefusalText(offer, _base), _ui.Body(), theme.text) +
           spacing * 0.5f;
      if (m_inspectedAt)
      {
        const float left =
          1.0f - _ui.Progress(*m_inspectedAt + NeuronClient::ERROR_HOLD_MILLISECONDS, NeuronClient::ERROR_FADE_MILLISECONDS);
        if (left > 0.0f)
        {
          _ui.Draw().StrokeRect({page.left, reasonTop, page.right, y}, theme.needs.WithAlpha(left),
                                _ui.Pixels(NeuronClient::STROKE_MILLIMETERS));
        }
        else
        {
          m_inspectedAt.reset();
        }
      }
    }
    const std::wstring offerTitle =
      queued != nullptr && !held.kind.has_value() ? ModuleLevelName(offer.kind, queued->level) : ModuleLevelName(offer.kind, offer.level);
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, Upper(offerTitle), smallBold, theme.mutedText);
    y += smallHeight * 1.3f;
    ShowFacts(_ui, {page.left, y, page.right, page.bottom}, _base, offer);
  }

  // The footer: the one Primary of the sheet.
  const Rect primary = footer.footer;
  if (queued != nullptr)
  {
    // The sheet of a queued build: cancelling it is the action, and it destroys what was begun.
    if (canCancel && _ui.Button(NeuronClient::ChildId(NeuronClient::MakeId("site-sheet-cancel-build", site),
                                                      static_cast<std::uint64_t>(queued->finishes.InMilliseconds())),
                                primary, L"Cancel build", NeuronClient::Emphasis::Danger))
    {
      result.cancel = queued->kind;
    }
    return closed();
  }
  // A tile chosen in this frame lays the footer out in the next.
  if (canQueue && _offers[m_choice].Allowed())
  {
    const std::wstring label = held.kind.has_value()
                                 ? std::format(L"Upgrade to {}", ModuleLevelName(_offers[m_choice].kind, _offers[m_choice].level))
                                 : std::wstring(L"Add to build queue");
    if (_ui.Button(NeuronClient::ChildId(NeuronClient::MakeId("site-sheet-queue", m_site.value_or(0)),
                                         static_cast<std::uint64_t>(_offers[m_choice].kind)),
                   primary, label, NeuronClient::Emphasis::Primary))
    {
      result.enqueue = _offers[m_choice].kind;
    }
  }
  return closed();
}

void SiteSheet::ShowShips(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, std::span<const ShipOffer> _ships,
                          SiteSheetResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const float smallHeight = _ui.Measure(L"0", smallBold, _area.Width()).height;
  const float target = _ui.TargetPixels();
  const float buttonWidth = std::min(_area.Width() * 0.3f, _ui.Pixels(BUTTON_WIDTH_MILLIMETERS));
  float y = _area.top;

  // The queue: the ship under way, then those that wait, each with Cancel (D126).
  _ui.LabelLine({_area.left, y, _area.right, y + smallHeight},
                std::format(L"SHIPYARD QUEUE · {} OF {} · BERTHS {} OF {}", _base.shipQueue.size(), CommonLogic::SHIPYARD_QUEUE_SLOTS,
                            _base.berthsUsed, _base.berths),
                smallBold, theme.mutedText);
  y += smallHeight * 1.3f;
  y = ShowSent(_ui, {_area.left, y, _area.right, _area.bottom}, _base, _base.sentShips);
  if (_base.shipQueue.empty() && _base.sentShips.empty())
  {
    y += _ui.Label({_area.left, y, _area.right, _area.bottom}, L"Nothing is being built.", _ui.Body(), theme.mutedText) + spacing;
  }
  for (std::size_t place = 0; place < _base.shipQueue.size(); ++place)
  {
    const BaseShipQueueEntry& entry = _base.shipQueue[place];
    const Rect row = {_area.left, y, _area.right, y + target};
    const std::wstring when = entry.UnderWay()
                                ? std::format(L"Done {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday))
                                : std::format(L"queued · ends {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday));
    const std::wstring label = entry.parts > 0 ? std::format(L"Parts, a batch of {}", entry.parts) : ShipLabel(entry.kind);
    _ui.LabelLine({row.left, row.top, row.right - buttonWidth - spacing, row.top + row.Height() * 0.5f}, label, smallBold, theme.text);
    _ui.LabelLine({row.left, row.top + row.Height() * 0.5f, row.right - buttonWidth - spacing, row.bottom}, when,
                  Small(_ui, NeuronClient::FontWeight::Regular), theme.mutedText);
    if (_ui.Button(NeuronClient::ChildId(NeuronClient::MakeId("site-sheet-cancel-ship", static_cast<std::uint64_t>(entry.kind)),
                                         static_cast<std::uint64_t>(entry.finishes.InMilliseconds())),
                   {row.right - buttonWidth, row.top, row.right, row.bottom}, L"Cancel", NeuronClient::Emphasis::Danger))
    {
      _result.cancelShip = static_cast<std::uint32_t>(place);
    }
    y = row.bottom + spacing * 0.5f;
  }
  y += spacing * 0.5f;

  // What it could make: each with what it costs and takes, and its button, or why not. Parts first, at home (C-67), so
  // that the batch a hint points at is never below the fold; then the ships.
  const auto costText = [&](const ShipOffer& _offer)
  {
    return std::format(L"{} materials{} · {} · ends {}", UnitsText(_offer.cost.materialsTenths),
                       _offer.cost.propellantTenths > 0 ? L", " + UnitsText(_offer.cost.propellantTenths) + L" propellant" : std::wstring(),
                       DurationText(_offer.duration), ClockText(_offer.finishes, _base.now, _base.startSinceMonday));
  };
  const auto offerRow = [&](const ShipOffer& _offer)
  {
    const Color ink = _offer.Allowed() ? theme.text : theme.mutedText;
    const std::wstring cost = costText(_offer);
    const float textRight = _area.right - (_offer.Allowed() ? buttonWidth + spacing : 0.0f);
    const std::wstring label =
      _offer.parts > 0 ? std::format(L"A batch of {} {}", _offer.parts, _offer.parts == 1 ? L"part" : L"parts") : ShipLabel(_offer.kind);
    _ui.LabelLine({_area.left, y, textRight, y + smallHeight}, label, smallBold, ink);
    y += smallHeight;
    const float costHeight = _ui.Label({_area.left, y, textRight, _area.bottom}, cost, _ui.Body(), theme.mutedText);
    if (_offer.Allowed())
    {
      const float top = y - smallHeight;
      const Rect button = {_area.right - buttonWidth, top, _area.right, std::max(top + target, y + costHeight)};
      if (_offer.parts > 0)
      {
        if (_ui.Button(NeuronClient::MakeId("site-sheet-make-parts"), button, L"Make", NeuronClient::Emphasis::Secondary))
        {
          _result.orderParts = true;
        }
      }
      else if (_ui.Button(NeuronClient::MakeId("site-sheet-order-ship", static_cast<std::uint64_t>(_offer.kind)), button, L"Order",
                          NeuronClient::Emphasis::Secondary))
      {
        _result.orderShip = _offer.kind;
      }
    }
    y += costHeight;
    if (!_offer.Allowed())
    {
      // Why it cannot be ordered: a caution shape and the words, as a module's refusal is drawn.
      const float glyph = smallBold.emPixels;
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {_area.left, y + (smallHeight - glyph) * 0.5f, _area.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
      y += _ui.Label({_area.left + glyph * 1.6f, y, _area.right, _area.bottom}, ShipRefusalText(_offer, _base), _ui.Body(), theme.text);
    }
    y += spacing;
  };
  std::vector<const ShipOffer*> ships;
  ships.reserve(_ships.size());
  for (const ShipOffer& offer : _ships)
  {
    if (offer.parts == 0)
    {
      ships.push_back(&offer);
    }
  }
  m_firstShip = ships.empty() ? 0 : std::min(m_firstShip, ships.size() - 1);
  for (const ShipOffer& offer : _ships)
  {
    if (offer.parts > 0 && m_firstShip == 0 && y + smallHeight * 1.3f + target <= _area.bottom)
    {
      _ui.LabelLine({_area.left, y, _area.right, y + smallHeight}, std::format(L"PARTS · {} HELD", _base.parts), smallBold,
                    theme.mutedText);
      y += smallHeight * 1.3f;
      offerRow(offer);
    }
  }
  // Where the ships do not all fit, the tab pages by ship as the Lab's pages by branch, the queue staying above (D432).
  if (m_firstShip > 0)
  {
    if (_ui.Button(NeuronClient::MakeId("site-sheet-ships-earlier"), {_area.left, y, _area.right, y + target},
                   std::format(L"SHIPS · {} ABOVE ▲", m_firstShip), NeuronClient::Emphasis::Quiet))
    {
      m_firstShip = 0;
    }
    y += target + spacing * 0.5f;
  }
  _ui.LabelLine({_area.left, y, _area.right, y + smallHeight}, L"ORDER A SHIP", smallBold, theme.mutedText);
  y += smallHeight * 1.3f;
  // A ship's height as its row is drawn above.
  const auto heightOf = [&](const ShipOffer& _offer)
  {
    const float textWidth = _area.Width() - (_offer.Allowed() ? buttonWidth + spacing : 0.0f);
    float height = smallHeight + _ui.Measure(costText(_offer), _ui.Body(), textWidth).height;
    if (!_offer.Allowed())
    {
      height += _ui.Measure(ShipRefusalText(_offer, _base), _ui.Body(), _area.Width() - smallBold.emPixels * 1.6f).height;
    }
    return height;
  };
  float rest = 0.0f;
  for (std::size_t index = m_firstShip; index < ships.size(); ++index)
  {
    rest += heightOf(*ships[index]) + (index + 1 < ships.size() ? spacing : 0.0f);
  }
  const float bottom = y + rest <= _area.bottom ? _area.bottom : _area.bottom - target;
  std::size_t shownEnd = m_firstShip;
  for (; shownEnd < ships.size() && (shownEnd == m_firstShip || y + heightOf(*ships[shownEnd]) <= bottom); ++shownEnd)
  {
    offerRow(*ships[shownEnd]);
  }

  const std::size_t hidden = ships.size() - shownEnd;
  int turn = SwipedTurn(_ui, _area);
  if (hidden > 0 &&
      _ui.Button(NeuronClient::MakeId("site-sheet-ships-more"), {_area.left, _area.bottom - target, _area.right, _area.bottom},
                 std::format(L"SHIPS{} ▼", HiddenJobsText(hidden)), NeuronClient::Emphasis::Quiet))
  {
    turn = 1;
  }
  if (turn > 0 && hidden > 0)
  {
    m_firstShip = shownEnd;
  }
  else if (turn < 0)
  {
    m_firstShip = 0;
  }
}

void SiteSheet::ShowRun(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const WorksRun& _run, SiteSheetResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  const float smallHeight = _ui.Measure(L"0", smallBold, _area.Width()).height;
  const float target = _ui.TargetPixels();
  const float buttonWidth = std::min(_area.Width() * 0.3f, _ui.Pixels(BUTTON_WIDTH_MILLIMETERS));
  float y = _area.top;

  // Where its run stands: going, and when it ends; or ended, and the works makes nothing (D378).
  const std::optional<CommonLogic::SimTime> ends = _run.GoesAt(_base.now) ? _run.until : std::nullopt;
  const bool goes = ends.has_value();
  _ui.LabelLine({_area.left, y, _area.right, y + smallHeight}, goes ? L"ON A RUN" : L"RUN ENDED", smallBold, theme.mutedText);
  y += smallHeight * 1.3f;
  std::wstring state = ends.has_value() ? std::format(L"On a run of {}: it ends {}, in {}.", RunLengthWords(_run.run),
                                                      ClockText(*ends, _base.now, _base.startSinceMonday), DurationText(*ends - _base.now))
                                        : std::wstring(L"Its run has ended, and it makes nothing until you set another.");
  if (_run.moving)
  {
    state += L" It is moving to another field, and makes nothing meanwhile.";
  }
  float stateLeft = _area.left;
  if (!goes)
  {
    // What needs the player: a caution shape and the words, as a refusal is drawn.
    const float glyph = smallBold.emPixels;
    _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                  {_area.left, y + (smallHeight - glyph) * 0.5f, _area.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
    stateLeft += glyph * 1.6f;
  }
  y += _ui.Label({stateLeft, y, _area.right, _area.bottom}, state, _ui.Body(), theme.text) + spacing;

  // The runs, each with its share of the works' rate and when it would end if set now (Game/Station-Work.md, section 3).
  _ui.LabelLine({_area.left, y, _area.right, y + smallHeight}, L"SET A RUN", smallBold, theme.mutedText);
  y += smallHeight * 1.3f;
  y += _ui.Label({_area.left, y, _area.right, _area.bottom},
                 L"A short run makes more an hour and thins its field faster. A long run makes less an hour and needs no visit. "
                 L"Each makes the share shown of the works' rate.",
                 _ui.Body(), theme.mutedText) +
       spacing * 0.5f;
  for (std::size_t run = 0; run < CommonLogic::RUN_LENGTHS && y + target <= _area.bottom; ++run)
  {
    const Rect row = {_area.left, y, _area.right, y + target};
    std::wstring name =
      std::format(L"{} · {}%", RunLengthWords(static_cast<std::int32_t>(run)), CommonLogic::RUN_RATE_THOUSANDTHS[run] / 10);
    name[0] = static_cast<wchar_t>(std::towupper(static_cast<wint_t>(name[0])));
    const CommonLogic::SimTime endsIfSet = _base.now + CommonLogic::SimDuration::Minutes(CommonLogic::RUN_MINUTES[run]);
    const std::wstring detail = L"ends " + ClockText(endsIfSet, _base.now, _base.startSinceMonday);
    const float textRight = row.right - buttonWidth - spacing;
    _ui.LabelLine({row.left, row.top, textRight, row.top + row.Height() * 0.5f}, name, smallBold, theme.text);
    _ui.LabelLine({row.left, row.top + row.Height() * 0.5f, textRight, row.bottom}, detail, smallRegular, theme.mutedText);
    if (_ui.Button(NeuronClient::MakeId("site-sheet-set-run", static_cast<std::uint64_t>(run)),
                   {row.right - buttonWidth, row.top, row.right, row.bottom}, L"Set", NeuronClient::Emphasis::Secondary))
    {
      _result.setRun = static_cast<std::int32_t>(run);
    }
    y = row.bottom + spacing * 0.5f;
  }
}

void SiteSheet::ShowResearch(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, std::span<const ResearchOffer> _research,
                             SiteSheetResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  const float smallHeight = _ui.Measure(L"0", smallBold, _area.Width()).height;
  const float target = _ui.TargetPixels();
  const float buttonWidth = std::min(_area.Width() * 0.3f, _ui.Pixels(BUTTON_WIDTH_MILLIMETERS));
  float y = _area.top;

  // The queue: the item under way, then the one that waits, each with Cancel (D126). An item a later
  // one waits on is cancelled after it, so it says so instead (ADR-031).
  _ui.LabelLine({_area.left, y, _area.right, y + smallHeight},
                std::format(L"LAB {} QUEUE · {} OF {}", _base.labLevel, _base.research.size(), CommonLogic::RESEARCH_QUEUE_SLOTS),
                smallBold, theme.mutedText);
  y += smallHeight * 1.3f;
  y = ShowSent(_ui, {_area.left, y, _area.right, _area.bottom}, _base, _base.sentResearch);
  if (_base.research.empty() && _base.sentResearch.empty())
  {
    y += _ui.Label({_area.left, y, _area.right, _area.bottom}, L"Nothing is being researched.", _ui.Body(), theme.mutedText) + spacing;
  }
  std::vector<CommonLogic::ResearchItem> queued;
  queued.reserve(_base.research.size());
  for (const BaseResearchEntry& entry : _base.research)
  {
    queued.push_back(entry.item);
  }
  const CommonLogic::ResearchState state{{}, queued};
  for (std::size_t place = 0; place < _base.research.size(); ++place)
  {
    const BaseResearchEntry& entry = _base.research[place];
    const Rect row = {_area.left, y, _area.right, y + target};
    const bool cancellable = !CommonLogic::ResearchCancelRefusalFor(state, entry.item).has_value();
    const float textRight = row.right - (cancellable ? buttonWidth + spacing : 0.0f);
    const std::wstring when = entry.UnderWay()
                                ? std::format(L"Researching · ends {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday))
                                : std::format(L"queued · ends {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday));
    _ui.LabelLine({row.left, row.top, textRight, row.top + row.Height() * 0.5f}, ResearchLabel(entry.item), smallBold, theme.text);
    _ui.LabelLine({row.left, row.top + row.Height() * 0.5f, textRight, row.bottom}, when, smallRegular, theme.mutedText);
    if (cancellable && _ui.Button(NeuronClient::MakeId("site-sheet-cancel-research", static_cast<std::uint64_t>(entry.item)),
                                  {row.right - buttonWidth, row.top, row.right, row.bottom}, L"Cancel", NeuronClient::Emphasis::Danger))
    {
      _result.cancelResearch = entry.item;
    }
    y = row.bottom + spacing * 0.5f;
  }
  y += spacing * 0.5f;

  // Research has ended once every item the Lab lists is researched (D109, D266): it says so, and no
  // branch is drawn.
  if (ResearchEnded(_research))
  {
    m_firstBranch = 0;
    _ui.Label({_area.left, y, _area.right, _area.bottom}, RESEARCH_ENDED_TEXT, _ui.Body(), theme.mutedText);
    return;
  }

  // Each branch (D108) with an item the Lab lists (D266), with what it has researched and its next
  // item: what it costs and takes, and Research, or why not. Where they do not all fit, as on a phone,
  // the tab pages by branch as the rail pages by card, and a line under the last says how many are
  // below it (D205, C-04).
  struct Branch
  {
    CommonLogic::ResearchBranch branch = CommonLogic::ResearchBranch::Reach;
    std::size_t items = 0;
    std::size_t researched = 0;
    const ResearchOffer* next = nullptr;
  };
  std::vector<Branch> branches;
  branches.reserve(4);
  for (const CommonLogic::ResearchBranch kind : {CommonLogic::ResearchBranch::Reach, CommonLogic::ResearchBranch::Sight,
                                                 CommonLogic::ResearchBranch::Drive, CommonLogic::ResearchBranch::Guard})
  {
    Branch branch{kind};
    for (const ResearchOffer& offer : _research)
    {
      if (offer.branch != branch.branch)
      {
        continue;
      }
      ++branch.items;
      if (offer.refusal == CommonLogic::ResearchRefusal::Researched)
      {
        ++branch.researched;
      }
      else if (branch.next == nullptr && offer.refusal != CommonLogic::ResearchRefusal::AlreadyQueued)
      {
        branch.next = &offer;
      }
    }
    if (branch.items > 0)
    {
      branches.push_back(branch);
    }
  }
  const float glyph = smallBold.emPixels;
  const auto allText = [](const Branch& _branch)
  { return _branch.researched == _branch.items ? std::wstring(L"Every item researched.") : std::wstring(L"The rest is in the queue."); };
  const auto costText = [&](const ResearchOffer& _offer)
  {
    return std::format(L"{} materials{} · {} · ends {}", UnitsText(_offer.cost.materialsTenths),
                       _offer.cost.propellantTenths > 0 ? L", " + UnitsText(_offer.cost.propellantTenths) + L" propellant" : std::wstring(),
                       DurationText(_offer.duration), ClockText(_offer.finishes, _base.now, _base.startSinceMonday));
  };
  // A branch's height as it is drawn below: its heading, and its next item with its cost and any refusal.
  const auto heightOf = [&](const Branch& _branch)
  {
    float height = smallHeight * 1.3f;
    if (_branch.next == nullptr)
    {
      return height + _ui.Measure(allText(_branch), _ui.Body(), _area.Width()).height + spacing;
    }
    const ResearchOffer& offer = *_branch.next;
    const float textWidth = _area.Width() - (offer.Allowed() ? buttonWidth + spacing : 0.0f);
    height += smallHeight + _ui.Measure(costText(offer), _ui.Body(), textWidth).height;
    if (!offer.Allowed())
    {
      height += _ui.Measure(ResearchRefusalText(offer, _base), _ui.Body(), _area.Width() - glyph * 1.6f).height;
    }
    return height + spacing;
  };

  m_firstBranch = std::min(m_firstBranch, branches.size() - 1);
  if (m_firstBranch > 0)
  {
    // The branches above, a tap back to them.
    if (_ui.Button(NeuronClient::MakeId("site-sheet-research-earlier"), {_area.left, y, _area.right, y + target},
                   std::format(L"RESEARCH · {} ABOVE ▲", m_firstBranch), NeuronClient::Emphasis::Quiet))
    {
      m_firstBranch = 0;
    }
    y += target + spacing * 0.5f;
  }
  // As many branches from the first as fit: all of them, or as many as leave room for the line that
  // says how many are below.
  float rest = 0.0f;
  for (std::size_t index = m_firstBranch; index < branches.size(); ++index)
  {
    rest += heightOf(branches[index]);
  }
  const float bottom = y + rest <= _area.bottom ? _area.bottom : _area.bottom - target;
  std::size_t shownEnd = m_firstBranch;
  for (float used = y; shownEnd < branches.size(); ++shownEnd)
  {
    const float height = heightOf(branches[shownEnd]);
    if (shownEnd > m_firstBranch && used + height > bottom)
    {
      break;
    }
    used += height;
  }

  for (std::size_t index = m_firstBranch; index < shownEnd; ++index)
  {
    const Branch& branch = branches[index];
    _ui.LabelLine(
      {_area.left, y, _area.right, y + smallHeight},
      std::format(L"{} · {} OF {} RESEARCHED", Upper(std::wstring(BranchLabel(branch.branch))), branch.researched, branch.items), smallBold,
      theme.mutedText);
    y += smallHeight * 1.3f;
    if (branch.next == nullptr)
    {
      y += _ui.Label({_area.left, y, _area.right, _area.bottom}, allText(branch), _ui.Body(), theme.mutedText) + spacing;
      continue;
    }
    const ResearchOffer& offer = *branch.next;
    const Color ink = offer.Allowed() ? theme.text : theme.mutedText;
    const float textRight = _area.right - (offer.Allowed() ? buttonWidth + spacing : 0.0f);
    _ui.LabelLine({_area.left, y, textRight, y + smallHeight}, ResearchLabel(offer.item), smallBold, ink);
    y += smallHeight;
    const float costHeight = _ui.Label({_area.left, y, textRight, _area.bottom}, costText(offer), _ui.Body(), theme.mutedText);
    if (offer.Allowed())
    {
      const float top = y - smallHeight;
      if (_ui.Button(NeuronClient::MakeId("site-sheet-research", static_cast<std::size_t>(offer.item)),
                     {_area.right - buttonWidth, top, _area.right, std::max(top + target, y + costHeight)}, L"Research",
                     NeuronClient::Emphasis::Secondary))
      {
        _result.startResearch = offer.item;
      }
    }
    y += costHeight;
    if (!offer.Allowed())
    {
      // Why it cannot be researched: a caution shape and the words, as a ship's refusal is drawn.
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {_area.left, y + (smallHeight - glyph) * 0.5f, _area.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
      y += _ui.Label({_area.left + glyph * 1.6f, y, _area.right, _area.bottom}, ResearchRefusalText(offer, _base), _ui.Body(), theme.text);
    }
    y += spacing;
  }

  // The line that says how many branches are below, a tap on to them; or a swipe up the tab, or the wheel.
  const std::size_t hidden = branches.size() - shownEnd;
  int turn = SwipedTurn(_ui, _area);
  if (hidden > 0 &&
      _ui.Button(NeuronClient::MakeId("site-sheet-research-more"), {_area.left, _area.bottom - target, _area.right, _area.bottom},
                 std::format(L"RESEARCH{} ▼", HiddenJobsText(hidden)), NeuronClient::Emphasis::Quiet))
  {
    turn = 1;
  }
  if (turn > 0 && hidden > 0)
  {
    m_firstBranch = shownEnd;
  }
  else if (turn < 0 && m_firstBranch > 0)
  {
    m_firstBranch = 0;
  }
}

void SiteSheet::ShowFacts(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const SiteOffer& _offer)
{
  if (_area.Width() < _ui.Pixels(FACT_GRID_WIDEST_MILLIMETERS))
  {
    ShowFactRows(_ui, _area, _base, _offer);
    return;
  }
  const NeuronClient::Theme& theme = _ui.Colors();
  const float gap = _ui.Pixels(FACT_GAP_MILLIMETERS);
  const float padding = _ui.Pixels(2.0);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const TextStyle bold = Bold(_ui);
  const float smallHeight = _ui.Measure(L"0", smallRegular, _area.Width()).height;
  const float boldHeight = _ui.Measure(L"0", bold, _area.Width()).height;
  const float boxHeight = 2.0f * padding + smallHeight + boldHeight + smallHeight * 2.0f;

  // A level that needs parts shows them in a third box beside the goods (C-67).
  const std::vector<Rect> top =
    NeuronClient::Columns({_area.left, _area.top, _area.right, _area.top + boxHeight}, _offer.parts > 0 ? 3 : 2, gap);
  const std::vector<Rect> bottom =
    NeuronClient::Columns({_area.left, _area.top + boxHeight + gap, _area.right, _area.top + 2.0f * boxHeight + gap}, 2, gap);

  const auto box = [&](const Rect& _box, std::wstring_view _label, std::wstring_view _value, std::wstring_view _beside,
                       std::wstring_view _line, int _sign, Color _lineColor)
  {
    _ui.Draw().FillRect(_box, theme.background.WithAlpha(0.55f), _ui.Pixels(0.8));
    float x = _box.left + padding;
    float y = _box.top + padding;
    _ui.LabelLine({x, y, _box.right - padding, y + smallHeight}, _label, smallBold, theme.mutedText);
    y += smallHeight;
    if (_sign != 0)
    {
      const float size = boldHeight * 0.62f;
      const NeuronClient::Point center = {x + size * 0.5f, y + boldHeight * 0.5f};
      if (_sign == 1)
      {
        DrawMaterialsSign(_ui.Draw(), center, size, theme.text);
      }
      else
      {
        DrawPropellantSign(_ui.Draw(), center, size, theme.text);
      }
      x += size + padding;
    }
    const float valueWidth = _ui.Measure(_value, bold, _box.Width()).width;
    _ui.LabelLine({x, y, _box.right - padding, y + boldHeight}, _value, bold, theme.text);
    if (!_beside.empty())
    {
      _ui.LabelLine({x + valueWidth + padding, y, _box.right - padding, y + boldHeight}, _beside, smallRegular, theme.mutedText);
    }
    y += boldHeight;
    if (!_line.empty())
    {
      _ui.Label({_box.left + padding, y, _box.right - padding, _box.bottom - padding}, _line, _ui.Body(), _lineColor);
    }
  };

  const GoodReading& materials = _base.pool.materials;
  const GoodReading& propellant = _base.pool.propellant;
  const auto spareLine = [&](std::int64_t _cost, const GoodReading& _good) -> std::wstring
  {
    const std::int64_t spare = std::max<std::int64_t>(0, _good.amountTenths - _good.reserveTenths);
    if (_cost == 0)
    {
      return L"None needed";
    }
    return std::format(L"{} spare above the reserve", UnitsText(spare));
  };
  box(top[0], L"MATERIALS", UnitsText(_offer.cost.materialsTenths), L"of " + UnitsText(materials.amountTenths),
      spareLine(_offer.cost.materialsTenths, materials), 1, theme.mutedText);
  box(top[1], L"PROPELLANT", UnitsText(_offer.cost.propellantTenths), L"of " + UnitsText(propellant.amountTenths),
      spareLine(_offer.cost.propellantTenths, propellant), 2, theme.mutedText);
  if (_offer.parts > 0)
  {
    box(top[2], L"PARTS", std::to_wstring(_offer.parts), std::format(L"of {}", _base.parts), L"The Shipyard makes them", 0,
        _offer.parts > _base.parts ? theme.needs : theme.mutedText);
  }
  box(bottom[0], L"BUILD TIME", DurationText(_offer.duration), L"", WhenText(_offer, _base.now, _base.startSinceMonday), 0,
      theme.mutedText);

  // Staffing (D98): the staff after this level against what is housed, as cells while they are few.
  const bool needsStaff = _offer.staffAfter > _base.staffNeeded;
  const std::wstring staffValue = std::format(L"{} of {}", _offer.staffAfter, _offer.staffHoused);
  std::wstring staffLine = needsStaff ? std::wstring(L"After this.") : std::wstring(L"Needs no more staff.");
  if (_offer.staffAfter >= _offer.staffHoused)
  {
    staffLine += L" A Habitat houses more.";
  }
  box(bottom[1], L"STAFFING", staffValue, L"", L"", 0, theme.mutedText);
  {
    const Rect& cellArea = bottom[1];
    const float barTop = cellArea.top + padding + smallHeight + boldHeight + smallHeight * 0.2f;
    const float barHeight = smallHeight * 0.45f;
    const float left = cellArea.left + padding;
    const float right = cellArea.right - padding;
    const std::int32_t housed = std::max<std::int32_t>(1, _offer.staffHoused);
    if (housed <= STAFF_CELLS_DRAWN_AT_MOST)
    {
      const float cellGap = _ui.Pixels(STAFF_CELL_GAP_MILLIMETERS);
      const float cellWidth = (right - left - cellGap * static_cast<float>(housed - 1)) / static_cast<float>(housed);
      for (std::int32_t i = 0; i < housed; ++i)
      {
        const float x = left + static_cast<float>(i) * (cellWidth + cellGap);
        const Rect cell = {x, barTop, x + cellWidth, barTop + barHeight};
        if (i < _base.staffNeeded)
        {
          _ui.Draw().FillRect(cell, theme.accent);
        }
        else if (i < _offer.staffAfter)
        {
          _ui.Draw().FillRect(cell, theme.needs);
        }
        else
        {
          _ui.Draw().StrokeRect(cell, theme.mutedText.WithAlpha(0.5f), 1.0f);
        }
      }
    }
    else
    {
      const float used = static_cast<float>(std::min(_base.staffNeeded, housed)) / static_cast<float>(housed);
      const float after = static_cast<float>(std::min(_offer.staffAfter, housed)) / static_cast<float>(housed);
      _ui.Draw().StrokeRect({left, barTop, right, barTop + barHeight}, theme.mutedText.WithAlpha(0.5f), 1.0f);
      _ui.Draw().FillRect({left, barTop, left + (right - left) * after, barTop + barHeight}, theme.needs);
      _ui.Draw().FillRect({left, barTop, left + (right - left) * used, barTop + barHeight}, theme.accent);
    }
    _ui.Label({left, barTop + barHeight + smallHeight * 0.2f, right, cellArea.bottom - padding}, staffLine, _ui.Body(), theme.mutedText);
  }

  // What the level gives, a line each, as far as there is room.
  float y = bottom[0].bottom + gap;
  if (!_offer.gives.empty() && y + smallHeight * 2.0f < _area.bottom)
  {
    _ui.LabelLine({_area.left, y, _area.right, y + smallHeight}, L"GIVES", smallBold, theme.mutedText);
    y += smallHeight * 1.3f;
    for (const std::wstring& line : _offer.gives)
    {
      const float height = _ui.Measure(line, _ui.Body(), _area.Width()).height;
      if (y + height > _area.bottom)
      {
        break;
      }
      y += _ui.Label({_area.left, y, _area.right, _area.bottom}, line, _ui.Body(), theme.text);
    }
  }
}

void SiteSheet::ShowFactRows(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const SiteOffer& _offer)
{
  // The phone's: a row a fact, its name at the left and what it is beside it, wrapped.
  const NeuronClient::Theme& theme = _ui.Colors();
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const float spacing = _ui.SpacingPixels();
  const float nameWidth = _ui.Measure(L"PROPELLANT", smallBold, _area.Width()).width + spacing;
  const float lineHeight = _ui.Measure(L"0", smallBold, _area.Width()).height;
  const Rect values = {_area.left + nameWidth, _area.top, _area.right, _area.bottom};
  float y = _area.top;

  const auto spare = [](std::int64_t _cost, const GoodReading& _good) -> std::wstring
  {
    if (_cost == 0)
    {
      return L"None needed";
    }
    return std::format(L"{} of {} · {} spare above the reserve", UnitsText(_cost), UnitsText(_good.amountTenths),
                       UnitsText(std::max<std::int64_t>(0, _good.amountTenths - _good.reserveTenths)));
  };
  const auto row = [&](std::wstring_view _name, std::wstring_view _value)
  {
    _ui.LabelLine({_area.left, y, values.left, y + lineHeight}, _name, smallBold, theme.mutedText);
    y += std::max(lineHeight, _ui.Label({values.left, y, values.right, _area.bottom}, _value, _ui.Body(), theme.text)) + spacing * 0.4f;
  };
  row(L"MATERIALS", spare(_offer.cost.materialsTenths, _base.pool.materials));
  row(L"PROPELLANT", spare(_offer.cost.propellantTenths, _base.pool.propellant));
  if (_offer.parts > 0)
  {
    row(L"PARTS", std::format(L"{} of {} · the Shipyard makes them", _offer.parts, _base.parts));
  }
  const std::wstring when = WhenText(_offer, _base.now, _base.startSinceMonday);
  row(L"BUILD TIME", when.empty() ? DurationText(_offer.duration) : DurationText(_offer.duration) + L" · " + when);
  std::wstring staff = std::format(L"{} of {}", _offer.staffAfter, _offer.staffHoused);
  staff += _offer.staffAfter > _base.staffNeeded ? L" after this" : L" · needs no more";
  row(L"STAFFING", staff);

  // What the level gives, as far as there is room.
  for (const std::wstring& line : _offer.gives)
  {
    const float height = _ui.Measure(line, _ui.Body(), values.Width()).height;
    if (y + height > _area.bottom)
    {
      break;
    }
    row(&line == &_offer.gives.front() ? L"GIVES" : L"", line);
  }
}

} // namespace GameApp
