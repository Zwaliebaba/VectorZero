#pragma once

#include "FrameStats.h"
#include "Ui.h"

namespace GameApp
{

/// Paragraphs that wrap at the width of their pane, at body and heading sizes, with well over
/// 2,000 glyphs on screen and the frame's cost beside them (MvpPlan S2.2).
class TextScreen
{
public:
  void Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const FrameStats& _stats);
};

} // namespace GameApp
