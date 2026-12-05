#pragma once

#include "SimTime.h"
#include "Timeline.h"
#include "Ui.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

/// A division of a strip: hours with every sixth labelled on the day's strip, days with 6-hour
/// ticks on the fortnight's (the owner's answer 5).
struct StripTick
{
  double fraction = 0;
  bool major = false;
  std::wstring label; // a major tick's: "06:00" on the day's strip, "Tue" on the fortnight's
};

/// The divisions of a strip from _now for _length, on the clock the run shows: _startSinceMonday
/// is how long after midnight at the start of a Monday the run began (MvpPlan 3.2).
[[nodiscard]] std::vector<StripTick> StripTicks(CommonLogic::SimTime _now, CommonLogic::SimDuration _length,
                                                CommonLogic::SimDuration _startSinceMonday);

/// Moments that lie within a target's width of their neighbour merge into one mark with a count
/// (the owner's answer 5). Spans are never merged: each order has its own bar.
struct StripCluster
{
  std::vector<std::size_t> placements; // indices into the placements, left to right
  float xPixels = 0.0f;                // where the mark is drawn, from the strip's left edge
};

/// The moments among _placed, in clusters, left to right, on a strip _widthPixels wide.
[[nodiscard]] std::vector<StripCluster> ClusterMoments(std::span<const CommonLogic::StripPlacement> _placed,
                                                       std::span<const CommonLogic::TimelineItem> _items, float _widthPixels,
                                                       float _targetPixels);

/// The shape a kind of item is drawn with on the strips and in What's coming's list (Interface.md 7):
/// an arrow for an arrival or an order under way, a square for a completion, a shield where standing
/// orders act, a disc for a report due, a triangle for an overdue one, and a diamond for the last
/// moment to decide or to change.
[[nodiscard]] NeuronClient::Glyph KindGlyph(const CommonLogic::TimelineItem& _item) noexcept;

/// "no word since 14:00" (the owner's answer 6).
[[nodiscard]] std::wstring NoWordSinceText(CommonLogic::SimTime _noWordSince, CommonLogic::SimDuration _startSinceMonday);

/// One line for an item, as the chooser lists it.
[[nodiscard]] std::wstring ItemText(const CommonLogic::TimelineItem& _item, CommonLogic::SimDuration _startSinceMonday);

/// One of the timeline's strips, drawn with the interface kit (MvpPlan 3.10, S5.3): a lane of moments
/// above, one bar per order in flight beneath it, and the divisions along the bottom. A known
/// moment is a filled mark and an estimated one a hollow outline. An overdue report is pinned at
/// the left edge with "no word since". A mark that stands for several items opens a chooser.
class TimelineStrip
{
public:
  /// The height a strip of _items from _now for _length needs, so that every order in flight has its
  /// bar (ADR-018).
  [[nodiscard]] static float HeightFor(const NeuronClient::Ui& _ui, std::span<const CommonLogic::TimelineItem> _items,
                                       CommonLogic::SimTime _now, CommonLogic::SimDuration _length);

  /// Draws the strip of _items from _now for _length in _area. Returns the item the player chose,
  /// by its index in _items: a tap on a single mark or a bar, or a row of the chooser.
  [[nodiscard]] std::optional<std::size_t> Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::string_view _name,
                                                std::span<const CommonLogic::TimelineItem> _items, CommonLogic::SimTime _now,
                                                CommonLogic::SimDuration _length, CommonLogic::SimDuration _startSinceMonday);

private:
  std::vector<std::size_t> m_chooser; // the items of the mark that was opened; empty when none is
  NeuronClient::Ui::ListState m_chooserList;
};

} // namespace GameApp
