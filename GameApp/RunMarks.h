#pragma once

#include "Tuning.h"

#include <cstdint>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameApp
{

/// The delay scale of the real speed of light. A run at any other scale is a comparison arm (D38).
/// This is a definition, not a playtest value: the scale a new run starts at is in Tuning.h.
inline constexpr std::int32_t REAL_DELAY_SCALE_HUNDREDTHS = 100;

/// What the logs must say about a run as a whole (MvpPlan 3.8): whether it counts, and the delay
/// scale it runs at. A run stops counting the first time a developer control is used, and never
/// counts again.
struct RunMarks
{
  bool counting = true;
  std::int32_t delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS;

  [[nodiscard]] bool ComparisonArm() const noexcept
  {
    return delayScaleHundredths != REAL_DELAY_SCALE_HUNDREDTHS;
  }

  /// The marks are saved with the run. A reader fails on a negative scale.
  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace GameApp
