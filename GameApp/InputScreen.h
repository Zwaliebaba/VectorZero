#pragma once

#include "Ui.h"

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// What the gesture recognizer makes of the pointer and the keys: a log of the latest events, the
/// trail of the current pan, and two small marks 5 mm apart whose 9 mm targets overlap, to try the
/// nearest-wins rule with a finger (MvpPlan S2.3 and S2.4).
class InputScreen
{
public:
  void Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);

private:
  static constexpr std::size_t LOG_LINES = 14;

  void Record(const NeuronClient::InputEvent& _event);

  std::deque<std::wstring> m_log;
  std::vector<NeuronClient::Point> m_trail;
  std::optional<NeuronClient::Point> m_lastTap;
  std::optional<NeuronClient::Point> m_lastLongPress;
  float m_wheelNotches = 0.0f;
  float m_pinchScale = 1.0f; // every pinch so far, multiplied together
  std::size_t m_leftTaps = 0;
  std::size_t m_rightTaps = 0;
};

} // namespace GameApp
