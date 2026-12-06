#include "pch.h"

#include "SeatScreens.h"

#include "Briefing.h"
#include "BriefingText.h"
#include "Catalogue.h"
#include "PlaceView.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Situation.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

constexpr std::size_t BRIEFING_TAB = 0;
constexpr std::size_t REGIONS_TAB = 1;
constexpr std::size_t COMING_TAB = 2;
constexpr std::size_t MAP_TAB = 3; // on a phone only: elsewhere the map is a pane, or follows in sequence

/// The key that goes to the map and back on a tablet, after the tabs' 1 to 3.
constexpr std::uint8_t MAP_KEY_DIGIT = 4;

constexpr std::array<std::wstring_view, 3> TAB_NAMES = {L"Briefing", L"Regions", L"What's coming"};
constexpr std::array<NeuronClient::Glyph, 3> TAB_ICONS = {NeuronClient::Glyph::Briefing, NeuronClient::Glyph::Regions,
                                                          NeuronClient::Glyph::Clock};
constexpr std::array<NeuronClient::TabDesc, 4> PHONE_TABS = {{{L"Briefing", NeuronClient::Glyph::Briefing},
                                                              {L"Regions", NeuronClient::Glyph::Square},
                                                              {L"Coming", NeuronClient::Glyph::Clock},
                                                              {L"Map", NeuronClient::Glyph::Ring}}};

constexpr double DONE_MILLIMETERS = 32.0;
constexpr double MENU_MILLIMETERS = 60.0;
constexpr double MAP_BUTTON_MILLIMETERS = 20.0;
constexpr double HINT_MILLIMETERS = 70.0;

const NeuronClient::WidgetId MENU_POPOVER = NeuronClient::MakeId("seat-menu-popover");
const NeuronClient::WidgetId WHERE_POPOVER = NeuronClient::MakeId("seat-where-popover");
const NeuronClient::WidgetId ABOUT_POPOVER = NeuronClient::MakeId("seat-about-popover");
const NeuronClient::WidgetId HINT_POPOVER = NeuronClient::MakeId("seat-hint-popover");

/// The sheet "Done for now" shows before the visit's two questions (Interface.md 5.8).
[[nodiscard]] std::wstring DoneSheet(const CommonLogic::Briefing& _briefing, const SeatFeed& _feed)
{
  if (_briefing.CountOf(CommonLogic::BriefingGroup::NeedsYou) > 0)
  {
    return std::format(L"Before you go: {} If you don't, standing orders act.", HeadlineOf(_briefing, _feed, 0).title);
  }
  if (_briefing.nextNews.has_value())
  {
    return std::format(L"Done for now.\nNext news: {}.\nNothing needs you before then. Standing orders have the rest.",
                       ClockText(*_briefing.nextNews, _feed.now));
  }
  return L"Done for now.\nNothing you set in motion is due to report. Standing orders have the rest.";
}

/// The light from the seat to each region: "News from Vesper takes 2 min to reach you, from Home 17 min".
[[nodiscard]] std::wstring LightLine(const SeatFeed& _feed)
{
  std::wstring line;
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    line += line.empty() ? std::format(L"News from {} takes {} to reach you", Widen(region.name), LightTo(_feed, region))
                         : std::format(L", from {} {}", Widen(region.name), LightTo(_feed, region));
  }
  return line.empty() ? line : line + L".";
}

} // namespace

SeatScreensResult SeatScreens::Show(NeuronClient::Ui& _ui, const SeatFeed& _feed, const SeatOrders& _orders, bool _developer,
                                    bool _fullScreen)
{
  SeatScreensResult result;
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  NeuronClient::Rect bounds = _ui.Bounds().Inflated(-spacing);
  bounds.top += m_reservedTop;
  const NeuronClient::SizeClass sizeClass = _ui.Class();
  const bool phone = sizeClass == NeuronClient::SizeClass::OneColumn;
  const bool mapBeside = sizeClass == NeuronClient::SizeClass::ThreePanes;
  m_mapBeside = mapBeside;
  m_hintAnchors = {};
  if (!phone && m_tab == MAP_TAB)
  {
    m_tab = BRIEFING_TAB;
  }

  // The keys: 1 to 3 choose the tabs, and 4 opens the map at every size.
  const std::size_t previousTab = m_tab;
  const std::optional<std::uint8_t> number = _ui.NumberPressed();
  if (!m_composing && number.has_value() && *number >= 1 && static_cast<std::size_t>(*number) <= TAB_NAMES.size())
  {
    m_tab = static_cast<std::size_t>(*number - 1);
    m_mapShown = false;
    m_glossary = false;
  }
  else if (!m_composing && number == MAP_KEY_DIGIT)
  {
    if (phone)
    {
      m_tab = m_tab == MAP_TAB ? BRIEFING_TAB : MAP_TAB;
    }
    else
    {
      m_mapShown = !m_mapShown;
    }
  }

  // The top bar, the same on every tab.
  const NeuronClient::Rect bar = {bounds.left, bounds.top, bounds.right, bounds.top + target};
  ShowTopBar(_ui, bar, _feed, _developer, _fullScreen, result);
  float top = bar.bottom + spacing;
  if (phone && _feed.Ready())
  {
    // On a phone the next news goes under the bar, there being no room beside "Done for now".
    const CommonLogic::Briefing briefing = ReadSeatBriefing(_feed);
    if (briefing.nextNews.has_value())
    {
      top += _ui.Label({bounds.left, top, bounds.right, bounds.bottom},
                       std::format(L"Next news {}", ClockText(*briefing.nextNews, _feed.now)), _ui.Body(), _ui.Colors().mutedText) +
             spacing * 0.5f;
    }
  }

  NeuronClient::Rect content = {bounds.left, top, bounds.right, bounds.bottom};
  if (phone)
  {
    // The tabs along the bottom, under the thumb.
    const float height = _ui.BottomTabsHeight();
    const NeuronClient::Rect tabs = {_ui.Bounds().left, _ui.Bounds().bottom - height, _ui.Bounds().right, _ui.Bounds().bottom};
    if (_ui.BottomTabs(NeuronClient::MakeId("seat-tabs"), tabs, PHONE_TABS, m_tab))
    {
      m_glossary = false;
    }
    content.bottom = tabs.top - spacing;
    m_mapShown = m_tab == MAP_TAB;
  }
  else
  {
    // The tabs along the top; Map opens the larger chart at their right.
    const NeuronClient::Rect row = {bounds.left, top, bounds.right, top + target};
    NeuronClient::Rect tabs = row;
    {
      const float width = _ui.Pixels(MAP_BUTTON_MILLIMETERS);
      tabs.right -= width + spacing;
      if (_ui.Button(NeuronClient::MakeId("seat-map"), {row.right - width, row.top, row.right, row.bottom}, m_mapShown ? L"Back" : L"Map",
                     NeuronClient::Emphasis::Quiet))
      {
        m_mapShown = !m_mapShown;
      }
    }
    std::size_t tab = std::min(m_tab, TAB_NAMES.size() - 1);
    if (_ui.Tabs(NeuronClient::MakeId("seat-tabs"), tabs, TAB_NAMES, tab, TAB_ICONS))
    {
      m_tab = tab;
      m_mapShown = false;
      m_glossary = false;
    }
    content.top = row.bottom + spacing;
  }

  if (m_tab != previousTab)
  {
    m_composing = false;
    if (m_tab == COMING_TAB && _feed.Ready() && ReadSeatBriefing(_feed).CountOf(CommonLogic::BriefingGroup::NeedsYou) == 0)
    {
      result.expectedOpenedWithNothingToDecide = true;
    }
  }

  if (m_glossary)
  {
    if (m_glossaryPage.Show(_ui, content))
    {
      m_glossary = false;
    }
    return result;
  }
  if (m_mapShown)
  {
    m_mapBeside = false;
    const MapResult map = m_map.Show(_ui, content, _feed);
    result.redrawAfterSimSeconds = map.redrawAfterSimSeconds;
    FollowMap(map);
    m_hintAnchors[static_cast<std::size_t>(Hint::MapLegend)] = content;
    ShowHint(_ui, result);
    return result;
  }
  std::optional<NeuronClient::Rect> mapArea;
  if (mapBeside)
  {
    const std::vector<NeuronClient::Rect> panes = NeuronClient::Columns(content, NeuronClient::PaneCount(sizeClass), spacing * 2.0f);
    mapArea = panes.back();
    content.right = panes[panes.size() - 2].right;
  }
  ShowContent(_ui, content, _feed, _orders, result);
  // The map is drawn after the screens beside it, so that a list's text is found before a map label.
  if (mapArea.has_value())
  {
    const MapResult map = m_map.Show(_ui, *mapArea, _feed);
    result.redrawAfterSimSeconds = map.redrawAfterSimSeconds;
    FollowMap(map);
    m_hintAnchors[static_cast<std::size_t>(Hint::MapLegend)] = *mapArea;
  }
  ShowHint(_ui, result);
  return result;
}

void SeatScreens::ShowTopBar(NeuronClient::Ui& _ui, const NeuronClient::Rect& _bar, const SeatFeed& _feed, bool _developer,
                             bool _fullScreen, SeatScreensResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const bool phone = _ui.Class() == NeuronClient::SizeClass::OneColumn;
  const std::optional<CommonLogic::Briefing> briefing = _feed.Ready() ? std::optional(ReadSeatBriefing(_feed)) : std::nullopt;
  _ui.Panel(_bar);
  float statusLeft = _bar.left + spacing;
  if (!phone)
  {
    const float logo = _ui.Pixels(4.5);
    const float middle = _bar.Center().y;
    _ui.DrawGlyph(NeuronClient::Glyph::Vector, {statusLeft, middle - logo * 0.5f, statusLeft + logo, middle + logo * 0.5f}, theme.accent);
    statusLeft += logo + spacing;
    NeuronClient::TextStyle brand = _ui.Body();
    brand.weight = NeuronClient::FontWeight::Bold;
    const float width = _ui.Measure(L"Vector:Zero", brand, _bar.Width()).width;
    _ui.LabelLine({statusLeft, _bar.top, statusLeft + width + 1.0f, _bar.bottom}, L"Vector:Zero", brand, theme.accent);
    statusLeft += width + spacing * 2.0f;
    _ui.Draw().Line({statusLeft - spacing, _bar.top + spacing}, {statusLeft - spacing, _bar.bottom - spacing}, 1.0f,
                    theme.accent.WithAlpha(0.35f));
  }

  // Right: "⋯", then "Done for now" with the next news beside it from two panes up.
  const NeuronClient::Rect menu = {_bar.right - target, _bar.top, _bar.right, _bar.bottom};
  if (_ui.Button(NeuronClient::MakeId("seat-menu"), menu, L"⋯", NeuronClient::Emphasis::Quiet))
  {
    _ui.OpenPopover(MENU_POPOVER);
  }
  // As wide as its words need, so that the line beside it keeps the rest of the bar. On a phone it
  // reads "Done", so that where the seat is stays in view (the owner's decision of 5 December 2026).
  const std::wstring_view doneLabel = phone ? L"Done" : L"Done for now";
  const float doneWords = _ui.Measure(doneLabel, _ui.Body(), _bar.Width()).width + spacing * 2.0f;
  const float doneWidth = std::min({_ui.Pixels(DONE_MILLIMETERS), _bar.Width() * 0.4f, std::max(target, doneWords)});
  const NeuronClient::Rect done = {menu.left - spacing - doneWidth, _bar.top, menu.left - spacing, _bar.bottom};
  m_doneButton = done;
  _result.drillTargets[static_cast<std::size_t>(CommonLogic::DrillStep::RaidOver)] = done; // the drill's last step: "Done for now"
  if (_ui.Button(NeuronClient::MakeId("seat-done"), done, doneLabel))
  {
    _result.endVisit = true;
    _result.doneSheet = briefing.has_value() ? DoneSheet(*briefing, _feed) : std::wstring(L"Done for now.");
  }
  float right = done.left - spacing;
  if (!phone && briefing.has_value() && briefing->nextNews.has_value())
  {
    const std::wstring next = std::format(L"Next news {}", ClockText(*briefing->nextNews, _feed.now));
    const NeuronClient::Size size = _ui.Measure(next, _ui.Body(), _bar.Width());
    right -= size.width;
    _ui.Label({right, _bar.Center().y - size.height * 0.5f, right + size.width + 1.0f, _bar.bottom}, next, _ui.Body(), theme.mutedText);
    right -= spacing;
  }
  if (_feed.delayScaleHundredths != CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS)
  {
    // A comparison arm is marked (MvpPlan 3.2, Interface.md 14).
    const std::wstring delay = std::format(L"Delay ×{:g}", static_cast<double>(_feed.delayScaleHundredths) / 100.0);
    const NeuronClient::Size size = _ui.TagSize(delay);
    right -= size.width;
    _ui.Tag({right, _bar.top, right + size.width, _bar.bottom}, NeuronClient::Glyph::Clock, delay, theme.needs);
    right -= spacing;
  }

  // Left: where and when, which opens the light to each region.
  if (_feed.Ready())
  {
    // One line at every size; a phone leaves the arrival to the popover (3.2).
    const std::wstring where = std::format(L"{} · {}", DayClockText(_feed.now), AboardText(_feed, !phone));
    const NeuronClient::Rect whereRect = {statusLeft, _bar.top, std::max(statusLeft + target, right), _bar.bottom};
    _result.drillTargets[static_cast<std::size_t>(CommonLogic::DrillStep::AboardTheCourtShip)] = whereRect;
    if (_ui.Button(NeuronClient::MakeId("seat-where"), whereRect, L"", NeuronClient::Emphasis::Quiet))
    {
      _ui.OpenPopover(WHERE_POPOVER);
    }
    NeuronClient::TextStyle bold = _ui.Body();
    bold.weight = NeuronClient::FontWeight::Bold;
    static_cast<void>(_ui.LabelLine(whereRect, where, bold, theme.text));
    const std::wstring said = std::format(L"You are {}. {}", SeatPlaceText(_feed), LightLine(_feed));
    const float width = std::min(_ui.Pixels(HINT_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
    _ui.Popover(WHERE_POPOVER, whereRect, {width, _ui.Measure(said, _ui.Body(), width).height},
                [said = said](NeuronClient::Ui& _inner, const NeuronClient::Rect& _area)
                { _inner.Label(_area, said, _inner.Body(), _inner.Colors().text); });
  }

  // The menu: what used to stand on the screen as buttons, and what has no other place.
  std::vector<std::wstring_view> items = {_fullScreen ? L"Window" : L"Full screen", L"Glossary", L"Run the drill again",
                                          L"Show hints again"};
  if (_developer)
  {
    items.push_back(L"Developer");
  }
  items.push_back(L"About this build");
  const float width = std::min(_ui.Pixels(MENU_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
  const float height = static_cast<float>(items.size()) * target + static_cast<float>(items.size() - 1) * spacing * 0.25f;
  _ui.Popover(MENU_POPOVER, menu, {width, height},
              [&](NeuronClient::Ui& _inner, const NeuronClient::Rect& _area)
              {
                float top = _area.top;
                for (std::size_t index = 0; index < items.size(); ++index)
                {
                  const std::wstring_view item = items[index];
                  if (_inner.Button(NeuronClient::MakeId("seat-menu-item", index), {_area.left, top, _area.right, top + target}, item,
                                    NeuronClient::Emphasis::Quiet))
                  {
                    _inner.ClosePopover();
                    if (item == L"Full screen" || item == L"Window")
                    {
                      _result.toggleFullScreen = true;
                    }
                    else if (item == L"Glossary")
                    {
                      m_glossary = true;
                    }
                    else if (item == L"Show hints again")
                    {
                      m_hints.Reset();
                      m_hintsRequested = true;
                      _result.hintsChanged = true;
                    }
                    else if (item == L"Developer")
                    {
                      _result.openDeveloper = true;
                    }
                    else if (item == L"Run the drill again")
                    {
                      _result.runDrill = true;
                    }
                    else
                    {
                      _inner.OpenPopover(ABOUT_POPOVER);
                    }
                  }
                  top += target + spacing * 0.25f;
                }
              });
  const std::wstring about = L"Vector:Zero, the MVP's stage 4 build: the seat screens of Interface.md.";
  _ui.Popover(ABOUT_POPOVER, menu, {width, _ui.Measure(about, _ui.Body(), width).height},
              [about = about](NeuronClient::Ui& _inner, const NeuronClient::Rect& _area)
              { _inner.Label(_area, about, _inner.Body(), _inner.Colors().text); });
}

void SeatScreens::ShowContent(NeuronClient::Ui& _ui, const NeuronClient::Rect& _content, const SeatFeed& _feed, const SeatOrders& _orders,
                              SeatScreensResult& _result)
{
  if (m_composing)
  {
    const ComposerResult composed = m_composer.Show(_ui, _content, _feed, _orders);
    if (composed.sent)
    {
      ++_result.actionsTaken;
    }
    if (composed.close)
    {
      m_composing = false;
    }
    return;
  }

  switch (m_tab)
  {
  case BRIEFING_TAB:
  {
    const BriefingResult briefing = m_briefing.Show(_ui, _content, _feed, _orders);
    // The map follows the card shown (Interface.md 8.1): when it changes, however it came to be shown,
    // and when it is tapped again. The first card, shown beside the list with nothing tapped, counts.
    const std::optional<CommonLogic::BriefingCard> followed = briefing.chosen.has_value() ? briefing.chosen : briefing.shown;
    if (followed.has_value() && _feed.Ready())
    {
      const std::optional<MapSubject> subject = SubjectOfCard(*followed, *_feed.view, *_feed.brief, *_feed.system);
      if (subject.has_value() && (briefing.chosen.has_value() || subject != m_mapFollows))
      {
        m_map.Choose(*subject);
      }
      m_mapFollows = subject;
    }
    _result.entriesShown += briefing.cardOpened ? 1u : 0u;
    _result.actionsTaken += briefing.ordersSent;
    if (briefing.compose && _feed.brief != nullptr)
    {
      m_composer.Open(std::nullopt, std::nullopt, *_feed.brief);
      m_composing = true;
    }
    if (briefing.openRegions)
    {
      m_tab = REGIONS_TAB;
      if (briefing.standingOrdersOf.has_value())
      {
        m_regions.OpenStandingOrders(*briefing.standingOrdersOf);
      }
    }
    if (briefing.openGlossary)
    {
      m_glossary = true;
    }
    if (briefing.showOnMap)
    {
      // The map follows the card: a tab on a phone, in sequence on a tablet, beside on the desktop.
      if (_ui.Class() == NeuronClient::SizeClass::OneColumn)
      {
        m_tab = MAP_TAB;
      }
      else if (_ui.Class() == NeuronClient::SizeClass::TwoPanes)
      {
        m_mapShown = true;
      }
    }
    m_hintAnchors[static_cast<std::size_t>(Hint::OldNews)] = briefing.chipShown;
    m_hintAnchors[static_cast<std::size_t>(Hint::DelayBar)] = briefing.barShown;
    m_hintAnchors[static_cast<std::size_t>(Hint::StandingOrders)] = briefing.standingShown;
    m_hintAnchors[static_cast<std::size_t>(Hint::DoneForNow)] = briefing.quietShown.has_value() ? m_doneButton : std::nullopt;
    m_hintAnchors[static_cast<std::size_t>(Hint::WhenToFight)] = briefing.wouldNotFight;

    // What the drill waits for, and where its coach marks point (Interface.md 11.2).
    if (const std::optional<CommonLogic::BriefingCard>& chosen = briefing.chosen; briefing.cardOpened && chosen.has_value())
    {
      const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
      _result.raidCardOpened = chosen->kind == CommonLogic::CardKind::Raid;
      _result.siegeReportOpened =
        std::ranges::any_of(chosen->situations,
                            [&](std::size_t _index) {
                              return _index < readings.size() &&
                                     readings[_index].report.situation.about.kind == CommonLogic::SituationKind::SettlementUnderAssault;
                            });
    }
    const auto at = [&_result](CommonLogic::DrillStep _step) -> std::optional<NeuronClient::Rect>&
    { return _result.drillTargets[static_cast<std::size_t>(_step)]; };
    at(CommonLogic::DrillStep::Briefing) = briefing.headlineShown;
    at(CommonLogic::DrillStep::RaidCard) = briefing.raidRow;
    at(CommonLogic::DrillStep::DelayBar) = briefing.barShown;
    at(CommonLogic::DrillStep::Answers) = briefing.cardShown; // the answers and the "Send" beneath them
    at(CommonLogic::DrillStep::OrderOnItsWay) = briefing.inMotionRow;
    at(CommonLogic::DrillStep::Siege) = briefing.siegeRow;
    at(CommonLogic::DrillStep::StandingOrders) = briefing.changeStandingShown;
    break;
  }
  case REGIONS_TAB:
  {
    // "New operation" is the tab's own, in its pinned footer (Interface.md 6.1).
    const RegionsResult regions = m_regions.Show(_ui, _content, _feed, _orders);
    if (regions.viewedBody.has_value() && _feed.system != nullptr)
    {
      const MapSubject subject = MapSubject::OfGroup(_feed.system->BodyAt(*regions.viewedBody).group);
      if (m_mapFollows != subject)
      {
        m_map.Choose(subject);
        m_mapFollows = subject;
      }
    }
    _result.entriesShown += regions.entryOpened ? 1u : 0u;
    _result.actionsTaken += regions.ordersSent;
    if ((regions.compose.has_value() || regions.newOperation) && _feed.brief != nullptr)
    {
      m_composer.Open(regions.compose, std::nullopt, *_feed.brief);
      m_composing = true;
    }
    break;
  }
  default:
    // A row tapped opens its card on the Briefing: the situation of an act-by, decide-by or change-by.
    if (const std::optional<CommonLogic::TimelineItem> tapped = m_coming.Show(_ui, _content, _feed);
        tapped.has_value() && tapped->region.has_value() &&
        (tapped->kind == CommonLogic::TimelineKind::ActBy || tapped->kind == CommonLogic::TimelineKind::DecideBy ||
         tapped->kind == CommonLogic::TimelineKind::ChangeBy))
    {
      m_briefing.OpenSituation(*tapped->region, static_cast<std::uint32_t>(tapped->subject));
      m_tab = BRIEFING_TAB;
    }
    break;
  }
}

void SeatScreens::FollowMap(const MapResult& _map)
{
  // "Open its card" opens the contact's card; on the desktop, where the Briefing stands beside the
  // map, choosing the contact is enough (Interface.md 8.1).
  std::optional<CommonLogic::ForceId> contact = _map.openCard;
  if (!contact.has_value() && m_mapBeside && _map.chosen.has_value() && _map.chosen->kind == MapSubject::Kind::Contact)
  {
    contact = CommonLogic::ForceId{static_cast<std::uint16_t>(_map.chosen->index)};
  }
  if (contact.has_value())
  {
    m_briefing.OpenContact(*contact);
    m_tab = BRIEFING_TAB;
    m_mapShown = false;
  }
}

void SeatScreens::ShowHint(NeuronClient::Ui& _ui, SeatScreensResult& _result)
{
  if (!m_hintsRequested)
  {
    return;
  }
  // The hint on screen goes once it is closed, by "Got it" or a tap elsewhere: seen, it is not shown again.
  if (m_hintShown.has_value() && !_ui.PopoverOpen(HINT_POPOVER))
  {
    m_hints.MarkSeen(*m_hintShown);
    m_hintShown.reset();
    _result.hintsChanged = true;
  }
  if (!m_hintShown.has_value())
  {
    for (std::size_t index = 0; index < HINT_COUNT; ++index)
    {
      const Hint hint = static_cast<Hint>(index);
      if (m_hintAnchors[index].has_value() && !m_hints.Seen(hint) && !_ui.AnyPopoverOpen())
      {
        m_hintShown = hint;
        _ui.OpenPopover(HINT_POPOVER);
        break;
      }
    }
  }
  if (!m_hintShown.has_value())
  {
    return;
  }
  const std::size_t index = static_cast<std::size_t>(*m_hintShown);
  const NeuronClient::Rect anchor = m_hintAnchors[index].value_or(NeuronClient::Rect{});
  const float width = std::min(_ui.Pixels(HINT_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
  NeuronClient::TextStyle bold = _ui.Body();
  bold.weight = NeuronClient::FontWeight::Bold;
  const std::wstring title(HintTitle(*m_hintShown));
  const std::wstring text(HintText(*m_hintShown));
  const float height =
    _ui.Measure(title, bold, width).height + _ui.Measure(text, _ui.Body(), width).height + _ui.TargetPixels() + _ui.SpacingPixels();
  // Beside what it explains, never over it, and never over a primary button (10.2, 12.3).
  std::vector<NeuronClient::Rect> avoid(_ui.PrimaryRects().begin(), _ui.PrimaryRects().end());
  avoid.push_back(anchor);
  _ui.Popover(
    HINT_POPOVER, anchor, {width, height},
    [&](NeuronClient::Ui& _inner, const NeuronClient::Rect& _area)
    {
      float top = _area.top + _inner.Label(_area, title, bold, _inner.Colors().text);
      top += _inner.Label({_area.left, top, _area.right, _area.bottom}, text, _inner.Body(), _inner.Colors().text) + _inner.SpacingPixels();
      if (_inner.Button(
            NeuronClient::MakeId("seat-hint-done"),
            {_area.left, top, std::min(_area.right, _area.left + _inner.Pixels(MAP_BUTTON_MILLIMETERS)), top + _inner.TargetPixels()},
            L"Got it", NeuronClient::Emphasis::Quiet))
      {
        _inner.ClosePopover();
      }
    },
    avoid);
}

} // namespace GameApp
