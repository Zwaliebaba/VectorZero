#include "pch.h"

#include "DrawList.h"
#include "SimTime.h"
#include "Ui.h"
#include "Workbench.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::InputEvent;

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

[[nodiscard]] InputEvent Digit(std::uint8_t _digit)
{
  InputEvent event;
  event.kind = NeuronClient::InputKind::KeyDown;
  event.key = NeuronClient::Key::Number;
  event.number = _digit;
  return event;
}

struct Screen
{
  NeuronClient::Size viewport;
  NeuronClient::SizeClass expected;
};

// At ten pixels to the millimetre: a phone held upright, a 13-inch tablet, a desktop monitor.
constexpr std::array<Screen, 3> SCREENS = {{
  {{700.0f, 1'500.0f}, NeuronClient::SizeClass::OneColumn},
  {{2'750.0f, 1'830.0f}, NeuronClient::SizeClass::TwoPanes},
  {{5'200.0f, 2'900.0f}, NeuronClient::SizeClass::ThreePanes},
}};

} // namespace

// MvpPlan stage 2: the workbench the renderer, input and interface kit are proven on.
TEST_CLASS(WorkbenchTests)
{
public:
  TEST_METHOD(EveryTabDrawsAtEverySizeClass)
  {
    for (const Screen& screen : SCREENS)
    {
      GameApp::Workbench workbench;
      NeuronClient::Ui ui(FakeMeasure);
      NeuronClient::DrawList draw;
      for (std::uint8_t tab = 1; tab <= 6; ++tab)
      {
        const std::vector<InputEvent> input = {Digit(tab)};
        for (int frame = 0; frame < 2; ++frame)
        {
          draw.Clear();
          ui.Begin({screen.viewport, {10.0, true}, frame == 0 ? std::span<const InputEvent>(input) : std::span<const InputEvent>()}, draw);
          Assert::IsTrue(ui.Class() == screen.expected);
          const GameApp::WorkbenchResult result = workbench.Show(ui, {}, CommonLogic::SimTime::Milliseconds(60'000), true);
          ui.End();
          Assert::IsFalse(result.toggleFullScreen);
          Assert::AreEqual(tab == 5, result.redrawAfterSeconds.has_value());
          // The chrome alone is three shapes (the tab strip, the chosen tab's underline and the
          // outline of the Secondary button) and eight texts: six tabs, the readout and the button.
          Assert::IsTrue(draw.Shapes().size() >= 3);
          Assert::IsTrue(draw.Texts().size() > 7);
        }
      }
    }
  }

  // S2.2 asks for the frame time with 2,000 glyphs on screen: the text tab of a tablet carries them.
  TEST_METHOD(TheTextTabCarriesTwoThousandGlyphsOnATablet)
  {
    GameApp::Workbench workbench;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    const std::vector<InputEvent> input = {Digit(2)};
    ui.Begin({SCREENS[1].viewport, {10.0, true}, input}, draw);
    static_cast<void>(workbench.Show(ui, {}, CommonLogic::SimTime::Start(), true));
    ui.End();

    std::size_t visible = 0;
    for (const NeuronClient::TextItem& item : draw.Texts())
    {
      if (item.bounds.top < SCREENS[1].viewport.height)
      {
        visible +=
          static_cast<std::size_t>(std::ranges::count_if(item.text, [](wchar_t _character) { return std::iswspace(_character) == 0; }));
      }
    }
    Assert::IsTrue(visible >= 2'000);
  }
};

} // namespace GameAppTests
