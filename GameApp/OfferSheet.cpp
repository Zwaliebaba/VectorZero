#include "pch.h"

#include "OfferSheet.h"

#include "SeatText.h"

#include <string>
#include <utility>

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

} // namespace

OfferSheetResult OfferSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const OpportunityCard& _card) const
{
  OfferSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("order-sheet"), _area, _ui.Colors().panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  // The footer holds the answers, and only while one can be given; the cross closes (D234).
  const Rect inner = _area.Inflated(-padding);
  const NeuronClient::FooterLayout footer = _card.answerable ? _ui.PinnedFooter(inner, 1) : NeuronClient::FooterLayout{inner, {}};
  const Rect page = footer.page;
  const float target = _ui.TargetPixels();
  const TextStyle small = SmallBold(_ui);
  const float smallHeight = _ui.Measure(L"0", small, page.Width()).height;
  float y = page.top;

  // The heading: what it is, and when it expires.
  y += _ui.Label({page.left, y, page.right - target - spacing, page.bottom}, _card.title, _ui.Heading(), theme.text);
  _ui.LabelLine({page.left, y, page.right, y + smallHeight},
                _card.answerable ? L"Expires " + DayClockText(_card.expires, _base.startSinceMonday) : std::wstring(L"No longer open"),
                small, _card.answerable ? theme.needs : theme.mutedText);
  y += smallHeight + spacing;

  // What it gives and what it costs, then how it is paid.
  for (const auto& [label, text] : {std::pair{L"GIVES", &_card.gives}, std::pair{L"COSTS", &_card.costs}})
  {
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, label, small, theme.mutedText);
    y += smallHeight;
    y += _ui.Label({page.left, y, page.right, page.bottom}, *text, _ui.Body(), theme.text) + spacing * 0.5f;
  }
  y += spacing * 0.5f;
  y += _ui.Label({page.left, y, page.right, page.bottom}, _card.note, _ui.Body(), theme.mutedText) + spacing * 0.5f;
  if (_card.answerable && !_card.lands.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, _card.lands, _ui.Body(), theme.text);
  }

  // The footer: Take and Decline.
  const float half = (footer.footer.Width() - spacing) * 0.5f;
  const Rect take = {footer.footer.left, footer.footer.top, footer.footer.left + half, footer.footer.bottom};
  const Rect decline = {take.right + spacing, footer.footer.top, footer.footer.right, footer.footer.bottom};
  if (_card.answerable)
  {
    if (_ui.Button(NeuronClient::MakeId("offer-sheet-take", m_opportunity.value_or(0)), take, L"Take", NeuronClient::Emphasis::Primary))
    {
      result.answer = true;
    }
    if (_ui.Button(NeuronClient::MakeId("offer-sheet-decline", m_opportunity.value_or(0)), decline, L"Decline",
                   NeuronClient::Emphasis::Secondary))
    {
      result.answer = false;
    }
  }
  // The cross last, so that the keyboard reaches the answers first.
  if (_ui.CloseButton(NeuronClient::MakeId("offer-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
