#pragma once

#include "Ui.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace GameApp
{

/// Every addition the redesign makes to the interface kit (Interface.md 12, MvpPlan S4.12), on one
/// card, to be tried by touch and by mouse at the three size classes: the button emphases, tags and
/// a time chip, an option group and the switch, a popover, coach marks, the pinned footer, the
/// bottom tab bar, and labels placed clear of marks. The tab bar chooses the section shown; from two
/// panes up, as many sections are shown side by side as there are panes.
class KitCardScreen
{
public:
  void Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);

private:
  void ShowButtons(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);
  void ShowOptions(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);
  void ShowOverlays(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);
  void ShowLabels(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);
  float Heading(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::wstring_view _text);

  std::size_t m_section = 0;
  std::optional<std::size_t> m_option = 0;
  bool m_standing = false;
  std::optional<std::size_t> m_coachStep; // the coach mark shown, if any
  std::wstring m_last = L"nothing yet";
};

} // namespace GameApp
