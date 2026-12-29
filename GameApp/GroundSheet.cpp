#include "pch.h"

#include "GroundSheet.h"

#include "BaseArt.h"
#include "GroundSurface.h"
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

constexpr double PADDING_MILLIMETERS = 2.5;
constexpr double CARD_WIDTH_MILLIMETERS = 66.0;
constexpr float CARD_SHARE_OF_WIDTH = 0.45f; // and never more of the ground than this, where the card stands beside a field
// The side panel of a wide screen (ADR-102): its width, no more of the screen than its share, and only where it is so tall.
constexpr double RAIL_MILLIMETERS = 76.0;
constexpr float RAIL_SHARE = 0.4f;
constexpr double RAIL_LEAST_HEIGHT_MILLIMETERS = 95.0;
constexpr float RAIL_ROW_SHARE = 1.35f;            // a row of its works, of the least a finger needs
constexpr float ROOM_FROM_TOP = 0.17f;             // the fields' room on a wide screen, below the mountains
constexpr double TAGS_FROM_TOP_MILLIMETERS = 15.0; // the tags' room, below the head
constexpr double TAGS_IN_MILLIMETERS = 3.0;        // and in from the edges
constexpr double TALL_ROOM_FROM_HEAD_MILLIMETERS = 5.0;
constexpr float TALL_ROOM_TO = 0.62f; // the same on a tall screen, down to where the card lies
constexpr std::size_t TILES_IN_A_ROW = 3;
constexpr std::wstring_view BACK_WORDS = L"‹ Station"; // the way back, by the name of what it goes back to
constexpr float TILE_HEIGHT_SHARE = 1.3f;              // a tile's height, of the least a finger needs

[[nodiscard]] TextStyle Bold(const NeuronClient::Ui& _ui)
{
  TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.singleLine = true;
  return style;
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

/// A look's sign: a glass.
void DrawLookSign(NeuronClient::DrawList& _draw, Point _center, float _size, Color _color)
{
  const float width = std::max(1.0f, _size * 0.09f);
  const Point glass = {_center.x - _size * 0.1f, _center.y - _size * 0.1f};
  _draw.StrokeCircle(glass, _size * 0.3f, width, _color);
  _draw.Line({glass.x + _size * 0.21f, glass.y + _size * 0.21f}, {_center.x + _size * 0.42f, _center.y + _size * 0.42f}, width * 1.4f,
             _color);
}

/// An arrow: up for a works' next level, and to the right for a move.
void DrawArrow(NeuronClient::DrawList& _draw, Point _center, float _size, Color _color, bool _up)
{
  const float width = std::max(1.0f, _size * 0.1f);
  const float half = _size * 0.4f;
  const auto at = [&](float _along, float _across)
  { return _up ? Point{_center.x + _across, _center.y - _along} : Point{_center.x + _along, _center.y + _across}; };
  _draw.Line(at(-half, 0.0f), at(half, 0.0f), width, _color);
  _draw.Line(at(half, 0.0f), at(half * 0.2f, half * 0.75f), width, _color);
  _draw.Line(at(half, 0.0f), at(half * 0.2f, -half * 0.75f), width, _color);
}

/// A tile of a field's card, by what it does. A tile of works to move holds the move of each.
struct Tile
{
  GroundTile kind = GroundTile::Look;
  std::vector<const GroundAction*> actions;

  [[nodiscard]] bool Allowed() const
  {
    return std::ranges::any_of(actions, &GroundAction::Allowed);
  }
};

[[nodiscard]] std::wstring_view TileText(GroundTile _tile)
{
  switch (_tile)
  {
  case GroundTile::Upgrade:
    return L"Upgrade";
  case GroundTile::Look:
    return L"Look";
  case GroundTile::Mine:
    return L"Mine";
  case GroundTile::IceWorks:
    return L"Ice works";
  case GroundTile::Move:
    return L"Move";
  case GroundTile::Foot:
    return L"Foot";
  }
  return {};
}

/// The word on the button that does what a tile says.
[[nodiscard]] std::wstring_view DoText(GroundTile _tile)
{
  switch (_tile)
  {
  case GroundTile::Upgrade:
    return L"Build it";
  case GroundTile::Mine:
  case GroundTile::IceWorks:
    return L"Build it here";
  case GroundTile::Look:
    return L"Look";
  case GroundTile::Move:
  case GroundTile::Foot:
    return L"Move it here";
  }
  return {};
}

void DrawTileSign(NeuronClient::DrawList& _draw, GroundTile _tile, Point _center, float _size, Color _color)
{
  switch (_tile)
  {
  case GroundTile::Upgrade:
    DrawArrow(_draw, _center, _size, _color, true);
    break;
  case GroundTile::Look:
    DrawLookSign(_draw, _center, _size, _color);
    break;
  case GroundTile::Mine:
    DrawModuleSign(_draw, ModuleKind::Mine, _center, _size, _color);
    break;
  case GroundTile::IceWorks:
    DrawModuleSign(_draw, ModuleKind::IceWorks, _center, _size, _color);
    break;
  case GroundTile::Move:
    DrawArrow(_draw, _center, _size, _color, false);
    break;
  case GroundTile::Foot:
    DrawFootSign(_draw, _center, _size, _color);
    break;
  }
}

/// The tiles of _field, but for its runs, which are chips of their own: a works' next level first.
[[nodiscard]] std::vector<Tile> TilesOf(const GroundField& _field, bool _upgrade)
{
  std::vector<Tile> tiles;
  if (_upgrade)
  {
    tiles.push_back({GroundTile::Upgrade, {}});
  }
  for (const GroundAction& action : _field.actions)
  {
    GroundTile kind = GroundTile::Look;
    switch (action.kind)
    {
    case GroundActionKind::Prospect:
      break;
    case GroundActionKind::Build:
      kind = action.module == ModuleKind::IceWorks ? GroundTile::IceWorks : GroundTile::Mine;
      break;
    case GroundActionKind::MoveWorks:
      kind = GroundTile::Move;
      break;
    case GroundActionKind::MoveFoot:
      kind = GroundTile::Foot;
      break;
    case GroundActionKind::SetRun:
      continue;
    }
    const auto same = std::ranges::find(tiles, kind, &Tile::kind);
    if (same != tiles.end())
    {
      same->actions.push_back(&action);
    }
    else
    {
      tiles.push_back({kind, {&action}});
    }
  }
  return tiles;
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
  const std::wstring power = std::format(L"Power {} / {}", UnitsText(_ground.powerUsedTenths), UnitsText(_ground.powerHeldTenths));
  if (_ground.arrayLevel <= 0)
  {
    return power + L" · No Array";
  }
  return std::format(L"{} · Looks {} / {}", power, _ground.looksHeld, _ground.looksAtMost);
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
    if (works.level == 0)
    {
      text = L"Queued";
    }
    else if (works.moving)
    {
      text = L"On the move";
    }
    else if (works.runUntil.has_value() && GroundWorksRunning(works, _base.now))
    {
      text = std::format(L"Runs to {}", ClockText(*works.runUntil, _base.now, _base.startSinceMonday));
    }
    else
    {
      text = works.run == CommonLogic::NO_RUN ? L"No run set" : L"Its run has ended";
    }
    text += std::format(L" · draws {}", UnitsText(works.drawTenths));
  }
  else if (_field.foot)
  {
    text = L"The foot stands here";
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

void GroundSheet::Select(std::int32_t _field) noexcept
{
  m_field = _field;
  m_tile.reset();
  m_moving.reset();
}

void GroundSheet::TouchFields(NeuronClient::Ui& _ui, const GroundAim& _aim, const GroundView& _ground)
{
  const float least = _ui.TargetPixels() * 0.5f;
  for (const GroundField& each : _ground.fields)
  {
    const Rect box = _aim.FieldBox(GroundPlace(each.place));
    const Point middle = box.Center();
    const float across = std::max(box.Width() * 0.5f, least);
    const float down = std::max(box.Height() * 0.5f, least);
    if (_ui.Area(NeuronClient::MakeId("ground-field", static_cast<std::uint32_t>(each.index)),
                 {middle.x - across, middle.y - down, middle.x + across, middle.y + down}))
    {
      Select(each.index);
    }
  }
}

void GroundSheet::ShowRail(NeuronClient::Ui& _ui, const Rect& _rail, const BaseSnapshot& _base, const GroundView& _ground,
                           const GroundField* _shown, const std::optional<SiteOffer>& _upgrade, GroundSheetResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const TextStyle bold = Bold(_ui);
  const float lineHeight = _ui.Measure(L"0", bold, _rail.Width()).height;
  _ui.Block(_rail);
  _ui.Plate(_rail);

  const float left = _rail.left + padding;
  const float right = _rail.right - padding;
  float y = _rail.top + padding;
  if (_shown != nullptr)
  {
    ShowCard(_ui, {.room = {_rail.left, _rail.top, _rail.right, _rail.bottom}, .panel = true}, _base, *_shown, _upgrade, _result);
    y = m_card.bottom;
    draw.FillRect({left, y, right, y + 1.0f}, theme.accent.WithAlpha(NeuronClient::HAIRLINE_ALPHA));
    y += spacing;
  }
  m_card = _rail; // a tap anywhere on it keeps the field picked

  TextStyle title = bold;
  title.trackingEms = NeuronClient::HEADING_TRACKING_EMS;
  TextStyle count = _ui.Body();
  count.align = NeuronClient::TextAlign::Trailing;
  count.singleLine = true;
  const auto heading = [&](std::wstring_view _name, const std::wstring& _count)
  {
    const Rect line = {left, y, right, y + lineHeight};
    static_cast<void>(_ui.LabelLine(line, _name, title, theme.accent));
    static_cast<void>(_ui.LabelLine(line, _count, count, theme.mutedText));
    y += lineHeight + spacing * 0.6f;
  };
  const float rowHeight = _ui.TargetPixels() * RAIL_ROW_SHARE;
  // A row for what stands on _field, which picks the field; the last that fit are left out on a panel too short for all.
  const auto row = [&](std::uint32_t _id, const GroundField& _field, std::optional<ModuleKind> _kind, const std::wstring& _name,
                       const std::wstring& _state, Color _color, float _left, bool _picked, bool _idle)
  {
    const Rect box = {left, y, right, y + rowHeight};
    if (box.bottom > _rail.bottom - padding)
    {
      return;
    }
    draw.FillRect(box, theme.panel.WithAlpha(NeuronClient::SURFACE_CARD_ALPHA), _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
    if (_picked)
    {
      draw.StrokeRect(box, theme.accent, 1.0f, _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
    }
    const float sign = rowHeight * 0.32f;
    const Point at = {box.left + padding * 0.8f + sign, box.Center().y};
    DrawGroundSign(_ui, _kind, at, sign, _color, _left);
    const float x = at.x + sign + padding;
    static_cast<void>(_ui.LabelLine({x, at.y - lineHeight, box.right - padding * 0.5f, at.y}, _name, bold, theme.text));
    static_cast<void>(
      _ui.LabelLine({x, at.y, box.right - padding * 0.5f, at.y + lineHeight}, _state, _ui.Body(), _idle ? theme.warning : theme.mutedText));
    if (_ui.Area(NeuronClient::MakeId("ground-row", _id), box))
    {
      Select(_field.index);
    }
    y += rowHeight + spacing * 0.5f;
  };

  const auto works = std::ranges::count_if(_ground.fields, [](const GroundField& _field) { return _field.works.has_value(); });
  const auto read = std::ranges::count_if(_ground.fields, [](const GroundField& _field) { return _field.reading.has_value(); });
  heading(L"WORKS", std::to_wstring(works));
  for (const GroundField& each : _ground.fields)
  {
    if (each.works.has_value())
    {
      const bool idle = each.works->level > 0 && !each.works->moving && !GroundWorksRunning(*each.works, _base.now);
      row(static_cast<std::uint32_t>(each.index), each, each.works->kind, GroundWorksName(*each.works), FieldWorksText(each, _base),
          GroundWorksColor(theme, *each.works, _base.now), GroundRunLeft(*each.works, _base.now), m_field == each.index, idle);
    }
  }
  if (const auto foot = std::ranges::find(_ground.fields, true, &GroundField::foot); foot != _ground.fields.end())
  {
    // Its ring is the power used, of what is held. Where it shares its field with works, their row is the one marked.
    const float used =
      _ground.powerHeldTenths > 0 ? static_cast<float>(_ground.powerUsedTenths) / static_cast<float>(_ground.powerHeldTenths) : 0.0f;
    row(static_cast<std::uint32_t>(_ground.fields.size()), *foot, std::nullopt, L"The foot",
        std::format(L"Power {} / {}", UnitsText(_ground.powerUsedTenths), UnitsText(_ground.powerHeldTenths)),
        _ground.footMoving ? theme.motion : theme.accent, std::clamp(used, 0.0f, 1.0f), m_field == foot->index && !foot->works.has_value(),
        false);
  }
  if (y + lineHeight <= _rail.bottom - padding)
  {
    y += spacing * 0.5f;
    heading(L"FIELDS READ", std::format(L"{} of {}", read, _ground.fields.size()));
  }
}

void GroundSheet::ShowCard(NeuronClient::Ui& _ui, const CardPlace& _place, const BaseSnapshot& _base, const GroundField& _field,
                           const std::optional<SiteOffer>& _upgrade, GroundSheetResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const Rect& room = _place.room;
  const std::optional<Point>& beside = _place.beside;
  const float clear = _place.clear;
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const float gap = spacing * 0.5f;
  const float target = _ui.TargetPixels();
  const TextStyle bold = Bold(_ui);
  const TextStyle body = _ui.Body();
  const float width = beside.has_value() ? std::min(_ui.Pixels(CARD_WIDTH_MILLIMETERS), room.Width() * CARD_SHARE_OF_WIDTH) : room.Width();
  const float inner = width - 2.0f * padding;
  const float lineHeight = _ui.Measure(L"0", bold, inner).height;

  const std::wstring head = _field.works.has_value() ? GroundWorksName(*_field.works) : std::format(L"Field {}", _field.index + 1);
  const std::wstring reading = FieldReadingText(_field, _base.now);
  const std::wstring state = FieldWorksText(_field, _base);

  // The works' runs, a row of chips, each with the share of its rate it makes.
  std::vector<const GroundAction*> runs;
  for (const GroundAction& action : _field.actions)
  {
    if (action.kind == GroundActionKind::SetRun)
    {
      runs.push_back(&action);
    }
  }
  const auto worksSite = _field.works.has_value() && _field.works->site >= 0
                           ? std::optional<std::uint32_t>{static_cast<std::uint32_t>(_field.works->site)}
                           : std::nullopt;
  const bool building = worksSite.has_value() && _base.QueuedOn(*worksSite) != nullptr;
  const std::vector<Tile> tiles = TilesOf(_field, building || _upgrade.has_value());

  // What a tile tapped says before it is done: what it costs and takes, or why it cannot be.
  const auto chosen = m_tile.has_value() ? std::ranges::find(tiles, *m_tile, &Tile::kind) : tiles.end();
  const GroundAction* action = nullptr;
  if (chosen != tiles.end() && chosen->actions.size() == 1)
  {
    action = chosen->actions.front();
  }
  else if (chosen != tiles.end() && m_moving.has_value())
  {
    const auto moved = std::ranges::find_if(chosen->actions, [this](const GroundAction* _each) { return _each->site == m_moving; });
    action = moved != chosen->actions.end() ? *moved : nullptr;
  }
  const bool picks = chosen != tiles.end() && chosen->actions.size() > 1;
  std::wstring says;
  std::optional<std::wstring> refusal;
  if (chosen != tiles.end() && chosen->kind == GroundTile::Upgrade && _upgrade.has_value())
  {
    says = std::format(L"{}: {} materials", ModuleLevelName(_upgrade->kind, _upgrade->level), UnitsText(_upgrade->cost.materialsTenths));
    if (_upgrade->cost.propellantTenths > 0)
    {
      says += std::format(L", {} propellant", UnitsText(_upgrade->cost.propellantTenths));
    }
    if (_upgrade->parts > 0)
    {
      says += std::format(L", {} {}", _upgrade->parts, _upgrade->parts == 1 ? L"part" : L"parts");
    }
    says += L" · " + DurationText(_upgrade->duration);
    refusal = _upgrade->Allowed() ? std::nullopt : std::optional<std::wstring>{RefusalText(*_upgrade, _base)};
  }
  else if (action != nullptr)
  {
    says = GroundActionText(*action);
    refusal = action->Allowed() ? std::nullopt : std::optional<std::wstring>{GroundRefusalText(*action, _base)};
  }

  // Its height, by what it holds.
  const float tileHeight = target * TILE_HEIGHT_SHARE;
  const std::size_t tileRows = (tiles.size() + TILES_IN_A_ROW - 1) / TILES_IN_A_ROW;
  float height = 2.0f * padding + lineHeight + _ui.Measure(reading, body, inner).height;
  height += state.empty() ? 0.0f : _ui.Measure(state, body, inner).height;
  height += runs.empty() ? 0.0f : gap + tileHeight;
  height += tiles.empty() ? 0.0f : gap + static_cast<float>(tileRows) * (tileHeight + gap) - gap;
  height += picks ? gap + target : 0.0f;
  if (!says.empty())
  {
    height += gap + _ui.Measure(says, body, inner).height;
    height += refusal.has_value() ? _ui.Measure(*refusal, body, inner - lineHeight).height : gap + target;
  }

  Rect card = {room.left, room.bottom - height, room.right, room.bottom};
  if (_place.panel)
  {
    card = {room.left, room.top, room.right, room.top + height};
  }
  if (beside.has_value())
  {
    // Beside its field, on the side away from the middle where it fits there, so that it covers the fewest others.
    const bool fitsRight = beside->x + clear + width <= room.right;
    const bool fitsLeft = beside->x - clear - width >= room.left;
    const bool right = beside->x >= room.Center().x ? fitsRight || !fitsLeft : !fitsLeft;
    const float left =
      std::clamp(right ? beside->x + clear : beside->x - clear - width, room.left, std::max(room.left, room.right - width));
    const float top = std::clamp(beside->y - height * 0.5f, room.top, std::max(room.top, room.bottom - height));
    card = {left, top, left + width, top + height};
  }
  const float corner = _ui.Pixels(1.2);
  m_card = card;
  if (!_place.panel)
  {
    _ui.Block(card);
    _ui.Plate(card, false, NeuronClient::SURFACE_SHEET_ALPHA);
  }

  const Rect in = card.Inflated(-padding);
  float y = in.top;
  _ui.LabelLine({in.left, y, in.right, y + lineHeight}, head, bold, theme.text);
  y += lineHeight;
  y += _ui.Label({in.left, y, in.right, in.bottom}, reading, body, theme.mutedText);
  if (!state.empty())
  {
    const bool idle =
      _field.works.has_value() && _field.works->level > 0 && !_field.works->moving && !GroundWorksRunning(*_field.works, _base.now);
    y += _ui.Label({in.left, y, in.right, in.bottom}, state, body, idle ? theme.warning : theme.mutedText);
  }

  TextStyle centered = body;
  centered.align = NeuronClient::TextAlign::Center;
  centered.singleLine = true;
  if (!runs.empty())
  {
    y += gap;
    const float chip = (inner - gap * static_cast<float>(runs.size() - 1)) / static_cast<float>(runs.size());
    const bool longNames = std::ranges::all_of(runs, [&](const GroundAction* _run)
                                               { return _ui.Measure(RunChipText(_run->run, false), body, inner).width + gap <= chip; });
    const std::int32_t current = _field.works.has_value() ? _field.works->run : CommonLogic::NO_RUN;
    for (std::size_t index = 0; index < runs.size(); ++index)
    {
      const GroundAction& run = *runs[index];
      const float left = in.left + static_cast<float>(index) * (chip + gap);
      const Rect visual = {left, y, left + chip, y + tileHeight};
      const bool set = run.run == current;
      if (run.Allowed() && _ui.Button(NeuronClient::MakeId("ground-run", static_cast<std::uint32_t>(run.run)), visual, L"",
                                      set ? NeuronClient::Emphasis::Chosen : NeuronClient::Emphasis::Secondary))
      {
        _result.act = GroundChoice{_field.index, run};
      }
      const Color ink = !run.Allowed() ? theme.mutedText : set ? theme.accentText : theme.text;
      const float middle = visual.Center().y;
      _ui.LabelLine({visual.left, middle - lineHeight, visual.right, middle}, RunChipText(run.run, !longNames), centered, ink);
      _ui.LabelLine({visual.left, middle, visual.right, middle + lineHeight}, std::format(L"{}%", (run.rateThousandths + 5) / 10), centered,
                    ink.WithAlpha(0.75f));
    }
    y += tileHeight;
  }

  if (!tiles.empty())
  {
    y += gap;
    const std::size_t columns = std::min(TILES_IN_A_ROW, tiles.size());
    const float side = (inner - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
    for (std::size_t index = 0; index < tiles.size(); ++index)
    {
      const Tile& tile = tiles[index];
      const float left = in.left + static_cast<float>(index % columns) * (side + gap);
      const std::size_t row = index / columns;
      const float top = y + static_cast<float>(row) * (tileHeight + gap);
      const Rect visual = {left, top, left + side, top + tileHeight};
      const bool upgrade = tile.kind == GroundTile::Upgrade;
      const bool allowed = upgrade ? building || (_upgrade.has_value() && _upgrade->Allowed()) : tile.Allowed();
      if (_ui.Button(NeuronClient::MakeId("ground-tile", static_cast<std::uint32_t>(tile.kind)), visual, L"",
                     allowed ? NeuronClient::Emphasis::Secondary : NeuronClient::Emphasis::Quiet))
      {
        if (upgrade && building)
        {
          _result.works = worksSite; // the build under way there is on the works' own sheet, where it can be canceled
        }
        else if (tile.kind == GroundTile::Look && allowed)
        {
          _result.act = GroundChoice{_field.index, *tile.actions.front()};
        }
        else
        {
          m_tile = m_tile == tile.kind ? std::nullopt : std::optional<GroundTile>{tile.kind};
          m_moving.reset();
        }
      }
      if (chosen != tiles.end() && chosen->kind == tile.kind)
      {
        draw.FillRect(visual, theme.accent.WithAlpha(0.22f), corner);
        draw.StrokeRect(visual, theme.accent, std::max(1.0f, _ui.Pixels(0.35)), corner);
      }
      const Color ink = allowed ? theme.text : theme.mutedText.WithAlpha(0.7f);
      const float sign = tileHeight - lineHeight - gap;
      DrawTileSign(draw, tile.kind, {visual.Center().x, visual.top + gap * 0.6f + sign * 0.5f}, sign * 0.85f, ink);
      _ui.LabelLine({visual.left, visual.bottom - lineHeight - gap * 0.4f, visual.right, visual.bottom - gap * 0.4f},
                    upgrade && building ? L"Building" : TileText(tile.kind), centered, ink);
    }
    y += static_cast<float>(tileRows) * (tileHeight + gap) - gap;
  }

  if (picks)
  {
    // Which works: a chip for each that may be moved here.
    y += gap;
    const auto count = static_cast<float>(chosen->actions.size());
    const float chip = (inner - gap * (count - 1.0f)) / count;
    float left = in.left;
    for (const GroundAction* move : chosen->actions)
    {
      if (_ui.Button(NeuronClient::MakeId("ground-move", static_cast<std::uint32_t>(move->site)), {left, y, left + chip, y + target},
                     ModuleLabel(move->module), action == move ? NeuronClient::Emphasis::Chosen : NeuronClient::Emphasis::Secondary))
      {
        m_moving = move->site;
      }
      left += chip + gap;
    }
    y += target;
  }

  if (!says.empty())
  {
    y += gap;
    y += _ui.Label({in.left, y, in.right, in.bottom}, says, body, theme.text);
    if (refusal.has_value())
    {
      // Why not: a caution shape and the words, as a module's refusal is drawn.
      const float glyph = bold.emPixels;
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {in.left, y + (lineHeight - glyph) * 0.5f, in.left + glyph, y + (lineHeight + glyph) * 0.5f}, theme.needs);
      static_cast<void>(_ui.Label({in.left + lineHeight, y, in.right, in.bottom}, *refusal, body, theme.text));
    }
    else
    {
      y += gap;
      if (_ui.Button(NeuronClient::MakeId("ground-do"), {in.left, y, in.right, y + target}, DoText(chosen->kind),
                     NeuronClient::Emphasis::Primary))
      {
        if (chosen->kind == GroundTile::Upgrade)
        {
          _result.upgrade = worksSite;
        }
        else if (action != nullptr)
        {
          _result.act = GroundChoice{_field.index, *action};
        }
        m_tile.reset();
        m_moving.reset();
      }
    }
  }
}

GroundSheetResult GroundSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const GroundView& _ground,
                                    const std::optional<SiteOffer>& _upgrade, const NeuronClient::ModelTable* _table)
{
  GroundSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const TextStyle bold = Bold(_ui);
  const Rect room = _area.Inflated(-spacing);
  if (m_field.has_value() && (*m_field < 0 || *m_field >= static_cast<std::int32_t>(_ground.fields.size())))
  {
    m_field.reset();
  }
  // A tap on bare ground puts the card away: one in the area that reached no control, outside the card.
  if (_ui.Activations() == 0 && std::ranges::any_of(_ui.Input(),
                                                    [&](const NeuronClient::InputEvent& _event) {
                                                      return _event.kind == NeuronClient::InputKind::Tap &&
                                                             _area.Contains(_event.position) && !m_card.Contains(_event.position);
                                                    }))
  {
    m_field.reset();
  }

  // On a wide screen the ground fills the area behind the side panel, its fields clear of the panel and of the mountains;
  // on a tall one they stand under the head, and the card lies along the bottom.
  const bool wide = _area.Width() >= _area.Height();
  const float headBottom = room.top + target;
  const bool railed = wide && _area.Height() >= _ui.Pixels(RAIL_LEAST_HEIGHT_MILLIMETERS);
  const float railWidth = railed ? std::min(_ui.Pixels(RAIL_MILLIMETERS), _area.Width() * RAIL_SHARE) : 0.0f;
  const Rect rail = {_area.right - railWidth, _area.top, _area.right, _area.bottom};
  const Rect fields = wide ? Rect{_area.left, _area.top + _area.Height() * ROOM_FROM_TOP, rail.left, _area.bottom}
                           : Rect{_area.left, headBottom + _ui.Pixels(TALL_ROOM_FROM_HEAD_MILLIMETERS), _area.right,
                                  _area.top + _area.Height() * TALL_ROOM_TO};
  GroundAim aim = AimGround(_area, fields, _ground.fields, SurfaceFor(_base.place).seed);
  if (!wide)
  {
    // The card along the bottom lifts the ground until the field it speaks of is clear of it.
    float lift = 0.0f;
    if (m_field.has_value() && m_card.Height() > 0.0f)
    {
      const Rect picked = aim.FieldBox(GroundPlace(_ground.fields[static_cast<std::size_t>(*m_field)].place));
      lift = std::max(0.0f, picked.bottom + spacing - m_card.top);
    }
    aim.area.top -=
      static_cast<std::int32_t>(std::round(_ui.Slide(NeuronClient::MakeId("ground-lift"), lift, NeuronClient::SHEET_MILLISECONDS)));
  }
  DrawGround(_ui, _area, aim, _base, _ground, _table, m_field);
  const float tagsIn = _ui.Pixels(TAGS_IN_MILLIMETERS);
  TouchFields(_ui, aim, _ground);
  if (const std::optional<std::int32_t> tapped = DrawGroundTags(
        _ui, {_area.left + tagsIn, _area.top + _ui.Pixels(TAGS_FROM_TOP_MILLIMETERS), rail.left - tagsIn, _area.bottom - tagsIn}, aim,
        _base, _ground, m_field);
      tapped.has_value())
  {
    Select(*tapped);
  }

  // The head, over the ground: the way back, and the power and the looks held.
  const std::wstring head = GroundHeadText(_ground);
  const float headWidth = _ui.Measure(head, bold, room.Width()).width;
  const float backWidth = _ui.Measure(BACK_WORDS, _ui.Body(), room.Width()).width + spacing * 2.0f;
  const Rect plate = {room.left, room.top, std::min(room.right, room.left + backWidth + headWidth + spacing * 2.5f), headBottom};
  _ui.Block(plate);
  _ui.Plate(plate);
  const Rect headArea = {plate.left + backWidth + spacing, plate.top, plate.right - spacing * 0.5f, plate.bottom};
  // On a phone the widest figures do not fit beside the button: they are drawn smaller rather than cut short.
  TextStyle headStyle = bold;
  headStyle.emPixels *= std::min(1.0f, headArea.Width() / (headWidth + 1.0f));
  const float lineHeight = _ui.Measure(L"0", headStyle, room.Width()).height;
  _ui.LabelLine({headArea.left, plate.Center().y - lineHeight * 0.5f, plate.right, plate.Center().y + lineHeight * 0.5f}, head, headStyle,
                theme.text);

  m_card = {};
  const GroundField* shown = nullptr;
  for (const GroundField& each : _ground.fields)
  {
    shown = each.index == m_field ? &each : shown;
  }
  if (railed)
  {
    ShowRail(_ui, rail, _base, _ground, shown, _upgrade, result);
  }
  else if (shown != nullptr)
  {
    const Rect box = aim.FieldBox(GroundPlace(shown->place));
    ShowCard(_ui,
             {.room = {room.left, headBottom + spacing * 0.5f, room.right, room.bottom},
              .beside = wide ? std::optional<Point>{box.Center()} : std::nullopt,
              .clear = box.Width() * 0.5f + spacing},
             _base, *shown, _upgrade, result);
  }

  // Last, so that the keyboard reaches the fields and the card first. Escape puts the card away, and then the ground.
  const bool back = _ui.Button(NeuronClient::MakeId("ground-sheet-close"), {plate.left, plate.top, plate.left + backWidth, plate.bottom},
                               BACK_WORDS, NeuronClient::Emphasis::Secondary);
  if (!back && m_field.has_value() && _ui.TakeEscape())
  {
    m_field.reset();
  }
  else if (back || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
