#pragma once

#include "GovernorPlan.h"
#include "Ids.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Temperament.h"

#include <cstdint>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

/// A governed colony (SB.3, D90): a founding in another bound group than its empire's home, under
/// the Governor's charter. It is a region of its own (D37), with its own stores (D21), and a governor
/// of the temperament chosen when its settler was sent (D156). Its outpost is the governor's: the seat
/// does not build there (D101), and it reports as a far region does, whatever its distance (D145).
/// Its governor builds by the plan in force, which the seat sets by order (SB.5).
struct Colony
{
  CommonLogic::PlaceId region;
  std::uint32_t outpost = 0;
  CommonLogic::Temperament temperament = CommonLogic::Temperament::Steady;
  CommonLogic::SimTime founded;
  CommonLogic::GovernorPlan plan{};

  [[nodiscard]] friend bool operator==(const Colony&, const Colony&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A settler sent under the charter: the temperament of the governor it carries, and the colony's
/// cargo, paid from home when it was first sent and aboard until it founds (D146, D156).
struct Charter
{
  std::uint32_t ship = 0;
  CommonLogic::Temperament temperament = CommonLogic::Temperament::Steady;

  [[nodiscard]] friend bool operator==(const Charter&, const Charter&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// A new governor on the way to a colony (D113, D156, D157): the ship from home that carries it, its
/// temperament, and the colony's body, where it takes the colony when the ship lands.
struct Passage
{
  std::uint32_t ship = 0;
  CommonLogic::Temperament temperament = CommonLogic::Temperament::Steady;
  CommonLogic::BodyId body;

  [[nodiscard]] friend bool operator==(const Passage&, const Passage&) noexcept = default;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace GameLogic
