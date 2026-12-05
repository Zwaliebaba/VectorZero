#pragma once

#include "FrameStats.h"
#include "FramingScreen.h"
#include "InputScreen.h"
#include "KitCardScreen.h"
#include "ListScreen.h"
#include "SimTime.h"
#include "TestCardScreen.h"
#include "TextScreen.h"
#include "Ui.h"

#include <cstddef>
#include <optional>

namespace GameApp
{

/// What the workbench asks of the client after a frame.
struct WorkbenchResult
{
  bool toggleFullScreen = false;
  std::optional<double> redrawAfterSeconds; // something on screen moves on its own
};

/// Stage 2's screens behind tabs (keys 1 to 6), with the kit card of S4.12 last, with a readout of the screen's metrics and the
/// frame's cost, and the button that switches full screen by touch (ADR-002). It is the scaffold the
/// renderer, input and interface kit are proven on, and gives way to the desk in stage 4.
class Workbench
{
public:
  WorkbenchResult Show(NeuronClient::Ui& _ui, const FrameStats& _stats, CommonLogic::SimTime _now, bool _fullScreen);

private:
  std::size_t m_tab = 0;
  TestCardScreen m_testCard;
  TextScreen m_text;
  InputScreen m_input;
  ListScreen m_list;
  FramingScreen m_framing;
  KitCardScreen m_kit;
};

} // namespace GameApp
