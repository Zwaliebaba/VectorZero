#include "pch.h"

#include "DrawList.h"
#include "KitCardScreen.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::InputEvent;
using NeuronClient::InputKind;
using NeuronClient::Point;

namespace GameAppTests
{

namespace
{

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

[[nodiscard]] InputEvent Tap(Point _position)
{
  InputEvent event;
  event.kind = InputKind::Tap;
  event.position = _position;
  return event;
}

// At ten pixels to the millimetre: a phone held upright, a 13-inch tablet, a desktop monitor.
constexpr std::array<NeuronClient::Size, 3> VIEWPORTS = {{{700.0f, 1'500.0f}, {2'750.0f, 1'830.0f}, {5'200.0f, 2'900.0f}}};

constexpr std::array<std::wstring_view, 4> HEADINGS = {L"Buttons and tags", L"Options", L"Popover and coach marks",
                                                       L"Labels clear of marks"};

} // namespace

// MvpPlan S4.12: the kit card shows every addition at every size class.
TEST_CLASS(KitCardScreenTests)
{
public:
  // Each section is chosen from the bottom tab bar and drawn, at each size class, with never more
  // than one Primary button on the page.
  TEST_METHOD(EverySectionDrawsAtEverySizeClass)
  {
    for (const NeuronClient::Size& viewport : VIEWPORTS)
    {
      GameApp::KitCardScreen card;
      NeuronClient::Ui ui(FakeMeasure);
      NeuronClient::DrawList draw;
      const auto frame = [&](std::span<const InputEvent> _input)
      {
        draw.Clear();
        ui.Begin({viewport, {10.0, true}, _input}, draw);
        card.Show(ui, ui.Bounds());
        ui.End();
      };
      frame({});
      for (std::size_t section = 0; section < 4; ++section)
      {
        // The tab bar is 14 mm along the bottom, in four equal tabs.
        const std::array<InputEvent, 1> tap = {
          Tap({viewport.width * (static_cast<float>(section) + 0.5f) / 4.0f, viewport.height - 70.0f})};
        frame(tap);
        frame({});
        Assert::IsTrue(ui.PrimaryCount() <= 1);
        Assert::IsTrue(
          std::ranges::any_of(draw.Texts(), [section](const NeuronClient::TextItem& _item) { return _item.text == HEADINGS[section]; }));
        Assert::IsTrue(std::ranges::any_of(draw.Texts(), [](const NeuronClient::TextItem& _item) { return _item.text == L"Send order"; }));
      }
    }
  }
};

} // namespace GameAppTests
