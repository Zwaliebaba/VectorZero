#include "pch.h"

#include "ShieldGlow.h"

#include "StationParts.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

namespace GameApp
{

namespace
{

// How bright the shell is face on at rest: at level 1, and what each level above adds.
constexpr float GLOW_AT_LEVEL_ONE = 0.003f;
constexpr float GLOW_PER_LEVEL = 0.0005f;
// The capsule as Tools/StationModels/Shield.py makes it, for a station of 600 m: its straight length is between its
// two half spheres.
constexpr float SHIELD_MADE_FOR_METERS = 600.0f;
constexpr float SHIELD_LEAST_ACROSS_SHARE = 0.5f;

} // namespace

StationPace PaceOf(bool _moving, bool _shieldBuilt, bool _shieldOnScreen) noexcept
{
  if (_moving)
  {
    return StationPace::Display;
  }
  return _shieldBuilt && _shieldOnScreen ? StationPace::ShieldDrift : StationPace::Rest;
}

std::optional<double> SecondsToNextFrame(StationPace _pace) noexcept
{
  switch (_pace)
  {
  case StationPace::Display:
    return 0.0;
  case StationPace::ShieldDrift:
    return 1.0 / SHIELD_DRIFT_FRAMES_PER_SECOND;
  case StationPace::Rest:
    break;
  }
  return std::nullopt;
}

bool PartInView(const NeuronClient::ClipTransform& _clip, const NeuronClient::MeshTransform& _world,
                const NeuronClient::ModelPart& _part) noexcept
{
  // Each corner in clip space, before the divide. The box is out of view only if every corner is beyond one and the
  // same of the view's six planes: -w < x < w, -w < y < w and 0 < z < w.
  constexpr std::size_t CLIP_PLANES = 6;
  std::array<bool, CLIP_PLANES> allBeyond = {true, true, true, true, true, true};
  for (std::size_t corner = 0; corner < 8; ++corner)
  {
    const std::array<float, 3> local = {(corner & 1) != 0 ? _part.boundsMax[0] : _part.boundsMin[0],
                                        (corner & 2) != 0 ? _part.boundsMax[1] : _part.boundsMin[1],
                                        (corner & 4) != 0 ? _part.boundsMax[2] : _part.boundsMin[2]};
    const std::array<float, 3> world = NeuronClient::MeshPointAt(_world, local);
    std::array<float, 4> clip = {};
    for (std::size_t row = 0; row < clip.size(); ++row)
    {
      clip[row] = _clip[row * 4] * world[0] + _clip[row * 4 + 1] * world[1] + _clip[row * 4 + 2] * world[2] + _clip[row * 4 + 3];
    }
    const float w = clip[3];
    std::array<bool, CLIP_PLANES> beyond = {};
    beyond[0] = clip[0] < -w;
    beyond[1] = w < clip[0];
    beyond[2] = clip[1] < -w;
    beyond[3] = w < clip[1];
    beyond[4] = clip[2] < 0.0f;
    beyond[5] = w < clip[2];
    for (std::size_t plane = 0; plane < CLIP_PLANES; ++plane)
    {
      allBeyond[plane] = allBeyond[plane] && beyond[plane];
    }
  }
  return std::ranges::none_of(allBeyond, [](bool _beyond) { return _beyond; });
}

ShieldShape ShieldShapeOf(const NeuronClient::ModelTable* _table) noexcept
{
  ShieldShape shape;
  const std::optional<std::size_t> field =
    _table != nullptr ? _table->Find(static_cast<std::uint32_t>(NeuronClient::StationPart::ShieldField)) : std::nullopt;
  if (field.has_value())
  {
    const NeuronClient::ModelPart& part = _table->parts[*field];
    shape.lowMeters = part.boundsMin[1];
    shape.highMeters = part.boundsMax[1];
    shape.radiusMeters = std::max({part.boundsMax[0], -part.boundsMin[0], part.boundsMax[2], -part.boundsMin[2]});
  }
  return shape;
}

std::vector<float> ShieldCoilHeights(const ShieldShape& _shape, float _stationMeters, int _level,
                                     std::optional<std::array<float, 2>> _dockBand)
{
  const float stretch = _stationMeters / SHIELD_MADE_FOR_METERS;
  const float low = (_shape.lowMeters + _shape.radiusMeters) * stretch;
  const float high = (_shape.highMeters - _shape.radiusMeters) * stretch;
  const float below = _dockBand.has_value() ? std::max(0.0f, std::min((*_dockBand)[0], high) - low) : high - low;
  const float above = _dockBand.has_value() ? std::max(0.0f, high - std::max((*_dockBand)[1], low)) : 0.0f;
  const float resume = _dockBand.has_value() ? std::max((*_dockBand)[1], low) : high;
  std::vector<float> heights;
  for (int coil = 0; coil < std::max(_level, 0); ++coil)
  {
    const float share = (static_cast<float>(coil) + 0.5f) / static_cast<float>(_level) * (below + above);
    heights.push_back(share < below ? low + share : resume + share - below);
  }
  return heights;
}

float ShieldAcrossShare(float _stationMeters) noexcept
{
  return std::clamp(_stationMeters / SHIELD_MADE_FOR_METERS, SHIELD_LEAST_ACROSS_SHARE, 1.0f);
}

float ShieldRadiusMeters(const ShieldShape& _shape, float _stationMeters) noexcept
{
  return _shape.radiusMeters * ShieldAcrossShare(_stationMeters);
}

std::array<float, 3> ShieldPointAt(const ShieldShape& _shape, float _stationMeters, double _aroundRadians, float _heightShare) noexcept
{
  const float stretch = _stationMeters / SHIELD_MADE_FOR_METERS;
  const float low = (_shape.lowMeters + _shape.radiusMeters) * stretch;
  const float high = (_shape.highMeters - _shape.radiusMeters) * stretch;
  const float radius = ShieldRadiusMeters(_shape, _stationMeters);
  return {radius * static_cast<float>(std::cos(_aroundRadians)), low + (high - low) * std::clamp(_heightShare, 0.0f, 1.0f),
          radius * static_cast<float>(std::sin(_aroundRadians))};
}

std::optional<std::array<float, 3>> ShieldCoilRim(const NeuronClient::ModelTable& _table, float _stationMeters, int _level,
                                                  std::optional<std::array<float, 2>> _dockBand, float _nearMeters, float _side)
{
  const std::optional<std::size_t> coil = _table.Find(static_cast<std::uint32_t>(NeuronClient::StationPart::ShieldCoil));
  const std::vector<float> heights = ShieldCoilHeights(ShieldShapeOf(&_table), _stationMeters, _level, _dockBand);
  if (!coil.has_value() || heights.empty())
  {
    return std::nullopt;
  }
  const float height = *std::ranges::min_element(heights, {}, [&](float _height) { return std::abs(_height - _nearMeters); });
  // The coil's part, stretched across as PlaceShield stretches it: its reach along X on the side asked for.
  const NeuronClient::ModelPart& part = _table.parts[*coil];
  const float reach = (_side < 0.0f ? -part.boundsMin[0] : part.boundsMax[0]) * ShieldAcrossShare(_stationMeters);
  return std::array<float, 3>{_side < 0.0f ? -reach : reach, height, 0.0f};
}

std::vector<NeuronClient::MeshInstance> PlaceShield(const NeuronClient::ModelTable& _table, float _stationMeters, int _level,
                                                    std::optional<std::array<float, 2>> _dockBand)
{
  std::vector<NeuronClient::MeshInstance> shield;
  const auto add = [&](NeuronClient::StationPart _part, const NeuronClient::MeshTransform& _world)
  {
    if (const std::optional<std::size_t> found = _table.Find(static_cast<std::uint32_t>(_part)); found.has_value())
    {
      NeuronClient::MeshInstance instance;
      instance.part = static_cast<std::uint32_t>(*found);
      instance.world = _world;
      shield.push_back(instance); // the Shield has no lamp
    }
  };
  const float across = ShieldAcrossShare(_stationMeters);
  add(NeuronClient::StationPart::ShieldField, NeuronClient::MeshStretched(across, _stationMeters / SHIELD_MADE_FOR_METERS, across));
  for (const float height : ShieldCoilHeights(ShieldShapeOf(&_table), _stationMeters, _level, _dockBand))
  {
    add(NeuronClient::StationPart::ShieldCoil,
        NeuronClient::MeshThen(NeuronClient::MeshStretched(across, 1.0f, across), NeuronClient::MeshMoved(0.0f, height, 0.0f)));
  }
  return shield;
}

float ShieldGlowAtRest(int _level) noexcept
{
  const int level = std::clamp(_level, 1, SHIELD_TOP_LEVEL);
  return GLOW_AT_LEVEL_ONE + GLOW_PER_LEVEL * static_cast<float>(level - 1);
}

void SetShieldGlow(NeuronClient::MeshScene& _scene, const ShieldShape& _shape, const std::array<double, 3>& _eye, float _stationMeters,
                   int _level, double _driftSeconds, const std::optional<ShieldStrike>& _strike) noexcept
{
  // The eye's fourth is the shell's radius, which MeshGlowPS.hlsl's path through the wall and the field's reach take.
  _scene.eye = {static_cast<float>(_eye[0]), static_cast<float>(_eye[1]), static_cast<float>(_eye[2]),
                ShieldRadiusMeters(_shape, _stationMeters)};
  _scene.glowColor = {SHIELD_GLOW_COLOR[0], SHIELD_GLOW_COLOR[1], SHIELD_GLOW_COLOR[2], ShieldGlowAtRest(_level)};
  const double drifted = std::fmod(std::max(0.0, _driftSeconds), SHIELD_DRIFT_WRAP_SECONDS);
  const float middle = (_shape.lowMeters + _shape.highMeters) * 0.5f * _stationMeters / SHIELD_MADE_FOR_METERS;
  _scene.glowField = {0.0f, middle, 0.0f, static_cast<float>(drifted)};
  if (_strike.has_value() && _strike->seconds >= 0.0 && _strike->seconds < SHIELD_STRIKE_SECONDS)
  {
    _scene.glowStrike = {_strike->at[0], _strike->at[1], _strike->at[2], static_cast<float>(_strike->seconds)};
  }
  else
  {
    _scene.glowStrike = {-1.0f, -1.0f, -1.0f, -1.0f};
  }
}

} // namespace GameApp
