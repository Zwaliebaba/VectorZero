#pragma once

#include "MeshView.h"
#include "ModelTable.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronClient
{

// The lamps' lights and their shadows (ADR-078, D319), with no Windows in them: where each part's lights stand in the
// world, which lights reach which part, how far a light reaches, and which shadow maps a frame must make again. The mesh
// pipeline draws by them (MeshPipeline.h, Shader/MeshPS.hlsl); everything here is tested without a GPU.

/// The most lights one part is lit by: the loop of Shader/MeshPS.hlsl, which names the same limit. A part met by more
/// takes the strongest at its nearest point. No part of the full station is met by more than 48 (D454), so it loses none.
inline constexpr std::uint32_t MESH_LIGHTS_PER_PART = 64;
/// A light reaches as far as it gives this share of the star's illuminance, unless its file gives it a shorter range.
inline constexpr double MESH_LIGHT_REACH_SHARE = 1.0e-3;
/// A light's shadow map: square faces of this many texels a side, of 16-bit depth, six for a point light and one for a
/// spot, all slices of one array. Its near plane: a light must stand this far clear of any surface it lights past.
inline constexpr std::uint32_t MESH_SHADOW_SIZE = 256;
inline constexpr float MESH_SHADOW_NEAR_METERS = 0.25f;
/// The slices the array may hold, Direct3D 12's most for a texture array.
inline constexpr std::uint32_t MESH_SHADOW_SLICE_LIMIT = 2048;
/// The array grows by this many slices at a time: a whole number of point lights' six.
inline constexpr std::uint32_t MESH_SHADOW_SLICE_STEP = 96;
/// A point light's six faces each see a little more than a quarter turn, so that the filter's taps at a face's edge fall
/// inside it: this many texels on every side.
inline constexpr std::uint32_t MESH_SHADOW_GUARD_TEXELS = 3;
/// What a light's shadow slice is when it has none: the light is not drawn (ADR-078 never lets a light through a hull).
inline constexpr std::uint32_t MESH_NO_SHADOW = 0xFFFF'FFFFu;
/// The flags of MeshLight::flags.
inline constexpr std::uint32_t MESH_LIGHT_SPOT = 1u;  // a cone, with one view; otherwise a point light, with six
inline constexpr std::uint32_t MESH_LIGHT_MOVES = 2u; // it moves against the station: its map is made every frame it is drawn

/// The light of a lamp in candela against the star (D193, ADR-078): the scene's units of light a lux gives, so that a lamp of
/// I candela at d metres adds I / d² lux in the same linear units as the star; and the illuminance a light reaches to.
struct MeshLightScale
{
  double scenePerLux = 0.0;
  double reachLux = 0.0;
};

/// One light of a pass, in the world, as Shader/MeshPS.hlsl reads it: 64 bytes.
struct MeshLight
{
  std::array<float, 3> position = {};
  float reachMeters = 0.0f;                             // where it ends: the far plane of its shadow map
  std::array<float, 3> color = {};                      // its light at 1 m in the scene's units: colour x candela x lamp x the scale
  float rangeMeters = 0.0f;                             // glTF's range, which fades it out smoothly; 0 for none
  std::array<float, 3> direction = {0.0f, 0.0f, -1.0f}; // the axis of its cone
  float coneScale = 0.0f;                               // a spot's cone: 1 / (cos inner - cos outer); 0 for a point
  float coneOffset = 1.0f;                              // -cos outer x coneScale; 1 for a point, whose cone term is then 1
                                                        // A light of six views may fall off round its axis too (C-46):
                                                        // the shader's cone term is the same for both.
  std::uint32_t shadowSlice = MESH_NO_SHADOW;           // the first slice of its map in the shadow array
  std::uint32_t shadowView = 0;                         // the first of its views among the pass's
  std::uint32_t flags = 0;                              // MESH_LIGHT_SPOT, MESH_LIGHT_MOVES
};
static_assert(sizeof(MeshLight) == 64, "MeshLight is read by Shader/MeshPS.hlsl as a 64-byte structure");

/// The light of a grey body at _kelvin against a white face under the star, red, green and blue, in the scene's linear
/// units: Shader/MeshGlowPS.hlsl's GreyBody, to the letter (C-36). Under 500 K, none. A hot face's light on what stands
/// round it is this times the star's colour, as the face itself is drawn.
[[nodiscard]] std::array<double, 3> MeshGrayBody(double _kelvin) noexcept;

/// Where _transform puts the box from _low to _high: the box round the eight corners it puts.
struct MeshBox
{
  std::array<float, 3> low = {};
  std::array<float, 3> high = {};
};
[[nodiscard]] MeshBox MeshBoxAt(const MeshTransform& _transform, const std::array<float, 3>& _low,
                                const std::array<float, 3>& _high) noexcept;

/// The inverse of _rigid, a turn and a move with no stretch: its turn's transpose, and the move undone.
[[nodiscard]] MeshTransform MeshRigidInverse(const MeshTransform& _rigid) noexcept;

/// _clip done after _first: a point carried by _first and then seen by _clip.
[[nodiscard]] ClipTransform MeshClipAfter(const MeshTransform& _first, const ClipTransform& _clip) noexcept;

/// Whether the ball of _radius round _center meets _box.
[[nodiscard]] bool MeshBallMeetsBox(const std::array<float, 3>& _center, float _radius, const MeshBox& _box) noexcept;

/// How far a light of _intensityCandela and _color reaches: where it gives _scale.reachLux, or the file's range if that is
/// shorter. It is the light's at full strength, whatever its lamp's share, so that dimming it never changes its map.
[[nodiscard]] float MeshLightReach(float _intensityCandela, const std::array<float, 3>& _color, const std::optional<float>& _rangeMeters,
                                   const MeshLightScale& _scale) noexcept;

/// The lights of _instances in the world: each lit part's lights (a lamp above 0), at its lamp's share, in the order of
/// the instances and then of the part's lights. A light of an instance flagged MESH_INSTANCE_MOVES moves too.
[[nodiscard]] std::vector<MeshLight> MeshLightsOf(const ModelTable& _table, std::span<const MeshInstance> _instances,
                                                  const MeshLightScale& _scale);

/// What AssignMeshLights found: every part's lights, a run each; the most lights that met any one part, and how many parts
/// were met by more than MESH_LIGHTS_PER_PART.
struct MeshLightAssignment
{
  std::vector<std::uint32_t> indices;
  std::uint32_t mostMet = 0;
  std::uint32_t capped = 0;
};

/// Gives each of _instances the lights of _lights whose reach meets its box, strongest at the box's nearest point first, at
/// most MESH_LIGHTS_PER_PART, as lightFirst and the count in lightCount into the indices returned. A glow is lit by none.
[[nodiscard]] MeshLightAssignment AssignMeshLights(const ModelTable& _table, std::span<MeshInstance> _instances,
                                                   std::span<const MeshLight> _lights);

/// What a light's shadow map holds, as a number: the light's place, axis, cone and reach, and every solid part its reach
/// meets, by its part and its place, in the order of _instances. A map whose key a frame finds again is not made again. A
/// light that does not move leaves out the parts that do (MESH_INSTANCE_MOVES): they cast no shadow from it.
[[nodiscard]] std::uint64_t MeshShadowKey(const MeshLight& _light, std::span<const MeshInstance> _instances,
                                          std::span<const ModelPart> _parts);

/// _light, given in a station's own space, in the world that _frame, a turn and a move, puts that space in.
[[nodiscard]] MeshLight MeshLightAt(const MeshLight& _light, const MeshTransform& _frame) noexcept;

/// How many views a light's map has: six faces for a point light, one for a spot.
[[nodiscard]] std::uint32_t MeshShadowViewCount(const MeshLight& _light) noexcept;

/// The world to the clip space of the light's view _view: a face of a point light, +X, -X, +Y, -Y, +Z and -Z in turn, each
/// a little wider than a quarter turn (MESH_SHADOW_GUARD_TEXELS); or a spot's outer cone, which its cone terms give. Depth runs from the near plane to its
/// reach. Shader/MeshPS.hlsl picks a point light's face by the largest axis of the way from the light.
[[nodiscard]] ClipTransform MeshShadowView(const MeshLight& _light, std::uint32_t _view) noexcept;

/// Which shadow maps a frame has and which it must make (ADR-078). A map is kept by its key (MeshShadowKey) in slices of one
/// array: six in a row for a point light, one for a spot. A light whose key a map already has takes that map; a new key takes
/// free slices, or those of the maps longest unused, and is made. The camera is in no key: a glide or a drag makes none.
class MeshShadowCache
{
public:
  /// Where each light's map is, and which lights' maps must be made this frame.
  struct Placement
  {
    std::vector<std::uint32_t> slices; // a light's first slice, or MESH_NO_SHADOW where there was no room
    std::vector<std::size_t> made;     // the lights whose maps are made this frame
    std::uint32_t slicesWanted = 0;    // the slices this frame's lights take, packed
    std::size_t faults = 0;            // lights with no room: not drawn
  };

  /// The array now holds _slices, every map in it gone.
  void Resize(std::uint32_t _slices);
  [[nodiscard]] std::uint32_t Slices() const noexcept
  {
    return static_cast<std::uint32_t>(m_taken.size());
  }

  /// Every map is made again on the next placement, as after a change of station: the measure of its cost.
  void Invalidate() noexcept;

  /// Places the maps of _lights, whose keys are _keys.
  [[nodiscard]] Placement Place(std::span<const std::uint64_t> _keys, std::span<const MeshLight> _lights);

private:
  struct Map
  {
    std::uint64_t key = 0;
    std::uint32_t slice = 0;
    bool spot = false;
    std::uint64_t used = 0; // the placement that last used it
  };

  [[nodiscard]] std::optional<std::uint32_t> Take(bool _spot);
  void Free(const Map& _map) noexcept;

  std::vector<Map> m_maps;
  std::vector<bool> m_taken; // by slice
  std::uint64_t m_placement = 0;
};

} // namespace NeuronClient
