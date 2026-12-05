#pragma once

#include "Catalogue.h"

#include <array>
#include <optional>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// A region's standing answers: one for each situation, or none, when its governor applies the
/// default (MvpPlan 3.11, section 13). The accepted odds the region fights by are kept with the
/// region itself, because every fight reads them.
struct Doctrine
{
  std::array<std::optional<Response>, SITUATION_KIND_COUNT> standing{};

  /// What the governor applies to _situation: the standing answer, or the default.
  [[nodiscard]] Response AnswerTo(SituationKind _situation) const noexcept
  {
    return standing[static_cast<std::uint8_t>(_situation)].value_or(DefaultResponse(_situation));
  }

  /// Makes _response the standing answer to the situation it answers.
  void Stand(Response _response) noexcept
  {
    standing[static_cast<std::uint8_t>(SituationOf(_response))] = _response;
  }

  void Serialize(NeuronCore::SaveArchive& _archive);
};

} // namespace CommonLogic
