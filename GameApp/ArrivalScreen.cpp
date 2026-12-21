#include "pch.h"

#include "ArrivalScreen.h"

#include "BaseArt.h"
#include "Module.h"
#include "SeatText.h"
#include "Tuning.h"
#include "StationParts.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Color;
using NeuronClient::Point;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

/// The story's premise (D277, D352; Game/Story.md, section 3), told here on every device as the ship closes on the dark
/// station (D309): its three sentences, one to a quiet frame (D330), with how many words each has.
constexpr std::array<std::wstring_view, 3> PREMISE_LINES = {L"You are not the first to come to Valen.",
                                                            L"StarWatch sent an expedition before you,\nand it never sent word home.",
                                                            L"Its ships are still out there, dark, where they stopped."};
/// Where a line breaks before it wraps: where its sense does, not where its width runs out (D353). It is never drawn.
constexpr wchar_t PREMISE_BREAK = L'\n';
constexpr std::array<std::int64_t, 3> PREMISE_LINE_WORDS = {9, 12, 10};
/// The three as one, as it stands at the lock when motion is reduced (D331).
constexpr std::wstring_view PREMISE =
  L"You are not the first to come to Valen. StarWatch sent an expedition before you, and it never sent word home. Its "
  L"ships are still out there, dark, where they stopped.";
constexpr std::wstring_view BRING_UP = L"Bring the station up";
/// Why the station is brought up, over the control (D352).
constexpr std::wstring_view CHARTER = L"Your charter: restore the outpost.";
constexpr std::wstring_view SKIP = L"Skip";

constexpr NeuronClient::WidgetId SKIP_ID = NeuronClient::MakeId("arrival-skip");
constexpr NeuronClient::WidgetId BRING_UP_ID = NeuronClient::MakeId("arrival-bring-up");

/// The premise is no wider than this, and as wide as the frame less its gutters on a phone.
constexpr double PREMISE_WIDTH_MILLIMETERS = 138.0;
constexpr float PREMISE_EM_SHARE = 1.32f; // of the body's size
/// The control is at least this wide.
constexpr double CONTROL_WIDTH_MILLIMETERS = 60.0;
/// The charter stands on a plate, as a label laid over the world does on the base screen: the ice is behind it. Its
/// words are set smaller than the control's, so that the plate is the control's width wherever they fit in it.
constexpr float CHARTER_EM_SHARE = 0.98f; // of the body's size
constexpr float CHARTER_PLATE_ALPHA = 0.92f;
constexpr double CHARTER_PLATE_CORNER_MILLIMETERS = 0.8;

/// How bright Hollin is drawn, as the base screen draws it behind the station.
constexpr float HOLLIN_SHADE = 0.55f;
/// A work on the limb is some 850 km away: its lamps are a point of light and their glow, the same few pixels at every
/// size class, as the base screen draws them; they stand this share of the frame's width either side of the axis.
constexpr float WORK_SHARE = 0.11f;
constexpr float WORK_BELOW_PIXELS = 2.0f;
constexpr float WORK_LAMP_PIXELS = 1.5f;
constexpr float WORK_GLOW_PIXELS = 5.0f;
constexpr Color WORK_LAMP = {1.0f, 0.88f, 0.66f, 1.0f};

/// A drag across the whole frame turns the view half round, and one down its whole height a quarter; the view looks no
/// further up or down than this.
constexpr double LOOK_PITCH_MOST_RADIANS = 0.6;

constexpr Color BLACK = {0.0f, 0.0f, 0.0f, 1.0f};

/// Under this the core's face sends no light the eye sees, and MeshGlowPS.hlsl gives it none: it is not drawn.
constexpr double CORE_DARK_KELVIN = 500.0;

[[nodiscard]] float Clamp01(float _value) noexcept
{
  return std::clamp(_value, 0.0f, 1.0f);
}

/// The box the corners _corners are drawn in, if every one is in front of the camera.
[[nodiscard]] std::optional<Rect> BoxOf(const ArrivalCamera& _camera, std::span<const std::array<double, 3>> _corners)
{
  std::optional<Rect> box;
  for (const std::array<double, 3>& corner : _corners)
  {
    const std::optional<Point> at = _camera.ScreenAt(corner);
    if (!at.has_value())
    {
      return std::nullopt;
    }
    box = box.has_value()
            ? Rect{std::min(box->left, at->x), std::min(box->top, at->y), std::max(box->right, at->x), std::max(box->bottom, at->y)}
            : Rect{at->x, at->y, at->x, at->y};
  }
  return box;
}

} // namespace

double ArrivalScreen::LookPitchRadians() const noexcept
{
  return std::clamp(m_pitch.Radians(), -LOOK_PITCH_MOST_RADIANS, LOOK_PITCH_MOST_RADIANS);
}

void ArrivalScreen::ReadInput(const NeuronClient::Ui& _ui, const Rect& _area, std::int64_t _nowMilliseconds, ArrivalResult& _result)
{
  const auto onControl = [&](Point _at)
  {
    return (m_layout.skip.has_value() && m_layout.skip->Contains(_at)) || (m_layout.bringUp.has_value() && m_layout.bringUp->Contains(_at));
  };
  for (const NeuronClient::InputEvent& event : _ui.Input())
  {
    switch (event.kind)
    {
    case NeuronClient::InputKind::PanStart:
      m_looking = _area.Contains(event.position) && !onControl(event.position);
      break;
    case NeuronClient::InputKind::Pan:
      if (m_looking && _area.Width() > 0.0f && _area.Height() > 0.0f)
      {
        // The world goes with the finger: a drag to the right turns the view to the left, one down tips it up.
        m_yaw.Drag(static_cast<double>(event.delta.x) / static_cast<double>(_area.Width()) * std::numbers::pi);
        m_pitch.Drag(-static_cast<double>(event.delta.y) / static_cast<double>(_area.Height()) * std::numbers::pi * 0.5);
      }
      break;
    case NeuronClient::InputKind::PanEnd:
    case NeuronClient::InputKind::Cancel:
    case NeuronClient::InputKind::Pinch:
      if (m_looking || m_yaw.Dragging())
      {
        m_yaw.Release(_nowMilliseconds);
        m_pitch.Release(_nowMilliseconds);
      }
      m_looking = false;
      break;
    case NeuronClient::InputKind::KeyDown:
      if (event.key == NeuronClient::Key::Enter && !event.repeat && m_arrival.BringUp(_nowMilliseconds))
      {
        _result.begun = true;
      }
      break;
    case NeuronClient::InputKind::Press:
    case NeuronClient::InputKind::Tap:
    case NeuronClient::InputKind::LongPress:
    case NeuronClient::InputKind::Wheel:
    case NeuronClient::InputKind::Twist:
    case NeuronClient::InputKind::Tilt:
    case NeuronClient::InputKind::TwoFingersUp:
    case NeuronClient::InputKind::KeyUp:
      break;
    }
  }
  if (_ui.EscapePressed())
  {
    m_arrival.Skip(_nowMilliseconds);
  }
  m_yaw.Advance(_nowMilliseconds);
  m_pitch.Advance(_nowMilliseconds);
}

ArrivalResult ArrivalScreen::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, std::int64_t _nowMilliseconds)
{
  ArrivalResult result;
  // The frame shows the phase it began in: a frame whose Escape skips the climb still draws the "Skip" it answered, and
  // the base screen takes over on the next.
  ArrivalPhase phase = m_arrival.Phase(_nowMilliseconds);
  float standing = m_arrival.ControlShare(_nowMilliseconds);
  ReadInput(_ui, _area, _nowMilliseconds, result);
  // Read the old controls first. Landing at the lock never counts as choosing to start.
  if (_ui.ReducedMotion())
  {
    m_arrival.Skip(_nowMilliseconds);
    // The frame accepting Enter still presents the docked view, just as a tap does. The next
    // frame belongs to the lit station. Never submit an empty intermediate arrival frame. A frame that lands at the
    // lock, from the film or from the moment before the control, shows the control it landed with.
    if (m_arrival.Phase(_nowMilliseconds) == ArrivalPhase::Docked)
    {
      phase = ArrivalPhase::Docked;
      standing = m_arrival.ControlShare(_nowMilliseconds);
    }
    if (!m_looking)
    {
      m_yaw = {};
      m_pitch = {};
    }
  }
  // A cut brings the free look home (D330): each shot opens on its own camera.
  if (const std::size_t shown = m_arrival.ShotIndex(_nowMilliseconds); shown != m_shot)
  {
    m_shot = shown;
    m_yaw = {};
    m_pitch = {};
  }
  const NeuronClient::Theme& theme = _ui.Colors();
  const std::int64_t now = _nowMilliseconds;
  m_layout = {};

  const StationPlan plan = PlanStation(_base, StationGeometryOf(m_table));
  float commandFoot = 0.0f;
  float lockHeight = 0.0f;
  for (const StationSection& section : plan.sections)
  {
    if (section.kind == StationSectionKind::Module && section.module == ModuleKind::Command)
    {
      commandFoot = section.footMeters;
      lockHeight = section.footMeters + plan.geometry.lock[1];
    }
  }
  const double turn = STATION_REST_RADIANS;
  const double aspect = static_cast<double>(std::max(1.0f, _area.Width())) / static_cast<double>(std::max(1.0f, _area.Height()));
  const ArrivalCamera camera(ArrivalViewAt(m_arrival, plan, turn, aspect, m_yaw.Radians(), LookPitchRadians(), now), _ui.Bounds());
  m_hearing = ArrivalHearingAt(m_arrival, plan, turn, lockHeight, aspect, m_yaw.Radians(), LookPitchRadians(), now);
  const std::array<float, 3> sun = ArrivalSunToward(turn);
  const std::array<float, 3> seenSun = camera.Seen(sun);
  const float skyShare = m_arrival.SkyShare(now);

  _ui.Draw().FillRect(_area, BLACK);

  // Cradle, straight below, its centre the orbit's height and its radius under the camera (Design/Game/Station.md section 3).
  // Its disc is the circle through its horizon at the middle column and at the frame's farther edge, as the base screen
  // draws its limb: the horizon is a gentle curve from 200 km up.
  const double below = STATION_BODY_RADIUS_METERS + STATION_ORBIT_HEIGHT_METERS + camera.Eye()[1];
  const Point middle = _ui.Bounds().Center();
  const std::optional<float> horizonTop = camera.HorizonAt(middle.x, STATION_BODY_RADIUS_METERS, below);
  std::optional<Point> limbCenter;
  float limbRadius = 0.0f;
  if (horizonTop.has_value())
  {
    const float edge = std::max(middle.x - _area.left, _area.right - middle.x);
    const float sag =
      std::max(0.5f, camera.HorizonAt(middle.x + edge, STATION_BODY_RADIUS_METERS, below).value_or(*horizonTop + 0.5f) - *horizonTop);
    limbRadius = std::min((edge * edge + sag * sag) / (2.0f * sag), 1.0e6f);
    limbCenter = Point{middle.x, *horizonTop + limbRadius};
  }

  // Hollin, opposite the star and full (D193), where it truly is: behind the player as the ship comes in.
  const std::array<float, 3> hollinToward = {-sun[0], -sun[1], -sun[2]};
  const std::optional<Point> hollinCenter = camera.SkyAt(hollinToward);
  const float hollinRadius = camera.FocalPixels() * static_cast<float>(std::tan(HollinAngularRadiusRadians()));

  // The sky (D307), dimmed by what of the view is lit (D193): the ice's day side, not its night, and Hollin's. A dark
  // station adds nothing.
  const LitNearBody ice = {camera.NearBody(), seenSun, NeuronClient::Size{_ui.Bounds().Width(), _ui.Bounds().Height()}};
  {
    std::vector<LitDisc> discs;
    if (hollinCenter.has_value())
    {
      discs.push_back({*hollinCenter, hollinRadius, seenSun, HOLLIN_SHADE});
    }
    StationSky sky = camera.Sky();
    sky.brightness = SkyBrightness(LitShare(_area, discs, {}, &ice));
    DrawStationSky(_ui, _area, sky);
  }
  if (hollinCenter.has_value())
  {
    const SurfaceLook hollin = SurfaceFor(L"Hollin");
    _ui.Draw().FillSurface(*hollinCenter, hollinRadius, hollin.palette, hollin.seed,
                           Color{HOLLIN_SHADE, HOLLIN_SHADE, HOLLIN_SHADE, HOLLIN_SHADE}, seenSun[0], seenSun[1], seenSun[2]);
  }
  if (limbCenter.has_value())
  {
    const SurfaceLook look = SurfaceFor(_base.place);
    if (look.palette == NeuronClient::SurfacePalette::Rust || look.palette == NeuronClient::SurfacePalette::Ice)
    {
      _ui.Draw().FillGlow(*limbCenter, limbRadius * 1.04f, theme.accent.WithAlpha(0.12f));
    }
    // The ice below, each pixel lit from the ground's own normal (ADR-041): turned from the star it dims to a sharp
    // terminator and a black band of night at the horizon, which still hides the stars.
    _ui.Draw().FillSurfaceNear(_area, ice.view, look.palette, look.seed, Color{1.0f, 1.0f, 1.0f, 1.0f}, seenSun[0], seenSun[1], seenSun[2]);
  }

  // The station and the ship (ADR-072). While the station is dark its only light is reflected sunlight: the star's, at the
  // 18 W/m² the limb is drawn in, and the fill the ice below gives back. No lamp and no ambient: a shape that hides
  // stars, lit at its edges from behind. Brought up, its lamps come on as the light climbs from Command both ways, and the
  // light it spills fills its shadows.
  const float climbed = m_arrival.ClimbShare(now);
  if (m_table != nullptr)
  {
    NeuronClient::MeshScene scene;
    scene.clip = camera.Clip();
    scene.starToward = {sun[0], sun[1], sun[2], 0.0f};
    scene.starColor = LinearFromDisplay(STATION_STAR_COLOR);
    const StationFill fill = StationIceFill(scene.starToward);
    scene.fillToward = fill.toward;
    scene.fillColor = fill.color;
    const std::array<float, 4> ambient = LinearFromDisplay(STATION_AMBIENT);
    scene.ambient = {ambient[0] * climbed, ambient[1] * climbed, ambient[2] * climbed, 0.0f};
    scene.materials = m_table->palette;
    // Where the camera stands, which the plume's light is summed from (C-46).
    scene.eye = {static_cast<float>(camera.Eye()[0]), static_cast<float>(camera.Eye()[1]), static_cast<float>(camera.Eye()[2]), 0.0f};
    std::vector<NeuronClient::MeshInstance> instances = StationInstances(*m_table, plan, turn);
    const float span = std::max(commandFoot, plan.heightMeters - commandFoot);
    for (NeuronClient::MeshInstance& instance : instances)
    {
      // The part's foot is the fourth column of its second row: its height up the spire.
      instance.lamp = instance.lamp > 0.0f ? m_arrival.LampAt(instance.world[7], commandFoot, span, now) : 0.0f;
    }
    // The seat's own ship (D302), its running lights lit.
    bool shipMoves = false;
    if (const std::optional<std::size_t> ship = m_table->Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SeatShip));
        ship.has_value())
    {
      NeuronClient::MeshInstance hull;
      hull.part = static_cast<std::uint32_t>(*ship);
      hull.world = ArrivalShipPose(m_arrival, turn, lockHeight, plan.geometry, now);
      hull.lamp = 1.0f;
      hull.flags = NeuronClient::MESH_INSTANCE_HIGHLIGHTS;
      // While it comes in it moves against the station: its running lights' maps are made every frame, and it casts no
      // shadow from the station's lamps (ADR-078). Docked, it is part of the station.
      shipMoves = !(ArrivalShipPose(m_arrival, turn, lockHeight, plan.geometry, now + 1) == hull.world);
      if (shipMoves)
      {
        hull.flags |= NeuronClient::MESH_INSTANCE_MOVES;
      }
      instances.push_back(hull);
      m_layout.ship = camera.ScreenAt({hull.world[3], hull.world[7], hull.world[11]});
      const NeuronClient::ModelPart& part = m_table->parts[*ship];
      std::array<std::array<double, 3>, 8> corners = {};
      for (std::size_t corner = 0; corner < corners.size(); ++corner)
      {
        const std::array<float, 3> local = {(corner & 1) != 0 ? part.boundsMax[0] : part.boundsMin[0],
                                            (corner & 2) != 0 ? part.boundsMax[1] : part.boundsMin[1],
                                            (corner & 4) != 0 ? part.boundsMax[2] : part.boundsMin[2]};
        const std::array<float, 3> world = NeuronClient::MeshPointAt(hull.world, local);
        corners[corner] = {world[0], world[1], world[2]};
      }
      m_layout.shipBox = BoxOf(camera, corners);
    }
    // The wreck of a ship of the first expedition (D330): a survey ship, its lamps dark, in one slow tumble where it
    // stopped, lit by the star as Hollin behind it is.
    if (const std::optional<std::size_t> wreck = m_table->Find(static_cast<std::uint32_t>(NeuronClient::StationPart::SurveyShip));
        wreck.has_value())
    {
      NeuronClient::MeshInstance hull;
      hull.part = static_cast<std::uint32_t>(*wreck);
      hull.world = ArrivalWreckPose(turn, lockHeight, plan.geometry, m_arrival.FilmMilliseconds(now));
      hull.lamp = 0.0f;
      hull.flags = NeuronClient::MESH_INSTANCE_MOVES;
      instances.push_back(hull);
      m_layout.wreck = camera.ScreenAt({hull.world[3], hull.world[7], hull.world[11]});
    }
    // Its engine (C-36, D193): a nuclear thermal engine burning hydrogen, whose hydrogen is dark and whose bell the
    // hydrogen cools. What gives light of its own is the core's exit face seen through the throat, at the core's
    // temperature until the cut-off, then cooling as the core's power is brought down; and that light falls on the bell
    // round it (C-46). Its light on the station beyond the bell is not drawn (ADR-073).
    const NeuronClient::MeshTransform exhaust = ArrivalExhaustPose(m_arrival, turn, lockHeight, plan.geometry, now);
    std::vector<NeuronClient::MeshLight> coreLights;
    if (const std::optional<std::size_t> hot = m_table->Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Exhaust));
        hot.has_value() && m_arrival.CoreHeat(now) * ARRIVAL_CORE_KELVIN >= CORE_DARK_KELVIN)
    {
      NeuronClient::MeshInstance core;
      core.part = static_cast<std::uint32_t>(*hot);
      core.world = exhaust;
      core.lamp = static_cast<float>(m_arrival.CoreHeat(now));
      core.flags = NeuronClient::MESH_INSTANCE_HOT;
      instances.push_back(core);
      if (const std::optional<NeuronClient::MeshLight> light =
            ArrivalCoreLight(exhaust, m_table->parts[*hot], m_arrival.CoreHeat(now) * ARRIVAL_CORE_KELVIN, scene.starColor, shipMoves);
          light.has_value())
      {
        coreLights.push_back(*light);
      }
    }
    // Its plume (C-46, D355), while the engine burns: by the owner's choice the burn is seen, as the core's own fuel
    // shed in grains that glow as they cool. The glow's pass sums it along each line of sight from the eye.
    if (const std::optional<std::size_t> plume = m_table->Find(static_cast<std::uint32_t>(NeuronClient::StationPart::Plume));
        plume.has_value() && m_arrival.BurnShare(now) > 0.0f)
    {
      NeuronClient::MeshInstance dust;
      dust.part = static_cast<std::uint32_t>(*plume);
      dust.world = exhaust;
      dust.lamp = m_arrival.BurnShare(now);
      dust.flags = NeuronClient::MESH_INSTANCE_PLUME;
      instances.push_back(dust);
    }
    // The lamps' lights (ADR-078), each going up with its part's lamps as the light climbs, and the core's.
    const StationLights lit = LightStation(*m_table, instances, coreLights);
    _ui.Draw().DrawMeshes(scene, instances, lit.lights, lit.assignment.indices);
  }

  // The station's box: about its axis as far as its widest part reaches, from its foot to its head.
  {
    double reach = 1.0;
    for (const StationSection& section : plan.sections)
    {
      reach = std::max(reach, static_cast<double>(section.reachMeters));
    }
    std::array<std::array<double, 3>, 8> corners = {};
    for (std::size_t corner = 0; corner < corners.size(); ++corner)
    {
      corners[corner] = {(corner & 1) != 0 ? reach : -reach, (corner & 2) != 0 ? static_cast<double>(plan.heightMeters) : 0.0,
                         (corner & 4) != 0 ? reach : -reach};
    }
    m_layout.stationBox = BoxOf(camera, corners);
  }

  // The two works on the ice come on below (D296), one after the other, and the free collars show their outlines.
  const std::optional<Point> axis = camera.ScreenAt({0.0, 0.0, 0.0});
  if (axis.has_value() && limbCenter.has_value())
  {
    for (std::size_t work = 0; work < plan.works.size(); ++work)
    {
      const float works = m_arrival.WorkShare(work, now);
      if (works <= 0.0f)
      {
        continue;
      }
      const float side = work % 2 == 0 ? -1.0f : 1.0f;
      const std::size_t pair = work / 2; // the third work and on stand farther out, a pair at a time
      const float x = axis->x + side * _area.Width() * WORK_SHARE * (1.0f + static_cast<float>(pair));
      const float y = camera.HorizonAt(x, STATION_BODY_RADIUS_METERS, below).value_or(*horizonTop) + WORK_BELOW_PIXELS;
      _ui.Draw().FillGlow({x, y}, WORK_GLOW_PIXELS, WORK_LAMP.WithAlpha(0.45f * works));
      _ui.Draw().FillCircle({x, y}, WORK_LAMP_PIXELS, WORK_LAMP.WithAlpha(works));
    }
  }
  const float collars = m_arrival.CollarsShare(now);
  if (collars > 0.0f)
  {
    for (const StationSection& section : plan.sections)
    {
      if (section.kind != StationSectionKind::Collar)
      {
        continue;
      }
      const float reach = section.reachMeters;
      const float foot = section.footMeters;
      const float head = section.footMeters + section.heightMeters;
      const std::array<std::array<double, 3>, 4> corners = {
        {{-reach, foot, 0.0}, {reach, foot, 0.0}, {reach, head, 0.0}, {-reach, head, 0.0}}};
      std::vector<Point> outline;
      for (const std::array<double, 3>& corner : corners)
      {
        if (const std::optional<Point> at = camera.ScreenAt(corner); at.has_value())
        {
          outline.push_back(*at);
        }
      }
      if (outline.size() == corners.size())
      {
        DrawDashedOutline(_ui.Draw(), outline, std::max(1.0f, _ui.Pixels(0.25)), theme.accent.WithAlpha(0.8f * collars), _ui.Pixels(0.9));
      }
    }
  }

  // Out of the black.
  if (skyShare < 1.0f)
  {
    _ui.Draw().FillRect(_area, BLACK.WithAlpha(1.0f - skyShare));
  }

  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  // "Skip", at the top right, while the black, the approach and the climb run (Design/Game/Station.md section 5: it can be
  // skipped), and through the beat before the control, which it gives way to as that comes up (D351).
  if (phase == ArrivalPhase::Dark || phase == ArrivalPhase::Approach || phase == ArrivalPhase::Rising ||
      (phase == ArrivalPhase::Docked && standing < 1.0f))
  {
    TextStyle style = _ui.Body();
    style.singleLine = true;
    const float width = std::max(target * 1.6f, _ui.Measure(SKIP, style, _area.Width()).width + 2.0f * spacing);
    const Rect skip = {_area.right - spacing - width, _area.top + spacing, _area.right - spacing, _area.top + spacing + target};
    m_layout.skip = skip;
    const NeuronClient::DrawList::Mark mark = _ui.Draw().Here();
    if (_ui.Button(SKIP_ID, skip, SKIP, NeuronClient::Emphasis::Quiet))
    {
      m_arrival.Skip(now);
    }
    _ui.Draw().FadeSince(mark, 1.0f - standing);
  }

  // The premise (D277, D309, D330): the active line, at the top under Skip, in the sky above what the shot shows. It fades
  // in and out within its time, and the first comes up out of the black with the stars. Once it has stood as long as its
  // words take to read, a look round fades it aside, so that it hides nothing the player turns to find.
  const std::int64_t film = m_arrival.FilmMilliseconds(now);
  const ArrivalCue cue = ArrivalCueAt(film);
  float premiseShare = 0.0f;
  if (cue.line >= 1 && cue.line <= PREMISE_LINES.size())
  {
    const std::int64_t in = film - cue.lineFromMilliseconds;
    const std::int64_t left = cue.lineUntilMilliseconds - film;
    premiseShare = Clamp01(static_cast<float>(std::min(in, left)) / static_cast<float>(ARRIVAL_LINE_FADE_MILLISECONDS));
    if (cue.line == 1)
    {
      premiseShare = std::min(premiseShare, skyShare);
    }
    const std::int64_t reading = PREMISE_LINE_WORDS[cue.line - 1] * ARRIVAL_PREMISE_READING_MILLISECONDS / ARRIVAL_PREMISE_WORDS;
    if (in >= reading)
    {
      const double looked = std::max(std::abs(m_yaw.Radians()), std::abs(LookPitchRadians())) / ARRIVAL_PREMISE_ASIDE_RADIANS;
      premiseShare *= 1.0f - Clamp01(static_cast<float>(looked));
    }
  }
  // With reduced motion the arrival lands at once at the lock, and the premise stands there whole (D331).
  const bool whole = _ui.ReducedMotion() && phase == ArrivalPhase::Docked;
  if (whole || (premiseShare > 0.0f && (phase == ArrivalPhase::Dark || phase == ArrivalPhase::Approach)))
  {
    const std::wstring_view line = whole ? PREMISE : PREMISE_LINES[cue.line - 1];
    premiseShare = whole ? 1.0f : premiseShare;
    TextStyle style = _ui.Body();
    style.emPixels *= PREMISE_EM_SHARE;
    style.align = NeuronClient::TextAlign::Center;
    const float gutter = std::max(spacing * 2.0f, _ui.Pixels(4.0));
    const float width = std::min(_area.Width() - 2.0f * gutter, _ui.Pixels(PREMISE_WIDTH_MILLIMETERS));
    const float left = (_area.left + _area.right - width) * 0.5f;
    // Reduced motion shows the entire paragraph and has no Skip row to clear.
    const float top = _area.top + spacing * 2.0f + (whole ? 0.0f : target);
    // A line is laid out in its parts, each under the last and wrapping as it must (D353).
    float bottom = top;
    for (std::wstring_view rest = line; !rest.empty();)
    {
      const std::wstring_view part = rest.substr(0, rest.find(PREMISE_BREAK));
      const float height = _ui.Measure(part, style, width).height;
      _ui.Label({left, bottom, left + width, bottom + height}, part, style, theme.text.WithAlpha(premiseShare));
      bottom += height;
      rest.remove_prefix(std::min(part.size() + 1, rest.size()));
    }
    m_layout.premise = Rect{left, top, left + width, bottom};
  }

  // At the lock, the one control (D298). It comes up once the whole station has stood a moment (D351), and goes as soon
  // as it is pressed: while it goes it is drawn and answers nothing.
  const std::optional<std::int64_t> risen = m_arrival.RisingMilliseconds(now);
  const float leaving =
    risen.has_value() ? 1.0f - Clamp01(static_cast<float>(*risen) / static_cast<float>(ARRIVAL_CONTROL_LEAVES_MILLISECONDS)) : 0.0f;
  if (const float shown = std::max(standing, leaving); shown > 0.0f)
  {
    TextStyle style = _ui.Body();
    style.singleLine = true;
    const float width =
      std::min(_area.Width() - 2.0f * spacing,
               std::max(_ui.Pixels(CONTROL_WIDTH_MILLIMETERS), _ui.Measure(BRING_UP, style, _area.Width()).width + 4.0f * spacing));
    const float left = (_area.left + _area.right - width) * 0.5f;
    const Rect control = {left, _area.bottom - spacing * 3.0f - target, left + width, _area.bottom - spacing * 3.0f};
    const NeuronClient::DrawList::Mark mark = _ui.Draw().Here();
    // Over it, the charter (D352): words alone, which come and go with the control and answer nothing.
    TextStyle charterStyle = _ui.Body();
    charterStyle.emPixels *= CHARTER_EM_SHARE;
    charterStyle.align = NeuronClient::TextAlign::Center;
    const float charterWidth = std::min(
      _area.Width() - 2.0f * spacing, std::max(control.Width(), _ui.Measure(CHARTER, charterStyle, _area.Width()).width + 2.0f * spacing));
    const float charterHeight = _ui.Measure(CHARTER, charterStyle, charterWidth - 2.0f * spacing).height;
    const float charterLeft = (_area.left + _area.right - charterWidth) * 0.5f;
    const Rect charter = {charterLeft, control.top - 2.0f * spacing - charterHeight, charterLeft + charterWidth, control.top - spacing};
    _ui.Draw().FillRect(charter, theme.background.WithAlpha(CHARTER_PLATE_ALPHA), _ui.Pixels(CHARTER_PLATE_CORNER_MILLIMETERS));
    _ui.Label({charter.left + spacing, charter.top + spacing * 0.5f, charter.right - spacing, charter.bottom - spacing * 0.5f}, CHARTER,
              charterStyle, theme.text);
    m_layout.charter = charter;
    const bool pressed = _ui.Button(BRING_UP_ID, control, BRING_UP, NeuronClient::Emphasis::Primary);
    _ui.Draw().FadeSince(mark, shown);
    if (standing > 0.0f)
    {
      m_layout.bringUp = control;
      if (pressed && m_arrival.BringUp(now))
      {
        result.begun = true;
      }
    }
  }

  if (_ui.ReducedMotion())
  {
    m_arrival.Skip(now);
    if (!Covers(now))
    {
      result.redrawAfterMilliseconds = 0;
    }
    return result;
  }

  // Into the black for the base screen.
  if (const float shade = m_arrival.HandoffShade(now); shade > 0.0f)
  {
    _ui.Draw().FillRect(_area, BLACK.WithAlpha(shade));
  }

  const bool moving = m_arrival.Moving(now) || result.begun;
  const std::optional<std::int64_t> yaw = m_yaw.NextFrameMilliseconds(now);
  const std::optional<std::int64_t> pitch = m_pitch.NextFrameMilliseconds(now);
  if (moving || m_looking)
  {
    result.redrawAfterMilliseconds = STATION_FRAME_MILLISECONDS;
  }
  else if (yaw.has_value() && pitch.has_value())
  {
    result.redrawAfterMilliseconds = std::min(*yaw, *pitch);
  }
  else
  {
    result.redrawAfterMilliseconds = yaw.has_value() ? yaw : pitch;
  }
  result.over = m_arrival.Over(now);
  return result;
}

ArrivalResult ArrivalScreen::ShowOver(NeuronClient::Ui& _ui, const Rect& _area, std::int64_t _nowMilliseconds)
{
  ArrivalResult result;
  if (_ui.ReducedMotion())
  {
    result.over = true;
    return result;
  }
  if (const float shade = m_arrival.HandoffShade(_nowMilliseconds); shade > 0.0f)
  {
    _ui.Draw().FillRect(_area, BLACK.WithAlpha(shade));
  }
  result.over = m_arrival.Over(_nowMilliseconds);
  if (!result.over)
  {
    result.redrawAfterMilliseconds = STATION_FRAME_MILLISECONDS;
  }
  return result;
}

BaseSnapshot ArrivalBase(const SeatFeed& _feed)
{
  // D94's start, from the rules both halves share: Command, its Mine and its Ice works at their starting levels, on as
  // many sites as Command's level gives, the rest free. Site 0 holds Command; the station places each module by its
  // family whichever site it stands on (D303), so the others' sites change nothing drawn.
  BaseSnapshot base;
  base.sites.resize(static_cast<std::size_t>(std::max(3, CommonLogic::CommandSites(CommonLogic::START_COMMAND_LEVEL))));
  base.sites[0] = {ModuleKind::Command, CommonLogic::START_COMMAND_LEVEL};
  base.sites[1] = {ModuleKind::Mine, CommonLogic::START_MINE_LEVEL};
  base.sites[2] = {ModuleKind::IceWorks, CommonLogic::START_ICE_WORKS_LEVEL};
  // The body the seat is docked at gives the limb its look (D194): Cradle's ice.
  if (_feed.system != nullptr && _feed.location.body.index < _feed.system->BodyCount())
  {
    base.place = Widen(_feed.system->BodyAt(_feed.location.body).name);
  }
  return base;
}

} // namespace GameApp
