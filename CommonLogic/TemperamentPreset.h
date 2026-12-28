#pragma once

#include "Catalogue.h"
#include "Doctrine.h"
#include "Fight.h"
#include "RaidOutlook.h"
#include "Temperament.h"

namespace CommonLogic
{

/// What a governor's temperament sets when it takes a colony (D111, SB.6): the accepted odds its
/// region fights by, and its standing answers; the rest is the governor's default. The values are
/// the leader's choice, not the model's, and are logged as such (D247, D445).
struct TemperamentPreset
{
  AcceptedOdds odds = DEFAULT_ACCEPTED_ODDS;
  Doctrine doctrine;
};

/// The preset of _temperament. Steady is the governor's default; cautious fights only when it is not
/// outnumbered and turns a threatened convoy back; bold fights when outnumbered by up to two to one and
/// relieves a threatened settlement at once.
[[nodiscard]] inline TemperamentPreset PresetOf(Temperament _temperament) noexcept
{
  TemperamentPreset preset;
  switch (_temperament)
  {
  case Temperament::Cautious:
    preset.odds = AcceptedOdds::Evens;
    preset.doctrine.Stand(Response::TurnBack);
    break;
  case Temperament::Bold:
    preset.odds = AcceptedOdds::TwoToOne;
    preset.doctrine.Stand(Response::RelieveAtOnce);
    break;
  case Temperament::Steady:
    break;
  }
  return preset;
}

/// Whether a governor of _temperament asks for reinforcements against a raid of _outlook (D114): a
/// cautious one unless the colony holds whole, a steady one when it would be besieged or has no
/// defender, a bold one only when it has none (the stage-B model's rule).
[[nodiscard]] constexpr bool AsksForReinforcements(Temperament _temperament, RaidOutlook _outlook) noexcept
{
  switch (_temperament)
  {
  case Temperament::Cautious:
    return _outlook != RaidOutlook::HoldsWhole;
  case Temperament::Bold:
    return _outlook == RaidOutlook::NoDefender;
  case Temperament::Steady:
    break;
  }
  return _outlook == RaidOutlook::Siege || _outlook == RaidOutlook::NoDefender;
}

} // namespace CommonLogic
