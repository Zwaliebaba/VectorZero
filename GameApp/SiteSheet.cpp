#include "pch.h"

#include "SiteSheet.h"

#include "BaseArt.h"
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
  return std::format(L"{}, done {}", _offer.startsNow ? L"Starts now" : L"After the queue",
                     ClockText(*_offer.finishes, _now, _startSinceMonday));
}

} // namespace

void SiteSheet::Open(std::uint32_t _site) noexcept
{
  m_site = _site;
  m_pickerExpanded = true;
  m_confirmCancel = false;
  m_choice = 0;
  m_tab = 0;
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
  const bool picking = !walls && !held.kind.has_value() && queued == nullptr;
  m_choice = _offers.empty() ? 0 : std::min(m_choice, _offers.size() - 1);

  _ui.Panel(_area, false);
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  const NeuronClient::FooterLayout footer = _ui.PinnedFooter(inner, 1);
  const Rect page = footer.page;
  float y = page.top;

  // The heading: the module's sign in a ring, what the sheet is for, and where.
  const float ring = _ui.TargetPixels();
  const NeuronClient::Point ringCenter = {page.left + ring * 0.5f, y + ring * 0.5f};
  _ui.Draw().FillCircle(ringCenter, ring * 0.5f, theme.background);
  _ui.Draw().StrokeCircle(ringCenter, ring * 0.5f, 1.5f, theme.accent);
  const std::optional<ModuleKind> shownModule = walls                   ? std::optional<ModuleKind>{ModuleKind::Defenses}
                                                : held.kind.has_value() ? held.kind
                                                : queued != nullptr
                                                  ? std::optional<ModuleKind>{queued->kind}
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
    subtitle = queued != nullptr ? std::wstring(queued->UnderWay() ? L"Round the base · building" : L"Round the base · queued")
                                 : std::wstring(L"Round the base · on no site");
  }
  else if (held.kind.has_value())
  {
    title = ModuleLevelName(*held.kind, held.level);
    subtitle = std::format(L"Site {} · built{}", site + 1, queued != nullptr ? L" · upgrade pending" : L"");
  }
  else if (queued != nullptr)
  {
    title = ModuleLevelName(queued->kind, queued->level);
    subtitle = std::format(L"Site {} · {}", site + 1, queued->UnderWay() ? L"building" : L"queued");
  }
  else
  {
    title = std::format(L"Build on site {}", site + 1);
    subtitle = L"Free site";
  }
  const float textLeft = page.left + ring + spacing;
  const TextStyle heading = _ui.Heading();
  const float titleHeight = _ui.Measure(L"0", heading, page.Width()).height;
  _ui.LabelLine({textLeft, y, page.right, y + titleHeight}, title, heading, theme.text);
  const TextStyle smallRegular = Small(_ui, NeuronClient::FontWeight::Regular);
  const TextStyle smallBold = Small(_ui, NeuronClient::FontWeight::Bold);
  const float smallHeight = _ui.Measure(L"0", smallRegular, page.Width()).height;
  _ui.LabelLine({textLeft, y + titleHeight, page.right, y + titleHeight + smallHeight}, subtitle, smallRegular, theme.mutedText);
  y += std::max(ring, titleHeight + smallHeight) + spacing;

  // Current capacity is separate from the next level's benefits. The report has no per-facility
  // efficiency, damage or running flag, so the sheet states built/rated facts without inventing them.
  if (held.kind.has_value() && held.level > 0)
  {
    const std::int32_t staff = CommonLogic::StaffFor(*held.kind, held.level);
    std::wstring current = std::format(L"Level {} · {} staff required", held.level, staff);
    if (*held.kind == ModuleKind::Mine)
    {
      current += std::format(L" · rated {}/day materials", UnitsText(CommonLogic::MineMaterialsPerDayTenths(held.level)));
    }
    else if (*held.kind == ModuleKind::IceWorks)
    {
      current += std::format(L" · rated {}/day propellant", UnitsText(CommonLogic::IceWorksPropellantPerDayTenths(held.level)));
    }
    y += _ui.Label({page.left, y, page.right, page.bottom}, current, _ui.Body(), theme.text) + spacing;
  }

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
      if (_ui.Button(NeuronClient::MakeId("site-sheet-close"), footer.footer, L"Close", NeuronClient::Emphasis::Secondary) ||
          _ui.EscapePressed())
      {
        result.close = true;
      }
      return result;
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
      if (_ui.Button(NeuronClient::MakeId("site-sheet-close"), footer.footer, L"Close", NeuronClient::Emphasis::Secondary) ||
          _ui.EscapePressed())
      {
        result.close = true;
      }
      return result;
    }
  }

  // On a free site, the choice of module: a tile each, dimmed when it cannot be built.
  if (picking && !_offers.empty() && m_pickerExpanded)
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
      if (_ui.Area(NeuronClient::MakeId("site-sheet-module", i), cell))
      {
        m_choice = i;
        m_pickerExpanded = false;
      }
    }
    y = grid.bottom + spacing;
    _ui.Label({page.left, y, page.right, page.bottom}, L"Select a module to inspect its cost, duration and benefits.", _ui.Body(),
              theme.mutedText);
    if (_ui.Button(NeuronClient::MakeId("site-sheet-close"), footer.footer, L"Close", NeuronClient::Emphasis::Secondary) ||
        _ui.EscapePressed())
    {
      result.close = true;
    }
    return result;
  }
  if (picking && !_offers.empty())
  {
    const Rect change = {page.left, y, page.right, y + _ui.TargetPixels()};
    if (_ui.Button(NeuronClient::MakeId("site-sheet-change-module"), change,
                   std::wstring(ModuleLabel(_offers[m_choice].kind)) + L" · change module", NeuronClient::Emphasis::Secondary))
    {
      m_pickerExpanded = true;
    }
    y = change.bottom + spacing;
  }

  if (queued != nullptr)
  {
    // A build of this site is in the queue: when it is done, and what cancelling it gives back (D126).
    const std::wstring state = m_confirmCancel      ? std::wstring(L"CONFIRM CANCELLATION")
                               : queued->UnderWay() ? std::wstring(L"BUILDING")
                                                    : std::wstring(L"WAITING FOR A CREW");
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, Upper(ModuleLevelName(queued->kind, queued->level)) + L" · " + state,
                  smallBold, theme.mutedText);
    y += smallHeight * 1.3f;
    if (queued->UnderWay())
    {
      const float progress = ProgressOf(*queued, _base.now);
      const float height = _ui.Pixels(0.9);
      _ui.Draw().FillRect({page.left, y, page.right, y + height}, theme.mutedText.WithAlpha(0.25f));
      _ui.Draw().FillRect({page.left, y, page.left + page.Width() * progress, y + height}, theme.needs);
      y += height + spacing;
    }
    const std::wstring done = std::format(L"Done {}, in {}.", ClockText(queued->finishes, _base.now, _base.startSinceMonday),
                                          DurationText(queued->finishes - _base.now));
    y += _ui.Label({page.left, y, page.right, page.bottom}, done, _ui.Body(), theme.text) + spacing * 0.5f;
    const std::wstring refund = std::format(L"Cancelling it gives back {} materials and {} propellant: {}.",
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
  else if (_offers.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, L"Nothing can be built here.", _ui.Body(), theme.mutedText);
  }
  else
  {
    const SiteOffer& offer = _offers[m_choice];
    if (!offer.Allowed())
    {
      // Why it cannot be built: a caution shape and the words.
      const float glyph = smallBold.emPixels;
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {page.left, y + (smallHeight - glyph) * 0.5f, page.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
      y += _ui.Label({page.left + glyph * 1.6f, y, page.right, page.bottom}, RefusalText(offer, _base), _ui.Body(), theme.text) +
           spacing * 0.5f;
    }
    const std::wstring offerTitle =
      queued != nullptr && !held.kind.has_value() ? ModuleLevelName(offer.kind, queued->level) : ModuleLevelName(offer.kind, offer.level);
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, Upper(offerTitle), smallBold, theme.mutedText);
    y += smallHeight * 1.3f;
    ShowFacts(_ui, {page.left, y, page.right, page.bottom}, _base, offer);
  }

  // The footer: the one Primary of the sheet, and Cancel.
  const float gap = spacing;
  const float cancelWidth = std::min(footer.footer.Width() * 0.35f, _ui.Pixels(30.0));
  const Rect cancel = {footer.footer.right - cancelWidth, footer.footer.top, footer.footer.right, footer.footer.bottom};
  const Rect primary = {footer.footer.left, footer.footer.top, cancel.left - gap, footer.footer.bottom};
  if (queued != nullptr)
  {
    // The sheet of a queued build: cancelling it is the action, and it destroys what was begun.
    if (m_confirmCancel)
    {
      if (_ui.Button(NeuronClient::MakeId("site-sheet-confirm-cancel"), primary, L"Confirm cancellation", NeuronClient::Emphasis::Danger))
      {
        result.cancel = queued->kind;
        m_confirmCancel = false;
      }
      if (_ui.Button(NeuronClient::MakeId("site-sheet-keep-build"), cancel, L"Keep build", NeuronClient::Emphasis::Secondary) ||
          _ui.EscapePressed())
      {
        m_confirmCancel = false;
      }
    }
    else
    {
      if (_ui.Button(NeuronClient::MakeId("site-sheet-cancel-build"), primary, L"Cancel build", NeuronClient::Emphasis::Danger))
      {
        if (queued->UnderWay())
        {
          m_confirmCancel = true;
        }
        else
        {
          result.cancel = queued->kind;
        }
      }
      if (_ui.Button(NeuronClient::MakeId("site-sheet-close"), cancel, L"Close", NeuronClient::Emphasis::Secondary) || _ui.EscapePressed())
      {
        result.close = true;
      }
    }
    return result;
  }
  const bool canQueue = !_offers.empty() && _offers[m_choice].Allowed();
  if (canQueue)
  {
    const std::wstring label = held.kind.has_value()
                                 ? std::format(L"Upgrade to {}", ModuleLevelName(_offers[m_choice].kind, _offers[m_choice].level))
                                 : std::wstring(L"Add to build queue");
    if (_ui.Button(NeuronClient::MakeId("site-sheet-queue"), primary, label, NeuronClient::Emphasis::Primary))
    {
      result.enqueue = _offers[m_choice].kind;
    }
  }
  if (_ui.Button(NeuronClient::MakeId("site-sheet-cancel"), canQueue ? cancel : footer.footer, canQueue ? L"Cancel" : L"Close",
                 NeuronClient::Emphasis::Secondary) ||
      _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

bool SiteSheet::CancelRequested(NeuronClient::Ui& _ui, NeuronClient::WidgetId _id, const Rect& _area, const ModuleCost& _refund,
                                bool _underWay)
{
  const NeuronClient::WidgetId popover = NeuronClient::ChildId(_id, 1);
  if (_ui.Button(_id, _area, L"Cancel", NeuronClient::Emphasis::Danger))
  {
    if (!_underWay)
    {
      return true;
    }
    _ui.OpenPopover(popover);
  }
  bool confirmed = false;
  if (_ui.PopoverOpen(popover))
  {
    const float gap = _ui.SpacingPixels();
    const float target = _ui.TargetPixels();
    const float width = std::min(_ui.Pixels(85.0), _ui.Bounds().Width() - gap * 4.0f);
    const std::wstring refund = std::format(L"Cancel started work? This returns {} materials and {} propellant. Half the cost is lost.",
                                            UnitsText(_refund.materialsTenths), UnitsText(_refund.propellantTenths));
    const float text = _ui.Measure(refund, _ui.Body(), width).height;
    _ui.Popover(popover, _area, {width, text + gap + target * 2.0f + gap * 0.5f},
                [&](NeuronClient::Ui& _inner, const Rect& _content)
                {
                  _inner.Label({_content.left, _content.top, _content.right, _content.top + text}, refund, _inner.Body(),
                               _inner.Colors().text);
                  const Rect confirm = {_content.left, _content.top + text + gap, _content.right, _content.top + text + gap + target};
                  const Rect keep = {_content.left, confirm.bottom + gap * 0.5f, _content.right, _content.bottom};
                  if (_inner.Button(NeuronClient::ChildId(_id, 2), confirm, L"Confirm cancellation", NeuronClient::Emphasis::Danger))
                  {
                    confirmed = true;
                    _inner.ClosePopover();
                  }
                  if (_inner.Button(NeuronClient::ChildId(_id, 3), keep, L"Keep operation", NeuronClient::Emphasis::Secondary))
                  {
                    _inner.ClosePopover();
                  }
                });
  }
  return confirmed;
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
  if (_base.shipQueue.empty())
  {
    y += _ui.Label({_area.left, y, _area.right, _area.bottom}, L"Nothing is being built.", _ui.Body(), theme.mutedText) + spacing;
  }
  for (std::size_t place = 0; place < _base.shipQueue.size(); ++place)
  {
    const BaseShipQueueEntry& entry = _base.shipQueue[place];
    const Rect row = {_area.left, y, _area.right, y + target};
    const std::wstring when = entry.UnderWay()
                                ? std::format(L"Done {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday))
                                : std::format(L"Waits · done {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday));
    _ui.LabelLine({row.left, row.top, row.right - buttonWidth - spacing, row.top + row.Height() * 0.5f}, ShipLabel(entry.kind), smallBold,
                  theme.text);
    _ui.LabelLine({row.left, row.top + row.Height() * 0.5f, row.right - buttonWidth - spacing, row.bottom}, when,
                  Small(_ui, NeuronClient::FontWeight::Regular), theme.mutedText);
    if (CancelRequested(_ui, NeuronClient::MakeId("site-sheet-cancel-ship", place),
                        {row.right - buttonWidth, row.top, row.right, row.bottom}, entry.refund, entry.UnderWay()))
    {
      _result.cancelShip = static_cast<std::uint32_t>(place);
    }
    y = row.bottom + spacing * 0.5f;
  }
  y += spacing * 0.5f;

  // The ships it could build: each with what it costs and takes, and Order, or why not.
  _ui.LabelLine({_area.left, y, _area.right, y + smallHeight}, L"ORDER A SHIP", smallBold, theme.mutedText);
  y += smallHeight * 1.3f;
  for (std::size_t index = 0; index < _ships.size() && y + target <= _area.bottom; ++index)
  {
    const ShipOffer& offer = _ships[index];
    const Color ink = offer.Allowed() ? theme.text : theme.mutedText;
    const std::wstring cost =
      std::format(L"{} materials{} · {} · done {}", UnitsText(offer.cost.materialsTenths),
                  offer.cost.propellantTenths > 0 ? L", " + UnitsText(offer.cost.propellantTenths) + L" propellant" : std::wstring(),
                  DurationText(offer.duration), ClockText(offer.finishes, _base.now, _base.startSinceMonday));
    const float textRight = _area.right - (offer.Allowed() ? buttonWidth + spacing : 0.0f);
    _ui.LabelLine({_area.left, y, textRight, y + smallHeight}, ShipLabel(offer.kind), smallBold, ink);
    y += smallHeight;
    const float costHeight = _ui.Label({_area.left, y, textRight, _area.bottom}, cost, _ui.Body(), theme.mutedText);
    if (offer.Allowed())
    {
      const float top = y - smallHeight;
      if (_ui.Button(NeuronClient::MakeId("site-sheet-order-ship", index),
                     {_area.right - buttonWidth, top, _area.right, std::max(top + target, y + costHeight)}, L"Order",
                     NeuronClient::Emphasis::Secondary))
      {
        _result.orderShip = offer.kind;
      }
    }
    y += costHeight;
    if (!offer.Allowed())
    {
      // Why it cannot be ordered: a caution shape and the words, as a module's refusal is drawn.
      const float glyph = smallBold.emPixels;
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {_area.left, y + (smallHeight - glyph) * 0.5f, _area.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
      y += _ui.Label({_area.left + glyph * 1.6f, y, _area.right, _area.bottom}, ShipRefusalText(offer, _base), _ui.Body(), theme.text);
    }
    y += spacing;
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
  if (_base.research.empty())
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
                                ? std::format(L"Researching · done {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday))
                                : std::format(L"Waits · done {}", ClockText(entry.finishes, _base.now, _base.startSinceMonday));
    _ui.LabelLine({row.left, row.top, textRight, row.top + row.Height() * 0.5f}, ResearchLabel(entry.item), smallBold, theme.text);
    _ui.LabelLine({row.left, row.top + row.Height() * 0.5f, textRight, row.bottom}, when, smallRegular, theme.mutedText);
    if (cancellable && CancelRequested(_ui, NeuronClient::MakeId("site-sheet-cancel-research", place),
                                       {row.right - buttonWidth, row.top, row.right, row.bottom}, entry.refund, entry.UnderWay()))
    {
      _result.cancelResearch = entry.item;
    }
    y = row.bottom + spacing * 0.5f;
  }
  y += spacing * 0.5f;

  // Each branch (D108), with what it has researched and its next item: what it costs and takes, and
  // Research, or why not.
  for (const CommonLogic::ResearchBranch branch : {CommonLogic::ResearchBranch::Reach, CommonLogic::ResearchBranch::Sight,
                                                   CommonLogic::ResearchBranch::Drive, CommonLogic::ResearchBranch::Guard})
  {
    if (y + smallHeight > _area.bottom)
    {
      break;
    }
    std::size_t items = 0;
    std::size_t researched = 0;
    const ResearchOffer* next = nullptr;
    for (const ResearchOffer& offer : _research)
    {
      if (offer.branch != branch)
      {
        continue;
      }
      ++items;
      if (offer.refusal == CommonLogic::ResearchRefusal::Researched)
      {
        ++researched;
      }
      else if (next == nullptr && offer.refusal != CommonLogic::ResearchRefusal::AlreadyQueued)
      {
        next = &offer;
      }
    }
    _ui.LabelLine({_area.left, y, _area.right, y + smallHeight},
                  std::format(L"{} · {} OF {} RESEARCHED", Upper(std::wstring(BranchLabel(branch))), researched, items), smallBold,
                  theme.mutedText);
    y += smallHeight * 1.3f;
    if (next == nullptr)
    {
      const std::wstring all = researched == items ? std::wstring(L"Every item researched.") : std::wstring(L"The rest is in the queue.");
      y += _ui.Label({_area.left, y, _area.right, _area.bottom}, all, _ui.Body(), theme.mutedText) + spacing;
      continue;
    }
    const ResearchOffer& offer = *next;
    const Color ink = offer.Allowed() ? theme.text : theme.mutedText;
    const std::wstring cost =
      std::format(L"{} materials{} · {} · done {}", UnitsText(offer.cost.materialsTenths),
                  offer.cost.propellantTenths > 0 ? L", " + UnitsText(offer.cost.propellantTenths) + L" propellant" : std::wstring(),
                  DurationText(offer.duration), ClockText(offer.finishes, _base.now, _base.startSinceMonday));
    const float textRight = _area.right - (offer.Allowed() ? buttonWidth + spacing : 0.0f);
    _ui.LabelLine({_area.left, y, textRight, y + smallHeight}, ResearchLabel(offer.item), smallBold, ink);
    y += smallHeight;
    const float costHeight = _ui.Label({_area.left, y, textRight, _area.bottom}, cost, _ui.Body(), theme.mutedText);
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
      const float glyph = smallBold.emPixels;
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {_area.left, y + (smallHeight - glyph) * 0.5f, _area.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
      y += _ui.Label({_area.left + glyph * 1.6f, y, _area.right, _area.bottom}, ResearchRefusalText(offer, _base), _ui.Body(), theme.text);
    }
    y += spacing;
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

  const std::vector<Rect> top = NeuronClient::Columns({_area.left, _area.top, _area.right, _area.top + boxHeight}, 2, gap);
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
  // Narrow sheets keep essential costs and benefits at full width. A permanent label column
  // made the values wrap into several lines and hid benefits behind the pinned action footer.
  const NeuronClient::Theme& theme = _ui.Colors();
  const TextStyle bold = Small(_ui, NeuronClient::FontWeight::Bold);
  const float line = _ui.Measure(L"0", _ui.Body(), _area.Width()).height;
  const auto usable = [](const GoodReading& _good)
  { return UnitsText(std::max<std::int64_t>(0, _good.amountTenths - _good.reserveTenths)); };
  const std::array<std::wstring, 4> facts = {
    std::format(L"Materials: {} · {} usable", UnitsText(_offer.cost.materialsTenths), usable(_base.pool.materials)),
    std::format(L"Propellant: {} · {} usable", UnitsText(_offer.cost.propellantTenths), usable(_base.pool.propellant)),
    L"Build time: " + DurationText(_offer.duration), std::format(L"Staff after build: {} / {}", _offer.staffAfter, _offer.staffHoused)};
  const float target = _ui.TargetPixels();
  const float gap = _ui.SpacingPixels() * 0.3f;
  const float contentBottom = _area.bottom - target - gap;
  float y = _area.top;
  for (const std::wstring& fact : facts)
  {
    const float height = _ui.Measure(fact, _ui.Body(), _area.Width()).height;
    if (y + height > contentBottom)
    {
      break;
    }
    y += _ui.Label({_area.left, y, _area.right, contentBottom}, fact, _ui.Body(), theme.text);
  }
  y += gap;
  if (!_offer.gives.empty() && y + line * 2.0f <= contentBottom)
  {
    _ui.LabelLine({_area.left, y, _area.right, y + line}, L"GIVES", bold, theme.mutedText);
    y += line;
    for (const std::wstring& benefit : _offer.gives)
    {
      const float height = _ui.Measure(benefit, _ui.Body(), _area.Width()).height;
      if (y + height > contentBottom)
      {
        break;
      }
      y += _ui.Label({_area.left, y, _area.right, contentBottom}, benefit, _ui.Body(), theme.text);
    }
  }
  // Every fact remains reachable even where large values or a short window require disclosure.
  const float moreTop = std::min(y + gap, _area.bottom - target);
  const Rect more = {_area.left, moreTop, _area.right, moreTop + target};
  if (_ui.Button(NeuronClient::MakeId("site-facts-details"), more, L"Cost and timing details", NeuronClient::Emphasis::Quiet))
  {
    _ui.OpenPopover(NeuronClient::MakeId("site-facts-popover"));
  }
  std::wstring detail = WhenText(_offer, _base.now, _base.startSinceMonday);
  for (const std::wstring& fact : facts)
  {
    detail += L"\n" + fact;
  }
  for (const std::wstring& benefit : _offer.gives)
  {
    detail += L"\n" + benefit;
  }
  detail += L"\nUsable stock excludes the protected reserve. Staff commitments include queued levels.";
  const float width = std::min(_ui.Bounds().Width() - _ui.SpacingPixels() * 4.0f, _ui.Pixels(90.0));
  const float height = _ui.Measure(detail, _ui.Body(), width).height;
  _ui.Popover(NeuronClient::MakeId("site-facts-popover"), more, {width, height},
              [&](NeuronClient::Ui& _inner, const Rect& _content) { _inner.Label(_content, detail, _inner.Body(), _inner.Colors().text); });
}

} // namespace GameApp
