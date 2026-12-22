#include "pch.h"

#include "GuardSheet.h"

#include "Tuning.h"

#include <algorithm>
#include <format>
#include <string>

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

/// What the relief half says of _keeps guards kept.
[[nodiscard]] std::wstring ReliefText(std::int32_t _keeps)
{
  if (_keeps == CommonLogic::RELIEF_OFF)
  {
    return L"Off: you are asked";
  }
  return _keeps == 0 ? std::wstring(L"Go, keep none") : std::format(L"Go, keep {} at home", _keeps);
}

/// What the escort half says of _escorts guards sent along.
[[nodiscard]] std::wstring EscortText(std::int32_t _escorts)
{
  return _escorts == 0 ? std::wstring(L"Off: it flies alone") : std::format(L"{} with each freighter", _escorts);
}

} // namespace

std::wstring GuardOrdersText(const CommonLogic::GuardOrders& _orders)
{
  std::wstring text;
  if (_orders.Relieves())
  {
    text = _orders.reliefKeeps == 0 ? std::wstring(L"all go to a colony that asks")
                                    : std::format(L"go to a colony that asks, keep {}", _orders.reliefKeeps);
  }
  if (_orders.escorts > 0)
  {
    text += std::format(L"{}{} with each freighter", text.empty() ? L"" : L", ", _orders.escorts);
  }
  return text.empty() ? std::wstring(L"none") : text;
}

void GuardSheet::Open(const GuardOrdersKnown& _guards) noexcept
{
  m_open = true;
  m_edit = _guards.Chosen();
}

GuardSheetResult GuardSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const GuardOrdersKnown& _guards, const std::wstring& _lands)
{
  GuardSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("order-sheet"), _area, _ui.Colors().panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  const NeuronClient::FooterLayout footer = _ui.PinnedFooter(inner, 1);
  const Rect page = footer.page;
  const float target = _ui.TargetPixels();
  const TextStyle small = SmallBold(_ui);
  const float smallHeight = _ui.Measure(L"0", small, page.Width()).height;
  float y = page.top;

  // The heading, and the orders as the seat knows them: taken, and those on their way.
  y += _ui.Label({page.left, y, page.right - target - spacing, page.bottom}, L"Guard orders", _ui.Heading(), theme.text);
  y += _ui.Label({page.left, y, page.right, page.bottom}, std::format(L"In force: {}.", GuardOrdersText(_guards.inForce)), _ui.Body(),
                 theme.mutedText);
  if (_guards.sent.has_value())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom}, std::format(L"Sent, not yet confirmed: {}.", GuardOrdersText(*_guards.sent)),
                   _ui.Body(), theme.needs);
  }
  y += spacing;

  // One half: its heading, a row with its number and − and + on the right, and what it does.
  const auto half = [&](const char* _key, const wchar_t* _heading, const std::wstring& _text, const wchar_t* _does, std::int32_t& _number,
                        std::int32_t _least, std::int32_t _most)
  {
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, _heading, small, theme.mutedText);
    y += smallHeight;
    const Rect line = {page.left, y, page.right, y + target};
    const Rect less = {line.right - 2.0f * target - spacing, line.top, line.right - target - spacing, line.bottom};
    const Rect more = {line.right - target, line.top, line.right, line.bottom};
    _ui.LabelLine({line.left, line.top, less.left - spacing, line.bottom}, _text, _ui.Body(), theme.text);
    if (_ui.Button(NeuronClient::MakeId(_key, 0), less, L"−", NeuronClient::Emphasis::Quiet))
    {
      _number = std::max(_least, _number - 1);
    }
    if (_ui.Button(NeuronClient::MakeId(_key, 1), more, L"+", NeuronClient::Emphasis::Quiet))
    {
      _number = std::min(_most, _number + 1);
    }
    y += target;
    y += _ui.Label({page.left, y, page.right, page.bottom}, _does, _ui.Body(), theme.mutedText) + spacing;
  };
  if (_guards.relief)
  {
    half("guard-sheet-relief", L"IF A COLONY NEEDS GUARDS", ReliefText(m_edit.reliefKeeps),
         L"One goes for each raider, if they can be there in time. Otherwise you are asked.", m_edit.reliefKeeps, CommonLogic::RELIEF_OFF,
         CommonLogic::RELIEF_MOST_KEPT);
  }
  if (_guards.escort)
  {
    half("guard-sheet-escort", L"WITH A LOADED FREIGHTER", EscortText(m_edit.escorts),
         L"Guards docked at home fly with it, fight for it where it lands, and come home.", m_edit.escorts, 0,
         CommonLogic::ESCORT_MOST_GUARDS);
  }
  if (!_lands.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, _lands, _ui.Body(), theme.text);
  }

  // The footer: send the orders as edited, or undo the edit back to those last chosen.
  const bool changed = m_edit != _guards.Chosen();
  const float width = (footer.footer.Width() - spacing) * 0.5f;
  const Rect send = {footer.footer.left, footer.footer.top, footer.footer.left + width, footer.footer.bottom};
  const Rect undo = {send.right + spacing, footer.footer.top, footer.footer.right, footer.footer.bottom};
  if (_ui.Button(NeuronClient::MakeId("guard-sheet-send"), send, L"Send the orders",
                 changed ? NeuronClient::Emphasis::Primary : NeuronClient::Emphasis::Quiet) &&
      changed)
  {
    result.send = m_edit;
  }
  if (_ui.Button(NeuronClient::MakeId("guard-sheet-undo"), undo, L"Undo", NeuronClient::Emphasis::Secondary))
  {
    Open(_guards);
  }
  // The cross last, so that the keyboard reaches the actions first.
  if (_ui.CloseButton(NeuronClient::MakeId("guard-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
