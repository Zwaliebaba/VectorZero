#pragma once

#include "Ui.h"

#include <span>
#include <string_view>

namespace GameApp
{

// The term table of Interface.md 2.1 and the glossary page of 10.3: each in-game name, its one-line
// explainer, and the design's own term beside it.

struct GlossaryEntry
{
  std::wstring_view name;      // in the game's words: "standing orders"
  std::wstring_view explainer; // the "?" text
  std::wstring_view design;    // the design's term: "doctrine"
};

/// Every entry, alphabetical by the in-game name (10.3).
[[nodiscard]] std::span<const GlossaryEntry> GlossaryEntries() noexcept;

/// The entry for _name, matched without regard to case; nothing when there is none.
[[nodiscard]] const GlossaryEntry* FindTerm(std::wstring_view _name) noexcept;

/// A quiet "?" at _visual that opens the explainer of _term in a popover (10.1): the name in bold,
/// its explainer, "In the design: …" in muted text, and "Glossary ›". True in the frame "Glossary ›"
/// is tapped.
bool Explain(NeuronClient::Ui& _ui, NeuronClient::WidgetId _id, const NeuronClient::Rect& _visual, std::wstring_view _term);

/// The glossary page: every entry, a page at a time.
class GlossaryPage
{
public:
  /// Returns true when the player leaves it.
  bool Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area);

private:
  NeuronClient::Ui::ListState m_list;
};

} // namespace GameApp
