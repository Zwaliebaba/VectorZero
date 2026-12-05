#include "pch.h"

#include "ComingScreen.h"

#include "BriefingText.h"
#include "Order.h"
#include "OperationPlan.h"
#include "SeatReading.h"
#include "SeatText.h"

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

using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::TimelineItem;
using CommonLogic::TimelineKind;

constexpr std::array<std::wstring_view, 7> WEEKDAY_NAMES = {L"Monday", L"Tuesday",  L"Wednesday", L"Thursday",
                                                            L"Friday", L"Saturday", L"Sunday"};
constexpr std::array<std::wstring_view, 2> STRIP_NAMES = {L"24 h", L"14 days"};
constexpr std::int64_t DAYS_IN_A_WEEK = 7;

/// A strip takes at most this share of the screen, so the list keeps room.
constexpr float STRIP_SHARE = 0.3f;

/// "07:00", whatever the day: the list's headings say the day.
[[nodiscard]] std::wstring TimeOfDay(SimTime _time)
{
  const std::wstring clock = DayClockText(_time);
  const std::size_t space = clock.find(L' ');
  return space == std::wstring::npos ? clock : clock.substr(space + 1);
}

[[nodiscard]] std::wstring RegionName(const SeatFeed& _feed, std::optional<CommonLogic::PlaceId> _region)
{
  const CommonLogic::BriefRegion* region = _region.has_value() ? FindRegion(*_feed.brief, *_region) : nullptr;
  return region != nullptr ? Widen(region->name) : std::wstring(L"the region");
}

/// What standing orders will do, as a verb phrase (Interface.md 5.10), for the situation an act-by
/// item stands for: the answer its region's standing orders give, as the seat knows them.
[[nodiscard]] std::wstring StandingVerb(const SeatFeed& _feed, const TimelineItem& _item)
{
  const CommonLogic::BriefRegion* region = _item.region.has_value() ? FindRegion(*_feed.brief, *_item.region) : nullptr;
  if (region == nullptr)
  {
    return L"act";
  }
  for (const CommonLogic::SituationReading& reading : _feed.view->Situations())
  {
    if (reading.report.region == region->region && reading.report.situation.id == _item.subject)
    {
      return std::wstring(AnswerVerb(KnownDoctrineOf(*region, *_feed.view).doctrine.AnswerTo(reading.report.situation.about.kind)));
    }
  }
  return L"act";
}

[[nodiscard]] std::wstring PlaceName(const SeatFeed& _feed, std::optional<CommonLogic::BodyId> _place)
{
  return _place.has_value() ? BodyName(*_feed.system, *_place) : std::wstring(L"its place");
}

/// The sentence of a completion: a build or a founding finishing, or an operation's last moment.
[[nodiscard]] std::wstring CompletionText(const SeatFeed& _feed, const TimelineItem& _item)
{
  const std::wstring place = PlaceName(_feed, _item.place);
  const CommonLogic::OrderRecord* record = _feed.view->FindOrder(_item.subject);
  if (record == nullptr)
  {
    return std::format(L"Something you ordered is finished at {}.", place);
  }
  const CommonLogic::Order& order = record->order;
  switch (order.kind)
  {
  case CommonLogic::OrderKind::BuildStrength:
    return std::format(L"A point of strength is built at {}.", place);
  case CommonLogic::OrderKind::BuildSensor:
    return std::format(L"A sensor is built at {}.", place);
  case CommonLogic::OrderKind::Operation:
    if (order.operation.aim == CommonLogic::Aim::Found)
    {
      return std::format(L"The outpost at {} is built.", place);
    }
    return std::format(L"{}'s operation ends at {}.", Capitalized(RecipientName(*_feed.brief, order.recipient)), place);
  default:
    break;
  }
  return std::format(L"{} is done at {}.", Capitalized(std::wstring(OrderKindName(order.kind))), place);
}

/// The row of a moment of the timeline, or none for what the list does not show.
[[nodiscard]] std::optional<ComingRow> TimelineRow(const SeatFeed& _feed, const TimelineItem& _item, std::size_t _index)
{
  ComingRow row;
  row.at = _item.at;
  row.item = _index;
  row.shape = KindGlyph(_item);
  switch (_item.kind)
  {
  case TimelineKind::Arrival:
    if (_item.contact)
    {
      row.there = true;
      row.role = ComingRole::Needs;
      row.text = std::format(L"Unknown ships could reach {}, at the earliest.", PlaceName(_feed, _item.place));
    }
    else
    {
      const CommonLogic::BriefForce* force = FindForce(*_feed.brief, CommonLogic::ForceId{static_cast<std::uint16_t>(_item.subject)});
      row.role = ComingRole::Own;
      row.text = std::format(L"{} arrives at {}.", force != nullptr ? Capitalized(Widen(force->name)) : std::wstring(L"Your force"),
                             PlaceName(_feed, _item.place));
    }
    return row;
  case TimelineKind::Completion:
    row.text = CompletionText(_feed, _item);
    return row;
  case TimelineKind::ActBy:
    row.there = true;
    row.role = ComingRole::Standing;
    row.text = _item.place.has_value()
                 ? std::format(L"Standing orders {} at {}.", StandingVerb(_feed, _item), PlaceName(_feed, _item.place))
                 : std::format(L"Standing orders {} in {}.", StandingVerb(_feed, _item), RegionName(_feed, _item.region));
    return row;
  case TimelineKind::DecideBy:
    row.role = ComingRole::Needs;
    row.text = std::format(L"Last moment to decide for {}.", RegionName(_feed, _item.region));
    return row;
  case TimelineKind::ChangeBy:
    row.role = ComingRole::Needs;
    row.text = std::format(L"Last moment to change {}'s standing orders for this raid.", RegionName(_feed, _item.region));
    return row;
  case TimelineKind::OrderInFlight:
  case TimelineKind::ReportDue:
    break; // a bar on the strips; what is expected of it is listed from the seat's orders
  }
  return std::nullopt;
}

[[nodiscard]] NeuronClient::Color RoleColor(const NeuronClient::Theme& _theme, ComingRole _role) noexcept
{
  switch (_role)
  {
  case ComingRole::Needs:
    return _theme.needs;
  case ComingRole::Standing:
    return _theme.standing;
  case ComingRole::Own:
    return _theme.accent;
  case ComingRole::Warning:
    return _theme.warning;
  case ComingRole::Plain:
    break;
  }
  return _theme.text;
}

} // namespace

std::vector<ComingRow> ComingRows(const SeatFeed& _feed, std::span<const TimelineItem> _timeline)
{
  std::vector<ComingRow> overdue;
  std::vector<ComingRow> rows;
  if (!_feed.Ready())
  {
    return rows;
  }
  for (const ExpectedItem& expected : ExpectedItems(_feed))
  {
    ComingRow row;
    row.at = expected.due;
    if (expected.overdue)
    {
      row.overdue = true;
      row.shape = NeuronClient::Glyph::Triangle;
      row.role = ComingRole::Warning;
      row.text = std::format(L"{}. It was due {}; last word {}.", expected.text, ClockText(expected.due, _feed.now),
                             ClockText(expected.lastWord, _feed.now));
      overdue.push_back(std::move(row));
      continue;
    }
    row.shape = NeuronClient::Glyph::Disc;
    row.text = expected.text + L".";
    rows.push_back(std::move(row));
  }
  for (std::size_t index = 0; index < _timeline.size(); ++index)
  {
    if (_timeline[index].at < _feed.now)
    {
      continue;
    }
    if (std::optional<ComingRow> row = TimelineRow(_feed, _timeline[index], index); row.has_value())
    {
      rows.push_back(std::move(*row));
    }
  }
  std::ranges::stable_sort(overdue, {}, &ComingRow::at);
  std::ranges::stable_sort(rows, {}, &ComingRow::at);
  overdue.insert(overdue.end(), std::make_move_iterator(rows.begin()), std::make_move_iterator(rows.end()));
  return overdue;
}

std::wstring DayHeading(const ComingRow& _row, SimTime _now)
{
  if (_row.overdue)
  {
    return L"Overdue";
  }
  const std::int64_t ahead = DayOf(_row.at) - DayOf(_now);
  if (ahead <= 0)
  {
    return L"Today";
  }
  if (ahead == 1)
  {
    return L"Tomorrow";
  }
  const std::int64_t day = DayOf(_row.at);
  const std::wstring_view weekday =
    WEEKDAY_NAMES[static_cast<std::size_t>(day - CommonLogic::FloorDivide(day, DAYS_IN_A_WEEK) * DAYS_IN_A_WEEK)];
  if (ahead < DAYS_IN_A_WEEK)
  {
    return std::wstring(weekday);
  }
  if (ahead < 2 * DAYS_IN_A_WEEK)
  {
    return std::format(L"{} next week", weekday);
  }
  return std::format(L"In {} days", ahead);
}

std::optional<CommonLogic::TimelineItem> ComingScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  if (!_feed.Ready())
  {
    _ui.Label(_area, L"Nothing has reached you yet.", _ui.Body(), theme.mutedText);
    return std::nullopt;
  }

  const std::vector<TimelineItem> timeline = CommonLogic::ReadTimeline(*_feed.view, *_feed.system, ReadSeatBriefing(_feed), _feed.now);
  const std::vector<ComingRow> rows = ComingRows(_feed, timeline);
  const CommonLogic::SimDuration startSinceMonday = SimDuration::Hours(RUN_START_HOUR);
  float top = _area.top;

  // The strips: one at a time on a phone, both stacked from two panes up. A mark tapped selects its row.
  const auto strip = [&](TimelineStrip& _strip, std::string_view _name, std::wstring_view _caption, SimDuration _length)
  {
    if (!_caption.empty())
    {
      top += _ui.Label({_area.left, top, _area.right, _area.bottom}, _caption, _ui.Body(), theme.mutedText);
    }
    const float height = std::min(TimelineStrip::HeightFor(_ui, timeline, _feed.now, _length), _area.Height() * STRIP_SHARE);
    const std::optional<std::size_t> chosen =
      _strip.Show(_ui, {_area.left, top, _area.right, top + height}, _name, timeline, _feed.now, _length, startSinceMonday);
    top += height + spacing;
    if (!chosen.has_value())
    {
      return;
    }
    const auto row = std::ranges::find(rows, chosen, &ComingRow::item);
    if (row != rows.end())
    {
      m_selected = static_cast<std::size_t>(row - rows.begin());
      m_first = *m_selected;
    }
  };
  if (_ui.Class() == NeuronClient::SizeClass::OneColumn)
  {
    const float width = std::min(_area.Width(), _ui.Pixels(60.0));
    static_cast<void>(
      _ui.Choice(NeuronClient::MakeId("coming-strip"), {_area.left, top, _area.left + width, top + target}, STRIP_NAMES, m_phoneStrip));
    top += target + spacing;
    if (m_phoneStrip == 0)
    {
      strip(m_dayStrip, "coming-day", L"", CommonLogic::NEXT_DAY_STRIP);
    }
    else
    {
      strip(m_fortnightStrip, "coming-fortnight", L"", CommonLogic::NEXT_FORTNIGHT_STRIP);
    }
  }
  else
  {
    strip(m_dayStrip, "coming-day", L"Next 24 hours", CommonLogic::NEXT_DAY_STRIP);
    strip(m_fortnightStrip, "coming-fortnight", L"Next 14 days", CommonLogic::NEXT_FORTNIGHT_STRIP);
  }

  if (rows.empty())
  {
    _ui.Label({_area.left, top, _area.right, _area.bottom},
              L"Nothing is expected, and nothing is due: no order of yours is waiting for word.", _ui.Body(), theme.mutedText);
    return std::nullopt;
  }

  // The list, under day headings, from the first row on screen; "Earlier" and "Later" turn it.
  m_first = std::min(m_first, rows.size() - 1);
  const float footer = target + spacing;
  const float bottom = _area.bottom - footer;
  NeuronClient::TextStyle heading = _ui.Body();
  heading.weight = NeuronClient::FontWeight::Bold;
  NeuronClient::TextStyle bold = heading;
  const float timeWidth = _ui.Measure(L"00:00 there", _ui.Body(), _area.Width()).width + spacing;
  const float glyph = _ui.Body().emPixels;
  std::wstring lastHeading;
  std::size_t shown = 0;
  std::optional<TimelineItem> tapped;
  for (std::size_t index = m_first; index < rows.size(); ++index)
  {
    const ComingRow& row = rows[index];
    const std::wstring dayHeading = DayHeading(row, _feed.now);
    const float textLeft = _area.left + timeWidth + glyph + spacing;
    const float textHeight = _ui.Measure(row.text, _ui.Body(), std::max(1.0f, _area.right - textLeft)).height;
    const float headingHeight = dayHeading != lastHeading ? _ui.Measure(dayHeading, heading, _area.Width()).height + spacing * 0.5f : 0.0f;
    if (shown > 0 && top + headingHeight + textHeight > bottom)
    {
      break;
    }
    if (dayHeading != lastHeading)
    {
      top += _ui.Label({_area.left, top, _area.right, bottom}, dayHeading, heading, row.overdue ? theme.warning : theme.mutedText) +
             spacing * 0.5f;
      lastHeading = dayHeading;
    }
    if (m_selected == index)
    {
      _ui.Draw().FillRect({_area.left, top, _area.right, top + textHeight}, theme.raised, spacing * 0.5f);
    }
    // A row is a target: tapped, it opens the card it stands for on the Briefing.
    if (_ui.Button(NeuronClient::MakeId("coming-row", index), {_area.left, top, _area.right, top + textHeight}, L"",
                   NeuronClient::Emphasis::Quiet) &&
        row.item.has_value() && *row.item < timeline.size())
    {
      m_selected = index;
      tapped = timeline[*row.item];
    }
    if (!row.overdue)
    {
      const float timeHeight = _ui.Label({_area.left, top, textLeft, top + textHeight}, TimeOfDay(row.at), bold, theme.text);
      if (row.there)
      {
        const float timeOnly = _ui.Measure(TimeOfDay(row.at) + L" ", bold, timeWidth).width;
        static_cast<void>(_ui.Label({_area.left + timeOnly, top, textLeft, top + timeHeight}, L"there", _ui.Body(), theme.mutedText));
      }
    }
    _ui.DrawGlyph(row.shape, {textLeft - glyph - spacing * 0.5f, top + (glyph * 0.1f), textLeft - spacing * 0.5f, top + glyph * 1.1f},
                  RoleColor(theme, row.role));
    _ui.Label({textLeft, top, _area.right, top + textHeight}, row.text, _ui.Body(), row.overdue ? theme.warning : theme.text);
    top += textHeight + spacing * 0.5f;
    ++shown;
  }

  const float buttonWidth = std::min(_area.Width() * 0.5f - spacing, _ui.Pixels(40.0));
  if (m_first > 0 &&
      _ui.Button(NeuronClient::MakeId("coming-earlier"), {_area.left, bottom + spacing, _area.left + buttonWidth, _area.bottom}, L"Earlier",
                 NeuronClient::Emphasis::Quiet))
  {
    m_first = m_first > shown ? m_first - shown : 0;
  }
  if (m_first + shown < rows.size() &&
      _ui.Button(NeuronClient::MakeId("coming-later"), {_area.right - buttonWidth, bottom + spacing, _area.right, _area.bottom}, L"Later",
                 NeuronClient::Emphasis::Quiet))
  {
    m_first += std::max<std::size_t>(shown, 1);
  }
  return tapped;
}

} // namespace GameApp
