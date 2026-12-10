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

/// The 3D system view's size rule (D200, Overhaul 2.18): every disc's radius in millimetres is
/// SCENE_SIZE_MILLIMETERS × (R / R_sun)^SCENE_SIZE_EXPONENT × (SCENE_REFERENCE_SCALE / S)^(1/3), and
/// never less than its true size, with no cap. R is the true radius (D199) and S the scale at the
/// focus, in metres per millimetre. 0.42 draws each moon a quarter to a sixth of its primary; the cube
/// root of the scale makes bodies part as the view zooms in, distances growing faster than sizes.
inline constexpr double SCENE_SIZE_MILLIMETERS = 5.0;
inline constexpr double SCENE_SIZE_EXPONENT = 0.42;
inline constexpr double SCENE_SUN_RADIUS_KILOMETERS = 696'000.0;
inline constexpr double SCENE_REFERENCE_SCALE = 100.0 * 1.495978707e11 / 508.0; // 100 AU across a 508 mm desktop
/// Below this drawn radius a body is a findable point, not a sphere.
inline constexpr double SCENE_FINDABLE_MILLIMETERS = 0.6;
/// A moon folds into its primary by the ratio q of its orbit to the two drawn radii and this gap, all
/// in millimetres on the plane, which no turn of the view changes (Overhaul 2.19, M37). Its own disc,
/// tag and ring carry w = smoothstep(SCENE_FOLD_LEAST_RATIO, SCENE_FOLD_MOST_RATIO, q). The band is
/// 1.51, not M37's 1.5: Marrow's drawn radii sit near the gap where it folds, and at 1.5 its weight
/// moved 0.253 in a 1.10x step, past M36's 0.25 (D227).
inline constexpr double SCENE_FOLD_GAP_MILLIMETERS = 0.3;
inline constexpr double SCENE_FOLD_LEAST_RATIO = 1.0;
inline constexpr double SCENE_FOLD_MOST_RATIO = 1.51;
/// A moon owns its disc, its tag and its tap target from w at this, until w falls below the other
/// (M17, M40).
inline constexpr float SCENE_OWN_DISC_WEIGHT = 0.5f;
inline constexpr float SCENE_FOLDED_WEIGHT = 0.35f;
/// The star's tag stands this many of its radii from its centre, past the corona's bright core: at
/// 1.5 radii tag text reaches 7:1 against it, measured at the desktop's widest (AC-11, ADR-052).
inline constexpr float SCENE_STAR_TAG_CLEAR_SHARE = 1.6f;
/// Below this weight a moon's own disc is not drawn at all (M36: nothing appears above 5%). In a 1.10x
/// step the last weight above it before q passes 1 is at most 0.046 (AC-17, ADR-052).
inline constexpr float SCENE_DRAWN_WEIGHT = 0.001f;
/// A tag that finds or loses its room beside its body, the body still drawn, fades in or out over this
/// long on the monotonic clock rather than switching (D228). It is the one fade on a clock: M35's
/// detail by approach stays a function of the pose, and a settled pose still draws the same at any
/// frame rate once this has run.
inline constexpr double SCENE_TAG_FADE_SECONDS = 0.2;
/// A folded moon's pip on its primary's limb stands at least this far from another, or merges into
/// the count (M38); and it takes a tap only while the primary is drawn at least this large in radius.
inline constexpr double SCENE_PIP_APART_MILLIMETERS = 1.0;
inline constexpr double SCENE_PIP_PICKABLE_MILLIMETERS = 2.0;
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

/// The drawn radius in millimetres of a thing _radiusKilometers in true radius, at _metersPerMillimeter.
[[nodiscard]] double SceneRadiusMillimeters(double _radiusKilometers, double _metersPerMillimeter) noexcept;

enum class SceneDiscKind : std::uint8_t
{
  Star,
  Primary, // the body a group is named for, at its centre, as Hollin
  Body
};

/// One thing drawn as a sphere, or as a point when it is too small to be one.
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
  bool point = false;                     // drawn as a findable point, not a sphere
  float sphere = 1.0f;                    // how much it is drawn as a sphere; its point mark takes the rest (M39)
  NeuronClient::ViewVector light;         // to the star, as the viewer sees it (D189, D193)
  std::size_t foldedMoons = 0;            // Primary: the moons folded into it, too near to draw apart
  std::optional<std::size_t> foldedInto;  // Body: the primary it is folded into, an index into the scene's discs
  float weight = 1.0f;                    // a moon: how much its own disc, tag and ring are drawn, w of M37; 1 for anything else
  std::optional<NeuronClient::Point> pip; // a moon not wholly its own: its pip on its primary's limb (M38)
  float pipAlpha = 0.0f;
  bool pipPickable = false; // a tap on the pip selects the moon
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
/// held still draws the same at any frame rate (M35, M40). Saved with the session's pose.
struct SceneMemory
{
  SceneLatches<bool> ownDisc;           // a moon: whether it was drawn as its own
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
  std::vector<std::vector<NeuronClient::Point>> runs; // the parts in front of the camera, each a polyline
};

/// How soon a tag or a pointer is placed where they compete, first to last (Overhaul 2.19, "one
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
  std::vector<std::wstring> names; // empty: the scene's own, the name in capitals and its folded moons
  std::vector<std::wstring> lines; // empty: the scene's own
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
  float alpha = 1.0f;    // its disc's weight (M37), times its share of its room (D228)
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
  std::vector<SceneDisc> discs; // far to near; folded moons are kept, marked, and not drawn
  std::vector<SceneRing> rings;
  std::vector<SceneTag> tags;
  std::optional<SceneStarEdge> starEdge;
  SceneMemory memory;  // the latches after this frame, for the next
  bool fading = false; // a tag is fading in or out of its room, and the next frame moves it on (D228)

  /// The disc a touch at _pixel means: the nearest drawn one whose hit radius, its disc or half of
  /// _targetPixels whichever is larger, holds the point. A folded moon is reached through its pip
  /// while that takes a tap, and through its primary otherwise (M17, M38).
  [[nodiscard]] std::optional<std::size_t> Pick(NeuronClient::Point _pixel, float _targetPixels) const;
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
  std::optional<CommonLogic::BodyId> selected; // its pip is kept first where pips crowd (M38)
  const SceneMemory* memory = nullptr;         // the last frame's latches
  std::optional<double> clockSeconds;          // the monotonic clock tags fade on; absent, they switch at once
  /// What the screen draws over the view, in the viewport's pixels: no tag is placed under it.
  std::vector<NeuronClient::Rect> covered;
  /// The size of a tag's two lines, for placing it.
  std::function<NeuronClient::Size(std::wstring_view, bool)> measure; // the text, and whether it is a name
  /// What the screen says of the disc at an index of the scene, folded and all, once the scene is laid
  /// out; nothing, or no function, the scene's own words. Empty names or lines are the scene's own.
  std::function<std::optional<SceneWords>(const SystemScene&, std::size_t)> describe;
  /// The marks of the plane, placed in the same pass.
  std::vector<SceneMarkTag> marks;
};

[[nodiscard]] SystemScene BuildSystemScene(const SceneInput& _input);

/// Distance and light delay, as the tags read them and the cards give them: "0.60 AU · 5 min light",
/// "400,000 km · 1.33 s light". The delay is CommonLogic::LightDelay's at _delayScaleHundredths, so a tag
/// and a card never disagree (Overhaul 2.19, "the three figures").
[[nodiscard]] std::wstring SceneDistanceText(double _meters, std::int32_t _delayScaleHundredths);

/// A light delay as a tag reads it, in the card's words: "1.33 s light", "5 min light", "1 h 12 min light".
[[nodiscard]] std::wstring SceneLightText(CommonLogic::SimDuration _delay);

} // namespace GameApp
