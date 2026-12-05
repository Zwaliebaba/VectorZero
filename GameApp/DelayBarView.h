#pragma once

#include "DelayBar.h"
#include "DelayBarLayout.h"
#include "Ui.h"

#include <string_view>

namespace GameApp
{

/// What the delay bar's lanes are called: "There · Vesper Works" and "Here · aboard the court ship".
struct DelayBarCaptions
{
  std::wstring_view there;
  std::wstring_view here;
};

/// Draws the delay bar of Interface.md 5.5 at the top of _area, its lanes' caption above it and,
/// keyed, its key below it; each mark is a target that opens a popover with the moment in both
/// clocks and what it means. Returns the height it took. The layout is kept for whoever asks
/// (a test reads what was placed).
class DelayBarView
{
public:
  float Show(NeuronClient::Ui& _ui, NeuronClient::WidgetId _id, const NeuronClient::Rect& _area, const CommonLogic::DelayBar& _bar,
             const DelayBarCaptions& _captions, bool _keyed);

  /// The height Show would take for _bar at _widthPixels, without drawing it.
  [[nodiscard]] static float Height(NeuronClient::Ui& _ui, float _widthPixels, const CommonLogic::DelayBar& _bar,
                                    const DelayBarCaptions& _captions, bool _keyed);

  [[nodiscard]] const DelayBarLayout& Layout() const noexcept
  {
    return m_layout;
  }

private:
  DelayBarLayout m_layout;
  CommonLogic::DelayMarkKind m_popoverKind = CommonLogic::DelayMarkKind::Now; // the mark whose popover is open
};

} // namespace GameApp
