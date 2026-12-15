#pragma once

// Written by Tools/StationModels/PlainSpire.py together with Model/StationParts.bin (ADR-072). Do not edit it: change
// the tool and run it, so that the names here and the ids in the table cannot disagree.

#include <cstdint>

namespace NeuronClient
{

/// The parts of the baked table, by the partId each of its records carries.
enum class StationPart : std::uint32_t
{
  Section = 0,
  Tank = 1,
  TrussArm = 2,
  Collar = 3,
  Dart = 4,
};

} // namespace NeuronClient
