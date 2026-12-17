#include "pch.h"

#include "SupplySheet.h"

#include "Tuning.h"

#include <algorithm>
#include <cstddef>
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

/// The rule the seat last chose: the one sent, or else the one in force; nothing when neither stands,
/// or the one sent lifts it (D260).
[[nodiscard]] std::optional<CommonLogic::GovernorPlan> Chosen(const SupplyRuleKnown& _supply)
{
  if (_supply.sent.has_value())
  {
    return _supply.sent->keepDays == CommonLogic::SUPPLY_RULE_LIFTED_DAYS ? std::nullopt : _supply.sent;
  }
  return _supply.inForce;
}

/// Whether two rules keep the same days and send to the same region: the plan's other half is not read.
[[nodiscard]] bool SameRule(const CommonLogic::GovernorPlan& _a, const CommonLogic::GovernorPlan& _b) noexcept
{
  return _a.keepDays == _b.keepDays && _a.sendTo == _b.sendTo;
}

} // namespace

std::wstring SupplyRuleText(const CommonLogic::GovernorPlan& _rule, const SupplyRuleKnown& _supply)
{
  if (_rule.keepDays == CommonLogic::SUPPLY_RULE_LIFTED_DAYS)
  {
    return L"lift the rule";
  }
  const auto target = std::ranges::find(_supply.targets, _rule.sendTo, &SupplyTarget::region);
  return std::format(L"keep {} days, send the rest to {}", _rule.keepDays,
                     target == _supply.targets.end() ? std::wstring(L"a colony") : target->name);
}

void SupplySheet::Open(const SupplyRuleKnown& _supply) noexcept
{
  m_open = true;
  if (const std::optional<CommonLogic::GovernorPlan> chosen = Chosen(_supply); chosen.has_value())
  {
    m_edit = *chosen;
    return;
  }
  // A first rule: the most days home may keep, the least it sends (D259).
  m_edit = CommonLogic::GovernorPlan{};
  m_edit.keepDays = CommonLogic::SUPPLY_KEEP_DAYS_CHOICES.back();
  if (!_supply.targets.empty())
  {
    m_edit.sendTo = _supply.targets.front().region;
  }
}

SupplySheetResult SupplySheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const SupplyRuleKnown& _supply, const std::wstring& _lands)
{
  SupplySheetResult result;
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

  // The heading, and the rule as the seat knows it: taken, or none, and one on its way.
  y += _ui.Label({page.left, y, page.right - target - spacing, page.bottom}, L"Supply rule", _ui.Heading(), theme.text);
  y += _ui.Label({page.left, y, page.right, page.bottom},
                 _supply.inForce.has_value() ? std::format(L"In force: {}.", SupplyRuleText(*_supply.inForce, _supply))
                                             : std::wstring(L"None in force: home keeps all it makes."),
                 _ui.Body(), theme.mutedText);
  if (_supply.sent.has_value())
  {
    y += _ui.Label({page.left, y, page.right, page.bottom},
                   std::format(L"Sent, not yet confirmed: {}.", SupplyRuleText(*_supply.sent, _supply)), _ui.Body(), theme.needs);
  }
  y += _ui.Label({page.left, y, page.right, page.bottom}, L"A freighter docked at home carries what lies above the keep to the colony.",
                 _ui.Body(), theme.mutedText);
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

  // The days of its own output home keeps (D148).
  _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"KEEP", small, theme.mutedText);
  y += smallHeight;
  if (const int step = stepper("supply-sheet-keep", std::format(L"{} days of its output", m_edit.keepDays), L"−", L"+"); step != 0)
  {
    const auto& days = CommonLogic::SUPPLY_KEEP_DAYS_CHOICES;
    const auto at = std::ranges::find(days, m_edit.keepDays);
    const auto index = at == days.end() ? std::ptrdiff_t{0} : at - days.begin();
    m_edit.keepDays = days[static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(index + step, 0, std::ssize(days) - 1))];
  }

  // The colony the rest goes to: one of those the seat knows.
  _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"SEND THE REST TO", small, theme.mutedText);
  y += smallHeight;
  const auto& targets = _supply.targets;
  const auto at = std::ranges::find(targets, m_edit.sendTo, &SupplyTarget::region);
  const std::wstring name = at == targets.end() ? std::wstring(L"a colony") : at->name;
  if (const int step = stepper("supply-sheet-to", name, L"‹", L"›"); step != 0 && !targets.empty())
  {
    const std::ptrdiff_t count = std::ssize(targets);
    const std::ptrdiff_t index = at == targets.end() ? 0 : ((at - targets.begin()) + step + count) % count;
    m_edit.sendTo = targets[static_cast<std::size_t>(index)].region;
  }
  y += spacing * 0.5f;
  // A rule chosen may be lifted (D260): home then keeps all it makes. Where it sent is kept as it was.
  const std::optional<CommonLogic::GovernorPlan> chosen = Chosen(_supply);
  if (chosen.has_value())
  {
    if (_ui.Button(NeuronClient::MakeId("supply-sheet-lift"), {page.left, y, page.right, y + target}, L"Lift the rule",
                   NeuronClient::Emphasis::Quiet))
    {
      CommonLogic::GovernorPlan lift = *chosen;
      lift.keepDays = CommonLogic::SUPPLY_RULE_LIFTED_DAYS;
      result.send = lift;
    }
    y += target + spacing * 0.5f;
  }
  if (!_lands.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, _lands, _ui.Body(), theme.text);
  }

  // The footer: send the rule as edited, or undo the edit back to the rule last chosen. With none, any
  // rule is a change.
  const bool changed = !chosen.has_value() || !SameRule(m_edit, *chosen);
  const float width = (footer.footer.Width() - spacing) * 0.5f;
  const Rect send = {footer.footer.left, footer.footer.top, footer.footer.left + width, footer.footer.bottom};
  const Rect undo = {send.right + spacing, footer.footer.top, footer.footer.right, footer.footer.bottom};
  if (_ui.Button(NeuronClient::MakeId("supply-sheet-send"), send, L"Send the rule",
                 changed ? NeuronClient::Emphasis::Primary : NeuronClient::Emphasis::Quiet) &&
      changed)
  {
    result.send = m_edit;
  }
  if (_ui.Button(NeuronClient::MakeId("supply-sheet-undo"), undo, L"Undo", NeuronClient::Emphasis::Secondary))
  {
    Open(_supply);
  }
  // The cross last, so that the keyboard reaches the actions first.
  if (_ui.CloseButton(NeuronClient::MakeId("supply-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
