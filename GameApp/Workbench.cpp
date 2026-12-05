#include "pch.h"

#include "Workbench.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace GameApp
{

namespace
{

constexpr std::array<std::wstring_view, 6> TAB_NAMES = {L"Shapes", L"Text", L"Input", L"List", L"Map", L"Kit"};
constexpr double FULL_SCREEN_BUTTON_MILLIMETERS = 32.0;

[[nodiscard]] std::wstring_view ClassName(NeuronClient::SizeClass _class) noexcept
{
  switch (_class)
  {
  case NeuronClient::SizeClass::OneColumn:
    return L"one column";
  case NeuronClient::SizeClass::TwoPanes:
    return L"two panes";
  case NeuronClient::SizeClass::ThreePanes:
    return L"three panes";
  }
  return L"?";
}

} // namespace

WorkbenchResult Workbench::Show(NeuronClient::Ui& _ui, const FrameStats& _stats, CommonLogic::SimTime _now, bool _fullScreen)
{
  WorkbenchResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const NeuronClient::Rect bounds = _ui.Bounds().Inflated(-spacing);

  if (const std::optional<std::uint8_t> number = _ui.NumberPressed();
      number.has_value() && *number >= 1 && static_cast<std::size_t>(*number) <= TAB_NAMES.size())
  {
    m_tab = static_cast<std::size_t>(*number - 1);
  }

  // The tabs across the top, then a line with the readout and the full-screen button.
  const NeuronClient::Rect tabs = {bounds.left, bounds.top, bounds.right, bounds.top + target};
  _ui.Tabs(NeuronClient::MakeId("workbench-tabs"), tabs, TAB_NAMES, m_tab);

  const float rowTop = tabs.bottom + spacing;
  const float buttonWidth = std::min(_ui.Pixels(FULL_SCREEN_BUTTON_MILLIMETERS), bounds.Width() * 0.5f);
  const NeuronClient::Rect button = {bounds.right - buttonWidth, rowTop, bounds.right, rowTop + target};
  if (_ui.Button(NeuronClient::MakeId("workbench-full-screen"), button, _fullScreen ? L"Window" : L"Full screen"))
  {
    result.toggleFullScreen = true;
  }

  const NeuronClient::ScreenMetrics& metrics = _ui.Metrics();
  const std::wstring gpu = _stats.gpuMilliseconds.has_value() ? std::format(L"{:.2f}", *_stats.gpuMilliseconds) : std::wstring(L"–");
  const std::wstring readout =
    std::format(L"{:.2f} px/mm {} · {:.0f} × {:.0f} mm · {} · CPU {:.2f} ms · GPU {} ms · {} glyphs", metrics.pixelsPerMillimeter,
                metrics.physicalSizeKnown ? L"(display)" : L"(Windows scale)", metrics.Millimeters(_ui.Bounds().right),
                metrics.Millimeters(_ui.Bounds().bottom), ClassName(_ui.Class()), _stats.cpuMilliseconds, gpu, _stats.glyphs);
  const NeuronClient::Rect readoutArea = {bounds.left, rowTop, button.left - spacing, rowTop + target};
  const float readoutHeight = _ui.Measure(readout, _ui.Body(), readoutArea.Width()).height;
  const float readoutTop = rowTop + std::max(0.0f, (target - readoutHeight) * 0.5f);
  const float readoutBottom =
    _ui.Label({readoutArea.left, readoutTop, readoutArea.right, bounds.bottom}, readout, _ui.Body(), theme.mutedText) + readoutTop;

  const NeuronClient::Rect content = {bounds.left, std::max(button.bottom, readoutBottom) + spacing, bounds.right, bounds.bottom};
  switch (m_tab)
  {
  case 0:
    m_testCard.Show(_ui, content);
    break;
  case 1:
    m_text.Show(_ui, content, _stats);
    break;
  case 2:
    m_input.Show(_ui, content);
    break;
  case 3:
    m_list.Show(_ui, content);
    break;
  case 4:
    result.redrawAfterSeconds = m_framing.Show(_ui, content, _now);
    break;
  default:
    m_kit.Show(_ui, content);
    break;
  }
  return result;
}

} // namespace GameApp
