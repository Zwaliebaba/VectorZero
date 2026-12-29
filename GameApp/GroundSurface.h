#pragma once

#include "BaseModel.h"
#include "TerrainView.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

namespace NeuronClient
{
struct ModelTable;
}

namespace GameApp
{

/// A field's disc, of the ground's: fields lie 0.4 of its radius apart at the least (D391).
inline constexpr float GROUND_FIELD_SHARE = 0.145f;
/// The metres to a radius of the ground's disc, for the works' models: large, so that they read from where the eye stands.
inline constexpr float GROUND_METERS = 600.0f;

inline constexpr NeuronClient::Color GROUND_ORE = {0.86f, 0.47f, 0.24f, 1.0f}; // rust: ore on the ground
inline constexpr NeuronClient::Color GROUND_ICE = {0.55f, 0.86f, 0.96f, 1.0f}; // pale cyan: ice on the ground

/// The ground as it is seen (ADR-102): the camera, which stands still, and where on the screen its picture lies. Places are
/// in radii of the ground's disc, x right and y away from the eye.
struct GroundAim
{
  NeuronClient::TerrainView view;
  NeuronClient::TerrainArea area;

  /// Where the place _place shows, _rise over the ground there.
  [[nodiscard]] NeuronClient::Point At(const std::array<float, 2>& _place, float _rise = 0.0f) const noexcept;
  /// The box a field's disc about _place takes.
  [[nodiscard]] NeuronClient::Rect FieldBox(const std::array<float, 2>& _place) const noexcept;
};

/// A field's middle, from where it lies on the disc, whose edge its own edge touches at the farthest.
[[nodiscard]] std::array<float, 2> GroundPlace(const CommonLogic::FieldPlace& _place) noexcept;

/// The ground over _area with _fields filling _room: on a slant, to the mountains and the sky over them, on a wide screen,
/// and from higher up on a tall one, whose fields then keep the least a finger needs apart. Its picture reaches past the foot
/// of a tall area, so that the ground can be lifted there. _seed lays out its relief.
[[nodiscard]] GroundAim AimGround(const NeuronClient::Rect& _area, const NeuronClient::Rect& _room, std::span<const GroundField> _fields,
                                  std::uint32_t _seed);

/// Where the works on _field stand, and the foot: in its middle, or side by side where it has both.
[[nodiscard]] std::array<float, 2> GroundWorksPlace(const GroundField& _field) noexcept;
[[nodiscard]] std::array<float, 2> GroundFootPlace(const GroundField& _field) noexcept;

/// The ground over _area as _aim sees it, with the fields, the power's threads, and the works and the foot from _table; with
/// no table, none of these stand. _selected is the field picked.
void DrawGround(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const GroundAim& _aim, const BaseSnapshot& _base,
                const GroundView& _ground, const NeuronClient::ModelTable* _table, std::optional<std::int32_t> _selected);

/// What the ground's fields say, over it: the pips of each reading, and the works and the foot by name, each on a plate with
/// a leader to it in _region, or, on a tall screen, by its sign alone, over it. The field whose plate was tapped, if one was.
[[nodiscard]] std::optional<std::int32_t> DrawGroundTags(NeuronClient::Ui& _ui, const NeuronClient::Rect& _region, const GroundAim& _aim,
                                                         const BaseSnapshot& _base, const GroundView& _ground,
                                                         std::optional<std::int32_t> _selected);

/// Its run's state: under way while its run has time left, idle once it has run out or before one is set.
[[nodiscard]] bool GroundWorksRunning(const GroundWorks& _works, CommonLogic::SimTime _now);
/// What is left of a works' run, of the whole of it: 1 where none is under way.
[[nodiscard]] float GroundRunLeft(const GroundWorks& _works, CommonLogic::SimTime _now);
/// The colour of a works' ring: amber while its first level is queued, blue-grey while it moves, green while its run has
/// time left, and red once it has run out or before one is set.
[[nodiscard]] NeuronClient::Color GroundWorksColor(const NeuronClient::Theme& _theme, const GroundWorks& _works, CommonLogic::SimTime _now);
/// A works' name on the ground: "Mine 2", or "Mine" while its first level is queued.
[[nodiscard]] std::wstring GroundWorksName(const GroundWorks& _works);

/// The sign of a works, or of the foot where _kind is empty, in its ring: _left of the ring is drawn in _color.
void DrawGroundSign(NeuronClient::Ui& _ui, std::optional<ModuleKind> _kind, NeuronClient::Point _center, float _radiusPixels,
                    NeuronClient::Color _color, float _left);
/// The foot's sign: a mast on its base, with the light at its head.
void DrawFootSign(NeuronClient::DrawList& _draw, NeuronClient::Point _center, float _size, NeuronClient::Color _color);

} // namespace GameApp
