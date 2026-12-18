#include "pch.h"

#include "AnswerSheet.h"

#include "SeatText.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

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

void AnswerSheet::Open(std::uint32_t _situation) noexcept
{
  m_situation = _situation;
  m_standingKind.reset();
  m_chosen.reset();
  m_standing.reset();
  m_standingOpen = false;
}

void AnswerSheet::OpenStanding(CommonLogic::SituationKind _kind) noexcept
{
  m_situation.reset();
  m_standingKind = _kind;
  m_chosen.reset();
  m_standing.reset();
  m_standingOpen = false;
}

AnswerSheetResult AnswerSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const AnswerOffer& _offer)
{
  AnswerSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("order-sheet"), _area, _ui.Colors().panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  // The footer holds the answer to send, and only while one can be sent; the cross closes (D234).
  const NeuronClient::FooterLayout footer = _offer.answerable ? _ui.PinnedFooter(inner, 1) : NeuronClient::FooterLayout{inner, {}};
  const Rect page = footer.page;
  float y = page.top;

  // The heading: a decision's diamond, what it is, and by when.
  const float mark = _ui.TargetPixels();
  _ui.DrawGlyph(NeuronClient::Glyph::Diamond, {page.left + mark * 0.2f, y + mark * 0.2f, page.left + mark * 0.8f, y + mark * 0.8f},
                theme.needs);
  const float textLeft = page.left + mark + spacing;
  const TextStyle heading = _ui.Heading();
  const float headingRight = page.right - _ui.TargetPixels() - spacing;
  const float titleHeight = _ui.Label({textLeft, y, headingRight, page.bottom}, _offer.title, heading, theme.text);
  // An answer is decided by its decide-by; too late for one, a standing-order change by its change-by.
  std::wstring when = _offer.standingOnly ? std::wstring(L"Standing order")
                      : _offer.answerable ? std::wstring(L"No deadline")
                                          : std::wstring(L"Too soon for an answer");
  if (_offer.decideBy.has_value() && !_offer.standingOnly)
  {
    when =
      (_offer.answerable ? L"Decide by " : L"Too soon for an answer · change by ") + DayClockText(*_offer.decideBy, _base.startSinceMonday);
  }
  const TextStyle small = SmallBold(_ui);
  const float smallHeight = _ui.Measure(L"0", small, page.Width()).height;
  _ui.LabelLine({textLeft, y + titleHeight, headingRight, y + titleHeight + smallHeight}, when, small, theme.needs);
  y += std::max(mark, titleHeight + smallHeight) + spacing;
  // What the place has, as last reported (UIDesignSystem.md 6.7 item 3, C-09).
  if (!_offer.have.empty())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom}, _offer.have, _ui.Body(), theme.text) + spacing * 0.5f;
  }
  if (!_offer.facts.empty())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom}, _offer.facts, _ui.Body(), theme.text) + spacing;
  }

  // The question and the three answers, while an answer still arrives in time.
  if (_offer.answerable)
  {
    y += _ui.Label({page.left, y, page.right, page.bottom}, _offer.question, SmallBold(_ui), theme.text) + spacing * 0.5f;
    for (std::size_t index = 0; index < _offer.choices.size(); ++index)
    {
      const AnswerChoice& choice = _offer.choices[index];
      const NeuronClient::OptionDesc option = {choice.name, choice.line, choice.standing ? L"Standing order" : L"",
                                               choice.standing ? NeuronClient::Glyph::Shield : NeuronClient::Glyph::None, true};
      const float height = _ui.OptionHeight(option, page.Width());
      if (_ui.Option(NeuronClient::MakeId("answer-sheet-answer", index), {page.left, y, page.right, y + height}, option, m_chosen == index))
      {
        m_chosen = index;
      }
      y += height + spacing * 0.25f;
      // Only the chosen answer opens to what it does and risks (UIDesignSystem.md 6.7 item 5).
      if (m_chosen == index)
      {
        const float indent = page.left + spacing;
        if (!choice.does.empty())
        {
          y += _ui.Label({indent, y, page.right, page.bottom}, L"Does: " + choice.does, _ui.Body(), theme.text) + spacing * 0.25f;
        }
        if (!choice.risk.empty())
        {
          y += _ui.Label({indent, y, page.right, page.bottom}, L"Risk: " + choice.risk, _ui.Body(), theme.mutedText) + spacing * 0.5f;
        }
      }
    }
    y += spacing * 0.5f;
  }
  if (!_offer.ifNothing.empty())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom}, _offer.ifNothing, _ui.Body(), theme.mutedText) + spacing * 0.5f;
  }
  if (_offer.answerable && m_chosen.has_value() && !_offer.lands.empty())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom}, _offer.lands, _ui.Body(), theme.text);
  }
  y += spacing * 0.5f;

  // The standing order for this kind of situation in the region (D50). Beside an answer it is one
  // line, which opens its choice when tapped; alone on the sheet, its choice is the sheet (D235).
  const auto current = std::ranges::find_if(_offer.choices, [](const AnswerChoice& _choice) { return _choice.standing; });
  const std::size_t standingIndex = current != _offer.choices.end() ? static_cast<std::size_t>(current - _offer.choices.begin()) : 0;
  const bool standingShown = _offer.standingOnly || m_standingOpen;
  if (!standingShown && standingIndex < _offer.choices.size() && y + _ui.TargetPixels() <= page.bottom)
  {
    const float target = _ui.TargetPixels();
    const std::wstring_view changeLabel = L"Change";
    const float changeWidth = std::min(page.Width() * 0.35f, _ui.Measure(changeLabel, SmallBold(_ui), page.Width()).width + target);
    const Rect line = {page.left, y, page.right - changeWidth - spacing, y + target};
    _ui.LabelLine(line, L"Standing order: " + _offer.choices[standingIndex].name, _ui.Body(), theme.mutedText);
    if (_ui.Button(NeuronClient::MakeId("answer-sheet-standing-open"), {line.right + spacing, y, page.right, y + target}, changeLabel,
                   NeuronClient::Emphasis::Quiet))
    {
      m_standingOpen = true;
    }
  }
  if (standingShown && y + smallHeight + _ui.TargetPixels() <= page.bottom)
  {
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"STANDING ORDER · " + _offer.standingName, small, theme.mutedText);
    y += smallHeight * 1.3f;
    std::array<std::wstring_view, CommonLogic::RESPONSES_PER_SITUATION> names{};
    float widest = 0.0f;
    for (std::size_t index = 0; index < _offer.choices.size(); ++index)
    {
      names[index] = _offer.choices[index].name;
      widest = std::max(widest, _ui.Measure(names[index], _ui.Body(), page.Width()).width);
    }
    // Alone on the sheet, the standing order can be set as it stands: setting it is the decision (D50).
    const bool changed = m_standing.has_value() && (*m_standing != standingIndex || _offer.standingOnly);
    const std::wstring_view changeLabel = _offer.standingOnly ? L"Set it" : L"Change it";
    const float changeWidth =
      changed ? std::min(page.Width() * 0.35f, _ui.Measure(changeLabel, SmallBold(_ui), page.Width()).width + _ui.TargetPixels()) : 0.0f;
    const float rowRight = page.right - (changeWidth > 0.0f ? changeWidth + spacing : 0.0f);
    // Side by side while every name fits its third; one under another when one does not.
    const bool stacked = widest + 2.0f * spacing > (rowRight - page.left) / static_cast<float>(names.size());
    std::size_t selected = m_standing.value_or(standingIndex);
    Rect row;
    if (stacked)
    {
      for (std::size_t index = 0; index < names.size(); ++index)
      {
        const NeuronClient::OptionDesc option = {names[index], L"", L"", NeuronClient::Glyph::None, false};
        const float height = _ui.OptionHeight(option, page.Width());
        if (_ui.Option(NeuronClient::MakeId("answer-sheet-standing-row", index), {page.left, y, page.right, y + height}, option,
                       selected == index))
        {
          m_standing = index;
        }
        y += height + spacing * 0.25f;
      }
      row = {page.left, y, page.right, changed ? y + _ui.TargetPixels() : y};
    }
    else
    {
      row = {page.left, y, rowRight, y + _ui.TargetPixels()};
      if (_ui.Choice(NeuronClient::MakeId("answer-sheet-standing"), row, names, selected))
      {
        m_standing = selected;
      }
    }
    const Rect change = stacked ? row : Rect{row.right + spacing, row.top, page.right, row.bottom};
    if (changed && m_standing.has_value() && _ui.Button(NeuronClient::MakeId("answer-sheet-change"), change, changeLabel))
    {
      result.standing = _offer.choices[*m_standing].response;
      m_standing.reset();
      m_standingOpen = false;
    }
    y = row.bottom + spacing * 0.5f;
    if (!_offer.standingLands.empty() && y + smallHeight <= page.bottom)
    {
      _ui.Label({page.left, y, page.right, page.bottom}, _offer.standingLands, _ui.Body(), theme.mutedText);
    }
  }

  // The footer: send the answer chosen, which says what it sends.
  const Rect primary = footer.footer;
  if (_offer.answerable)
  {
    if (m_chosen.has_value() && *m_chosen < _offer.choices.size())
    {
      const AnswerChoice& choice = _offer.choices[*m_chosen];
      if (_ui.Button(NeuronClient::MakeId("answer-sheet-send", m_situation.value_or(0)), primary, std::format(L"Send: {}", choice.name),
                     NeuronClient::Emphasis::Primary))
      {
        result.answer = choice.response;
      }
    }
    else
    {
      // Disabled until an answer is chosen: drawn, and not a target.
      _ui.Draw().FillGradient(primary, theme.raised, 0.7f, _ui.Pixels(0.5));
      TextStyle label = SmallBold(_ui);
      label.align = NeuronClient::TextAlign::Center;
      _ui.LabelLine(primary, L"Choose an answer", label, theme.mutedText);
    }
  }
  // The cross last, so that the keyboard reaches the answers first.
  if (_ui.CloseButton(NeuronClient::MakeId("answer-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
