#pragma once

#include "Ui.h"
#include "VisitTracker.h"

#include <string_view>

namespace GameApp
{

/// The two questions asked at the end of a visit, one tap each (MvpPlan 3.8): "did you want this
/// visit?" and "do you want the next one?". It stands in front of everything else while the
/// tracker is asking, and goes once both are answered or the player chooses "Not now".
class VisitQuestionsScreen
{
public:
  /// _sheet is what "Done for now" says before the questions (UIDesignSystem.md 6.2), when it ended the visit.
  void Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, VisitTracker& _visits, std::wstring_view _sheet = {});
};

} // namespace GameApp
