#pragma once

#include "Ui.h"

#include <string>
#include <vector>

namespace GameApp
{

/// A paged list of thirty wrapped entries and the entry chosen from it: side by side from two panes
/// up, and as a sequence on one column, list then entry with a way back (MvpPlan S2.4, 3.10).
class ListScreen
{
public:
  ListScreen();

  void Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);

private:
  void ShowEntry(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, bool _withBack);

  std::vector<std::wstring> m_entries;
  NeuronClient::Ui::ListState m_list;
  bool m_forceOneColumn = false;
  bool m_entryOpen = false; // on one column: the entry is shown instead of the list
};

} // namespace GameApp
