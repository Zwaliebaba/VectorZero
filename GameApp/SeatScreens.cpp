#include "pch.h"

#include "SeatScreens.h"

#include "Desk.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

constexpr std::array<std::wstring_view, 3> TAB_NAMES = {L"Desk", L"Regions", L"Expected"};
constexpr std::size_t EXPECTED_TAB = 2;

[[nodiscard]] bool NothingToDecide(const SeatFeed& _feed)
{
  const CommonLogic::Desk desk = ReadSeatDesk(_feed);
  return std::ranges::none_of(desk.entries, [](const CommonLogic::DeskEntry& _entry)
                              { return CommonLogic::GroupOf(_entry) == CommonLogic::DeskGroup::Decide; });
}

} // namespace

SeatScreensResult SeatScreens::Show(NeuronClient::Ui& _ui, const SeatFeed& _feed, const SeatOrders& _orders, bool _developer,
                                    bool _fullScreen)
{
  SeatScreensResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const NeuronClient::Rect bounds = _ui.Bounds().Inflated(-spacing);

  const std::size_t previousTab = m_tab;
  if (const std::optional<std::uint8_t> number = _ui.NumberPressed();
      !m_composing && number.has_value() && *number >= 1 && static_cast<std::size_t>(*number) <= TAB_NAMES.size())
  {
    m_tab = static_cast<std::size_t>(*number - 1);
  }
  float top = bounds.top;
  static_cast<void>(_ui.Tabs(NeuronClient::MakeId("seat-tabs"), {bounds.left, top, bounds.right, top + target}, TAB_NAMES, m_tab));
  top += target + spacing;
  if (m_tab != previousTab)
  {
    m_composing = false;
    if (m_tab == EXPECTED_TAB && _feed.Ready() && NothingToDecide(_feed))
    {
      result.expectedOpenedWithNothingToDecide = true;
    }
  }

  // The buttons a finger needs, side by side across the page.
  std::vector<std::wstring_view> buttons = {L"New operation", L"End visit"};
  if (_developer)
  {
    buttons.push_back(L"Developer");
  }
  buttons.push_back(_fullScreen ? L"Window" : L"Full screen");
  const float width = (bounds.Width() - spacing * static_cast<float>(buttons.size() - 1)) / static_cast<float>(buttons.size());
  for (std::size_t index = 0; index < buttons.size(); ++index)
  {
    const float left = bounds.left + static_cast<float>(index) * (width + spacing);
    if (!_ui.Button(NeuronClient::MakeId("seat-bar", index), {left, top, left + width, top + target}, buttons[index]))
    {
      continue;
    }
    const std::wstring_view pressed = buttons[index];
    if (pressed == L"New operation" && _feed.brief != nullptr)
    {
      m_composer.Open(std::nullopt, std::nullopt, *_feed.brief);
      m_composing = true;
    }
    else if (pressed == L"End visit")
    {
      result.endVisit = true;
    }
    else if (pressed == L"Developer")
    {
      result.openDeveloper = true;
    }
    else
    {
      result.toggleFullScreen = true;
    }
  }
  top += target + spacing;

  // The seat's clock.
  const std::wstring clock =
    std::format(L"{} at the seat{}", DayClockText(_feed.now),
                _feed.delayScaleHundredths == CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS
                  ? std::wstring()
                  : std::format(L" · delay scale {:.2f}", static_cast<double>(_feed.delayScaleHundredths) / 100.0));
  top += _ui.Label({bounds.left, top, bounds.right, bounds.bottom}, clock, _ui.Body(), theme.mutedText) + spacing;

  const NeuronClient::Rect content = {bounds.left, top, bounds.right, bounds.bottom};
  if (m_composing)
  {
    const ComposerResult composed = m_composer.Show(_ui, content, _feed, _orders);
    if (composed.sent)
    {
      ++result.actionsTaken;
    }
    if (composed.close)
    {
      m_composing = false;
    }
    return result;
  }

  switch (m_tab)
  {
  case 0:
  {
    const DeskResult desk = m_desk.Show(_ui, content, _feed, _orders);
    result.entriesShown += desk.entryOpened ? 1u : 0u;
    result.actionsTaken += desk.ordersSent;
    break;
  }
  case 1:
  {
    const RegionsResult regions = m_regions.Show(_ui, content, _feed, _orders);
    result.entriesShown += regions.entryOpened ? 1u : 0u;
    result.actionsTaken += regions.ordersSent;
    if (regions.compose.has_value() && _feed.brief != nullptr)
    {
      m_composer.Open(regions.compose, std::nullopt, *_feed.brief);
      m_composing = true;
    }
    break;
  }
  default:
    m_expected.Show(_ui, content, _feed);
    break;
  }
  return result;
}

} // namespace GameApp
