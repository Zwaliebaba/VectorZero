#pragma once

#include "SeatFeed.h"
#include "SimTime.h"
#include "Timeline.h"
#include "TimelineStrip.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

/// What a row of What's coming is drawn in: a colour of the kit's, so that the shape and the word
/// beside it carry the meaning and the colour only repeats it (Interface.md 4).
enum class ComingRole : std::uint8_t
{
  Plain,    // a report expected, a completion
  Needs,    // the last moment to decide or to change; unknown ships arriving
  Standing, // standing orders act
  Own,      // the player's own ships arriving
  Warning   // overdue
};

/// One row of What's coming's list (Interface.md 7).
struct ComingRow
{
  CommonLogic::SimTime at;
  bool there = false; // the time is a far place's clock
  bool overdue = false;
  NeuronClient::Glyph shape = NeuronClient::Glyph::Disc;
  ComingRole role = ComingRole::Plain;
  std::wstring text;
  std::optional<std::size_t> item; // the timeline item it stands for, which a mark on the strips selects
};

/// The rows of What's coming at _feed's time: what the seat expects to hear and has not heard, and
/// what is due to happen from _timeline (its arrivals, completions, act-by moments, and the last
/// moments to decide or to change), each as one sentence. Overdue rows come first, by when they were
/// due; then every row from now on in time order. What has passed and is not overdue is not listed,
/// and an order in flight is a bar on the strips, not a row.
[[nodiscard]] std::vector<ComingRow> ComingRows(const SeatFeed& _feed, std::span<const CommonLogic::TimelineItem> _timeline);

/// The heading a row falls under: "Overdue", "Today", "Tomorrow", a weekday for the rest of the
/// week, "{Weekday} next week", and "In {n} days" beyond that.
[[nodiscard]] std::wstring DayHeading(const ComingRow& _row, CommonLogic::SimTime _now);

/// What's coming (Interface.md 7): the two strips of the timeline over the list of what is expected
/// and due, in time order. It replaces the expected screen and the strips along the bottom of every
/// screen. On a phone one strip is shown at a time, with "24 h | 14 days" to switch.
class ComingScreen
{
public:
  /// Returns the timeline item of a row tapped in this frame, whose card the Briefing opens.
  std::optional<CommonLogic::TimelineItem> Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed);

  /// The row a mark on a strip selected, if any.
  [[nodiscard]] std::optional<std::size_t> Selected() const noexcept
  {
    return m_selected;
  }

private:
  TimelineStrip m_dayStrip;
  TimelineStrip m_fortnightStrip;
  std::size_t m_phoneStrip = 0; // 0: the next 24 hours, 1: the next 14 days
  std::size_t m_first = 0;      // the first row of the list on screen
  std::optional<std::size_t> m_selected;
};

} // namespace GameApp
