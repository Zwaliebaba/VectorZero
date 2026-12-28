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

constexpr double PADDING_MILLIMETERS = 2.5;
constexpr double CARD_WIDTH_MILLIMETERS = 66.0;
constexpr float CARD_SHARE_OF_WIDTH = 0.45f; // and never more of the ground than this, where the card stands beside a field
constexpr float DISC_SHARE = 0.96f;          // the disc the fields lie on, of the room for it
constexpr double DISC_RADIANS = 0.3;         // how far round the body the disc's edge lies, seen from straight above
constexpr double TALL_DISC_RADIANS = 0.2;    // on a tall screen, whose corners lie much farther out than the disc
constexpr double EYE_RADII = 6.0;            // from so high that the ground fills the screen to its corners
constexpr float SURFACE_SHADE = 0.34f;       // how bright the body's ground is drawn: dark, so that the marks glow on it
constexpr float LIGHT_RIGHT = -0.5f;         // the ground lit low from the upper left, so that its relief shows
constexpr float LIGHT_UP = 0.45f;
constexpr float LIGHT_TOWARD = 0.74f;
constexpr float FIELD_SHARE = 0.145f;          // a field's disc, of the ground's: fields lie 0.4 of its radius apart at the least (D391)
constexpr double WORKS_MILLIMETERS = 3.4;      // a works' icon, its ring's radius, at most
constexpr float WORKS_SHARE = 0.42f;           // and of its field's disc, where that is small
constexpr double LABEL_FROM_MILLIMETERS = 9.0; // a field's disc from this radius carries its works' name
constexpr std::int32_t FIELD_BANDS = 8;        // a read field's disc thickens to its edge in so many bands
constexpr std::int32_t DOTS_ON_A_RING = 36;    // an unread field's dotted ring
constexpr std::int32_t PIPS = 3;               // a good's pips on a field: one lit where poor, two where fair, three where rich
constexpr double READING_FADE_DAYS = 3.0;      // a reading's colour halves over its first three days, and holds there
constexpr std::size_t TILES_IN_A_ROW = 3;
constexpr float TILE_HEIGHT_SHARE = 1.3f;          // a tile's height, of the least a finger needs
constexpr Color ORE = {0.86f, 0.47f, 0.24f, 1.0f}; // rust: ore on the ground
constexpr Color ICE = {0.55f, 0.86f, 0.96f, 1.0f}; // pale cyan: ice on the ground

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

/// How many of its pips a richness lights.
[[nodiscard]] std::int32_t PipsOf(std::int32_t _thousandths)
{
  switch (CommonLogic::ReadingWordOf(_thousandths))
  {
  case CommonLogic::ReadingWord::Poor:
    return 1;
  case CommonLogic::ReadingWord::Fair:
    return 2;
  case CommonLogic::ReadingWord::Rich:
    return PIPS;
  }
  return 1;
}

/// The foot's sign: a mast on its base, with the light at its head.
void DrawFootSign(NeuronClient::DrawList& _draw, Point _center, float _size, Color _color)
{
  const float half = _size * 0.5f;
  const float width = std::max(1.0f, _size * 0.09f);
  const Point head = {_center.x, _center.y - half * 0.62f};
  _draw.Line(head, {_center.x - half * 0.5f, _center.y + half * 0.8f}, width, _color);
  _draw.Line(head, {_center.x + half * 0.5f, _center.y + half * 0.8f}, width, _color);
  _draw.Line({_center.x - half * 0.8f, _center.y + half * 0.8f}, {_center.x + half * 0.8f, _center.y + half * 0.8f}, width, _color);
  _draw.Line({_center.x - half * 0.27f, _center.y + half * 0.15f}, {_center.x + half * 0.27f, _center.y + half * 0.15f}, width, _color);
  _draw.FillCircle(head, _size * 0.13f, _color);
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

/// A works' name on the ground: "Mine 2", or "Mine" while its first level is queued.
[[nodiscard]] std::wstring WorksName(const GroundWorks& _works)
{
  return _works.level > 0 ? ModuleLevelName(_works.kind, _works.level) : std::wstring(ModuleLabel(_works.kind));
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
    else if (works.runUntil.has_value() && Running(works, _base.now))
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

void GroundSheet::ShowSurface(NeuronClient::Ui& _ui, const Rect& _area, Point _center, float _radius, const BaseSnapshot& _base,
                              const GroundView& _ground)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const float stroke = std::max(1.0f, _ui.Pixels(0.25));

  // The body's own ground, from straight above it: no edge in view, since it fills the area to its corners.
  const double round = _area.Width() >= _area.Height() ? DISC_RADIANS : TALL_DISC_RADIANS;
  const double edge = std::sin(round) / (EYE_RADII - std::cos(round));
  const Rect bounds = _ui.Bounds();
  NeuronClient::NearBodyView view;
  view.right = {1.0f, 0.0f, 0.0f};
  view.up = {0.0f, 0.0f, -1.0f};
  view.toward = {0.0f, 1.0f, 0.0f};
  view.axisOffsetPixels = {_center.x - bounds.Center().x, _center.y - bounds.Center().y};
  view.focalPixels = static_cast<float>(_radius / edge);
  view.distanceRadii = static_cast<float>(EYE_RADII);
  const SurfaceLook look = SurfaceFor(_base.place);
  draw.FillSurfaceNear(_area, view, look.palette, look.seed, Color{SURFACE_SHADE, SURFACE_SHADE, SURFACE_SHADE, 1.0f}, LIGHT_RIGHT,
                       LIGHT_UP, LIGHT_TOWARD);

  const float field = _radius * FIELD_SHARE;
  const float reach = std::max(0.0f, _radius - field);
  const auto at = [&](const CommonLogic::FieldPlace& _place)
  { return Point{_center.x + static_cast<float>(_place.x) / 1000.0f * reach, _center.y - static_cast<float>(_place.y) / 1000.0f * reach}; };
  const float works = std::min(_ui.Pixels(WORKS_MILLIMETERS), field * WORKS_SHARE);
  const bool named = field >= _ui.Pixels(LABEL_FROM_MILLIMETERS);

  // Each field a soft disc in the colour of the richer of its goods, the stronger the richer and paler as its reading
  // ages; one not read has no colour, only a dotted edge.
  for (const GroundField& each : _ground.fields)
  {
    const Point point = at(each.place);
    if (each.reading.has_value())
    {
      const float fresh = Freshness(*each.reading, _base.now);
      const bool ice = each.reading->iceThousandths > each.reading->oreThousandths;
      const float strength = Strength(std::max(each.reading->oreThousandths, each.reading->iceThousandths));
      const Color good = ice ? ICE : ORE;
      draw.FillGlow(point, field * 1.4f, good.WithAlpha((0.08f + 0.2f * strength) * fresh));
      draw.FillCircle(point, field, good.WithAlpha((0.07f + 0.1f * strength) * fresh));
      // Denser towards its edge, in bands, so that what stands in the middle reads.
      for (std::int32_t band = 0; band < FIELD_BANDS; ++band)
      {
        const float width = field * 0.5f / static_cast<float>(FIELD_BANDS);
        const float share = 1.0f - static_cast<float>(band) / static_cast<float>(FIELD_BANDS);
        draw.StrokeCircle(point, field - width * (static_cast<float>(band) + 0.5f), width,
                          good.WithAlpha((0.1f + 0.4f * strength) * fresh * share * share));
      }
    }
    else
    {
      draw.FillCircle(point, field, theme.text.WithAlpha(0.06f));
      DottedRing(draw, point, field, stroke * 0.9f, theme.text.WithAlpha(0.55f));
    }
  }

  // The power runs from the foot to each works, as a thread of light: the longer it is, the more the works draws (D384).
  const auto foot = std::ranges::find(_ground.fields, true, &GroundField::foot);
  Point footAt = _center;
  if (foot != _ground.fields.end())
  {
    footAt = at(foot->place);
    if (foot->works.has_value())
    {
      // Beside the works it shares its field with, towards the middle of the ground.
      footAt.x += footAt.x > _center.x ? -field * 0.95f : field * 0.95f;
    }
    for (const GroundField& each : _ground.fields)
    {
      if (each.works.has_value())
      {
        const Color ink = each.works->moving || _ground.footMoving ? theme.motion : theme.accent;
        const Point point = at(each.place);
        draw.Line(footAt, point, stroke * 8.0f, ink.WithAlpha(0.14f));
        draw.Line(footAt, point, stroke * 4.0f, ink.WithAlpha(0.3f));
        draw.Line(footAt, point, stroke * 1.4f, ink);
      }
    }
  }

  TextStyle label = Bold(_ui);
  label.align = NeuronClient::TextAlign::Center;
  const float lineHeight = _ui.Measure(L"0", label, _area.Width()).height;
  const auto icon = [&](Point _at, float _size, Color _ink)
  {
    draw.FillGlow(_at, _size * 1.7f, theme.background.WithAlpha(0.7f));
    draw.FillCircle(_at, _size, theme.background.WithAlpha(0.88f));
    draw.StrokeCircle(_at, _size, stroke * 1.6f, _ink.WithAlpha(0.45f));
  };
  for (const GroundField& each : _ground.fields)
  {
    const Point point = at(each.place);
    if (each.works.has_value())
    {
      const Color ink = WorksColor(theme, *each.works, _base.now);
      icon(point, works, ink);
      float left = 1.0f;
      if (Running(*each.works, _base.now) && each.works->run >= 0 && each.works->run < static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS))
      {
        // What is left of its run, round its ring.
        const double days = static_cast<double>(CommonLogic::RUN_MINUTES[static_cast<std::size_t>(each.works->run)]) / (24.0 * 60.0);
        left = std::clamp(static_cast<float>((each.works->runUntil.value_or(_base.now) - _base.now).InDays() / days), 0.0f, 1.0f);
      }
      DrawArc(draw, point, works, stroke * 2.6f, ink, left);
      DrawModuleSign(draw, each.works->kind, point, works * 1.05f, theme.text);
      if (named)
      {
        const Rect name = {point.x - field * 1.5f, point.y - works - lineHeight * 1.15f, point.x + field * 1.5f,
                           point.y - works - lineHeight * 0.15f};
        _ui.LabelLine(name, WorksName(*each.works), label, theme.text);
      }
    }
    if (each.reading.has_value())
    {
      // What the reading found: pips of ore, and pips of ice.
      const float pip = std::max(1.5f, field * 0.055f);
      const float step = pip * 2.9f;
      const float width = step * (2.0f * static_cast<float>(PIPS) - 1.0f + 0.9f);
      const float y = point.y + (each.works.has_value() || each.foot ? (works + field) * 0.5f : 0.0f);
      const auto pips = [&](float _left, std::int32_t _lit, Color _color)
      {
        for (std::int32_t index = 0; index < PIPS; ++index)
        {
          const Point dot = {_left + step * static_cast<float>(index), y};
          draw.FillCircle(dot, pip * 1.5f, theme.background.WithAlpha(0.45f));
          if (index < _lit)
          {
            draw.FillCircle(dot, pip, _color);
          }
          else
          {
            draw.StrokeCircle(dot, pip, std::max(1.0f, stroke * 0.7f), _color.WithAlpha(0.55f));
          }
        }
      };
      pips(point.x - width * 0.5f, PipsOf(each.reading->oreThousandths), ORE);
      pips(point.x + width * 0.5f - step * static_cast<float>(PIPS - 1), PipsOf(each.reading->iceThousandths), ICE);
    }
    if (m_field == each.index)
    {
      draw.FillGlow(point, field * 1.35f, theme.focus.WithAlpha(0.18f));
      draw.StrokeCircle(point, field, stroke * 2.4f, theme.focus);
    }
    const float hit = std::max(field, _ui.TargetPixels() * 0.5f);
    if (_ui.Area(NeuronClient::MakeId("ground-field", static_cast<std::uint32_t>(each.index)),
                 {point.x - hit, point.y - hit, point.x + hit, point.y + hit}))
    {
      Select(each.index);
    }
  }
  if (foot != _ground.fields.end())
  {
    const Color ink = _ground.footMoving ? theme.motion : theme.accent;
    icon(footAt, works * 0.8f, ink);
    draw.StrokeCircle(footAt, works * 0.8f, stroke * 1.6f, ink);
    DrawFootSign(draw, footAt, works * 0.95f, theme.text);
  }
}

void GroundSheet::ShowCard(NeuronClient::Ui& _ui, const Rect& _room, std::optional<Point> _beside, float _clear, const BaseSnapshot& _base,
                           const GroundField& _field, const std::optional<SiteOffer>& _upgrade, GroundSheetResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const float gap = spacing * 0.5f;
  const float target = _ui.TargetPixels();
  const TextStyle bold = Bold(_ui);
  const TextStyle body = _ui.Body();
  const float width =
    _beside.has_value() ? std::min(_ui.Pixels(CARD_WIDTH_MILLIMETERS), _room.Width() * CARD_SHARE_OF_WIDTH) : _room.Width();
  const float inner = width - 2.0f * padding;
  const float lineHeight = _ui.Measure(L"0", bold, inner).height;

  const std::wstring head = _field.works.has_value() ? WorksName(*_field.works) : std::format(L"Field {}", _field.index + 1);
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

  Rect card = {_room.left, _room.bottom - height, _room.right, _room.bottom};
  if (_beside.has_value())
  {
    // Beside its field, on the side away from the middle where it fits there, so that it covers the fewest others.
    const bool fitsRight = _beside->x + _clear + width <= _room.right;
    const bool fitsLeft = _beside->x - _clear - width >= _room.left;
    const bool right = _beside->x >= _room.Center().x ? fitsRight || !fitsLeft : !fitsLeft;
    const float left =
      std::clamp(right ? _beside->x + _clear : _beside->x - _clear - width, _room.left, std::max(_room.left, _room.right - width));
    const float top = std::clamp(_beside->y - height * 0.5f, _room.top, std::max(_room.top, _room.bottom - height));
    card = {left, top, left + width, top + height};
  }
  const float corner = _ui.Pixels(1.2);
  m_card = card;
  _ui.Block(card);
  draw.FillRect(card, theme.panel.WithAlpha(0.94f), corner);
  draw.StrokeRect(card, theme.accent.WithAlpha(0.35f), 1.0f, corner);

  const Rect in = card.Inflated(-padding);
  float y = in.top;
  _ui.LabelLine({in.left, y, in.right, y + lineHeight}, head, bold, theme.text);
  y += lineHeight;
  y += _ui.Label({in.left, y, in.right, in.bottom}, reading, body, theme.mutedText);
  if (!state.empty())
  {
    const bool idle = _field.works.has_value() && _field.works->level > 0 && !_field.works->moving && !Running(*_field.works, _base.now);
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
                                      set ? NeuronClient::Emphasis::Primary : NeuronClient::Emphasis::Secondary))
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
                     ModuleLabel(move->module), action == move ? NeuronClient::Emphasis::Primary : NeuronClient::Emphasis::Secondary))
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
                                    const std::optional<SiteOffer>& _upgrade)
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

  // The fields' disc: in the middle of a wide screen, and under the head of a tall one, where the card lies below it.
  const bool wide = _area.Width() >= _area.Height();
  const float headBottom = room.top + target;
  const float radius = std::max(1.0f, (wide ? _area.Height() : std::min(_area.Width(), room.bottom - headBottom)) * 0.5f * DISC_SHARE);
  Point center = wide ? _area.Center() : Point{_area.Center().x, headBottom + spacing + radius};
  const float field = radius * FIELD_SHARE;
  const float reach = std::max(0.0f, radius - field);
  const auto at = [&](const CommonLogic::FieldPlace& _place)
  { return Point{center.x + static_cast<float>(_place.x) / 1000.0f * reach, center.y - static_cast<float>(_place.y) / 1000.0f * reach}; };
  if (!wide)
  {
    // The card along the bottom lifts the ground until the field it speaks of is clear of it.
    float lift = 0.0f;
    if (m_field.has_value() && m_card.Height() > 0.0f)
    {
      lift = std::max(0.0f, at(_ground.fields[static_cast<std::size_t>(*m_field)].place).y + field + spacing - m_card.top);
    }
    center.y -= _ui.Slide(NeuronClient::MakeId("ground-lift"), lift, NeuronClient::SHEET_MILLISECONDS);
  }
  ShowSurface(_ui, _area, center, radius, _base, _ground);

  // The head, over the ground: the way back, and the power and the looks held.
  NeuronClient::DrawList& draw = _ui.Draw();
  const std::wstring head = GroundHeadText(_ground);
  const float headWidth = _ui.Measure(head, bold, room.Width()).width;
  const float backWidth = _ui.Measure(L"‹ Back", _ui.Body(), room.Width()).width + spacing * 2.0f;
  const Rect plate = {room.left, room.top, std::min(room.right, room.left + backWidth + headWidth + spacing * 2.0f), headBottom};
  _ui.Block(plate);
  draw.FillRect(plate, theme.background.WithAlpha(0.78f), _ui.Pixels(1.2));
  const float lineHeight = _ui.Measure(L"0", bold, room.Width()).height;
  _ui.LabelLine(
    {plate.left + backWidth + spacing * 0.5f, plate.Center().y - lineHeight * 0.5f, plate.right, plate.Center().y + lineHeight * 0.5f},
    head, bold, theme.text);

  m_card = {};
  const GroundField* shown = nullptr;
  for (const GroundField& each : _ground.fields)
  {
    shown = each.index == m_field ? &each : shown;
  }
  if (shown != nullptr)
  {
    const Point point = at(shown->place);
    ShowCard(_ui, {room.left, headBottom + spacing * 0.5f, room.right, room.bottom}, wide ? std::optional<Point>{point} : std::nullopt,
             field * (shown->foot ? 1.4f : 1.0f) + spacing, _base, *shown, _upgrade, result);
  }

  // Last, so that the keyboard reaches the fields and the card first. Escape puts the card away, and then the ground.
  const bool back = _ui.Button(NeuronClient::MakeId("ground-sheet-close"), {plate.left, plate.top, plate.left + backWidth, plate.bottom},
                               L"‹ Back", NeuronClient::Emphasis::Quiet);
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
