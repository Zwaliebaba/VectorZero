#include "pch.h"

#include "GroundSheet.h"

#include "BaseArt.h"
#include "SeatText.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Color;
using NeuronClient::Point;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;
constexpr double BUTTON_WIDTH_MILLIMETERS = 20.0;
constexpr float FIELD_SHARE = 0.07f;         // a field's mark, of the disc's radius
constexpr float FIELD_SHARE_AT_MOST = 0.12f; // fields lie 0.4 of the radius apart at the least (D391)
constexpr float ORE_PATCH_LEAST = 1.5f;      // the ore's patch, of the field's mark, where poorest
constexpr float ORE_PATCH_MORE = 1.2f;       // and what it gains up to the richest
constexpr float ICE_PATCH_LEAST = 0.7f;      // the ice's, the same, at the field's upper right
constexpr float ICE_PATCH_MORE = 0.6f;
constexpr float GLOW_BEYOND_PATCH = 1.5f; // a patch's glow, of the patch
constexpr float WORKS_RING_SHARE = 1.35f; // a works' ring, of the field's mark
constexpr float FOOT_RING_SHARE = 1.75f;  // the foot's outer ring
constexpr float SELECTED_RING_SHARE = 2.1f;
constexpr std::int32_t DOTS_ON_A_RING = 18; // an unread field's dotted ring
constexpr double READING_FADE_DAYS = 3.0;   // a reading's glow halves over its first three days, and holds there
constexpr float SURFACE_SHADE = 0.45f;      // how bright the body's ground is drawn under the marks
constexpr float SURFACE_DIM = 0.62f;        // and the dark laid over it, so that the glows read
constexpr float LIGHT_RIGHT = -0.3f;        // the ground lit from the upper left, nearly from the viewer
constexpr float LIGHT_UP = 0.35f;
constexpr float LIGHT_TOWARD = 0.89f;
constexpr Color ORE = {0.86f, 0.47f, 0.24f, 1.0f}; // rust: ore on the ground
constexpr Color ICE = {0.55f, 0.86f, 0.96f, 1.0f}; // pale cyan: ice on the ground
constexpr std::wstring_view KEY =
  L"Ore glows rust and ice cyan, brighter where richer and dimmer as the reading ages. A field not read is dark. "
  L"Dotted lines carry the power from the foot.";
constexpr std::wstring_view SHORT_KEY = L"Ore glows rust and ice cyan, brighter where richer. A field not read is dark.";
constexpr std::wstring_view TINY_KEY = L"Rust: ore · cyan: ice · dotted: not read";

[[nodiscard]] TextStyle Bold(const NeuronClient::Ui& _ui)
{
  TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.singleLine = true;
  return style;
}

/// How strong a richness is drawn: dim where poor, bright where rich, by the words of Array 1 (D379).
[[nodiscard]] float Strength(std::int32_t _thousandths)
{
  switch (CommonLogic::ReadingWordOf(_thousandths))
  {
  case CommonLogic::ReadingWord::Poor:
    return 0.3f;
  case CommonLogic::ReadingWord::Fair:
    return 0.6f;
  case CommonLogic::ReadingWord::Rich:
    return 0.95f;
  }
  return 0.3f;
}

/// How much of its glow a reading keeps at its age: all when new, half from READING_FADE_DAYS on.
[[nodiscard]] float Freshness(const CommonLogic::FieldReading& _reading, CommonLogic::SimTime _now)
{
  const double days = _reading.taken < _now ? (_now - _reading.taken).InDays() : 0.0;
  return 1.0f - 0.5f * static_cast<float>(std::min(1.0, days / READING_FADE_DAYS));
}

/// A line of dots from _from to _to, _gap apart.
void DottedLine(NeuronClient::DrawList& _draw, Point _from, Point _to, float _dot, float _gap, Color _color)
{
  const float dx = _to.x - _from.x;
  const float dy = _to.y - _from.y;
  const float length = std::hypot(dx, dy);
  const auto count = static_cast<std::int32_t>(length / std::max(1.0f, _gap));
  for (std::int32_t index = 0; index <= count; ++index)
  {
    const float share = count == 0 ? 0.0f : static_cast<float>(index) / static_cast<float>(count);
    _draw.FillCircle({_from.x + dx * share, _from.y + dy * share}, _dot, _color);
  }
}

/// A ring of dots about _center.
void DottedRing(NeuronClient::DrawList& _draw, Point _center, float _radius, float _dot, Color _color)
{
  constexpr float TURN = 6.2831853f;
  for (std::int32_t index = 0; index < DOTS_ON_A_RING; ++index)
  {
    const float angle = TURN * static_cast<float>(index) / static_cast<float>(DOTS_ON_A_RING);
    _draw.FillCircle({_center.x + _radius * std::cos(angle), _center.y + _radius * std::sin(angle)}, _dot, _color);
  }
}

[[nodiscard]] std::wstring_view WordText(std::int32_t _thousandths)
{
  switch (CommonLogic::ReadingWordOf(_thousandths))
  {
  case CommonLogic::ReadingWord::Poor:
    return L"poor";
  case CommonLogic::ReadingWord::Fair:
    return L"fair";
  case CommonLogic::ReadingWord::Rich:
    return L"rich";
  }
  return L"poor";
}

[[nodiscard]] std::wstring_view Article(ModuleKind _kind)
{
  return _kind == ModuleKind::IceWorks ? L"an" : L"a";
}

/// Its run's state: under way while its run has time left, idle once it has run out or before one is set.
[[nodiscard]] bool Running(const GroundWorks& _works, CommonLogic::SimTime _now)
{
  return _works.run != CommonLogic::NO_RUN && _works.runUntil.has_value() && *_works.runUntil > _now;
}

/// The colour of a works' ring: amber while its first level is queued, blue-grey while it moves, green
/// while its run has time left, and red once it has run out or before one is set.
[[nodiscard]] Color WorksColor(const NeuronClient::Theme& _theme, const GroundWorks& _works, CommonLogic::SimTime _now)
{
  if (_works.level == 0)
  {
    return _theme.needs;
  }
  if (_works.moving)
  {
    return _theme.motion;
  }
  return Running(_works, _now) ? _theme.positive : _theme.warning;
}

[[nodiscard]] std::wstring_view ButtonText(GroundActionKind _kind)
{
  switch (_kind)
  {
  case GroundActionKind::Prospect:
    return L"Look";
  case GroundActionKind::Build:
    return L"Build";
  case GroundActionKind::MoveWorks:
  case GroundActionKind::MoveFoot:
    return L"Move";
  case GroundActionKind::SetRun:
    return L"Set";
  }
  return L"Do";
}

/// The rows of a field's actions: each its own, but for the runs, which share one.
struct ActionRow
{
  std::vector<const GroundAction*> actions;
};

[[nodiscard]] std::vector<ActionRow> RowsOf(const GroundField& _field)
{
  std::vector<ActionRow> rows;
  ActionRow runs;
  for (const GroundAction& action : _field.actions)
  {
    if (action.kind == GroundActionKind::SetRun)
    {
      runs.actions.push_back(&action);
    }
    else
    {
      rows.push_back({{&action}});
    }
  }
  if (!runs.actions.empty())
  {
    // The run first: on a field with a works it is what is set most often.
    rows.insert(rows.begin(), runs);
  }
  return rows;
}

/// A run's chip, as it reads in a row of five: "½ day", "1 day", "2 days", "4 days", "1 week", or where those do
/// not fit, "½ d", "1 d", "2 d", "4 d", "1 wk".
[[nodiscard]] std::wstring RunChipText(std::int32_t _run, bool _short)
{
  constexpr std::wstring_view LONG_NAMES[] = {L"½ day", L"1 day", L"2 days", L"4 days", L"1 week"};
  constexpr std::wstring_view SHORT_NAMES[] = {L"½ d", L"1 d", L"2 d", L"4 d", L"1 wk"};
  const auto& names = _short ? SHORT_NAMES : LONG_NAMES;
  return _run >= 0 && _run < static_cast<std::int32_t>(std::size(names)) ? std::wstring(names[static_cast<std::size_t>(_run)])
                                                                         : RunName(_run);
}

} // namespace

std::wstring GroundHeadText(const GroundView& _ground)
{
  const std::wstring power = std::format(L"Power {} of {}", UnitsText(_ground.powerUsedTenths), UnitsText(_ground.powerHeldTenths));
  if (_ground.arrayLevel <= 0)
  {
    return L"No Array · " + power;
  }
  return std::format(L"Looks {} of {} · {} a day · {}", _ground.looksHeld, _ground.looksAtMost, _ground.looksPerDay, power);
}

std::wstring FieldReadingText(const GroundField& _field, CommonLogic::SimTime _now)
{
  if (!_field.reading.has_value())
  {
    return L"Not read";
  }
  const CommonLogic::FieldReading& reading = *_field.reading;
  const std::wstring age = reading.taken < _now ? L"read " + DurationText(_now - reading.taken) + L" ago" : std::wstring(L"read now");
  if (reading.figure)
  {
    return std::format(L"Ore {}% · Ice {}% · {}", (reading.oreThousandths + 5) / 10, (reading.iceThousandths + 5) / 10, age);
  }
  return std::format(L"Ore {} · Ice {} · {}", WordText(reading.oreThousandths), WordText(reading.iceThousandths), age);
}

std::wstring FieldWorksText(const GroundField& _field, const BaseSnapshot& _base)
{
  std::wstring text;
  if (_field.works.has_value())
  {
    const GroundWorks& works = *_field.works;
    text = std::format(L"{}{} on site {}", ModuleLabel(works.kind), works.level > 0 ? std::format(L" {}", works.level) : std::wstring(),
                       works.site + 1);
    if (works.level == 0)
    {
      text += L", queued";
    }
    else if (works.moving)
    {
      text += L" · on the move";
    }
    else if (works.runUntil.has_value() && Running(works, _base.now))
    {
      text += std::format(L" · runs to {}", ClockText(*works.runUntil, _base.now, _base.startSinceMonday));
    }
    else
    {
      text += works.run == CommonLogic::NO_RUN ? L" · no run set" : L" · its run has ended";
    }
    text += std::format(L" · draws {}", UnitsText(works.drawTenths));
  }
  if (_field.foot)
  {
    text += text.empty() ? L"The foot stands here" : L" · the foot stands here";
  }
  return text;
}

std::wstring GroundActionName(const GroundAction& _action)
{
  switch (_action.kind)
  {
  case GroundActionKind::Prospect:
    return L"Prospect";
  case GroundActionKind::Build:
    return std::format(L"Build {} {}", Article(_action.module), ModuleLabel(_action.module));
  case GroundActionKind::MoveWorks:
    return std::format(L"Move the {} on site {} here", ModuleLabel(_action.module), _action.site + 1);
  case GroundActionKind::MoveFoot:
    return L"Move the foot here";
  case GroundActionKind::SetRun:
    return L"Run " + RunName(_action.run);
  }
  return {};
}

std::wstring GroundActionText(const GroundAction& _action)
{
  const auto goods = [&]
  {
    std::wstring text = UnitsText(_action.cost.materialsTenths) + L" materials";
    if (_action.cost.propellantTenths > 0)
    {
      text += L", " + UnitsText(_action.cost.propellantTenths) + L" propellant";
    }
    return text;
  };
  switch (_action.kind)
  {
  case GroundActionKind::Prospect:
    return L"A look of the Array reads its ore and its ice.";
  case GroundActionKind::Build:
    return std::format(L"{} · {} · draws {}", goods(), DurationText(_action.duration), UnitsText(_action.drawTenths));
  case GroundActionKind::MoveWorks:
    return std::format(L"{}, making nothing · draws {}", DurationText(_action.duration), UnitsText(_action.drawTenths));
  case GroundActionKind::MoveFoot:
    return std::format(L"{} · {}, every works stopped · all draw {}", goods(), DurationText(_action.duration),
                       UnitsText(_action.drawTenths));
  case GroundActionKind::SetRun:
    return std::format(L"Makes {}% of its rate for {}", (_action.rateThousandths + 5) / 10, DurationText(_action.duration));
  }
  return {};
}

void GroundSheet::KeepField(const GroundView& _ground) noexcept
{
  if (!m_field.has_value() || *m_field < 0 || *m_field >= static_cast<std::int32_t>(_ground.fields.size()))
  {
    const auto foot = std::ranges::find(_ground.fields, true, &GroundField::foot);
    m_field = foot != _ground.fields.end() ? foot->index : 0;
    m_firstAction = 0;
  }
}

void GroundSheet::ShowSurface(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const GroundView& _ground)
{
  KeepField(_ground);
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const float stroke = std::max(1.0f, _ui.Pixels(0.35));
  const TextStyle bold = Bold(_ui);
  const TextStyle body = _ui.Body();
  const float lineHeight = _ui.Measure(L"0", bold, _area.Width()).height;
  // The whole key where it takes two lines at most, else the short one; where the disc is tight, one line.
  const bool tight = _area.Height() < _area.Width() * 0.8f;
  const auto fits = [&](std::wstring_view _words, float _lines)
  { return _ui.Measure(_words, body, _area.Width()).height <= lineHeight * _lines; };
  const std::wstring_view words = tight ? TINY_KEY : fits(KEY, 2.5f) ? KEY : SHORT_KEY;
  const float key = _ui.Measure(words, body, _area.Width()).height;

  // The disc: the body's ground from above, the fields where they lie in thousandths of its radius.
  const float side = std::max(0.0f, std::min(_area.Width(), _area.Height() - key - spacing * 0.5f));
  const float radius = side * 0.5f;
  const Point center = {_area.Center().x, _area.top + radius};
  const float field = std::min(radius * FIELD_SHARE_AT_MOST, std::max(radius * FIELD_SHARE, lineHeight * 0.6f));
  const float reach = std::max(0.0f, radius - field * SELECTED_RING_SHARE);
  const auto at = [&](const CommonLogic::FieldPlace& _place)
  { return Point{center.x + static_cast<float>(_place.x) / 1000.0f * reach, center.y - static_cast<float>(_place.y) / 1000.0f * reach}; };
  const SurfaceLook look = SurfaceFor(_base.place);
  draw.FillSurface(center, radius, look.palette, look.seed, Color{SURFACE_SHADE, SURFACE_SHADE, SURFACE_SHADE, 1.0f}, LIGHT_RIGHT, LIGHT_UP,
                   LIGHT_TOWARD);
  draw.FillCircle(center, radius, theme.background.WithAlpha(SURFACE_DIM));
  draw.StrokeCircle(center, radius, stroke, theme.accent.WithAlpha(0.45f));

  // What a reading found: ore over the field and ice at its upper right, each the wider and brighter the
  // richer, and both dimmer as the reading ages.
  for (const GroundField& each : _ground.fields)
  {
    if (each.reading.has_value())
    {
      const Point point = at(each.place);
      const float fresh = Freshness(*each.reading, _base.now);
      const float ore = Strength(each.reading->oreThousandths);
      const float ice = Strength(each.reading->iceThousandths);
      // Each a translucent patch with a rim, in a soft glow.
      const auto patch = [&](Point _at, float _radius, float _strength, Color _color)
      {
        draw.FillGlow(_at, _radius * GLOW_BEYOND_PATCH, _color.WithAlpha((0.4f + 0.5f * _strength) * fresh));
        draw.FillCircle(_at, _radius, _color.WithAlpha((0.14f + 0.26f * _strength) * fresh));
        draw.StrokeCircle(_at, _radius, stroke, _color.WithAlpha((0.35f + 0.5f * _strength) * fresh));
      };
      // A patch keeps within half the least distance between fields, so that a phone's small disc stays legible.
      const float most = reach * 0.2f;
      const float oreRadius = std::min(most, field * (ORE_PATCH_LEAST + ORE_PATCH_MORE * ore));
      patch(point, oreRadius, ore, ORE);
      const float iceRadius = std::min(most * 0.5f, field * (ICE_PATCH_LEAST + ICE_PATCH_MORE * ice));
      const float out = oreRadius * 0.72f;
      patch({point.x + out, point.y - out}, iceRadius, ice, ICE);
    }
  }

  // The power runs from the foot to each works, in dots: the longer the line, the more it draws (D384).
  const auto foot = std::ranges::find(_ground.fields, true, &GroundField::foot);
  if (foot != _ground.fields.end())
  {
    for (const GroundField& each : _ground.fields)
    {
      if (each.works.has_value() && !each.foot)
      {
        const Color ink = each.works->moving || _ground.footMoving ? theme.motion : theme.accent;
        DottedLine(draw, at(foot->place), at(each.place), stroke * 0.9f, stroke * 4.0f, ink.WithAlpha(0.9f));
      }
    }
  }

  TextStyle number = bold;
  number.align = NeuronClient::TextAlign::Center;
  for (const GroundField& each : _ground.fields)
  {
    const Point point = at(each.place);
    // Each field a node: dark, ringed in dots until it is read.
    draw.FillCircle(point, field, theme.background.WithAlpha(each.reading.has_value() ? 0.7f : 0.55f));
    if (each.reading.has_value())
    {
      draw.StrokeCircle(point, field, stroke, theme.text.WithAlpha(0.75f));
    }
    else
    {
      DottedRing(draw, point, field, stroke * 0.7f, theme.mutedText.WithAlpha(0.8f));
    }
    if (each.works.has_value())
    {
      draw.StrokeCircle(point, field * WORKS_RING_SHARE, stroke * 2.5f, WorksColor(theme, *each.works, _base.now));
      const float glyph = field * 0.8f;
      const Rect mark = {point.x + field * 0.7f, point.y + field * 0.5f, point.x + field * 0.7f + glyph, point.y + field * 0.5f + glyph};
      draw.FillCircle(mark.Center(), glyph * 0.7f, theme.background.WithAlpha(0.85f));
      _ui.DrawGlyph(each.works->kind == ModuleKind::IceWorks ? NeuronClient::Glyph::Diamond : NeuronClient::Glyph::Square, mark,
                    theme.text);
    }
    if (each.foot)
    {
      const Color ink = _ground.footMoving ? theme.motion : theme.accent;
      draw.StrokeCircle(point, field * WORKS_RING_SHARE, stroke * 2.5f, ink);
      draw.StrokeCircle(point, field * FOOT_RING_SHARE, stroke, ink.WithAlpha(0.7f));
      const float glyph = field * 0.9f;
      const Rect mark = {point.x - glyph * 0.5f, point.y - field * FOOT_RING_SHARE - glyph, point.x + glyph * 0.5f,
                         point.y - field * FOOT_RING_SHARE};
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle, mark, ink);
    }
    if (m_field == each.index)
    {
      draw.StrokeCircle(point, field * SELECTED_RING_SHARE, stroke * 2.0f, theme.focus);
    }
    const float half = std::max(field, lineHeight * 0.8f);
    const Rect box = {point.x - half, point.y - lineHeight * 0.5f, point.x + half, point.y + lineHeight * 0.5f};
    _ui.LabelLine(box, std::to_wstring(each.index + 1), number, each.reading.has_value() ? theme.text : theme.mutedText);
    const float hit = std::max(field * 2.0f, target) * 0.5f;
    if (_ui.Area(NeuronClient::MakeId("ground-field", static_cast<std::uint32_t>(each.index)),
                 {point.x - hit, point.y - hit, point.x + hit, point.y + hit}))
    {
      Select(each.index);
    }
  }
  TextStyle centered = body;
  centered.align = NeuronClient::TextAlign::Center;
  _ui.Label({_area.left, _area.top + side + spacing * 0.5f, _area.right, _area.bottom}, words, centered, theme.mutedText);
}

GroundSheetResult GroundSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const GroundView& _ground,
                                    bool _withSurface)
{
  GroundSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("ground-sheet"), _area, theme.panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const float stroke = std::max(1.0f, _ui.Pixels(0.35));
  const Rect inner = _area.Inflated(-padding);
  const TextStyle bold = Bold(_ui);
  const TextStyle body = _ui.Body();
  const float lineHeight = _ui.Measure(L"0", bold, inner.Width()).height;
  const float buttonWidth = std::min(inner.Width() * 0.3f, _ui.Pixels(BUTTON_WIDTH_MILLIMETERS));
  float y = inner.top;

  y += _ui.Label({inner.left, y, inner.right - target - spacing, inner.bottom}, L"Ground", _ui.Heading(), theme.text);
  y += _ui.Label({inner.left, y, inner.right, inner.bottom}, GroundHeadText(_ground), body, theme.text);
  y += spacing * 0.5f;

  KeepField(_ground);
  if (_withSurface)
  {
    // What is left once the field's lines, a run's chips and the pager have their room, but never less than half the
    // width.
    const float room = inner.bottom - y - (lineHeight * 5.0f + target * 2.0f + spacing * 2.5f);
    const float height = std::max(0.0f, std::min(inner.Width() + lineHeight * 3.0f, std::max(room, inner.Width() * 0.5f)));
    ShowSurface(_ui, {inner.left, y, inner.right, y + height}, _base, _ground);
    y += height + spacing * 0.5f;
  }

  // The field: its reading and its age, what stands on it, and what can be done there.
  const GroundField* shown = nullptr;
  for (const GroundField& each : _ground.fields)
  {
    shown = each.index == m_field ? &each : shown;
  }
  if (shown != nullptr)
  {
    // Beside them, the way to its works' next level, or to the build queued on its site (D440).
    const float headTop = y;
    const bool works = shown->works.has_value() && shown->works->site >= 0;
    const float headRight = works ? inner.right - buttonWidth - spacing : inner.right;
    _ui.LabelLine({inner.left, y, headRight, y + lineHeight}, std::format(L"Field {}", shown->index + 1), bold, theme.text);
    y += lineHeight;
    y += _ui.Label({inner.left, y, headRight, inner.bottom}, FieldReadingText(*shown, _base.now), body, theme.text);
    if (works)
    {
      const auto site = static_cast<std::uint32_t>(shown->works->site);
      if (_ui.Button(NeuronClient::MakeId("ground-works", site), {inner.right - buttonWidth, headTop, inner.right, headTop + target},
                     _base.QueuedOn(site) != nullptr ? L"Build" : L"Upgrade", NeuronClient::Emphasis::Secondary))
      {
        result.works = site;
      }
      y = std::max(y, headTop + target);
    }
    const std::wstring worksText = FieldWorksText(*shown, _base);
    if (!worksText.empty())
    {
      y += _ui.Label({inner.left, y, inner.right, inner.bottom}, worksText, body, theme.mutedText);
    }
    y += spacing * 0.5f;

    const std::vector<ActionRow> rows = RowsOf(*shown);
    const float textWidth = inner.Width() - buttonWidth - spacing;
    const auto refusalOf = [&](const ActionRow& _row) -> std::optional<std::wstring>
    {
      // Of the runs, the first refused says why; one alone says its own.
      for (const GroundAction* action : _row.actions)
      {
        if (!action->Allowed())
        {
          return GroundRefusalText(*action, _base);
        }
      }
      return std::nullopt;
    };
    // The runs' chips in one row where their names fit, else where their short names do, else in rows of three.
    const auto fitsInRow = [&](const ActionRow& _row, bool _short)
    {
      const std::size_t count = _row.actions.size();
      float widest = 0.0f;
      for (const GroundAction* action : _row.actions)
      {
        widest = std::max(widest, _ui.Measure(RunChipText(action->run, _short), body, inner.Width()).width + spacing);
      }
      return (inner.Width() - spacing * static_cast<float>(count - 1)) / static_cast<float>(count) >= widest;
    };
    const auto shortOf = [&](const ActionRow& _row) { return !fitsInRow(_row, false) && fitsInRow(_row, true); };
    const auto columnsOf = [&](const ActionRow& _row)
    {
      const std::size_t count = _row.actions.size();
      return fitsInRow(_row, shortOf(_row)) ? count : (count + 1) / 2;
    };
    const auto chipRowsOf = [&](const ActionRow& _row)
    {
      const std::size_t columns = columnsOf(_row);
      return (_row.actions.size() + columns - 1) / columns;
    };
    const auto heightOf = [&](const ActionRow& _row)
    {
      const GroundAction& first = *_row.actions.front();
      float height = lineHeight;
      if (first.kind == GroundActionKind::SetRun)
      {
        const float chipRows = static_cast<float>(chipRowsOf(_row));
        height += chipRows * target + (chipRows - 1.0f) * spacing * 0.5f;
      }
      else
      {
        height += _ui.Measure(GroundActionText(first), body, textWidth).height;
      }
      if (const std::optional<std::wstring> refusal = refusalOf(_row); refusal.has_value())
      {
        height += _ui.Measure(*refusal, body, inner.Width() - lineHeight).height;
      }
      return std::max(target, height) + spacing * 0.5f;
    };
    float all = 0.0f;
    for (const ActionRow& row : rows)
    {
      all += heightOf(row);
    }
    Rect page = {inner.left, y, inner.right, inner.bottom};
    std::optional<NeuronClient::FooterLayout> footer;
    if (all > page.Height())
    {
      footer = _ui.PinnedFooter(page, 1);
      page = footer->page;
    }
    m_firstAction = std::min(m_firstAction, rows.empty() ? std::size_t{0} : rows.size() - 1);
    std::size_t index = m_firstAction;
    for (; index < rows.size(); ++index)
    {
      const ActionRow& row = rows[index];
      const float height = heightOf(row);
      if (y + height > page.bottom && index > m_firstAction)
      {
        break;
      }
      const GroundAction& first = *row.actions.front();
      if (first.kind == GroundActionKind::SetRun)
      {
        // The run: five chips, the one set filled, each set by a tap where it may be.
        const std::int32_t current = shown->works.has_value() ? shown->works->run : CommonLogic::NO_RUN;
        _ui.LabelLine({page.left, y, page.right, y + lineHeight}, L"Run", bold, theme.text);
        y += lineHeight;
        const std::size_t count = row.actions.size();
        const std::size_t columns = columnsOf(row);
        const bool shortNames = shortOf(row);
        const float chip = (page.Width() - spacing * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        bool refused = false;
        for (std::size_t chipIndex = 0; chipIndex < count; ++chipIndex)
        {
          const GroundAction& action = *row.actions[chipIndex];
          const float left = page.left + static_cast<float>(chipIndex % columns) * (chip + spacing);
          const std::size_t chipRow = chipIndex / columns;
          const float top = y + static_cast<float>(chipRow) * (target + spacing * 0.5f);
          const Rect visual = {left, top, left + chip, top + target};
          const std::wstring label = RunChipText(action.run, shortNames);
          if (action.Allowed())
          {
            if (_ui.Button(NeuronClient::MakeId("ground-run", static_cast<std::uint32_t>(action.run)), visual, label,
                           action.run == current ? NeuronClient::Emphasis::Primary : NeuronClient::Emphasis::Secondary))
            {
              result.act = GroundChoice{shown->index, action};
            }
          }
          else
          {
            refused = true;
            TextStyle centered = body;
            centered.align = NeuronClient::TextAlign::Center;
            centered.singleLine = true;
            _ui.Draw().StrokeRect(visual, theme.mutedText.WithAlpha(0.4f), stroke, _ui.Pixels(0.8));
            _ui.LabelLine(visual, label, centered, action.run == current ? theme.text : theme.mutedText);
          }
        }
        const float chipRows = static_cast<float>(chipRowsOf(row));
        y += chipRows * target + (chipRows - 1.0f) * spacing * 0.5f;
        if (const std::optional<std::wstring> refusal = refusalOf(row); refusal.has_value() && refused)
        {
          y += _ui.Label({page.left + lineHeight, y, page.right, page.bottom}, *refusal, body, theme.mutedText);
        }
        y += spacing * 0.5f;
        continue;
      }

      const float top = y;
      const Color ink = first.Allowed() ? theme.text : theme.mutedText;
      const float right = first.Allowed() ? page.right - buttonWidth - spacing : page.right;
      _ui.LabelLine({page.left, y, right, y + lineHeight}, GroundActionName(first), bold, ink);
      y += lineHeight;
      y += _ui.Label({page.left, y, right, page.bottom}, GroundActionText(first), body, theme.mutedText);
      if (first.Allowed())
      {
        const std::uint32_t id = static_cast<std::uint32_t>(index) << 8U | static_cast<std::uint32_t>(first.kind);
        if (_ui.Button(NeuronClient::MakeId("ground-act", id), {page.right - buttonWidth, top, page.right, std::max(top + target, y)},
                       ButtonText(first.kind), NeuronClient::Emphasis::Secondary))
        {
          result.act = GroundChoice{shown->index, first};
        }
      }
      else if (const std::optional<std::wstring> refusal = refusalOf(row); refusal.has_value())
      {
        // Why not: a caution shape and the words, as a module's refusal is drawn.
        const float glyph = bold.emPixels;
        _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                      {page.left, y + (lineHeight - glyph) * 0.5f, page.left + glyph, y + (lineHeight + glyph) * 0.5f}, theme.needs);
        y += _ui.Label({page.left + lineHeight, y, page.right, page.bottom}, *refusal, body, theme.text);
      }
      y = std::max(y, top + target) + spacing * 0.5f;
    }

    if (footer.has_value())
    {
      const float width = (footer->footer.Width() - spacing) * 0.5f;
      const Rect earlier = {footer->footer.left, footer->footer.top, footer->footer.left + width, footer->footer.bottom};
      const Rect later = {earlier.right + spacing, footer->footer.top, footer->footer.right, footer->footer.bottom};
      if (m_firstAction > 0 &&
          _ui.Button(NeuronClient::MakeId("ground-sheet-earlier"), earlier, L"‹ Earlier", NeuronClient::Emphasis::Quiet))
      {
        m_firstAction = 0;
      }
      if (index < rows.size() && _ui.Button(NeuronClient::MakeId("ground-sheet-more"), later, L"More ›", NeuronClient::Emphasis::Quiet))
      {
        m_firstAction = index;
      }
    }
  }

  // The cross last, so that the keyboard reaches the fields and actions first.
  if (_ui.CloseButton(NeuronClient::MakeId("ground-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
