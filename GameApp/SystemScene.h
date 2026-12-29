#pragma once

#include "Geometry.h"
#include "PerspectiveCamera.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

/// The 3D system view's size rule (D200, Game/System-Map-Look.md 2.18): every disc's radius in millimetres is
/// SCENE_SIZE_MILLIMETERS × (R / R_sun)^SCENE_SIZE_EXPONENT × (SCENE_REFERENCE_SCALE / S)^(1/3), and
/// never less than its true size, with no cap. R is the true radius (D199) and S the scale at the
/// focus, in metres per millimetre. 0.42 draws each moon a quarter to a sixth of its primary; the cube
/// root of the scale makes bodies part as the view zooms in, distances growing faster than sizes.
inline constexpr double SCENE_SIZE_MILLIMETERS = 5.0;
inline constexpr double SCENE_SIZE_EXPONENT = 0.42;
inline constexpr double SCENE_SUN_RADIUS_KILOMETERS = 696'000.0;
inline constexpr double SCENE_REFERENCE_SCALE = 100.0 * 1.495978707e11 / 508.0; // 100 AU across a 508 mm desktop
/// What a framed tag adds to its words (M54): its sign and its margins across, and its margins up and down.
inline constexpr double SCENE_FRAME_SIDE_MILLIMETERS = 9.4;
inline constexpr double SCENE_FRAME_FOOT_MILLIMETERS = 2.4;
/// Below this drawn radius a body is a findable point, not a sphere.
inline constexpr double SCENE_FINDABLE_MILLIMETERS = 0.6;
/// The star's tag stands this many of its radii from its centre, past the corona's bright core: at
/// 1.5 radii tag text reaches 7:1 against it, measured at the desktop's widest (AC-11, ADR-052).
inline constexpr float SCENE_STAR_TAG_CLEAR_SHARE = 1.6f;
/// A tag that finds or loses its room beside its body, the body still drawn, fades in or out over this
/// long on the monotonic clock rather than switching (D228). It is the one fade on a clock: M35's
/// detail by approach stays a function of the pose, and a settled pose still draws the same at any
/// frame rate once this has run.
inline constexpr double SCENE_TAG_FADE_SECONDS = 0.2;
/// A body's sphere and its point mark cross-fade between these drawn radii (M39).
inline constexpr double SCENE_POINT_LEAST_MILLIMETERS = 0.5;
inline constexpr double SCENE_SPHERE_MOST_MILLIMETERS = 0.7;
/// The star's glow reaches this many radii of its disc, and this much more (2.18: a strong glow,
/// several radii, always visible).
inline constexpr float SCENE_CORONA_REACH_SHARE = 6.0f;
inline constexpr double SCENE_CORONA_REACH_MILLIMETERS = 6.0;
/// Off the view, by e, the star's centre's distance outside it in units of its glow's reach (M42):
/// its light rises at the edge from e of the first to full at the second, and its tag shows at the
/// edge beyond the third.
inline constexpr double SCENE_STAR_EDGE_LEAST_OUTSIDE = 0.3;
inline constexpr double SCENE_STAR_EDGE_MOST_OUTSIDE = 1.0;
inline constexpr double SCENE_STAR_EDGE_TAG_OUTSIDE = 0.5;
/// A body whose radius is not modelled, as in Arden.
inline constexpr double SCENE_UNMODELLED_RADIUS_KILOMETERS = 1'000.0;
/// A ring fades in between these diameters, in millimetres as drawn at its centre's depth, and out
/// between these many view widths, where it is near a straight line across the view (M41).
inline constexpr double RING_FADE_IN_LEAST_MILLIMETERS = 1.3;
inline constexpr double RING_FADE_IN_MOST_MILLIMETERS = 4.3;
inline constexpr double RING_FADE_OUT_LEAST_WIDTHS = 12.0;
inline constexpr double RING_FADE_OUT_MOST_WIDTHS = 40.0;
/// A ring is sampled finely enough that no chord strays more than this from the true curve, in
/// pixels, and at least RING_LEAST_SAMPLES times round (M41).
inline constexpr double RING_SAGITTA_PIXELS = 0.25;
inline constexpr int RING_LEAST_SAMPLES = 32;
inline constexpr int RING_MOST_SAMPLES = 4'096;
/// The arc of its orbit a body has just run fades out as the orbit grows from this many view widths
/// across to this many: past that it is a line over the view that says nothing of a turn (M55).
inline constexpr double TRAIL_FADE_LEAST_WIDTHS = 1.5;
inline constexpr double TRAIL_FADE_MOST_WIDTHS = 4.5;
/// A ring of the light layer fades in and out as its radius, in view widths, crosses these (M56), each
/// band wide enough for M36.
inline constexpr double LIGHT_RING_IN_LEAST_WIDTHS = 0.07;
inline constexpr double LIGHT_RING_IN_MOST_WIDTHS = 0.125;
inline constexpr double LIGHT_RING_OUT_LEAST_WIDTHS = 0.6;
inline constexpr double LIGHT_RING_OUT_MOST_WIDTHS = 1.07;

/// The drawn radius in millimetres of a thing _radiusKilometers in true radius, at _metersPerMillimeter.
[[nodiscard]] double SceneRadiusMillimeters(double _radiusKilometers, double _metersPerMillimeter) noexcept;

enum class SceneDiscKind : std::uint8_t
{
  Star,
  Primary, // the body a group is named for, at its centre, as Hollin
  Body
};

/// One thing drawn as a sphere, or as a point when it is too small to be one. A moon is always drawn
/// where it is, at the size rule's size, over or beside its primary; nothing folds into another (D236).
struct SceneDisc
{
  SceneDiscKind kind = SceneDiscKind::Body;
  std::optional<CommonLogic::BodyId> body;   // Body
  std::optional<CommonLogic::GroupId> group; // Primary: its group; Body: the group it is in
  std::wstring name;
  CommonLogic::Vec2 worldMeters;
  NeuronClient::Point pixel;
  double depth = 0.0;
  float radiusPixels = 0.0f;
  double radiusMillimeters = 0.0;
  bool point = false;                 // drawn as a findable point, not a sphere
  float sphere = 1.0f;                // how much it is drawn as a sphere; its point mark takes the rest (M39)
  NeuronClient::ViewVector light;     // to the star, as the viewer sees it (D189, D193)
  std::optional<std::size_t> primary; // Body: the primary it goes round, an index into the scene's discs
};

/// A thing of the scene by what it is, not where it falls in the list: kind, then index.
[[nodiscard]] std::uint32_t SceneKeyOf(const SceneDisc& _disc) noexcept;

/// A latch for each thing of the scene, by its key (SceneKeyOf), held in key order. A sorted vector
/// rather than a std::map: the standard library's map can allocate, and so throw, as it moves, and
/// the scene and its memory move every frame.
template <typename T> class SceneLatches
{
public:
  /// The latch for _key, or null where it has none.
  [[nodiscard]] const T* Find(std::uint32_t _key) const noexcept
  {
    const auto at = std::ranges::lower_bound(m_entries, _key, std::ranges::less{}, &Entry::key);
    return at != m_entries.end() && at->key == _key ? &at->value : nullptr;
  }
  /// The latch for _key, made with its default where it has none.
  T& operator[](std::uint32_t _key)
  {
    auto at = std::ranges::lower_bound(m_entries, _key, std::ranges::less{}, &Entry::key);
    if (at == m_entries.end() || at->key != _key)
    {
      at = m_entries.insert(at, Entry{_key, T{}});
    }
    return at->value;
  }

private:
  struct Entry
  {
    std::uint32_t key = 0;
    T value{};
  };
  std::vector<Entry> m_entries;
};

/// What carries from one drawn frame to the next: the discrete switches, each latched so that a pose
/// held still draws the same at any frame rate (M35). Saved with the session's pose.
struct SceneMemory
{
  SceneLatches<std::uint8_t> tagCorner; // a tag: the corner beside its disc it took
  /// A tag's share of its room, 0 to 1, and where and what it was last placed, which a tag fading out
  /// of a room it lost is drawn by (D228).
  struct TagRoom
  {
    float share = 1.0f;
    std::wstring name;
    std::wstring line;
    NeuronClient::Rect offset; // from its body's centre
    bool leader = false;
    bool framed = false;
    bool chosen = false; // it was the selection's
  };
  SceneLatches<TagRoom> tagRoom;
  std::optional<double> clockSeconds; // the clock the shares were last moved at
};

/// An orbit on the plane, as the screen draws it.
struct SceneRing
{
  CommonLogic::Vec2 centerMeters;
  double radiusMeters = 0.0;
  double diameterMillimeters = 0.0;                   // as drawn at its centre's depth
  float alpha = 0.0f;                                 // after the fade
  std::uint32_t mover = 0;                            // what goes round on it, by its SceneKeyOf
  double moverRadians = 0.0;                          // where on it that is
  double behindRadians = 1.0;                         // 1 or -1: which way round lies what it has just run
  float trailAlpha = 0.0f;                            // how strong that arc is (M55)
  std::vector<std::vector<NeuronClient::Point>> runs; // the parts in front of the camera, each a polyline
};

/// How soon a tag or a pointer is placed where they compete, first to last (Game/System-Map.md 2.19, "one
/// priority order"; M44, M50).
enum class ScenePriority : std::uint8_t
{
  Selection,
  Decision, // a contact with an open decision
  Ship,     // an own ship arriving or in flight
  Seat,     // the seat's place
  OwnPlace, // the player's other places
  HomeGroup,
  FarPlace,
  Star
};

/// What the screen says on one disc's tag (M44): its names and its lines, each longest first, the
/// shorter tried where the longer has no room; and how soon it is placed.
struct SceneWords
{
  ScenePriority priority = ScenePriority::HomeGroup;
  std::vector<std::wstring> names; // empty: the scene's own, the name in capitals
  std::vector<std::wstring> lines; // empty: the scene's own
  bool framed = false;             // on a framed plate, with room for a sign at its left (M54)
  bool always = false;             // tagged even with no room beside it, set apart with a line to it
};

/// A mark of the plane, tagged in the same pass as the discs and by the same order (M44).
struct SceneMarkTag
{
  std::uint32_t key = 0; // what it is, for its tag's corner from one frame to the next
  NeuronClient::Point pixel;
  float radiusPixels = 0.0f;
  std::vector<std::wstring> names; // longest first
  std::vector<std::wstring> lines; // longest first
  ScenePriority priority = ScenePriority::HomeGroup;
  bool framed = false; // as SceneWords::framed
  bool always = false; // the selection's: placed even over others where nothing is free
};

/// A compact tag: a name, and a line of distance and light time beneath it.
struct SceneTag
{
  static constexpr std::size_t NO_DISC = static_cast<std::size_t>(-1);
  std::size_t disc = 0;            // NO_DISC for a mark's
  std::optional<std::size_t> mark; // the input's mark it tags
  std::wstring name;
  std::wstring line;
  NeuronClient::Rect rect;
  bool leader = false;   // set apart from its body, with a line to it, as no place beside it was free
  float alpha = 1.0f;    // its share of its room, eased (D228, D236)
  bool framed = false;   // as SceneWords::framed
  bool roomless = false; // fading out of a room it lost: drawn, but it holds no room
};

/// The star off the view: where its light rises at the edge, and its tag.
struct SceneStarEdge
{
  NeuronClient::Point pixel;
  std::wstring text;
  NeuronClient::Rect rect; // the tag, along the edge and clear of the discs
  double outside = 0.0;    // e of M42
  float glow = 0.0f;       // the edge light's strength
  bool tagged = false;     // whether the tag shows
};

/// What the 3D system view draws on one frame (ADR-045), as plain data. Built only from the seat's
/// known system: nothing in it comes from the world's truth (D58).
struct SystemScene
{
  std::vector<SceneDisc> discs; // far to near
  std::vector<SceneRing> rings;
  std::vector<SceneTag> tags;
  std::optional<SceneStarEdge> starEdge;
  SceneMemory memory;  // the latches after this frame, for the next
  bool fading = false; // a tag is fading in or out of its room, and the next frame moves it on (D228)

  /// The disc a touch at _pixel means: the nearest drawn one whose hit radius, its disc or half of
  /// _targetPixels whichever is larger, holds the point; of two that do, the nearer centre. A moon
  /// huddled into its primary is drawn, but a touch on it means the primary (D236).
  [[nodiscard]] std::optional<std::size_t> Pick(NeuronClient::Point _pixel, float _targetPixels) const;
  /// Whether the disc at _index is a moon drawn inside its primary's target, a square _targetPixels on
  /// a side about the primary's centre: too near it for a finger to pick out. The primary's card lists
  /// it instead (M18, D236).
  [[nodiscard]] bool Huddled(std::size_t _index, float _targetPixels) const noexcept;
};

/// What the scene is built from.
struct SceneInput
{
  const CommonLogic::StarSystem* system = nullptr; // the seat's known system
  double timeSeconds = 0.0;
  const NeuronClient::PerspectiveCamera* camera = nullptr;
  double pixelsPerMillimeter = 1.0;
  std::wstring starName = L"Valen";
  std::optional<CommonLogic::BodyId> home;     // the home group is this body's
  std::optional<CommonLogic::Vec2> seatMeters; // distances and light on the tags are from here; absent, from home
  std::int32_t delayScaleHundredths = 100;     // the run's light delay scale, as the cards use it
  std::optional<CommonLogic::BodyId> docked;   // the seat is docked here: "YOU" on its tag (D169)
  /// The home base's line: "home base · live", or under siege or recovering, as the screen words it (C-06).
  std::wstring homeLine = L"home base · live";
  const SceneMemory* memory = nullptr; // the last frame's latches
  std::optional<double> clockSeconds;  // the monotonic clock tags fade on; absent, they switch at once
  /// What the screen draws over the view, in the viewport's pixels: no tag is placed under it.
  std::vector<NeuronClient::Rect> covered;
  /// The size of a tag's two lines, for placing it.
  std::function<NeuronClient::Size(std::wstring_view, bool)> measure; // the text, and whether it is a name
  /// What the screen says of the disc at an index of the scene, once the scene is laid
  /// out; nothing, or no function, the scene's own words. Empty names or lines are the scene's own.
  std::function<std::optional<SceneWords>(const SystemScene&, std::size_t)> describe;
  /// The marks of the plane, placed in the same pass.
  std::vector<SceneMarkTag> marks;
};

[[nodiscard]] SystemScene BuildSystemScene(const SceneInput& _input);

/// A ring of the light layer (M56): how far a signal has gone from the seat after a round time.
struct SceneLightRing
{
  std::int64_t milliseconds = 0;
  double radiusMeters = 0.0;
  float alpha = 0.0f;
};

/// The rings of the light layer on a view _acrossMeters wide at its middle, the nearest first, at the
/// run's _delayScaleHundredths; none where light takes no time at all.
[[nodiscard]] std::vector<SceneLightRing> SceneLightRings(double _acrossMeters, std::int32_t _delayScaleHundredths);

/// What a ring of the light layer says: "light in 0.5 s", "light in 5 min", "light in 2 h".
[[nodiscard]] std::wstring SceneLightRingText(std::int64_t _milliseconds);

/// Distance and light delay, as the tags read them and the cards give them: "0.60 AU · 5 min light",
/// "400,000 km · 1.33 s light". The delay is CommonLogic::LightDelay's at _delayScaleHundredths, so a tag
/// and a card never disagree (Game/System-Map.md 2.19, "the three figures").
[[nodiscard]] std::wstring SceneDistanceText(double _meters, std::int32_t _delayScaleHundredths);

/// A light delay as a tag reads it, in the card's words: "1.33 s light", "5 min light", "1 h 12 min light".
[[nodiscard]] std::wstring SceneLightText(CommonLogic::SimDuration _delay);

} // namespace GameApp
