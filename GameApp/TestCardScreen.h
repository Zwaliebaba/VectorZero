#pragma once

#include "Ui.h"

namespace GameApp
{

/// Every shape the shapes pipeline draws, at sizes from a hairline up, to be looked at under 100%,
/// 150% and 200% scaling for smooth edges (MvpPlan S2.1).
class TestCardScreen
{
public:
  void Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);
};

} // namespace GameApp
