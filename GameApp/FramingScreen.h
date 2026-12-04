#pragma once

#include "Camera.h"
#include "Framing.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Ui.h"

#include <cstddef>
#include <optional>

namespace GameApp
{

/// Arden in the three fixed framings, with its orbits, bodies and labels, moving in real time
/// (MvpPlan S2.5). A framing is fitted when it is chosen or the view changes size, and then holds
/// still in Arden's frame, so that the bodies are seen to move across it.
class FramingScreen
{
public:
  FramingScreen();

  /// Draws the map at _now and returns how many seconds may pass before it must be drawn again.
  [[nodiscard]] double Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, CommonLogic::SimTime _now);

private:
  CommonLogic::StarSystem m_system;
  NeuronClient::Camera m_camera;
  std::size_t m_kind = 0;
  std::optional<std::size_t> m_framedKind;
  NeuronClient::Size m_framedSize;
  Framing m_framing;
  std::optional<std::size_t> m_selectedBody;
};

} // namespace GameApp
