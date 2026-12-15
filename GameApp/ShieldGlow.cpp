#include "pch.h"

#include "ShieldGlow.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace GameApp
{

namespace
{

// How bright the shell is face on at rest: at level 1, and what each level above adds.
constexpr float GLOW_AT_LEVEL_ONE = 0.003f;
constexpr float GLOW_PER_LEVEL = 0.0005f;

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

float ShieldGlowAtRest(int _level) noexcept
{
  const int level = std::clamp(_level, 1, SHIELD_TOP_LEVEL);
  return GLOW_AT_LEVEL_ONE + GLOW_PER_LEVEL * static_cast<float>(level - 1);
}

void SetShieldGlow(NeuronClient::MeshScene& _scene, const std::array<double, 3>& _eye, const std::array<float, 3>& _fieldMiddle, int _level,
                   double _driftSeconds, const std::optional<ShieldStrike>& _strike) noexcept
{
  _scene.eye = {static_cast<float>(_eye[0]), static_cast<float>(_eye[1]), static_cast<float>(_eye[2]), 0.0f};
  _scene.glowColor = {SHIELD_GLOW_COLOR[0], SHIELD_GLOW_COLOR[1], SHIELD_GLOW_COLOR[2], ShieldGlowAtRest(_level)};
  const double drifted = std::fmod(std::max(0.0, _driftSeconds), SHIELD_DRIFT_WRAP_SECONDS);
  _scene.glowField = {_fieldMiddle[0], _fieldMiddle[1], _fieldMiddle[2], static_cast<float>(drifted)};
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
