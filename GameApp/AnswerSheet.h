#pragma once

#include "BaseModel.h"
#include "Catalogue.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace GameApp
{

/// What the answer sheet asks for on one frame.
struct AnswerSheetResult
{
  bool close = false;
  std::optional<CommonLogic::Response> answer;   // "Send" was pressed with this answer chosen
  std::optional<CommonLogic::Response> standing; // the standing order is to change to this
};

/// The sheet a decision of the rail opens (ADR-036): the threat as the seat knows it, the question,
/// the region's three answers with what the rules say each would do, what happens if nothing is
/// sent, and when an answer sent now arrives. Below them, the standing order this kind of situation
/// follows in the region, which a change sets for every one after it (D50's first session). Every
/// word and time on it is the model's (AnswerOffer); the sheet works none out.
class AnswerSheet
{
public:
  /// Opens the sheet on the _situation-th situation of the seat's view, with nothing chosen yet.
  void Open(std::uint32_t _situation) noexcept;
  /// Opens the sheet on the standing answer alone to situations of _kind (SA.7), with nothing to
  /// answer: what a hint opens before the first threat comes.
  void OpenStanding(CommonLogic::SituationKind _kind) noexcept;
  void Close() noexcept
  {
    m_situation.reset();
    m_standingKind.reset();
  }
  [[nodiscard]] std::optional<std::uint32_t> Situation() const noexcept
  {
    return m_situation;
  }
  [[nodiscard]] std::optional<CommonLogic::SituationKind> StandingKind() const noexcept
  {
    return m_standingKind;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_situation.has_value() || m_standingKind.has_value();
  }

  AnswerSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const AnswerOffer& _offer);

private:
  std::optional<std::uint32_t> m_situation;
  std::optional<CommonLogic::SituationKind> m_standingKind;
  std::optional<std::size_t> m_chosen;   // the answer chosen, by index
  std::optional<std::size_t> m_standing; // the standing order chosen, by index, until sent
  bool m_standingOpen = false;           // the standing order's choice is shown, not only its line (D235)
};

} // namespace GameApp
