#include "pch.h"

#include "PlanSheet.h"

#include "Module.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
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

/// The next kind a project may name after _kind, by _step, skipping the kinds that stand only at home.
[[nodiscard]] ModuleKind NextProject(ModuleKind _kind, int _step) noexcept
{
  auto index = static_cast<int>(_kind);
  for (int tried = 0; tried < CommonLogic::MODULE_KIND_COUNT; ++tried)
  {
    index = (index + _step + CommonLogic::MODULE_KIND_COUNT) % CommonLogic::MODULE_KIND_COUNT;
    if (IsProjectKind(static_cast<ModuleKind>(index)))
    {
      return static_cast<ModuleKind>(index);
    }
  }
  return _kind;
}

} // namespace

PlanSheetResult PlanSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const ColonyPlan& _plan, const std::wstring& _lands)
{
  PlanSheetResult result;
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

  // The heading, and the plan as the seat knows it: confirmed, or the founding's, and one on its way.
  y += _ui.Label({page.left, y, page.right - target - spacing, page.bottom}, L"Governor's plan", _ui.Heading(), theme.text);
  y += _ui.Label(
    {page.left, y, page.right, page.bottom},
    std::format(L"{}: {}.", _plan.confirmed ? L"In force" : L"In force since the founding", PlanText(_plan.inForce, _plan.sendTo)),
    _ui.Body(), theme.mutedText);
  if (_plan.sent.has_value())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom},
                   std::format(L"Sent, not yet confirmed: {}.", PlanText(*_plan.sent, _plan.sendTo)), _ui.Body(), theme.needs);
  }
  y += spacing;

  // One row: a label on the left, and − and + (or ‹ and ›) on the right.
  const auto stepper = [&](const char* _key, const std::wstring& _text, const wchar_t* _less, const wchar_t* _more) -> int
  {
    const Rect line = {page.left, y, page.right, y + target};
    const Rect less = {line.right - 2.0f * target - spacing, line.top, line.right - target - spacing, line.bottom};
    const Rect more = {line.right - target, line.top, line.right, line.bottom};
    _ui.LabelLine({line.left, line.top, less.left - spacing, line.bottom}, _text, _ui.Body(), theme.text);
    int step = 0;
    if (_ui.Button(NeuronClient::MakeId(_key, 0), less, _less, NeuronClient::Emphasis::Quiet))
    {
      step = -1;
    }
    if (_ui.Button(NeuronClient::MakeId(_key, 1), more, _more, NeuronClient::Emphasis::Quiet))
    {
      step = 1;
    }
    y += target + spacing * 0.5f;
    return step;
  };

  // The dial (D112): what the governor builds when its project waits.
  _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"PRIORITY", small, theme.mutedText);
  y += smallHeight;
  {
    const float half = (page.Width() - spacing) * 0.5f;
    const std::array<std::pair<CommonLogic::Dial, const wchar_t*>, 2> dials{std::pair{CommonLogic::Dial::Grow, L"Grow"},
                                                                            std::pair{CommonLogic::Dial::Arm, L"Arm"}};
    for (std::size_t index = 0; index < dials.size(); ++index)
    {
      const float left = page.left + static_cast<float>(index) * (half + spacing);
      const auto& [dial, name] = dials[index];
      if (_ui.Button(NeuronClient::MakeId("plan-sheet-dial", index), {left, y, left + half, y + target}, name,
                     m_edit.dial == dial ? NeuronClient::Emphasis::Secondary : NeuronClient::Emphasis::Quiet))
      {
        m_edit.dial = dial;
      }
    }
    y += target + spacing * 0.5f;
    y += _ui.Label({page.left, y, page.right, page.bottom}, DialText(m_edit.dial), _ui.Body(), theme.mutedText) + spacing;
  }

  // The project (D110): one module and the level it is taken to, built before the dial.
  _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"PROJECT", small, theme.mutedText);
  y += smallHeight;
  if (const int step = stepper("plan-sheet-project", std::wstring(ModuleLabel(m_edit.project)), L"‹", L"›"); step != 0)
  {
    m_edit.project = NextProject(m_edit.project, step);
    m_edit.projectLevel = std::clamp(m_edit.projectLevel, 1, CommonLogic::HighestLevel(m_edit.project));
  }
  if (const int step = stepper("plan-sheet-level", std::format(L"to level {}", m_edit.projectLevel), L"−", L"+"); step != 0)
  {
    m_edit.projectLevel = std::clamp(m_edit.projectLevel + step, 1, CommonLogic::HighestLevel(m_edit.project));
  }
  y += spacing * 0.5f;

  // The supply rule (D148): the days of its own output it keeps; the rest goes where it goes.
  _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"SUPPLY RULE", small, theme.mutedText);
  y += smallHeight;
  if (const int step =
        stepper("plan-sheet-keep", std::format(L"Keep {} days, send the rest {}", m_edit.keepDays, _plan.sendTo), L"−", L"+");
      step != 0)
  {
    const auto& days = CommonLogic::SUPPLY_KEEP_DAYS_CHOICES;
    const auto at = std::ranges::find(days, m_edit.keepDays);
    const auto index = at == days.end() ? std::ptrdiff_t{0} : at - days.begin();
    m_edit.keepDays = days[static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(index + step, 0, std::ssize(days) - 1))];
  }
  y += spacing * 0.5f;
  if (m_answering.has_value())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom}, L"Its governor asked for this project. Sending the plan answers the request.",
                   _ui.Body(), theme.needs);
  }
  if (!_lands.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, _lands, _ui.Body(), theme.text);
  }

  // The footer: send the plan as edited, or undo the edit back to the plan last sent or in force.
  const CommonLogic::GovernorPlan shown = _plan.sent.value_or(_plan.inForce);
  const bool changed = m_edit != shown;
  const float width = (footer.footer.Width() - spacing) * 0.5f;
  const Rect send = {footer.footer.left, footer.footer.top, footer.footer.left + width, footer.footer.bottom};
  const Rect undo = {send.right + spacing, footer.footer.top, footer.footer.right, footer.footer.bottom};
  if (_ui.Button(NeuronClient::MakeId("plan-sheet-send"), send, L"Send to the governor",
                 changed ? NeuronClient::Emphasis::Primary : NeuronClient::Emphasis::Quiet) &&
      changed)
  {
    result.send = m_edit;
  }
  if (_ui.Button(NeuronClient::MakeId("plan-sheet-undo"), undo, L"Undo", NeuronClient::Emphasis::Secondary))
  {
    m_edit = shown;
  }
  // The cross last, so that the keyboard reaches the actions first.
  if (_ui.CloseButton(NeuronClient::MakeId("plan-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
