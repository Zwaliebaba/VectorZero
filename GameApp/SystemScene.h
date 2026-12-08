#pragma once

#include "Geometry.h"
#include "PerspectiveCamera.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <cstddef>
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
/// A body whose radius is not modelled, as in Arden.
inline constexpr double SCENE_UNMODELLED_RADIUS_KILOMETERS = 1'000.0;
/// A ring fades in between these widths on the screen, in pixels, and out between these many
/// screen widths, where it is near a straight line across the view.
inline constexpr float RING_FADE_IN_LEAST_PIXELS = 12.0f;
inline constexpr float RING_FADE_IN_MOST_PIXELS = 40.0f;
inline constexpr float RING_FADE_OUT_LEAST_WIDTHS = 12.0f;
inline constexpr float RING_FADE_OUT_MOST_WIDTHS = 40.0f;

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
  bool point = false;                    // drawn as a findable point, not a sphere
  NeuronClient::ViewVector light;        // to the star, as the viewer sees it (D189, D193)
  std::size_t foldedMoons = 0;           // Primary: the moons folded into it, too near to draw apart
  std::optional<std::size_t> foldedInto; // Body: the primary it is folded into, an index into the scene's discs
};

/// An orbit on the plane, as the screen draws it.
struct SceneRing
{
  CommonLogic::Vec2 centerMeters;
  double radiusMeters = 0.0;
  float alpha = 0.0f;                                 // after the fade
  std::vector<std::vector<NeuronClient::Point>> runs; // the parts in front of the camera, each a polyline
};

/// A compact tag: a name, and a line of distance and light time beneath it.
struct SceneTag
{
  std::size_t disc = 0;
  std::wstring name;
  std::wstring line;
  NeuronClient::Rect rect;
  bool leader = false; // set apart from its body, with a line to it, as no place beside it was free
};

/// The star off the view: where its light rises at the edge, and its tag.
struct SceneStarEdge
{
  NeuronClient::Point pixel;
  std::wstring text;
  NeuronClient::Rect rect; // the tag, along the edge and clear of the discs
};

/// What the 3D system view draws on one frame (ADR-045), as plain data. Built only from the seat's
/// known system: nothing in it comes from the world's truth (D58).
struct SystemScene
{
  std::vector<SceneDisc> discs; // far to near; folded moons are kept, marked, and not drawn
  std::vector<SceneRing> rings;
  std::vector<SceneTag> tags;
  std::optional<SceneStarEdge> starEdge;

  /// The disc a touch at _pixel means: the nearest drawn one whose hit radius, its disc or half of
  /// _targetPixels whichever is larger, holds the point. A folded moon is reached through its primary.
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
  std::optional<CommonLogic::BodyId> home;   // distances on the tags are from here
  std::optional<CommonLogic::BodyId> docked; // the seat is docked here: "YOU" on its tag (D169)
  /// What the screen draws over the view, in the viewport's pixels: no tag is placed under it.
  std::vector<NeuronClient::Rect> covered;
  /// The size of a tag's two lines, for placing it.
  std::function<NeuronClient::Size(std::wstring_view, bool)> measure; // the text, and whether it is a name
};

[[nodiscard]] SystemScene BuildSystemScene(const SceneInput& _input);

/// Distance and light time, as the tags read them: AU and minutes or hours far, million km and seconds near.
[[nodiscard]] std::wstring SceneDistanceText(double _meters);

} // namespace GameApp
