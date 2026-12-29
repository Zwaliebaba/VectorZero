#include "pch.h"

#include "GroundSurface.h"

#include "BaseArt.h"
#include "BaseStation.h"
#include "SeatText.h"
#include "StationParts.h"
#include "StationTags.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <limits>
#include <numbers>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Color;
using NeuronClient::Point;
using NeuronClient::Rect;
using NeuronClient::TextStyle;
using Place = std::array<float, 2>;

constexpr float RADIANS = std::numbers::pi_v<float> / 180.0f;

/// How the ground is seen on one shape of screen: how steeply the camera looks down, how far off it stands, in radii of the
/// disc, and how much of its room the fields take.
struct GroundCamera
{
  float downRadians = 0.0f;
  float farOff = 1.0f;
  float share = 1.0f;
  float reserve = 0.0f; // the picture's further reach past the area's foot, of its height
};
constexpr GroundCamera WIDE_CAMERA = {29.0f * RADIANS, 3.4f, 0.88f, 0.0f};
// So steep and so far off that no two fields come nearer each other than a finger needs, whichever way they lie.
constexpr GroundCamera TALL_CAMERA = {64.0f * RADIANS, 5.0f, 0.96f, 0.35f};

constexpr float BODY_RADIUS = 9.0f;      // the body's, in radii of the disc: small, so that its curve shows
constexpr float FIELD_DRAWN = 0.92f;     // a field's disc as it is drawn, of its own
constexpr float SKY_SHARE = 0.4f;        // the sky shows over the ground no lower than this, of a wide area
constexpr float SUN_RIGHT = -0.72f;      // low from the left and beyond, so that the relief shows
constexpr float SUN_AWAY = 0.42f;        //
constexpr float SUN_UP = 0.40f;          //
constexpr double RIM_MILLIMETERS = 0.16; // half a field's rim
constexpr float WORKS_ASIDE = -0.040f;   // where a field holds both, the works stand so far to the left of its middle
constexpr float FOOT_ASIDE = 0.100f;     // and the foot so far to its right
constexpr float WORKS_RADIUS = 0.075f;   // the ground a works takes, and its height
constexpr float WORKS_HEIGHT = 0.055f;   //
constexpr float FOOT_RADIUS = 0.050f;    //
constexpr float FOOT_HEIGHT = 0.125f;    //
constexpr float CABLE_REACH = 1.4f;      // how far up the lifter's cable is drawn
constexpr std::int32_t CABLE_PIECES = 6; // in so many pieces, each fainter
constexpr float IDLE_LAMPS = 0.25f;      // how far the lamps of a works with no run are lit
constexpr float STARLIGHT = 2.2f;        // the star on the works, of the station's
constexpr std::array<float, 4> SKYLIGHT = {0.036f, 0.046f, 0.062f, 0.0f}; // and what reaches every face of theirs, in light
constexpr float MINE_RING_METERS = 46.0f;                                 // the ring its bins stand on, and the still's tanks
constexpr float ICE_RING_METERS = 44.0f;                                  //
constexpr float NEAR_METERS = 300.0f;                                     // the solids' depths: they stand well inside these
constexpr float FAR_METERS = 6'000.0f;                                    //
constexpr std::int32_t PIPS = 3;          // a good's pips on a field: one lit where poor, two where fair, three where rich
constexpr double READING_FADE_DAYS = 3.0; // a reading's colour halves over its first three days, and holds there
constexpr double PIP_MILLIMETERS = 0.62;  // a pip's radius, and on a tall screen
constexpr double TALL_PIP_MILLIMETERS = 0.42;
constexpr float PIPS_DOWN = 0.60f; // how far toward the eye from its middle a field's pips stand, of its disc
constexpr double TAG_PADDING_MILLIMETERS = 1.2;
constexpr double TAG_GAP_MILLIMETERS = 2.0;
constexpr double TAG_LEAST_MILLIMETERS = 11.0;
constexpr float SIGN_SHARE = 0.30f;           // a tag's sign, its ring's radius, of the least a finger needs
constexpr float FIELD_COVER_COST = 260.0f;    // what covering a field costs a tag, in pixels of its leader
constexpr double SIGN_OVER_MILLIMETERS = 3.6; // on a tall screen, how far over the works its sign's middle stands

// Round which way each level's bin or tank stands, in degrees from the eye's side: the first where they show best.
constexpr std::array<float, 8> LEVEL_DEGREES = {50.0f, -50.0f, 98.0f, -98.0f, 146.0f, -146.0f, 0.0f, 180.0f};

constexpr Color THREAD = {0.20f, 0.46f, 0.72f, 1.0f};        // in light, as every colour laid on the ground
constexpr Color THREAD_MOVING = {0.34f, 0.40f, 0.48f, 1.0f}; //
constexpr Color UNREAD = {0.50f, 0.58f, 0.66f, 1.0f};        //
constexpr Color LAMPLIGHT = {1.0f, 0.56f, 0.24f, 1.0f};      //

[[nodiscard]] std::array<float, 4> Light(const Color& _color) noexcept
{
  return {_color.red, _color.green, _color.blue, 1.0f};
}

[[nodiscard]] std::array<float, 4> Times(const std::array<float, 4>& _light, float _by) noexcept
{
  return {_light[0] * _by, _light[1] * _by, _light[2] * _by, _light[3]};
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

/// How much of its colour a reading keeps at its age: all when new, half from READING_FADE_DAYS on.
[[nodiscard]] float Freshness(const CommonLogic::FieldReading& _reading, CommonLogic::SimTime _now)
{
  const double days = _reading.taken < _now ? (_now - _reading.taken).InDays() : 0.0;
  return 1.0f - 0.5f * static_cast<float>(std::min(1.0, days / READING_FADE_DAYS));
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

[[nodiscard]] TextStyle Bold(const NeuronClient::Ui& _ui)
{
  TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.singleLine = true;
  return style;
}

/// The places the ground lies level at: every field, and what stands off a field's middle.
[[nodiscard]] std::vector<Place> LevelPlaces(const GroundView& _ground)
{
  std::vector<Place> places;
  places.reserve(_ground.fields.size() + 2);
  for (const GroundField& field : _ground.fields)
  {
    places.push_back(GroundPlace(field.place));
  }
  for (const GroundField& field : _ground.fields)
  {
    if (field.foot && field.works.has_value())
    {
      places.push_back(GroundWorksPlace(field));
      places.push_back(GroundFootPlace(field));
    }
  }
  return places;
}

[[nodiscard]] std::vector<NeuronClient::TerrainMark> MarksOf(const BaseSnapshot& _base, const GroundView& _ground,
                                                             std::optional<std::int32_t> _selected)
{
  using NeuronClient::TerrainMark;
  using NeuronClient::TerrainMarkKind;
  std::vector<TerrainMark> marks;
  constexpr float RADIUS = GROUND_FIELD_SHARE * FIELD_DRAWN;
  for (const GroundField& field : _ground.fields)
  {
    TerrainMark mark;
    mark.at = GroundPlace(field.place);
    mark.radius = RADIUS;
    mark.kind = TerrainMarkKind::Unknown;
    mark.color = Light(UNREAD);
    if (field.reading.has_value())
    {
      const CommonLogic::FieldReading& reading = *field.reading;
      const bool ice = reading.iceThousandths > reading.oreThousandths;
      mark.kind = TerrainMarkKind::Known;
      mark.strength = Strength(std::max(reading.oreThousandths, reading.iceThousandths)) * Freshness(reading, _base.now);
      mark.color = Light(NeuronClient::LinearFromDisplay(ice ? GROUND_ICE : GROUND_ORE));
    }
    marks.push_back(mark);
    if (_selected == field.index)
    {
      mark.kind = TerrainMarkKind::Picked;
      marks.push_back(mark);
    }
  }
  const auto foot = std::ranges::find(_ground.fields, true, &GroundField::foot);
  for (const GroundField& field : _ground.fields)
  {
    if (!field.works.has_value())
    {
      continue;
    }
    const Place at = GroundWorksPlace(field);
    if (foot != _ground.fields.end())
    {
      const bool still = field.works->moving || _ground.footMoving;
      marks.push_back(
        {.at = GroundFootPlace(*foot), .to = at, .kind = TerrainMarkKind::Thread, .color = Light(still ? THREAD_MOVING : THREAD)});
    }
    marks.push_back({.at = at,
                     .radius = WORKS_RADIUS,
                     .strength = GroundWorksRunning(*field.works, _base.now) ? 1.0f : IDLE_LAMPS,
                     .kind = TerrainMarkKind::Site,
                     .height = WORKS_HEIGHT,
                     .color = Light(LAMPLIGHT)});
  }
  if (foot != _ground.fields.end())
  {
    marks.push_back({.at = GroundFootPlace(*foot),
                     .radius = FOOT_RADIUS,
                     .strength = _ground.footMoving ? IDLE_LAMPS : 1.0f,
                     .kind = TerrainMarkKind::Site,
                     .height = FOOT_HEIGHT,
                     .color = Light(LAMPLIGHT)});
  }
  return marks;
}

/// The works and the foot, from the station's table, where they stand on the ground.
void DrawWorks(NeuronClient::Ui& _ui, const GroundAim& _aim, const BaseSnapshot& _base, const GroundView& _ground,
               const NeuronClient::ModelTable& _table)
{
  using NeuronClient::StationPart;
  std::vector<NeuronClient::MeshInstance> instances;
  const auto stand = [&](StationPart _part, const Place& _at, float _lamp, float _turnDegrees = 0.0f, float _outMeters = 0.0f)
  {
    const std::optional<std::size_t> part = _table.Find(static_cast<std::uint32_t>(_part));
    if (!part.has_value())
    {
      return;
    }
    const NeuronClient::MeshTransform out = NeuronClient::MeshMoved(0.0f, 0.0f, _outMeters);
    const NeuronClient::MeshTransform turned =
      NeuronClient::MeshThen(out, NeuronClient::MeshTurned(NeuronClient::MeshAxis::Y, static_cast<double>(_turnDegrees * RADIANS)));
    const float low = NeuronClient::TerrainFall(_aim.view, _at[0], _at[1]);
    instances.push_back({.world = NeuronClient::MeshThen(
                           turned, NeuronClient::MeshMoved(_at[0] * GROUND_METERS, -low * GROUND_METERS, -_at[1] * GROUND_METERS)),
                         .lamp = _lamp,
                         .part = static_cast<std::uint32_t>(*part)});
  };
  for (const GroundField& field : _ground.fields)
  {
    if (field.foot)
    {
      stand(StationPart::LifterFoot, GroundFootPlace(field), _ground.footMoving ? IDLE_LAMPS : 1.0f);
    }
    if (!field.works.has_value())
    {
      continue;
    }
    const GroundWorks& works = *field.works;
    const Place at = GroundWorksPlace(field);
    if (works.level <= 0)
    {
      stand(StationPart::BuildFrame, at, 1.0f);
      continue;
    }
    const bool ice = works.kind == ModuleKind::IceWorks;
    const float lamp = GroundWorksRunning(works, _base.now) ? 1.0f : IDLE_LAMPS;
    stand(ice ? StationPart::IceStill : StationPart::MineHead, at, lamp);
    const std::size_t levels = std::min(static_cast<std::size_t>(works.level), LEVEL_DEGREES.size());
    for (const float degrees : std::span(LEVEL_DEGREES).first(levels))
    {
      stand(ice ? StationPart::IceTank : StationPart::MineBin, at, lamp, degrees, ice ? ICE_RING_METERS : MINE_RING_METERS);
    }
  }
  if (instances.empty())
  {
    return;
  }
  // Lit by the ground's own star and by the sky's light, as strong as the ground is drawn (TerrainBakePS.hlsl), and from below
  // by the ground about them.
  const Rect bounds = _ui.Bounds();
  NeuronClient::MeshScene scene;
  scene.clip = NeuronClient::TerrainClip(_aim.view, _aim.area, bounds.Width(), bounds.Height(), GROUND_METERS, NEAR_METERS, FAR_METERS);
  scene.eye = {_aim.view.eye[0] * GROUND_METERS, _aim.view.eye[2] * GROUND_METERS, -_aim.view.eye[1] * GROUND_METERS, 0.0f};
  scene.starToward = {_aim.view.sunToward[0], _aim.view.sunToward[2], -_aim.view.sunToward[1], 0.0f};
  scene.starColor = Times(LinearFromDisplay(STATION_STAR_COLOR), STARLIGHT);
  const StationFill fill = StationIceFill(scene.starToward);
  scene.fillToward = fill.toward;
  scene.fillColor = Times(fill.color, STARLIGHT);
  scene.ambient = SKYLIGHT;
  scene.materials = _table.palette;
  const StationLights lit = LightStation(_table, instances);
  _ui.Draw().DrawMeshes(scene, instances, lit.lights, lit.assignment.indices);
}

/// The lifter's cable, from the foot's mast up out of the view, fainter the higher.
void DrawCable(NeuronClient::Ui& _ui, const Rect& _area, const GroundAim& _aim, const Place& _foot)
{
  const float width = std::max(1.0f, _ui.Pixels(0.14));
  Point from = _aim.At(_foot, FOOT_HEIGHT);
  for (std::int32_t piece = 1; piece <= CABLE_PIECES && from.y > _area.top; ++piece)
  {
    const float share = static_cast<float>(piece) / static_cast<float>(CABLE_PIECES);
    Point to = _aim.At(_foot, FOOT_HEIGHT + CABLE_REACH * share);
    if (to.y < _area.top)
    {
      to = {from.x + (to.x - from.x) * (from.y - _area.top) / (from.y - to.y), _area.top};
    }
    _ui.Draw().Line(from, to, width, _ui.Colors().text.WithAlpha(0.5f * (1.0f - share * 0.8f)));
    from = to;
  }
}

/// The pips of _reading, of ore and of ice, on a plate about _center.
void DrawPips(NeuronClient::Ui& _ui, Point _center, float _pip, const CommonLogic::FieldReading& _reading)
{
  NeuronClient::DrawList& draw = _ui.Draw();
  const float step = _pip * 2.75f;
  const float halfWidth = step * 3.2f;
  const float halfHeight = _pip * 2.1f;
  draw.FillRect({_center.x - halfWidth - _pip, _center.y - halfHeight, _center.x + halfWidth + _pip, _center.y + halfHeight},
                _ui.Colors().background.WithAlpha(0.72f), halfHeight);
  const auto row = [&](float _left, std::int32_t _lit, Color _color)
  {
    for (std::int32_t index = 0; index < PIPS; ++index)
    {
      const Point dot = {_left + step * static_cast<float>(index), _center.y};
      if (index < _lit)
      {
        draw.FillCircle(dot, _pip, _color);
      }
      else
      {
        draw.StrokeCircle(dot, _pip, std::max(1.0f, _ui.Pixels(0.12)), _color.WithAlpha(0.6f));
      }
    }
  };
  row(_center.x - halfWidth + step * 0.5f, PipsOf(_reading.oreThousandths), GROUND_ORE);
  row(_center.x + halfWidth - step * 2.5f, PipsOf(_reading.iceThousandths), GROUND_ICE);
}

/// What stands on the ground, for its tag.
struct Standing
{
  std::int32_t field = 0;
  Point target;
  std::optional<ModuleKind> kind; // none for the foot
  std::wstring name;
  std::wstring state;
  Color color;
  float left = 1.0f;
  bool idle = false;
};

[[nodiscard]] std::vector<Standing> StandingOn(const NeuronClient::Theme& _theme, const GroundAim& _aim, const BaseSnapshot& _base,
                                               const GroundView& _ground)
{
  std::vector<Standing> all;
  for (const GroundField& field : _ground.fields)
  {
    if (field.works.has_value())
    {
      const GroundWorks& works = *field.works;
      Standing each = {.field = field.index, .target = _aim.At(GroundWorksPlace(field), WORKS_HEIGHT), .kind = works.kind};
      each.name = GroundWorksName(works);
      each.color = GroundWorksColor(_theme, works, _base.now);
      each.left = GroundRunLeft(works, _base.now);
      if (works.level == 0)
      {
        each.state = L"Queued";
      }
      else if (works.moving)
      {
        each.state = L"On the move";
      }
      else if (works.runUntil.has_value() && GroundWorksRunning(works, _base.now))
      {
        each.state = DurationText(*works.runUntil - _base.now) + L" left";
      }
      else
      {
        each.state = works.run == CommonLogic::NO_RUN ? L"No run set" : L"Its run has ended";
        each.idle = true;
      }
      all.push_back(std::move(each));
    }
    if (field.foot)
    {
      all.push_back({.field = field.index,
                     .target = _aim.At(GroundFootPlace(field), FOOT_HEIGHT * 0.8f),
                     .name = L"The foot",
                     .state = std::format(L"Power {} / {}", UnitsText(_ground.powerUsedTenths), UnitsText(_ground.powerHeldTenths)),
                     .color = _ground.footMoving ? _theme.motion : _theme.accent});
    }
  }
  return all;
}

} // namespace

Point GroundAim::At(const std::array<float, 2>& _place, float _rise) const noexcept
{
  const std::array<float, 2> pixel = NeuronClient::TerrainPixelAt(view, _place[0], _place[1], _rise);
  return {static_cast<float>(area.left) + pixel[0], static_cast<float>(area.top) + pixel[1]};
}

Rect GroundAim::FieldBox(const std::array<float, 2>& _place) const noexcept
{
  const float left = At({_place[0] - GROUND_FIELD_SHARE, _place[1]}).x;
  const float right = At({_place[0] + GROUND_FIELD_SHARE, _place[1]}).x;
  return {left, At({_place[0], _place[1] + GROUND_FIELD_SHARE}).y, right, At({_place[0], _place[1] - GROUND_FIELD_SHARE}).y};
}

std::array<float, 2> GroundPlace(const CommonLogic::FieldPlace& _place) noexcept
{
  constexpr float REACH = (1.0f - GROUND_FIELD_SHARE) / 1000.0f;
  return {static_cast<float>(_place.x) * REACH, static_cast<float>(_place.y) * REACH};
}

std::array<float, 2> GroundWorksPlace(const GroundField& _field) noexcept
{
  const Place middle = GroundPlace(_field.place);
  return {middle[0] + (_field.foot ? WORKS_ASIDE : 0.0f), middle[1]};
}

std::array<float, 2> GroundFootPlace(const GroundField& _field) noexcept
{
  const Place middle = GroundPlace(_field.place);
  return {middle[0] + (_field.works.has_value() ? FOOT_ASIDE : 0.0f), middle[1]};
}

GroundAim AimGround(const Rect& _area, const Rect& _room, std::span<const GroundField> _fields, std::uint32_t _seed)
{
  const GroundCamera& camera = _area.Width() >= _area.Height() ? WIDE_CAMERA : TALL_CAMERA;
  const float s = std::sin(camera.downRadians);
  const float c = std::cos(camera.downRadians);
  GroundAim aim;
  aim.view.eye = {0.0f, -camera.farOff * c, camera.farOff * s};
  aim.view.right = {1.0f, 0.0f, 0.0f};
  aim.view.up = {0.0f, s, c};
  aim.view.forward = {0.0f, c, -s};
  const float level = std::sqrt(SUN_RIGHT * SUN_RIGHT + SUN_AWAY * SUN_AWAY + SUN_UP * SUN_UP);
  aim.view.sunToward = {SUN_RIGHT / level, SUN_AWAY / level, SUN_UP / level};
  aim.view.bodyRadius = BODY_RADIUS;
  aim.view.seed = _seed;

  // As large as the fields' box fills the room, its middle on the room's: first with a focal length of 1.
  Rect box = {-1.0f, -1.0f, 1.0f, 1.0f};
  if (!_fields.empty())
  {
    box = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::lowest(),
           std::numeric_limits<float>::lowest()};
    for (const GroundField& field : _fields)
    {
      const Rect each = aim.FieldBox(GroundPlace(field.place));
      box = {std::min(box.left, each.left), std::min(box.top, each.top), std::max(box.right, each.right),
             std::max(box.bottom, each.bottom)};
    }
  }
  aim.view.focalPixels = std::max(1.0f, std::min(_room.Width() / box.Width(), _room.Height() / box.Height()) * camera.share);
  aim.area.left = static_cast<std::int32_t>(std::floor(_area.left));
  aim.area.top = static_cast<std::int32_t>(std::floor(_area.top));
  aim.area.widthPixels = static_cast<std::uint32_t>(std::max(1.0f, std::ceil(_area.right) - std::floor(_area.left)));
  aim.area.heightPixels =
    static_cast<std::uint32_t>(std::max(1.0f, std::ceil(_area.bottom + _area.Height() * camera.reserve) - std::floor(_area.top)));
  aim.area.clip = {aim.area.left, aim.area.top, static_cast<std::int32_t>(std::ceil(_area.right)),
                   static_cast<std::int32_t>(std::ceil(_area.bottom))};
  aim.view.axisPixels = {_room.Center().x - std::floor(_area.left) - box.Center().x * aim.view.focalPixels,
                         _room.Center().y - std::floor(_area.top) - box.Center().y * aim.view.focalPixels};
  return aim;
}

void DrawGround(NeuronClient::Ui& _ui, const Rect& _area, const GroundAim& _aim, const BaseSnapshot& _base, const GroundView& _ground,
                const NeuronClient::ModelTable* _table, std::optional<std::int32_t> _selected)
{
  NeuronClient::DrawList& draw = _ui.Draw();
  if (_area.Width() >= _area.Height())
  {
    // The map's stars over the mountains (ADR-052), laid out by the way the camera looks. A tall screen shows no sky.
    const Rect bounds = _ui.Bounds();
    const NeuronClient::TerrainView& view = _aim.view;
    StationSky sky;
    sky.basis.right = {view.right[0], view.right[2], -view.right[1]};
    sky.basis.up = {view.up[0], view.up[2], -view.up[1]};
    sky.basis.toward = {-view.forward[0], -view.forward[2], view.forward[1]};
    sky.basis.axisOffsetPixels = {static_cast<float>(_aim.area.left) + view.axisPixels[0] - bounds.Center().x,
                                  static_cast<float>(_aim.area.top) + view.axisPixels[1] - bounds.Center().y};
    sky.focalPixels = view.focalPixels;
    DrawStationSky(_ui, {_area.left, _area.top, _area.right, _area.top + _area.Height() * SKY_SHARE}, sky);
  }
  draw.DrawTerrain(_aim.view, _aim.area, LevelPlaces(_ground), MarksOf(_base, _ground, _selected),
                   std::max(0.75f, _ui.Pixels(RIM_MILLIMETERS)));
  if (const auto foot = std::ranges::find(_ground.fields, true, &GroundField::foot); foot != _ground.fields.end())
  {
    DrawCable(_ui, _area, _aim, GroundFootPlace(*foot));
  }
  if (_table != nullptr)
  {
    DrawWorks(_ui, _aim, _base, _ground, *_table);
  }
}

std::optional<std::int32_t> DrawGroundTags(NeuronClient::Ui& _ui, const Rect& _region, const GroundAim& _aim, const BaseSnapshot& _base,
                                           const GroundView& _ground, std::optional<std::int32_t> _selected)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const bool tall = _region.Width() < _region.Height();
  std::optional<std::int32_t> tapped;
  std::vector<TagObstacle> obstacles;
  for (const GroundField& field : _ground.fields)
  {
    const Place middle = GroundPlace(field.place);
    const Rect box = _aim.FieldBox(middle);
    obstacles.push_back({_aim.At(middle), box.Width() * 0.4f, FIELD_COVER_COST});
    if (field.reading.has_value())
    {
      DrawPips(_ui, _aim.At({middle[0], middle[1] - GROUND_FIELD_SHARE * PIPS_DOWN}),
               std::max(2.0f, _ui.Pixels(tall ? TALL_PIP_MILLIMETERS : PIP_MILLIMETERS)), *field.reading);
    }
  }

  const std::vector<Standing> standing = StandingOn(theme, _aim, _base, _ground);
  const float sign = _ui.TargetPixels() * SIGN_SHARE;
  if (tall)
  {
    // Its sign alone, over what it names: a phone has no room for the names beside the fields, and the card says them.
    for (const Standing& each : standing)
    {
      const Point over = {each.target.x, each.target.y - _ui.Pixels(SIGN_OVER_MILLIMETERS)};
      draw.Line({over.x, over.y + sign * 0.8f}, each.target, std::max(1.0f, _ui.Pixels(0.12)), theme.accent.WithAlpha(0.75f));
      DrawGroundSign(_ui, each.kind, over, sign * 0.8f, each.color, each.left);
    }
    return tapped;
  }

  const float hairline = std::max(1.0f, _ui.Pixels(0.12));
  const float padding = _ui.Pixels(TAG_PADDING_MILLIMETERS);
  const TextStyle name = Bold(_ui);
  TextStyle small = _ui.Body();
  small.singleLine = true;
  const float line = _ui.Measure(L"0", name, _region.Width()).height;
  std::vector<StationTag> tags;
  for (const Standing& each : standing)
  {
    const float words =
      std::max(_ui.Measure(each.name, name, _region.Width()).width, _ui.Measure(each.state, small, _region.Width()).width);
    tags.push_back({each.target, {sign * 2.0f + padding * 2.6f + words, std::max(sign * 2.0f, line * 2.0f) + padding * 1.2f}});
  }
  const std::vector<StationTagPlace> places =
    PlaceStationTags(tags, _region, obstacles, _ui.Pixels(TAG_GAP_MILLIMETERS), _ui.Pixels(TAG_LEAST_MILLIMETERS));
  for (std::size_t index = 0; index < standing.size(); ++index)
  {
    const Standing& each = standing[index];
    const Rect plate = places[index].plate;
    const Point end = places[index].end;
    const Color leader = theme.accent.WithAlpha(0.75f);
    const Point elbow = {end.x + _ui.Pixels(2.5) * (end.x < plate.Center().x ? -1.0f : 1.0f), end.y};
    draw.Line(end, elbow, hairline, leader);
    draw.Line(elbow, each.target, hairline, leader);
    const float node = _ui.Pixels(0.7);
    const Rect foot = {each.target.x - node, each.target.y - node, each.target.x + node, each.target.y + node};
    draw.FillRect(foot, theme.background.WithAlpha(0.6f));
    draw.StrokeRect(foot, theme.text, hairline);
    _ui.Plate(plate, _selected == each.field && each.kind.has_value());
    const Point at = {plate.left + padding * 0.8f + sign, plate.Center().y};
    DrawGroundSign(_ui, each.kind, at, sign, each.color, each.left);
    const float left = at.x + sign + padding;
    static_cast<void>(_ui.LabelLine({left, plate.Center().y - line, plate.right, plate.Center().y}, each.name, name, theme.text));
    static_cast<void>(_ui.LabelLine({left, plate.Center().y, plate.right, plate.Center().y + line}, each.state, small,
                                    each.idle ? theme.warning : theme.mutedText));
    if (_ui.Area(NeuronClient::MakeId("ground-tag", static_cast<std::uint32_t>(index)), plate))
    {
      tapped = each.field;
    }
  }
  return tapped;
}

bool GroundWorksRunning(const GroundWorks& _works, CommonLogic::SimTime _now)
{
  return _works.run != CommonLogic::NO_RUN && _works.runUntil.has_value() && *_works.runUntil > _now;
}

float GroundRunLeft(const GroundWorks& _works, CommonLogic::SimTime _now)
{
  if (!GroundWorksRunning(_works, _now) || _works.run < 0 || _works.run >= static_cast<std::int32_t>(CommonLogic::RUN_LENGTHS))
  {
    return 1.0f;
  }
  const double days = static_cast<double>(CommonLogic::RUN_MINUTES[static_cast<std::size_t>(_works.run)]) / (24.0 * 60.0);
  return std::clamp(static_cast<float>((_works.runUntil.value_or(_now) - _now).InDays() / days), 0.0f, 1.0f);
}

Color GroundWorksColor(const NeuronClient::Theme& _theme, const GroundWorks& _works, CommonLogic::SimTime _now)
{
  if (_works.level == 0)
  {
    return _theme.needs;
  }
  if (_works.moving)
  {
    return _theme.motion;
  }
  return GroundWorksRunning(_works, _now) ? _theme.positive : _theme.warning;
}

std::wstring GroundWorksName(const GroundWorks& _works)
{
  return _works.level > 0 ? ModuleLevelName(_works.kind, _works.level) : std::wstring(ModuleLabel(_works.kind));
}

void DrawGroundSign(NeuronClient::Ui& _ui, std::optional<ModuleKind> _kind, Point _center, float _radiusPixels, Color _color, float _left)
{
  NeuronClient::DrawList& draw = _ui.Draw();
  const NeuronClient::Theme& theme = _ui.Colors();
  const float hairline = std::max(1.0f, _ui.Pixels(0.12));
  draw.FillCircle(_center, _radiusPixels, theme.background.WithAlpha(0.85f));
  draw.StrokeCircle(_center, _radiusPixels, hairline * 1.5f, _color.WithAlpha(0.4f));
  DrawArc(draw, _center, _radiusPixels, hairline * 3.0f, _color, _left);
  if (_kind.has_value())
  {
    DrawModuleSign(draw, *_kind, _center, _radiusPixels * 1.1f, theme.text);
  }
  else
  {
    DrawFootSign(draw, _center, _radiusPixels * 1.15f, theme.text);
  }
}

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

} // namespace GameApp
