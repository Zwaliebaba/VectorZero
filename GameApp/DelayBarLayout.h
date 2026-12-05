#pragma once

#include "DelayBar.h"
#include "Geometry.h"
#include "SimTime.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

// The delay bar of Interface.md 5.5, laid out: where each mark, line of light, label and tick time
// goes in a rectangle, worked out from the model of CommonLogic::DelayBarModel and nothing else. It
// is a pure function of the model, the area and how wide a line of text is, so it is tested without
// a window (Interface.md 12.5); DelayBarView draws what it returns.

/// The named rows a label may take (Interface.md 5.5), from the top of the bar down. The there-lane
/// runs between the first two and the here-lane between the fourth and the ticks.
enum class DelayRow : std::uint8_t
{
  AboveThere,
  BelowThere,
  Caption,
  AboveHere,
  Ticks
};

/// How the bar is to be laid out.
struct DelayBarDesc
{
  NeuronClient::Rect area;       // the bar's width, and its top; its height is what the layout needs
  float lineHeightPixels = 0.0f; // one line of body text
  float markPixels = 0.0f;       // a mark's shape, across
  float gapPixels = 0.0f;        // between a mark and its label, and between labels
  bool keyed = false;            // on a phone: only "Now" and the tick times beside the bar, every other label in a key below it
};

/// A mark, at its place in its lane.
struct DelayBarMark
{
  CommonLogic::DelayMarkKind kind = CommonLogic::DelayMarkKind::Now;
  NeuronClient::Point at;
  NeuronClient::Rect visual;
  bool offScale = false; // drawn as an arrow at the right edge
};

/// A line of light, or the "now" line: the obstacles a label must not cross.
struct DelayBarLine
{
  CommonLogic::DelayMarkKind kind = CommonLogic::DelayMarkKind::Now;
  NeuronClient::Point from;
  NeuronClient::Point to;
  bool dashed = false;
};

struct DelayBarLabel
{
  CommonLogic::DelayMarkKind kind = CommonLogic::DelayMarkKind::Now;
  std::wstring text;
  NeuronClient::Rect rect;
  DelayRow row = DelayRow::AboveThere;
};

struct DelayBarTick
{
  float x = 0.0f;
  std::wstring text;
  std::optional<NeuronClient::Rect> rect; // none when it had no room, and was dropped
};

/// One line of the key under a keyed bar, led by its mark's shape.
struct DelayBarKeyLine
{
  CommonLogic::DelayMarkKind kind = CommonLogic::DelayMarkKind::Now;
  std::wstring text;
};

struct DelayBarLayout
{
  NeuronClient::Rect area; // the bar's area, as tall as its rows
  float thereY = 0.0f;
  float hereY = 0.0f;
  float plotLeft = 0.0f;
  float plotRight = 0.0f;
  std::optional<float> standingFromX; // the there-lane is standing orders' from here to the right
  std::optional<float> byToX;         // the decide-by or change-by bracket runs from now to here
  std::vector<DelayBarMark> marks;
  std::vector<DelayBarLine> lines;
  std::vector<DelayBarLabel> labels;
  std::vector<DelayBarTick> ticks;
  std::vector<DelayBarKeyLine> key;
  bool keyed = false; // the labels are in the key: on a phone, or wherever the bar is too narrow for them beside their marks

  /// The labels that had no room. A tick time with none is dropped; any other is a defect of the
  /// layout, and the bar's test fails on it (Interface.md 5.5).
  std::vector<CommonLogic::DelayMarkKind> unplaced;
};

/// How wide _text is on one line, in pixels.
using LineWidth = std::function<float(std::wstring_view)>;

/// The words of a mark's label, beside the bar: "standing orders act at 09:50".
[[nodiscard]] std::wstring DelayLabelText(const CommonLogic::DelayMark& _mark, CommonLogic::SimTime _now);

/// The bar of _bar laid out in _desc.area. Labels are placed in Interface.md 5.5's order, each in the
/// first free place among its rows, on either side of its mark: free of every label placed before
/// it, every mark and every line of light, and inside the area; beside the mark where any row has
/// room there, and otherwise as near it as a row allows. Tick times come last and are dropped where
/// there is no room. A full bar on which a label still has no room is laid out keyed instead.
[[nodiscard]] DelayBarLayout LayOutDelayBar(const CommonLogic::DelayBar& _bar, const DelayBarDesc& _desc, const LineWidth& _width);

} // namespace GameApp
