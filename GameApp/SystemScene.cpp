#include "pch.h"

#include "SystemScene.h"

#include "SeatText.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cwctype>
#include <format>
#include <numbers>
#include <utility>

namespace GameApp
{

namespace
{

constexpr double METERS_PER_AU = 1.495978707e11;
constexpr double KILOMETERS_TO_METERS = 1'000.0;
constexpr double SECONDS_PER_MINUTE = 60.0;
constexpr double MINUTES_PER_HOUR = 60.0;
/// A moon folds into its primary when its disc would come within this of the primary's.
constexpr float FOLD_GAP_PIXELS = 3.0f;
/// A ring is sampled at this many points round, and its runs are cut where it leaves the camera's front.
constexpr int RING_SAMPLES = 360;
/// A sampled point this far off the view is too far to draw from: the run is cut there.
constexpr float RING_FAR_PIXELS = 100'000.0f;
constexpr double TAG_GAP_MILLIMETERS = 1.4;
constexpr double TAG_PADDING_MILLIMETERS = 1.6;
constexpr double EDGE_INSET_MILLIMETERS = 6.0;
/// The star's tag at the edge tries this many places along it.
constexpr int STAR_TAG_TRIES = 9;
/// And this many rows in from the edge, when the edge itself has no room.
constexpr int STAR_TAG_ROWS = 4;
/// A home-group tag with no room beside its body tries this many rings farther out, each in this
/// many directions.
constexpr int LEADER_RINGS = 5;
constexpr int LEADER_DIRECTIONS = 8;

[[nodiscard]] float Smooth(float _low, float _high, float _value) noexcept
{
  const float t = std::clamp((_value - _low) / (_high - _low), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

[[nodiscard]] std::wstring Capitals(std::wstring _text)
{
  std::ranges::transform(_text, _text.begin(), [](wchar_t _c) { return static_cast<wchar_t>(std::towupper(_c)); });
  return _text;
}

[[nodiscard]] bool Overlap(const NeuronClient::Rect& _a, const NeuronClient::Rect& _b) noexcept
{
  return _a.left < _b.right && _a.right > _b.left && _a.top < _b.bottom && _a.bottom > _b.top;
}

/// The disc of the primary _body's moons fold into: its own group's primary, or the primary of the
/// group its group goes round, as Marrow goes round Hollin.
[[nodiscard]] std::optional<std::size_t> PrimaryOf(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body,
                                                   const std::vector<SceneDisc>& _discs)
{
  const CommonLogic::GroupId group = _system.BodyAt(_body).group;
  const auto primaryOf = [&](CommonLogic::GroupId _group) -> std::optional<std::size_t>
  {
    for (std::size_t index = 0; index < _discs.size(); ++index)
    {
      if (_discs[index].kind == SceneDiscKind::Primary && _discs[index].group == _group)
      {
        return index;
      }
    }
    return std::nullopt;
  };
  if (const std::optional<std::size_t> own = primaryOf(group); own.has_value())
  {
    return own;
  }
  const std::optional<CommonLogic::GroupId> parent = _system.GroupAt(group).parent;
  return parent.has_value() ? primaryOf(*parent) : std::nullopt;
}

} // namespace

double SceneRadiusMillimeters(double _radiusKilometers, double _metersPerMillimeter) noexcept
{
  const double radius = _radiusKilometers > 0.0 ? _radiusKilometers : SCENE_UNMODELLED_RADIUS_KILOMETERS;
  const double scale = _metersPerMillimeter > 0.0 ? _metersPerMillimeter : SCENE_REFERENCE_SCALE;
  const double rule =
    SCENE_SIZE_MILLIMETERS * std::pow(radius / SCENE_SUN_RADIUS_KILOMETERS, SCENE_SIZE_EXPONENT) * std::cbrt(SCENE_REFERENCE_SCALE / scale);
  const double trueSize = radius * KILOMETERS_TO_METERS / scale;
  return std::max(rule, trueSize);
}

std::wstring SceneDistanceText(double _meters)
{
  const double au = _meters / METERS_PER_AU;
  const double seconds = _meters / CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
  if (au < 0.05)
  {
    return std::format(L"{:.1f} M km · {:.1f} s light", _meters / 1.0e9, seconds);
  }
  const double minutes = seconds / SECONDS_PER_MINUTE;
  if (minutes < MINUTES_PER_HOUR)
  {
    return std::format(L"{:.2f} AU · {:.0f} min light", au, minutes);
  }
  const auto whole = static_cast<std::int64_t>(std::round(minutes));
  return std::format(L"{:.2f} AU · {} h {:02} min light", au, whole / 60, whole % 60);
}

SystemScene BuildSystemScene(const SceneInput& _input)
{
  SystemScene scene;
  if (_input.system == nullptr || _input.camera == nullptr)
  {
    return scene;
  }
  const CommonLogic::StarSystem& system = *_input.system;
  const NeuronClient::PerspectiveCamera& camera = *_input.camera;
  const double seconds = _input.timeSeconds;
  const double pixelsPerMillimeter = std::max(_input.pixelsPerMillimeter, 1e-6);
  const double metersPerMillimeter = camera.UnitsPerPixel() * pixelsPerMillimeter;
  const NeuronClient::Size viewport = camera.Viewport();

  // ── The discs: the star, each group's primary at its centre, and every body ──────────────────
  const auto add = [&](SceneDiscKind _kind, std::wstring _name, CommonLogic::Vec2 _at, double _radiusKilometers)
  {
    SceneDisc disc;
    disc.kind = _kind;
    disc.name = std::move(_name);
    disc.worldMeters = _at;
    const NeuronClient::Projected drawn = camera.Project({_at.x, _at.y, 0.0});
    disc.pixel = drawn.pixel;
    disc.depth = drawn.depth;
    disc.radiusMillimeters = SceneRadiusMillimeters(_radiusKilometers, metersPerMillimeter);
    // The size is set at the focus's depth, so perspective draws nearer bodies a little larger.
    disc.radiusPixels =
      drawn.depth > 0.0 ? static_cast<float>(disc.radiusMillimeters * pixelsPerMillimeter * camera.Distance() / drawn.depth) : 0.0f;
    disc.point = disc.radiusPixels < static_cast<float>(SCENE_FINDABLE_MILLIMETERS * pixelsPerMillimeter);
    const double length = std::hypot(_at.x, _at.y);
    if (length > 0.0)
    {
      disc.light = camera.ToView(-_at.x / length, -_at.y / length, 0.0);
    }
    scene.discs.push_back(std::move(disc));
    return scene.discs.size() - 1;
  };
  const double starKilometers = system.StarRadiusKilometers() > 0.0 ? system.StarRadiusKilometers() : SCENE_SUN_RADIUS_KILOMETERS;
  add(SceneDiscKind::Star, _input.starName, {}, starKilometers);
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
    if (system.GroupAt(group).primaryRadiusKilometers > 0.0)
    {
      const std::size_t at = add(SceneDiscKind::Primary, Widen(system.GroupAt(group).name), system.GroupCenterAt(group, seconds),
                                 system.GroupAt(group).primaryRadiusKilometers);
      scene.discs[at].group = group;
    }
  }
  for (std::size_t index = 0; index < system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    const std::size_t at =
      add(SceneDiscKind::Body, Widen(system.BodyAt(body).name), system.BodyPositionAt(body, seconds), system.BodyAt(body).radiusKilometers);
    scene.discs[at].body = body;
    scene.discs[at].group = system.BodyAt(body).group;
  }
  // Far to near, so that the nearer is drawn over the farther.
  std::ranges::stable_sort(scene.discs, [](const SceneDisc& _a, const SceneDisc& _b) { return _a.depth > _b.depth; });

  // ── Folding: a moon whose disc would touch its primary's is counted in the primary's tag ──────
  for (std::size_t index = 0; index < scene.discs.size(); ++index)
  {
    SceneDisc& disc = scene.discs[index];
    if (disc.kind != SceneDiscKind::Body || !disc.body.has_value() || disc.depth <= 0.0)
    {
      continue;
    }
    const std::optional<std::size_t> primary = PrimaryOf(system, *disc.body, scene.discs);
    if (!primary.has_value() || scene.discs[*primary].depth <= 0.0)
    {
      continue;
    }
    SceneDisc& onto = scene.discs[*primary];
    const float apart = std::hypot(disc.pixel.x - onto.pixel.x, disc.pixel.y - onto.pixel.y);
    if (apart < onto.radiusPixels + std::max(disc.radiusPixels, 1.0f) + FOLD_GAP_PIXELS)
    {
      disc.foldedInto = primary;
      ++onto.foldedMoons;
    }
  }

  // ── Rings: every orbit, round the star, round a parent group's centre, or round a group's centre ─
  const auto ring = [&](CommonLogic::Vec2 _center, double _radiusMeters)
  {
    SceneRing drawn;
    drawn.centerMeters = _center;
    drawn.radiusMeters = _radiusMeters;
    std::vector<NeuronClient::Point> run;
    float left = RING_FAR_PIXELS;
    float right = -RING_FAR_PIXELS;
    for (int sample = 0; sample <= RING_SAMPLES; ++sample)
    {
      const double angle = 2.0 * std::numbers::pi * static_cast<double>(sample) / RING_SAMPLES;
      const NeuronClient::Projected point =
        camera.Project({_center.x + _radiusMeters * std::cos(angle), _center.y + _radiusMeters * std::sin(angle), 0.0});
      const bool usable = point.depth > 0.0 && std::abs(point.pixel.x) < RING_FAR_PIXELS && std::abs(point.pixel.y) < RING_FAR_PIXELS;
      if (!usable)
      {
        if (run.size() > 1)
        {
          drawn.runs.push_back(std::move(run));
        }
        run.clear();
        continue;
      }
      left = std::min(left, point.pixel.x);
      right = std::max(right, point.pixel.x);
      run.push_back(point.pixel);
    }
    if (run.size() > 1)
    {
      drawn.runs.push_back(std::move(run));
    }
    const float extent = right - left;
    drawn.alpha = Smooth(RING_FADE_IN_LEAST_PIXELS, RING_FADE_IN_MOST_PIXELS, extent) *
                  (1.0f - Smooth(viewport.width * RING_FADE_OUT_LEAST_WIDTHS, viewport.width * RING_FADE_OUT_MOST_WIDTHS, extent));
    if (drawn.alpha > 0.005f && !drawn.runs.empty())
    {
      scene.rings.push_back(std::move(drawn));
    }
  };
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
    const CommonLogic::BoundGroup& bound = system.GroupAt(group);
    const CommonLogic::Vec2 around = bound.parent.has_value() ? system.GroupCenterAt(*bound.parent, seconds) : CommonLogic::Vec2{};
    ring(around, bound.orbit.radiusMeters);
  }
  for (std::size_t index = 0; index < system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    if (system.BodyAt(body).orbit.has_value())
    {
      ring(system.GroupCenterAt(system.BodyAt(body).group, seconds), system.BodyAt(body).orbit->radiusMeters);
    }
  }

  // ── The star off the view: its light at the edge it lies beyond ─────────────────────────────
  const std::optional<CommonLogic::Vec2> home = _input.home.has_value() && _input.home->index < system.BodyCount()
                                                  ? std::optional<CommonLogic::Vec2>{system.BodyPositionAt(*_input.home, seconds)}
                                                  : std::nullopt;
  const auto starIndex = static_cast<std::size_t>(
    std::ranges::find_if(scene.discs, [](const SceneDisc& _disc) { return _disc.kind == SceneDiscKind::Star; }) - scene.discs.begin());
  const SceneDisc& star = scene.discs[starIndex];
  const bool starInView = star.depth > 0.0 && star.pixel.x > -star.radiusPixels && star.pixel.x < viewport.width + star.radiusPixels &&
                          star.pixel.y > -star.radiusPixels && star.pixel.y < viewport.height + star.radiusPixels;
  if (!starInView)
  {
    const float middleX = viewport.width * 0.5f;
    const float middleY = viewport.height * 0.5f;
    float dx = star.pixel.x - middleX;
    float dy = star.pixel.y - middleY;
    if (star.depth <= 0.0)
    {
      // Behind the camera the projection turns the direction round; the star is the other way.
      const NeuronClient::ViewVector toward = camera.ToView(-camera.Focus().x, -camera.Focus().y, 0.0);
      dx = static_cast<float>(toward.right);
      dy = static_cast<float>(-toward.up);
    }
    const float inset = static_cast<float>(EDGE_INSET_MILLIMETERS * pixelsPerMillimeter);
    const float reach = std::max({std::abs(dx) / std::max(middleX - inset, 1.0f), std::abs(dy) / std::max(middleY - inset, 1.0f), 1e-6f});
    const double fromHome = std::hypot(home.value_or(CommonLogic::Vec2{}).x, home.value_or(CommonLogic::Vec2{}).y);
    scene.starEdge = SceneStarEdge{{middleX + dx / reach, middleY + dy / reach},
                                   std::format(L"{}  {:.1f} AU", Capitals(_input.starName), fromHome / METERS_PER_AU)};
  }

  // ── Tags, placed greedily: the star, then primaries and planets, then moons ───────────────────
  if (!_input.measure)
  {
    return scene;
  }
  std::vector<NeuronClient::Rect> taken = _input.covered;
  std::vector<std::pair<int, std::size_t>> order;
  for (std::size_t index = 0; index < scene.discs.size(); ++index)
  {
    const SceneDisc& disc = scene.discs[index];
    if (disc.foldedInto.has_value() || disc.depth <= 0.0 || disc.pixel.x < 0.0f || disc.pixel.x > viewport.width || disc.pixel.y < 0.0f ||
        disc.pixel.y > viewport.height)
    {
      continue;
    }
    taken.push_back({disc.pixel.x - disc.radiusPixels, disc.pixel.y - disc.radiusPixels, disc.pixel.x + disc.radiusPixels,
                     disc.pixel.y + disc.radiusPixels});
    const bool moon = disc.kind == SceneDiscKind::Body && disc.body.has_value() && PrimaryOf(system, *disc.body, scene.discs).has_value();
    // The star, then the home base, which is always tagged, then primaries and planets, then moons.
    const bool homeBase = disc.kind == SceneDiscKind::Body && disc.body.has_value() && disc.body == _input.home;
    order.emplace_back(disc.kind == SceneDiscKind::Star ? 0 : homeBase ? 1 : moon ? 3 : 2, index);
  }
  std::ranges::stable_sort(order, {}, &std::pair<int, std::size_t>::first);
  if (scene.starEdge.has_value())
  {
    // The star's tag along the edge it lies beyond, slid along it until it is clear of the discs.
    const NeuronClient::Size size = _input.measure(scene.starEdge->text, false);
    const float margin = static_cast<float>(EDGE_INSET_MILLIMETERS * pixelsPerMillimeter) * 0.5f;
    const NeuronClient::Point at = scene.starEdge->pixel;
    const bool upright = at.x < margin * 3.0f || at.x > viewport.width - margin * 3.0f;
    const bool right = at.x > viewport.width * 0.5f;
    const bool below = at.y > viewport.height * 0.5f;
    // Along the edge by _along, and in from it, toward the middle, by _inward.
    const auto place = [&](float _along, float _inward)
    {
      const float inX = upright ? (right ? -_inward : _inward) : 0.0f;
      const float inY = upright ? 0.0f : (below ? -_inward : _inward);
      const float x = std::clamp(at.x - size.width * 0.5f + (upright ? 0.0f : _along) + inX, margin,
                                 std::max(margin, viewport.width - margin - size.width));
      const float y = std::clamp(at.y - size.height * 0.5f + (upright ? _along : 0.0f) + inY, margin,
                                 std::max(margin, viewport.height - margin - size.height));
      return NeuronClient::Rect{x, y, x + size.width, y + size.height};
    };
    NeuronClient::Rect chosen = place(0.0f, 0.0f);
    bool clear = false;
    const float stride = upright ? size.height * 1.5f : size.width * 0.6f;
    const float inward = upright ? size.width * 0.6f : size.height * 1.5f;
    for (int row = 0; row < STAR_TAG_ROWS && !clear; ++row)
    {
      for (int step = 0; step < STAR_TAG_TRIES && !clear; ++step)
      {
        const int away = (step + 1) / 2; // 0, 1, 1, 2, 2, ...: one way, then the other
        const NeuronClient::Rect rect =
          place(static_cast<float>(away) * (step % 2 == 0 ? 1.0f : -1.0f) * stride, static_cast<float>(row) * inward);
        if (std::ranges::none_of(taken, [&](const NeuronClient::Rect& _other) { return Overlap(rect, _other); }))
        {
          chosen = rect;
          clear = true;
        }
      }
    }
    scene.starEdge->rect = chosen;
    taken.push_back(chosen);
  }
  const float gap = static_cast<float>(TAG_GAP_MILLIMETERS * pixelsPerMillimeter);
  const float padding = static_cast<float>(TAG_PADDING_MILLIMETERS * pixelsPerMillimeter);
  for (const auto& [priority, index] : order)
  {
    const SceneDisc& disc = scene.discs[index];
    SceneTag tag;
    tag.disc = index;
    tag.name = Capitals(disc.name);
    if (disc.foldedMoons > 0)
    {
      tag.name += std::format(L"  · {} moon{}", disc.foldedMoons, disc.foldedMoons == 1 ? L"" : L"s");
    }
    if (disc.kind == SceneDiscKind::Body && disc.body.has_value() && disc.body == _input.docked)
    {
      tag.name += L"  · YOU";
    }
    if (disc.kind == SceneDiscKind::Body && disc.body == _input.home)
    {
      tag.line = L"home base · live";
    }
    else if (disc.kind == SceneDiscKind::Primary && _input.home.has_value() && disc.group == system.BodyAt(*_input.home).group)
    {
      tag.line = L"home group · " + SceneDistanceText(std::hypot(disc.worldMeters.x, disc.worldMeters.y)) + L" from " + _input.starName;
    }
    else if (disc.kind != SceneDiscKind::Star)
    {
      const CommonLogic::Vec2 from = home.value_or(CommonLogic::Vec2{});
      tag.line = SceneDistanceText(std::hypot(disc.worldMeters.x - from.x, disc.worldMeters.y - from.y));
    }
    // A tag with no room for its whole line is tried again with a short one: "home group" for the
    // home group's primary, and the name alone for anything else.
    const bool homePrimary = tag.line.starts_with(L"home group");
    std::vector<std::wstring> lines = {tag.line};
    if (!tag.line.empty())
    {
      lines.emplace_back(homePrimary ? L"home group" : L"");
    }
    const float r = std::max(disc.radiusPixels, static_cast<float>(SCENE_FINDABLE_MILLIMETERS * pixelsPerMillimeter));
    const NeuronClient::Rect own = {disc.pixel.x - disc.radiusPixels, disc.pixel.y - disc.radiusPixels, disc.pixel.x + disc.radiusPixels,
                                    disc.pixel.y + disc.radiusPixels};
    const NeuronClient::Size name = _input.measure(tag.name, true);
    std::optional<std::pair<NeuronClient::Rect, std::size_t>> placed; // where, and with which line
    for (std::size_t choice = 0; choice < lines.size() && !placed.has_value(); ++choice)
    {
      const std::wstring& candidate = lines[choice];
      const NeuronClient::Size line = candidate.empty() ? NeuronClient::Size{} : _input.measure(candidate, false);
      const float width = std::max(name.width, line.width) + padding;
      const float height = name.height + line.height;
      // Above and below, a tag slides along to stay on the screen, as by a body near its edge.
      const float across = std::clamp(disc.pixel.x - width * 0.5f, 3.0f, std::max(3.0f, viewport.width - 3.0f - width));
      const std::array<NeuronClient::Point, 4> corners = {
        NeuronClient::Point{disc.pixel.x + r + gap, disc.pixel.y - height * 0.5f},
        NeuronClient::Point{disc.pixel.x - r - gap - width, disc.pixel.y - height * 0.5f},
        NeuronClient::Point{across, disc.pixel.y - r - gap - height},
        NeuronClient::Point{across, disc.pixel.y + r + gap},
      };
      for (const NeuronClient::Point corner : corners)
      {
        const NeuronClient::Rect rect = {corner.x, corner.y, corner.x + width, corner.y + height};
        const bool inside =
          rect.left > 2.0f && rect.top > 2.0f && rect.right < viewport.width - 2.0f && rect.bottom < viewport.height - 2.0f;
        const bool clear =
          std::ranges::none_of(taken, [&](const NeuronClient::Rect& _other) { return _other != own && Overlap(rect, _other); });
        if (inside && clear)
        {
          placed = std::pair{rect, choice};
          break;
        }
      }
    }
    // A body of the home group, and the home base above all, is tagged even with no room beside
    // it: set apart, farther out, with a line to it.
    const bool homeGroup = home.has_value() && disc.group.has_value() && _input.home.has_value() &&
                           (disc.group == system.BodyAt(*_input.home).group ||
                            (disc.kind == SceneDiscKind::Body && disc.body.has_value() &&
                             PrimaryOf(system, *disc.body, scene.discs) == PrimaryOf(system, *_input.home, scene.discs)));
    if (!placed.has_value() && homeGroup && disc.kind != SceneDiscKind::Star)
    {
      for (std::size_t choice = 0; choice < lines.size() && !placed.has_value(); ++choice)
      {
        const NeuronClient::Size line = lines[choice].empty() ? NeuronClient::Size{} : _input.measure(lines[choice], false);
        const float width = std::max(name.width, line.width) + padding;
        const float height = name.height + line.height;
        for (int circle = 1; circle <= LEADER_RINGS && !placed.has_value(); ++circle) // each farther out
        {
          const float away = r + gap + static_cast<float>(circle) * (height + gap);
          for (int direction = 0; direction < LEADER_DIRECTIONS && !placed.has_value(); ++direction)
          {
            const double angle = 2.0 * std::numbers::pi * static_cast<double>(direction) / LEADER_DIRECTIONS;
            const float cx = disc.pixel.x + static_cast<float>(std::cos(angle)) * (away + width * 0.5f);
            const float cy = disc.pixel.y + static_cast<float>(std::sin(angle)) * away;
            const NeuronClient::Rect rect = {cx - width * 0.5f, cy - height * 0.5f, cx + width * 0.5f, cy + height * 0.5f};
            const bool inside =
              rect.left > 2.0f && rect.top > 2.0f && rect.right < viewport.width - 2.0f && rect.bottom < viewport.height - 2.0f;
            if (inside && std::ranges::none_of(taken, [&](const NeuronClient::Rect& _other) { return Overlap(rect, _other); }))
            {
              placed = std::pair{rect, choice};
              tag.leader = true;
            }
          }
        }
      }
    }
    if (placed.has_value())
    {
      tag.rect = placed->first;
      tag.line = std::move(lines[placed->second]);
      taken.push_back(placed->first);
      scene.tags.push_back(std::move(tag));
    }
  }
  return scene;
}

std::optional<std::size_t> SystemScene::Pick(NeuronClient::Point _pixel, float _targetPixels) const
{
  std::optional<std::size_t> picked;
  float nearest = 0.0f;
  for (std::size_t index = 0; index < discs.size(); ++index)
  {
    const SceneDisc& disc = discs[index];
    if (disc.depth <= 0.0 || disc.foldedInto.has_value())
    {
      continue;
    }
    const float apart = std::hypot(_pixel.x - disc.pixel.x, _pixel.y - disc.pixel.y);
    const float reach = std::max(disc.radiusPixels, _targetPixels * 0.5f);
    // Of two that hold the touch, the nearer centre wins; at a tie the one drawn later, which is on top.
    if (apart <= reach && (!picked.has_value() || apart <= nearest))
    {
      picked = index;
      nearest = apart;
    }
  }
  return picked;
}

} // namespace GameApp
