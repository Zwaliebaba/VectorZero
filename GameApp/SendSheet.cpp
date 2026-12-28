#include "pch.h"

#include "SendSheet.h"

#include "SeatText.h"

#include <algorithm>
#include <cstddef>
#include <cwctype>
#include <format>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;

[[nodiscard]] TextStyle SmallBold(const NeuronClient::Ui& _ui)
{
  // Never smaller than body text (MvpPlan 3.9): set apart by weight and case only.
  TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.singleLine = true;
  return style;
}

[[nodiscard]] std::wstring Upper(std::wstring _text)
{
  std::ranges::transform(_text, _text.begin(), [](wchar_t _letter) { return static_cast<wchar_t>(std::towupper(_letter)); });
  return _text;
}

[[nodiscard]] std::wstring Heading(const BaseSnapshot& _base, const SendRequest& _request)
{
  if (_request.ship.has_value())
  {
    const auto ship = std::ranges::find_if(_base.ships, [&_request](const BaseShip& _each) { return _each.ship == *_request.ship; });
    if (ship != _base.ships.end())
    {
      return L"SEND THE " + Upper(ShipLabel(ship->kind));
    }
  }
  return L"SEND A SHIP";
}

} // namespace

SendSheetResult SendSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, std::span<const SendOption> _options,
                                std::span<const std::int32_t> _thrusts)
{
  SendSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("order-sheet"), _area, _ui.Colors().panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  // No footer: each send has its own Send, and the cross closes the sheet (D234).
  const Rect page = _area.Inflated(-padding);
  const TextStyle small = SmallBold(_ui);
  const float smallHeight = _ui.Measure(L"0", small, page.Width()).height;
  float y = page.top;

  const SendRequest request = m_request.value_or(SendRequest{});
  std::wstring heading = Heading(_base, request);
  if (request.to.has_value() && !_options.empty())
  {
    heading = L"SEND A SHIP TO " + Upper(_options.front().toPlace);
  }
  _ui.LabelLine({page.left, y, page.right - target - spacing, y + target}, heading, small, theme.mutedText);
  y += target + spacing * 0.5f;
  if (_options.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, L"No ship of the base's is docked to send.", _ui.Body(), theme.mutedText);
  }

  // How fast, once a drive gives the choice (D425).
  if (_thrusts.size() > 1 && !_options.empty() && m_request.has_value())
  {
    std::vector<std::wstring_view> labels;
    labels.reserve(_thrusts.size());
    std::ranges::transform(_thrusts, std::back_inserter(labels), ThrustLabel);
    const auto asked = std::ranges::find(_thrusts, request.thrustMilliG);
    std::size_t chosen = asked == _thrusts.end() ? 0 : static_cast<std::size_t>(asked - _thrusts.begin());
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"THRUST", small, theme.mutedText);
    y += smallHeight;
    if (_ui.Choice(NeuronClient::MakeId("send-sheet-thrust"), {page.left, y, page.right, y + target}, labels, chosen))
    {
      m_request->thrustMilliG = _thrusts[chosen];
    }
    y += target + spacing;
  }

  // Each send: where and why, when it lands and what it burns, and Send, or Found where it is docked; or why not.
  const float buttonWidth = std::min(page.Width() * 0.3f, _ui.Pixels(22.0));
  for (std::size_t index = 0; index < _options.size() && y + target <= page.bottom; ++index)
  {
    const SendOption& option = _options[index];
    const NeuronClient::Color ink = option.Allowed() ? theme.text : theme.mutedText;
    // Opened on a body, the ship is what varies; opened on a ship, the errand.
    // A buoy's watch says how long there, since the sheet's title names the place (D432).
    const bool watch = option.kind == CommonLogic::ShipKind::PicketBuoy && option.errand == CommonLogic::ShipErrand::Survey;
    const std::wstring title = request.ship.has_value() ? SendErrandText(option)
                               : watch ? std::format(L"{} · Watch for {} days", ShipLabel(option.kind), CommonLogic::BUOY_WATCH_DAYS)
                                       : ShipLabel(option.kind) + L" · " + SendErrandText(option);
    const float textRight = page.right - (option.Allowed() ? buttonWidth + spacing : 0.0f);
    _ui.LabelLine({page.left, y, textRight, y + smallHeight}, title, small, ink);
    y += smallHeight;
    float lineHeight = 0.0f;
    if (option.lands.has_value())
    {
      std::wstring line =
        std::format(L"Lands {} · {} propellant", DayClockText(*option.lands, _base.startSinceMonday), UnitsText(option.propellantTenths));
      if (option.materialsTenths > 0)
      {
        line += std::format(L" · {} materials", UnitsText(option.materialsTenths));
      }
      lineHeight = _ui.Label({page.left, y, textRight, page.bottom}, line, _ui.Body(), theme.mutedText);
    }
    else if (option.founded.has_value())
    {
      lineHeight = _ui.Label({page.left, y, textRight, page.bottom},
                             std::format(L"Docked there · Founded {}", DayClockText(*option.founded, _base.startSinceMonday)), _ui.Body(),
                             theme.mutedText);
    }
    if (option.Allowed())
    {
      const float top = y - smallHeight;
      if (_ui.Button(NeuronClient::ChildId(NeuronClient::ChildId(NeuronClient::MakeId("send-sheet-send", option.ship), option.to.index),
                                           static_cast<std::uint64_t>(option.errand)),
                     {page.right - buttonWidth, top, page.right, std::max(top + target, y + lineHeight)},
                     option.founded.has_value() ? L"Found" : L"Send", NeuronClient::Emphasis::Secondary))
      {
        result.send = option;
      }
      y = std::max(y + lineHeight, top + target);
    }
    else
    {
      y += lineHeight;
      // Why it cannot be sent: a caution shape and the words, as a ship's refusal is drawn.
      const float glyph = small.emPixels;
      _ui.DrawGlyph(NeuronClient::Glyph::Triangle,
                    {page.left, y + (smallHeight - glyph) * 0.5f, page.left + glyph, y + (smallHeight + glyph) * 0.5f}, theme.needs);
      y += _ui.Label({page.left + glyph * 1.6f, y, page.right, page.bottom}, SendRefusalText(option), _ui.Body(), theme.text);
    }
    y += spacing;
  }
  // The cross last, so that the keyboard reaches the sends first.
  if (_ui.CloseButton(NeuronClient::MakeId("send-sheet-close"), page) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
