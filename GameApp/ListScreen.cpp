#include "pch.h"

#include "ListScreen.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

constexpr std::size_t ENTRY_COUNT = 30;

// Placeholder entries of different lengths, so that rows wrap to one, two or three lines.
constexpr std::array<std::wstring_view, 6> SUBJECTS = {
  L"Convoy V-7 reported on time.",
  L"Propellant at Ashfall below the week's need; the next delivery is due on Thursday morning if nothing slips.",
  L"Nothing to report from Brask.",
  L"An unknown drive flare seen from Tuve, low and slow, headed in the general direction of the Cut, seen once and not since.",
  L"Vesper Works asks whether the standing order on escorts still holds now that two ships are in dock for repair.",
  L"Pale Harbor confirms the doctrine change; in force there from 14:20.",
};

} // namespace

ListScreen::ListScreen()
{
  m_entries.reserve(ENTRY_COUNT);
  for (std::size_t index = 0; index < ENTRY_COUNT; ++index)
  {
    m_entries.push_back(std::format(L"{}. {}", index + 1, SUBJECTS[(index * 5 + index / 6) % SUBJECTS.size()]));
  }
}

void ListScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area)
{
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();

  const NeuronClient::Rect toggle = {_area.left, _area.top, std::min(_area.right, _area.left + _ui.Pixels(60.0)), _area.top + target};
  _ui.Toggle(NeuronClient::MakeId("list-one-column"), toggle, L"One column", m_forceOneColumn);
  const NeuronClient::Rect content = {_area.left, toggle.bottom + spacing, _area.right, _area.bottom};

  const bool oneColumn = m_forceOneColumn || _ui.Class() == NeuronClient::SizeClass::OneColumn;
  if (oneColumn)
  {
    if (m_entryOpen && m_list.selected.has_value())
    {
      ShowEntry(_ui, content, true);
      if (_ui.EscapePressed())
      {
        m_entryOpen = false;
      }
      return;
    }
    if (_ui.PagedList(NeuronClient::MakeId("list"), content, m_entries, m_list).has_value())
    {
      m_entryOpen = true;
    }
    return;
  }

  // Two or three panes: the list beside the entry. The list takes one pane.
  const std::vector<NeuronClient::Rect> panes = NeuronClient::Columns(content, NeuronClient::PaneCount(_ui.Class()), spacing * 2.0f);
  static_cast<void>(_ui.PagedList(NeuronClient::MakeId("list"), panes.front(), m_entries, m_list));
  ShowEntry(_ui, {panes[1].left, content.top, content.right, content.bottom}, false);
}

void ListScreen::ShowEntry(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, bool _withBack)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  _ui.Panel(_area);
  const NeuronClient::Rect inside = _area.Inflated(-spacing);
  float top = inside.top;

  if (_withBack)
  {
    const NeuronClient::Rect back = {inside.left, top, std::min(inside.right, inside.left + _ui.Pixels(30.0)), top + _ui.TargetPixels()};
    if (_ui.Button(NeuronClient::MakeId("list-back"), back, L"← Back"))
    {
      m_entryOpen = false;
    }
    top = back.bottom + spacing;
  }

  if (!m_list.selected.has_value())
  {
    _ui.Label({inside.left, top, inside.right, inside.bottom}, L"Choose an entry.", _ui.Body(), theme.mutedText);
    return;
  }
  const std::size_t index = *m_list.selected;
  top +=
    _ui.Label({inside.left, top, inside.right, inside.bottom}, std::format(L"Entry {}", index + 1), _ui.Heading(), theme.text) + spacing;
  top += _ui.Label({inside.left, top, inside.right, inside.bottom}, m_entries[index], _ui.Body(), theme.text) + spacing;
  _ui.Label({inside.left, top, inside.right, inside.bottom},
            L"An opened entry will show the report, the ledger and the responses (MvpPlan 3.10). Here it shows that the row chosen in "
            L"the list is the one that opens, and that on one column the list and the entry follow one another.",
            _ui.Body(), theme.mutedText);
}

} // namespace GameApp
