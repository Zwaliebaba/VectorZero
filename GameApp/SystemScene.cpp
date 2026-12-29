#include "pch.h"

#include "SystemScene.h"

#include "BodyCard.h"
#include "LightDelay.h"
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

constexpr double KILOMETERS_TO_METERS = 1'000.0;
/// A sampled point this far off the view is too far to draw from: the run is cut there.
constexpr float RING_FAR_PIXELS = 100'000.0f;
constexpr double TAG_GAP_MILLIMETERS = 1.4;
constexpr double TAG_PADDING_MILLIMETERS = 3.4;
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

[[nodiscard]] double Smooth(double _low, double _high, double _value) noexcept
{
  const double t = std::clamp((_value - _low) / (_high - _low), 0.0, 1.0);
  return t * t * (3.0 - 2.0 * t);
}

/// The round times the light layer's rings stand at, 1-2-5 where that stays round (M56).
constexpr std::array<std::int64_t, 17> LIGHT_RING_MILLISECONDS = {500,       1'000,     2'000,      5'000,      10'000,    30'000,
                                                                  60'000,    120'000,   300'000,    600'000,    1'200'000, 1'800'000,
                                                                  3'600'000, 7'200'000, 14'400'000, 28'800'000, 57'600'000};

[[nodiscard]] std::uint32_t SceneKey(SceneDiscKind _kind, std::uint32_t _index) noexcept
{
  return (static_cast<std::uint32_t>(_kind) << 16U) | _index;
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

/// The disc of the primary _body goes round: its own group's primary, or the primary of the group its
/// group goes round, as Marrow goes round Hollin.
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

std::uint32_t SceneKeyOf(const SceneDisc& _disc) noexcept
{
  const std::uint32_t index = _disc.kind == SceneDiscKind::Body      ? (_disc.body.has_value() ? _disc.body->index : 0U)
                              : _disc.kind == SceneDiscKind::Primary ? (_disc.group.has_value() ? _disc.group->index : 0U)
                                                                     : 0U;
  return SceneKey(_disc.kind, index);
}

double SceneRadiusMillimeters(double _radiusKilometers, double _metersPerMillimeter) noexcept
{
  const double radius = _radiusKilometers > 0.0 ? _radiusKilometers : SCENE_UNMODELLED_RADIUS_KILOMETERS;
  const double scale = _metersPerMillimeter > 0.0 ? _metersPerMillimeter : SCENE_REFERENCE_SCALE;
  const double rule =
    SCENE_SIZE_MILLIMETERS * std::pow(radius / SCENE_SUN_RADIUS_KILOMETERS, SCENE_SIZE_EXPONENT) * std::cbrt(SCENE_REFERENCE_SCALE / scale);
  const double trueSize = radius * KILOMETERS_TO_METERS / scale;
  return std::max(rule, trueSize);
}

std::wstring SceneLightText(CommonLogic::SimDuration _delay)
{
  return DurationText(_delay) + L" light";
}

std::vector<SceneLightRing> SceneLightRings(double _acrossMeters, std::int32_t _delayScaleHundredths)
{
  std::vector<SceneLightRing> rings;
  if (_acrossMeters <= 0.0 || _delayScaleHundredths <= 0)
  {
    return rings;
  }
  // Eased over the logarithm of the size, so that a step of the zoom moves the fade alike anywhere (M36).
  const auto eased = [](double _least, double _most, double _widths)
  { return Smooth(std::log(_least), std::log(_most), std::log(_widths)); };
  const double metersPerSecond = 1.0 / CommonLogic::ScaledLightSeconds(1.0, _delayScaleHundredths);
  for (const std::int64_t milliseconds : LIGHT_RING_MILLISECONDS)
  {
    const double radius = static_cast<double>(milliseconds) / 1'000.0 * metersPerSecond;
    const double widths = radius / _acrossMeters;
    const double alpha = eased(LIGHT_RING_IN_LEAST_WIDTHS, LIGHT_RING_IN_MOST_WIDTHS, widths) *
                         (1.0 - eased(LIGHT_RING_OUT_LEAST_WIDTHS, LIGHT_RING_OUT_MOST_WIDTHS, widths));
    if (alpha > 0.0)
    {
      rings.push_back({milliseconds, radius, static_cast<float>(alpha)});
    }
  }
  return rings;
}

std::wstring SceneLightRingText(std::int64_t _milliseconds)
{
  constexpr std::int64_t SECOND = 1'000;
  constexpr std::int64_t MINUTE = 60 * SECOND;
  constexpr std::int64_t HOUR = 60 * MINUTE;
  if (_milliseconds < SECOND)
  {
    return std::format(L"light in {}.{} s", _milliseconds / SECOND, _milliseconds % SECOND / 100);
  }
  if (_milliseconds < MINUTE)
  {
    return std::format(L"light in {} s", _milliseconds / SECOND);
  }
  return _milliseconds < HOUR ? std::format(L"light in {} min", _milliseconds / MINUTE)
                              : std::format(L"light in {} h", _milliseconds / HOUR);
}

std::wstring SceneDistanceText(double _meters, std::int32_t _delayScaleHundredths)
{
  return DistanceText(_meters) + L" · " + SceneLightText(CommonLogic::LightDelay(_meters, _delayScaleHundredths));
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
    disc.sphere = static_cast<float>(Smooth(SCENE_POINT_LEAST_MILLIMETERS * pixelsPerMillimeter,
                                            SCENE_SPHERE_MOST_MILLIMETERS * pixelsPerMillimeter, static_cast<double>(disc.radiusPixels)));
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
  for (SceneDisc& disc : scene.discs)
  {
    if (disc.kind == SceneDiscKind::Body && disc.body.has_value())
    {
      disc.primary = PrimaryOf(system, *disc.body, scene.discs);
    }
  }

  const SceneMemory none;
  const SceneMemory& last = _input.memory != nullptr ? *_input.memory : none;

  // ── Rings: every orbit, round the star, round a parent group's centre, or round a group's centre ─
  const auto ring = [&](CommonLogic::Vec2 _center, const CommonLogic::Orbit& _orbit, std::uint32_t _mover)
  {
    const double radiusMeters = _orbit.radiusMeters;
    SceneRing drawn;
    drawn.centerMeters = _center;
    drawn.radiusMeters = radiusMeters;
    drawn.mover = _mover;
    const CommonLogic::Vec2 arm = _orbit.PositionAt(seconds);
    drawn.moverRadians = std::atan2(arm.y, arm.x);
    drawn.behindRadians = _orbit.periodSeconds >= 0.0 ? -1.0 : 1.0;
    // Its size is the analytic diameter at its centre's depth, so that it fades alike on every device
    // and at every turn (M41).
    const NeuronClient::Projected middle = camera.Project({_center.x, _center.y, 0.0});
    const double depth = middle.depth > 0.0 ? middle.depth : camera.Distance();
    const double diameterPixels = 2.0 * radiusMeters / camera.UnitsPerPixel() * camera.Distance() / depth;
    drawn.diameterMillimeters = diameterPixels / pixelsPerMillimeter;
    const double viewWidthMillimeters = viewport.width / pixelsPerMillimeter;
    drawn.alpha = static_cast<float>(Smooth(RING_FADE_IN_LEAST_MILLIMETERS, RING_FADE_IN_MOST_MILLIMETERS, drawn.diameterMillimeters) *
                                     (1.0 - Smooth(viewWidthMillimeters * RING_FADE_OUT_LEAST_WIDTHS,
                                                   viewWidthMillimeters * RING_FADE_OUT_MOST_WIDTHS, drawn.diameterMillimeters)));
    if (drawn.alpha <= 0.005f)
    {
      return;
    }
    drawn.trailAlpha =
      drawn.alpha * static_cast<float>(1.0 - Smooth(viewWidthMillimeters * TRAIL_FADE_LEAST_WIDTHS,
                                                    viewWidthMillimeters * TRAIL_FADE_MOST_WIDTHS, drawn.diameterMillimeters));
    // As many samples as keep each chord within a quarter pixel of the curve (M41).
    const double radiusPixels = diameterPixels * 0.5;
    const int samples = radiusPixels > RING_SAGITTA_PIXELS * 2.0
                          ? std::clamp(static_cast<int>(std::ceil(std::numbers::pi / std::acos(1.0 - RING_SAGITTA_PIXELS / radiusPixels))),
                                       RING_LEAST_SAMPLES, RING_MOST_SAMPLES)
                          : RING_LEAST_SAMPLES;
    std::vector<NeuronClient::Point> run;
    for (int sample = 0; sample <= samples; ++sample)
    {
      const double angle = 2.0 * std::numbers::pi * static_cast<double>(sample) / samples;
      const NeuronClient::Projected point =
        camera.Project({_center.x + radiusMeters * std::cos(angle), _center.y + radiusMeters * std::sin(angle), 0.0});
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
      run.push_back(point.pixel);
    }
    if (run.size() > 1)
    {
      drawn.runs.push_back(std::move(run));
    }
    if (!drawn.runs.empty())
    {
      scene.rings.push_back(std::move(drawn));
    }
  };
  for (std::size_t index = 0; index < system.GroupCount(); ++index)
  {
    const CommonLogic::GroupId group{static_cast<std::uint16_t>(index)};
    const CommonLogic::BoundGroup& bound = system.GroupAt(group);
    const CommonLogic::Vec2 around = bound.parent.has_value() ? system.GroupCenterAt(*bound.parent, seconds) : CommonLogic::Vec2{};
    ring(around, bound.orbit, SceneKey(SceneDiscKind::Primary, group.index));
  }
  for (std::size_t index = 0; index < system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    if (const std::optional<CommonLogic::Orbit>& orbit = system.BodyAt(body).orbit; orbit.has_value())
    {
      ring(system.GroupCenterAt(system.BodyAt(body).group, seconds), *orbit, SceneKey(SceneDiscKind::Body, body.index));
    }
  }

  // ── The star off the view: its light at the edge it lies beyond ─────────────────────────────
  const std::optional<CommonLogic::Vec2> home = _input.home.has_value() && _input.home->index < system.BodyCount()
                                                  ? std::optional<CommonLogic::Vec2>{system.BodyPositionAt(*_input.home, seconds)}
                                                  : std::nullopt;
  // The three figures are from the seat (Game/System-Map.md 2.19).
  const CommonLogic::Vec2 seat = _input.seatMeters.value_or(home.value_or(CommonLogic::Vec2{}));
  const auto starIndex = static_cast<std::size_t>(
    std::ranges::find_if(scene.discs, [](const SceneDisc& _disc) { return _disc.kind == SceneDiscKind::Star; }) - scene.discs.begin());
  const SceneDisc& star = scene.discs[starIndex];
  // e: how far the star's centre lies outside the view, in its glow's reach (M42). Behind the camera
  // it is as far as can be.
  const double glowReach = star.radiusPixels * SCENE_CORONA_REACH_SHARE + SCENE_CORONA_REACH_MILLIMETERS * pixelsPerMillimeter;
  const double outsideX = std::max({0.0, -static_cast<double>(star.pixel.x), static_cast<double>(star.pixel.x - viewport.width)});
  const double outsideY = std::max({0.0, -static_cast<double>(star.pixel.y), static_cast<double>(star.pixel.y - viewport.height)});
  const double outside = star.depth > 0.0 ? std::hypot(outsideX, outsideY) / std::max(glowReach, 1.0) : SCENE_STAR_EDGE_MOST_OUTSIDE * 10.0;
  if (outside > SCENE_STAR_EDGE_LEAST_OUTSIDE)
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
    scene.starEdge = SceneStarEdge{{middleX + dx / reach, middleY + dy / reach},
                                   Capitals(_input.starName) + L" · " + DistanceText(std::hypot(seat.x, seat.y))};
    scene.starEdge->outside = outside;
    scene.starEdge->glow = static_cast<float>(Smooth(SCENE_STAR_EDGE_LEAST_OUTSIDE, SCENE_STAR_EDGE_MOST_OUTSIDE, outside));
    scene.starEdge->tagged = outside > SCENE_STAR_EDGE_TAG_OUTSIDE;
  }

  // ── Tags, placed greedily, discs and the plane's marks alike, by the one priority order (M44) ───
  if (!_input.measure)
  {
    return scene;
  }
  std::vector<NeuronClient::Rect> taken = _input.covered;
  const float gap = static_cast<float>(TAG_GAP_MILLIMETERS * pixelsPerMillimeter);
  const float padding = static_cast<float>(TAG_PADDING_MILLIMETERS * pixelsPerMillimeter);
  const float findable = static_cast<float>(SCENE_FINDABLE_MILLIMETERS * pixelsPerMillimeter);
  const auto inside = [&](const NeuronClient::Rect& _rect)
  { return _rect.left > 2.0f && _rect.top > 2.0f && _rect.right < viewport.width - 2.0f && _rect.bottom < viewport.height - 2.0f; };
  const std::optional<std::size_t> homePrimary =
    _input.home.has_value() && _input.home->index < system.BodyCount() ? PrimaryOf(system, *_input.home, scene.discs) : std::nullopt;
  const auto inHomeGroup = [&](const SceneDisc& _disc)
  {
    if (!_input.home.has_value() || _input.home->index >= system.BodyCount() || !_disc.group.has_value())
    {
      return false;
    }
    return _disc.group == system.BodyAt(*_input.home).group ||
           (_disc.kind == SceneDiscKind::Body && _disc.body.has_value() && homePrimary.has_value() &&
            PrimaryOf(system, *_disc.body, scene.discs) == homePrimary);
  };
  // The scene's own words, where the screen gives none: the name and "YOU"; the
  // distance from home; and an order of the star last, home first, then home's group, then the rest.
  const auto ownWords = [&](std::size_t _index)
  {
    const SceneDisc& disc = scene.discs[_index];
    SceneWords words;
    std::wstring name = Capitals(disc.name);
    if (disc.kind == SceneDiscKind::Body && disc.body.has_value() && disc.body == _input.docked)
    {
      name += L" · YOU";
    }
    words.names = {name};
    std::wstring line;
    if (disc.kind == SceneDiscKind::Body && disc.body == _input.home)
    {
      line = _input.homeLine;
    }
    else if (disc.kind == SceneDiscKind::Primary && _input.home.has_value() && disc.group == system.BodyAt(*_input.home).group)
    {
      line = L"home group · " + DistanceText(std::hypot(disc.worldMeters.x, disc.worldMeters.y)) + L" from " + _input.starName;
    }
    else if (disc.kind != SceneDiscKind::Star)
    {
      line = SceneDistanceText(std::hypot(disc.worldMeters.x - seat.x, disc.worldMeters.y - seat.y), _input.delayScaleHundredths);
    }
    // A tag with no room for its whole line is tried again with a short one: "home group" for the
    // home group's primary, and the name alone for anything else.
    words.lines = {line};
    // The home base under siege or recovering keeps that much in its short line (C-06).
    constexpr std::wstring_view HOME_BASE = L"home base · ";
    if (line.starts_with(HOME_BASE) && line.size() > HOME_BASE.size() && line != L"home base · live")
    {
      words.lines.emplace_back(line.substr(HOME_BASE.size()));
    }
    if (!line.empty())
    {
      words.lines.emplace_back(line.starts_with(L"home group") ? L"home group" : L"");
    }
    const bool homeBody =
      disc.kind == SceneDiscKind::Body && disc.body.has_value() && (disc.body == _input.home || disc.body == _input.docked);
    words.priority = disc.kind == SceneDiscKind::Star ? ScenePriority::Star
                     : homeBody                       ? ScenePriority::Seat
                     : inHomeGroup(disc)              ? ScenePriority::HomeGroup
                                                      : ScenePriority::FarPlace;
    words.always = disc.kind != SceneDiscKind::Star && inHomeGroup(disc);
    return words;
  };
  struct Candidate
  {
    ScenePriority priority = ScenePriority::HomeGroup;
    int within = 0; // primaries and planets before moons
    std::size_t disc = SceneTag::NO_DISC;
    std::optional<std::size_t> mark;
    SceneWords words;
  };
  std::vector<Candidate> candidates;
  for (std::size_t index = 0; index < scene.discs.size(); ++index)
  {
    const SceneDisc& disc = scene.discs[index];
    if (disc.depth <= 0.0 || disc.pixel.x < 0.0f || disc.pixel.x > viewport.width || disc.pixel.y < 0.0f || disc.pixel.y > viewport.height)
    {
      continue;
    }
    taken.push_back({disc.pixel.x - disc.radiusPixels, disc.pixel.y - disc.radiusPixels, disc.pixel.x + disc.radiusPixels,
                     disc.pixel.y + disc.radiusPixels});
    std::optional<SceneWords> told = _input.describe ? _input.describe(scene, index) : std::nullopt;
    SceneWords words = told.has_value() ? std::move(*told) : ownWords(index);
    if (words.names.empty() || words.lines.empty())
    {
      const SceneWords own = ownWords(index);
      words.names = words.names.empty() ? own.names : words.names;
      words.lines = words.lines.empty() ? own.lines : words.lines;
    }
    const bool moon = disc.kind == SceneDiscKind::Body && disc.body.has_value() && PrimaryOf(system, *disc.body, scene.discs).has_value();
    candidates.push_back({words.priority, moon ? 1 : 0, index, std::nullopt, std::move(words)});
  }
  for (std::size_t index = 0; index < _input.marks.size(); ++index)
  {
    const SceneMarkTag& mark = _input.marks[index];
    const float r = mark.radiusPixels;
    taken.push_back({mark.pixel.x - r, mark.pixel.y - r, mark.pixel.x + r, mark.pixel.y + r});
    if (mark.pixel.x < 0.0f || mark.pixel.x > viewport.width || mark.pixel.y < 0.0f || mark.pixel.y > viewport.height || mark.names.empty())
    {
      continue;
    }
    SceneWords words;
    words.priority = mark.priority;
    words.names = mark.names;
    words.lines = mark.lines.empty() ? std::vector<std::wstring>{L""} : mark.lines;
    words.always = mark.always;
    words.framed = mark.framed;
    candidates.push_back({mark.priority, 0, SceneTag::NO_DISC, index, std::move(words)});
  }
  std::ranges::stable_sort(candidates, [](const Candidate& _a, const Candidate& _b)
                           { return _a.priority != _b.priority ? _a.priority < _b.priority : _a.within < _b.within; });

  for (Candidate& candidate : candidates)
  {
    const bool isDisc = candidate.disc != SceneTag::NO_DISC;
    const NeuronClient::Point center = isDisc ? scene.discs[candidate.disc].pixel : _input.marks[*candidate.mark].pixel;
    const float radius = isDisc ? scene.discs[candidate.disc].radiusPixels : _input.marks[*candidate.mark].radiusPixels;
    // The star's tag stands clear of the bright core of its corona, so its words read (AC-11).
    const bool theStar = isDisc && scene.discs[candidate.disc].kind == SceneDiscKind::Star;
    const float r = std::max(theStar ? radius * SCENE_STAR_TAG_CLEAR_SHARE : radius, findable);
    const NeuronClient::Rect own = {center.x - radius, center.y - radius, center.x + radius, center.y + radius};
    const std::uint32_t key = isDisc ? SceneKeyOf(scene.discs[candidate.disc]) : (0xFF00'0000U | _input.marks[*candidate.mark].key);
    const std::vector<std::wstring>& names = candidate.words.names;
    const std::vector<std::wstring>& lines = candidate.words.lines;
    const auto size = [&](std::size_t _name, std::size_t _line)
    {
      const NeuronClient::Size name = _input.measure(names[_name], true);
      const NeuronClient::Size line = lines[_line].empty() ? NeuronClient::Size{} : _input.measure(lines[_line], false);
      const float side = candidate.words.framed ? static_cast<float>(SCENE_FRAME_SIDE_MILLIMETERS * pixelsPerMillimeter) : padding;
      const float foot = candidate.words.framed ? static_cast<float>(SCENE_FRAME_FOOT_MILLIMETERS * pixelsPerMillimeter) : 0.0f;
      return NeuronClient::Size{std::max(name.width, line.width) + side, name.height + line.height + foot};
    };
    struct Placed
    {
      NeuronClient::Rect rect;
      std::size_t name = 0;
      std::size_t line = 0;
      bool leader = false;
    };
    std::optional<Placed> placed;
    for (std::size_t name = 0; name < names.size() && !placed.has_value(); ++name)
    {
      for (std::size_t choice = 0; choice < lines.size() && !placed.has_value(); ++choice)
      {
        const auto [width, height] = size(name, choice);
        // Above and below, a tag slides along to stay on the screen, as by a body near its edge.
        const float across = std::clamp(center.x - width * 0.5f, 3.0f, std::max(3.0f, viewport.width - 3.0f - width));
        const std::array<NeuronClient::Point, 4> corners = {
          NeuronClient::Point{center.x + r + gap, center.y - height * 0.5f},
          NeuronClient::Point{center.x - r - gap - width, center.y - height * 0.5f},
          NeuronClient::Point{across, center.y - r - gap - height},
          NeuronClient::Point{across, center.y + r + gap},
        };
        // The corner it took last frame first, while that is still free (M40); then the rest in order.
        std::array<std::size_t, 4> tries = {0, 1, 2, 3};
        if (const std::uint8_t* remembered = last.tagCorner.Find(key); remembered != nullptr && *remembered < 4)
        {
          std::ranges::rotate(tries.begin(), tries.begin() + *remembered, tries.begin() + *remembered + 1);
        }
        for (const std::size_t corner : tries)
        {
          const NeuronClient::Rect rect = {corners[corner].x, corners[corner].y, corners[corner].x + width, corners[corner].y + height};
          const bool clear =
            std::ranges::none_of(taken, [&](const NeuronClient::Rect& _other) { return _other != own && Overlap(rect, _other); });
          if (inside(rect) && clear)
          {
            placed = Placed{rect, name, choice};
            scene.memory.tagCorner[key] = static_cast<std::uint8_t>(corner);
            break;
          }
        }
      }
    }
    // What must be tagged is tagged even with no room beside it: set apart, farther out, with a line
    // to it; and a mark, failing that, over what is there.
    for (std::size_t name = 0; !placed.has_value() && candidate.words.always && name < names.size(); ++name)
    {
      for (std::size_t choice = 0; choice < lines.size() && !placed.has_value(); ++choice)
      {
        const auto [width, height] = size(name, choice);
        for (int circle = 1; circle <= LEADER_RINGS && !placed.has_value(); ++circle) // each farther out
        {
          const float away = r + gap + static_cast<float>(circle) * (height + gap);
          for (int direction = 0; direction < LEADER_DIRECTIONS && !placed.has_value(); ++direction)
          {
            const double angle = 2.0 * std::numbers::pi * static_cast<double>(direction) / LEADER_DIRECTIONS;
            const float cx = center.x + static_cast<float>(std::cos(angle)) * (away + width * 0.5f);
            const float cy = center.y + static_cast<float>(std::sin(angle)) * away;
            const NeuronClient::Rect rect = {cx - width * 0.5f, cy - height * 0.5f, cx + width * 0.5f, cy + height * 0.5f};
            if (inside(rect) && std::ranges::none_of(taken, [&](const NeuronClient::Rect& _other) { return Overlap(rect, _other); }))
            {
              placed = Placed{rect, name, choice, true};
            }
          }
        }
      }
    }
    if (!placed.has_value() && candidate.words.always && candidate.mark.has_value())
    {
      const auto [width, height] = size(0, 0);
      const float left = std::clamp(center.x + r + gap, 3.0f, std::max(3.0f, viewport.width - 3.0f - width));
      placed = Placed{{left, center.y - height * 0.5f, left + width, center.y + height * 0.5f}, 0, 0};
    }
    // Its share of its room moves towards having it or not at one over SCENE_TAG_FADE_SECONDS a
    // second (D228). A tag new to the scene, come in across the edge, takes its share at once: it
    // slides in.
    const SceneMemory::TagRoom* before = last.tagRoom.Find(key);
    // A tag that gains or loses its frame as the view moves fades out as it was, and in as it is, so that
    // no plate pops (M54, AC-17). One tapped, or let go, changes at once.
    const bool chosen = candidate.priority == ScenePriority::Selection;
    if (before != nullptr && before->share > 0.0f && before->framed != candidate.words.framed && before->chosen == chosen &&
        _input.clockSeconds.has_value() && last.clockSeconds.has_value())
    {
      placed.reset();
    }
    const float target = placed.has_value() ? 1.0f : 0.0f;
    float share = target;
    if (before != nullptr && _input.clockSeconds.has_value() && last.clockSeconds.has_value())
    {
      const double step = std::max(*_input.clockSeconds - *last.clockSeconds, 0.0) / SCENE_TAG_FADE_SECONDS;
      share = before->share + std::clamp(target - before->share, static_cast<float>(-step), static_cast<float>(step));
    }
    if (!placed.has_value())
    {
      // Out of room: fading where it last stood beside its body, over what took the room, and holding none.
      if (share > 0.0f && before != nullptr)
      {
        SceneMemory::TagRoom room = *before;
        room.share = share;
        SceneTag tag;
        tag.disc = candidate.disc;
        tag.mark = candidate.mark;
        tag.name = room.name;
        tag.line = room.line;
        tag.rect = {center.x + room.offset.left, center.y + room.offset.top, center.x + room.offset.right, center.y + room.offset.bottom};
        tag.leader = room.leader;
        tag.alpha = Smooth(0.0f, 1.0f, share);
        tag.roomless = true;
        tag.framed = room.framed;
        scene.fading = true;
        scene.memory.tagRoom[key] = std::move(room);
        scene.tags.push_back(std::move(tag));
      }
      else
      {
        // Drawn with no room: held at nothing, so that the room it finds later fades it in rather than
        // pops it. Every moon is drawn at every zoom now, so this is how its tag first comes (D236).
        SceneMemory::TagRoom room;
        room.share = 0.0f;
        scene.memory.tagRoom[key] = std::move(room);
      }
      continue;
    }
    SceneTag tag;
    tag.disc = candidate.disc;
    tag.mark = candidate.mark;
    tag.name = names[placed->name];
    tag.line = lines[placed->line];
    tag.rect = placed->rect;
    tag.leader = placed->leader;
    tag.framed = candidate.words.framed;
    // Eased, so that its first and last frames are faint: at 60 Hz a frame moves the share by 0.08,
    // which eases to 0.018, under M36's 5% (D236).
    tag.alpha = Smooth(0.0f, 1.0f, share);
    scene.fading = scene.fading || share < 1.0f;
    scene.memory.tagRoom[key] = {
      share,
      tag.name,
      tag.line,
      {placed->rect.left - center.x, placed->rect.top - center.y, placed->rect.right - center.x, placed->rect.bottom - center.y},
      placed->leader,
      candidate.words.framed,
      chosen};
    taken.push_back(placed->rect);
    scene.tags.push_back(std::move(tag));
  }
  scene.memory.clockSeconds = _input.clockSeconds;

  // The star's tag along the edge it lies beyond, last of all (its light keeps it findable, D200),
  // slid along the edge until it is clear of what was placed.
  if (scene.starEdge.has_value() && scene.starEdge->tagged)
  {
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
    if (disc.depth <= 0.0)
    {
      continue;
    }
    const auto hold = [&](std::size_t _means, NeuronClient::Point _at, float _reach)
    {
      // Of two that hold the touch, the nearer centre wins; at a tie the one drawn later, which is on top.
      const float apart = std::hypot(_pixel.x - _at.x, _pixel.y - _at.y);
      if (apart <= _reach && (!picked.has_value() || apart <= nearest))
      {
        picked = _means;
        nearest = apart;
      }
    };
    hold(Huddled(index, _targetPixels) ? disc.primary.value_or(index) : index, disc.pixel,
         std::max(disc.radiusPixels, _targetPixels * 0.5f));
  }
  return picked;
}

bool SystemScene::Huddled(std::size_t _index, float _targetPixels) const noexcept
{
  if (_index >= discs.size())
  {
    return false;
  }
  const SceneDisc& moon = discs[_index];
  if (!moon.primary.has_value() || *moon.primary >= discs.size() || moon.depth <= 0.0)
  {
    return false;
  }
  const SceneDisc& primary = discs[*moon.primary];
  const float half = _targetPixels * 0.5f;
  return primary.depth > 0.0 && std::abs(moon.pixel.x - primary.pixel.x) <= half && std::abs(moon.pixel.y - primary.pixel.y) <= half;
}

} // namespace GameApp
