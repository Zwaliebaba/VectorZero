#include "pch.h"

#include "ChronicleSheet.h"

#include "DiscoverySheet.h"
#include "KnownSystem.h"
#include "RaidRail.h"
#include "SeatText.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <iterator>
#include <utility>

namespace GameApp
{

namespace
{

using CommonLogic::ChronicleEntry;
using CommonLogic::ChronicleFall;
using CommonLogic::ChronicleKind;
using CommonLogic::SimDuration;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;
constexpr std::size_t CARD_TITLES = 3; // how many entries the headline names

/// How soon the headline names an entry: what was lost or fought first, what was built last.
[[nodiscard]] int RankOf(const ChronicleEntry& _entry) noexcept
{
  switch (_entry.kind)
  {
  case ChronicleKind::Fell:
    return 0;
  case ChronicleKind::Besieged:
  case ChronicleKind::RaidArrived:
  case ChronicleKind::SiegeEnded:
    return 1;
  case ChronicleKind::Fought:
    return 2;
  case ChronicleKind::Found:
  case ChronicleKind::Traced:
  case ChronicleKind::Founded:
    return 3;
  case ChronicleKind::Surveyed:
  case ChronicleKind::Researched:
    return 4;
  case ChronicleKind::ShipBuilt:
  case ChronicleKind::Built:
    break;
  }
  return 5;
}

[[nodiscard]] bool IsBad(const ChronicleEntry& _entry) noexcept
{
  return _entry.kind == ChronicleKind::Fell || _entry.kind == ChronicleKind::Besieged || _entry.kind == ChronicleKind::RaidArrived ||
         (_entry.kind == ChronicleKind::Fought && (_entry.what & CommonLogic::FOUGHT_HELD) == 0);
}

[[nodiscard]] std::wstring FoughtText(std::uint8_t _what, const std::wstring& _place)
{
  if ((_what & CommonLogic::FOUGHT_LOST) != 0)
  {
    return L"No word from the strike on " + _place;
  }
  const bool fought = (_what & CommonLogic::FOUGHT_BATTLE) != 0;
  if ((_what & CommonLogic::FOUGHT_HELD) != 0)
  {
    return (fought ? L"Strike won at " : L"Raiders fled ") + _place;
  }
  return (fought ? L"Strike thrown back from " : L"Strike turned back from ") + _place;
}

[[nodiscard]] std::wstring FellText(ChronicleFall _how, const std::wstring& _place)
{
  switch (_how)
  {
  case ChronicleFall::Taken:
    return _place + L" lost to raiders";
  case ChronicleFall::Sacked:
    return _place + L" sacked by raiders";
  case ChronicleFall::Scuttled:
    return _place + L" scuttled";
  }
  return _place;
}

/// The body's name, as it was when the entry was made: a fallen base was the raiders' base.
[[nodiscard]] std::wstring PlaceText(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body)
{
  return _system.BodyAt(_body).name == FALLEN_BASE_NAME ? Widen(RAIDER_BASE_NAME) : BodyName(_system, _body);
}

/// "14:02" of "Day 9 14:02": the sheet's days are its headings.
[[nodiscard]] std::wstring TimeText(CommonLogic::SimTime _time, SimDuration _startSinceMonday)
{
  return ClockText(_time, _time, _startSinceMonday);
}

} // namespace

ChronicleText ChronicleTextOf(const ChronicleEntry& _entry, const SeatFeed& _feed)
{
  const std::wstring place = PlaceText(*_feed.system, _entry.body);
  switch (_entry.kind)
  {
  case ChronicleKind::Built:
    return {ModuleLevelName(static_cast<ModuleKind>(_entry.what), _entry.amount) + L" finished", place};
  case ChronicleKind::ShipBuilt:
    return {ShipLabel(static_cast<CommonLogic::ShipKind>(_entry.what)) + L" built", place};
  case ChronicleKind::Researched:
    return {ResearchLabel(static_cast<CommonLogic::ResearchItem>(_entry.what)) + L" researched", place};
  case ChronicleKind::Surveyed:
    return {Capitalized(place) + L" surveyed", {}};
  case ChronicleKind::Founded:
    return {Capitalized(place) + L" settled", {}};
  case ChronicleKind::Traced:
    return {L"Raid source traced", place};
  case ChronicleKind::Found:
    return {std::wstring(DiscoveryTextOf(static_cast<CommonLogic::DiscoveryRecord>(_entry.what)).title), place};
  case ChronicleKind::RaidArrived:
    return {L"Raiders arrived at " + place, {}};
  case ChronicleKind::Besieged:
    return {Capitalized(place) + L" under siege", {}};
  case ChronicleKind::SiegeEnded:
    return {L"Siege of " + place + L" ended", {}};
  case ChronicleKind::Fought:
    // One of the seat's own settlements fights where it stands; anywhere else is a strike.
    if (_feed.view->FindSettlement(_entry.body) != nullptr)
    {
      return {FightTitle((_entry.what & CommonLogic::FOUGHT_BATTLE) != 0, (_entry.what & CommonLogic::FOUGHT_HELD) != 0, place), {}};
    }
    return {FoughtText(_entry.what, place), {}};
  case ChronicleKind::Fell:
    return {Capitalized(FellText(static_cast<ChronicleFall>(_entry.what), place)), {}};
  }
  return {};
}

std::vector<ChronicleEntry> ShownEntries(const SeatFeed& _feed)
{
  std::vector<ChronicleEntry> shown;
  if (const CommonLogic::Chronicle* const chronicle = _feed.view->Chronicled(); chronicle != nullptr)
  {
    std::ranges::copy_if(chronicle->Entries(), std::back_inserter(shown),
                         [&](const ChronicleEntry& _entry) { return _entry.body.index < _feed.system->BodyCount(); });
  }
  return shown;
}

bool HeardWhileAway(const ChronicleEntry& _entry, const SeatFeed& _feed) noexcept
{
  return _feed.absence.has_value() && _entry.heard > _feed.absence->left && _entry.heard <= _feed.absence->back;
}

void AppendChronicleCard(std::vector<RailItem>& _items, const SeatFeed& _feed, SimDuration _startSinceMonday, bool _read)
{
  std::vector<ChronicleEntry> entries = ShownEntries(_feed);
  if (entries.empty())
  {
    return;
  }
  RailItem item;
  item.section = RailSection::Chronicle;
  item.title = L"Chronicle";
  item.detail = L"All we have heard, day by day.";
  item.jump = {RailJump::Kind::Chronicle, 0, {}};
  std::erase_if(entries, [&](const ChronicleEntry& _entry) { return !HeardWhileAway(_entry, _feed); });
  if (!_read && !entries.empty() && _feed.absence.has_value())
  {
    std::ranges::stable_sort(entries, {}, [](const ChronicleEntry& _entry) { return RankOf(_entry); });
    const std::size_t named = std::min(entries.size(), CARD_TITLES);
    item.detail.clear();
    for (std::size_t index = 0; index < named; ++index)
    {
      const bool last = index + 1 == entries.size();
      item.detail += (index == 0 ? L"" : last ? L" and " : L", ") + ChronicleTextOf(entries[index], _feed).title;
    }
    item.detail += entries.size() > named ? std::format(L" and {} more.", entries.size() - named) : std::wstring(L".");
    item.title = L"Since " + DayClockText(_feed.absence->left, _startSinceMonday);
    item.headline = true;
  }
  _items.push_back(std::move(item));
}

ChronicleSheetResult ChronicleSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const SeatFeed& _feed, SimDuration _startSinceMonday)
{
  ChronicleSheetResult result;
  if (!m_open || _feed.view->Chronicled() == nullptr)
  {
    result.close = true;
    return result;
  }
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  TextStyle regular = _ui.Body();
  regular.singleLine = true;
  TextStyle bold = regular;
  bold.weight = NeuronClient::FontWeight::Bold;
  TextStyle head = bold;
  head.emPixels *= 1.25f;

  _ui.Sheet(NeuronClient::MakeId("chronicle-sheet"), _area, theme.panel, _ui.Pixels(0.5));
  const Rect inner = _area.Inflated(-_ui.Pixels(PADDING_MILLIMETERS));
  _ui.LabelLine({inner.left, inner.top, inner.right - target - spacing, inner.top + target}, L"Chronicle", head, theme.text);

  const std::vector<ChronicleEntry> entries = ShownEntries(_feed);
  const float line = _ui.Measure(L"0", bold, inner.Width()).height;
  const float row = std::max(target, line * 2.0f) + spacing * 0.5f;
  const float heading = line * 1.5f;
  const float glyph = bold.emPixels * 0.7f;
  const float clockWidth = _ui.Measure(L"00:00", regular, inner.Width()).width;
  float y = inner.top + target;
  if (entries.empty())
  {
    _ui.Label({inner.left, y, inner.right, inner.bottom}, L"Nothing has been heard yet.", _ui.Body(), theme.mutedText);
  }

  // The entries from the page's first, the newest at the top, under the day their word came.
  const std::size_t top = m_pages.empty() ? entries.size() : std::min(m_pages.back(), entries.size());
  const bool pages = !m_pages.empty() || [&]
  {
    float height = 0.0f;
    std::optional<std::int64_t> day;
    for (const ChronicleEntry& entry : entries)
    {
      const std::int64_t own = RunDay(entry.heard, _startSinceMonday);
      height += row + (day != own ? heading : 0.0f);
      day = own;
    }
    return height > inner.bottom - y;
  }();
  Rect page = {inner.left, y, inner.right, inner.bottom};
  std::optional<NeuronClient::FooterLayout> footer;
  if (pages)
  {
    footer = _ui.PinnedFooter(page, 1);
    page = footer->page;
  }
  std::optional<std::int64_t> day;
  std::size_t left = top; // how many entries are still under the last one drawn
  while (left > 0)
  {
    const ChronicleEntry& entry = entries[left - 1];
    const std::int64_t own = RunDay(entry.heard, _startSinceMonday);
    const float headingHeight = day != own ? heading : 0.0f;
    if (y + headingHeight + row > page.bottom && left < top)
    {
      break;
    }
    if (day != own)
    {
      _ui.LabelLine({page.left, y, page.right, y + heading}, std::format(L"DAY {}", own), bold, theme.mutedText);
      y += heading;
      day = own;
    }
    const Rect area = {page.left, y, page.right, y + row - spacing * 0.5f};
    const NeuronClient::WidgetId id = NeuronClient::MakeId("chronicle-row", static_cast<std::uint32_t>(left - 1));
    _ui.PressFill(id, area);
    // What came while the player was away: a ring before it, as the Log marks news.
    if (HeardWhileAway(entry, _feed))
    {
      const float middle = area.top + line * 0.5f;
      _ui.DrawGlyph(NeuronClient::Glyph::Ring, {area.left, middle - glyph * 0.5f, area.left + glyph, middle + glyph * 0.5f}, theme.accent);
    }
    const float clockLeft = area.left + glyph * 1.6f;
    const float textLeft = clockLeft + clockWidth + spacing;
    _ui.LabelLine({clockLeft, area.top, textLeft, area.top + line}, TimeText(entry.heard, _startSinceMonday), regular, theme.mutedText);
    const ChronicleText text = ChronicleTextOf(entry, _feed);
    _ui.LabelLine({textLeft, area.top, area.right, area.top + line}, text.title, bold, IsBad(entry) ? theme.warning : theme.text);
    // Both its times, as any report's, where they read apart (Game/Story.md, section 4, rule 3).
    std::wstring under = text.place;
    if (DayClockText(entry.at, _startSinceMonday) != DayClockText(entry.heard, _startSinceMonday))
    {
      under +=
        (under.empty() ? L"Seen " : L" · seen ") +
        (RunDay(entry.at, _startSinceMonday) == own ? TimeText(entry.at, _startSinceMonday) : DayClockText(entry.at, _startSinceMonday));
    }
    _ui.LabelLine({textLeft, area.top + line, area.right, area.top + line * 2.0f}, under, regular, theme.mutedText);
    if (_ui.Area(id, area))
    {
      result.show = entry;
    }
    y += row;
    --left;
  }

  if (footer.has_value())
  {
    const Rect& foot = footer->footer;
    const float width = (foot.Width() - spacing) * 0.5f;
    if (!m_pages.empty() && _ui.Button(NeuronClient::MakeId("chronicle-newer"), {foot.left, foot.top, foot.left + width, foot.bottom},
                                       L"‹ Newer", NeuronClient::Emphasis::Quiet))
    {
      m_pages.pop_back();
    }
    else if (left > 0 && _ui.Button(NeuronClient::MakeId("chronicle-older"), {foot.right - width, foot.top, foot.right, foot.bottom},
                                    L"Older ›", NeuronClient::Emphasis::Quiet))
    {
      m_pages.push_back(left);
    }
  }
  // The cross last, so that the keyboard reaches the rows first.
  result.close = _ui.CloseButton(NeuronClient::MakeId("chronicle-sheet-close"), inner) || _ui.EscapePressed();
  return result;
}

} // namespace GameApp
