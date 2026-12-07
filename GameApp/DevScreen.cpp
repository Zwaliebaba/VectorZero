#include "pch.h"

#include "DevScreen.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>

namespace GameApp
{

namespace
{

constexpr std::array<std::wstring_view, DEV_SPEED_FACTORS.size()> SPEED_NAMES = {L"×1", L"×60", L"×3600"};
constexpr std::array<std::wstring_view, DEV_DELAY_SCALES_HUNDREDTHS.size()> SCALE_NAMES = {L"Delay ×1", L"Delay ×5", L"No delay"};
constexpr std::array<std::wstring_view, DEV_JUMP_HOURS.size()> JUMP_NAMES = {L"Jump 1 h", L"Jump 1 day"};

// The run's start is Monday 07:00 (MvpPlan 3.2).
constexpr std::int64_t RUN_START_HOUR = 7;

constexpr double ROW_WIDTH_MILLIMETERS = 120.0;
constexpr double SEED_BUTTON_MILLIMETERS = 14.0;

/// The clock is plain ASCII.
[[nodiscard]] std::wstring Widen(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

} // namespace

DevAction DevScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::int64_t _speedFactor, const RunMarks& _marks,
                          CommonLogic::SimTime _now, std::wstring_view _status)
{
  DevAction action;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const NeuronClient::Rect inside = _area.Inflated(-spacing);
  const float right = std::min(inside.right, inside.left + _ui.Pixels(ROW_WIDTH_MILLIMETERS));
  float top = inside.top;

  top += _ui.Label({inside.left, top, inside.right, inside.bottom}, L"Developer controls", _ui.Heading(), theme.text) + spacing;

  const std::wstring state =
    std::format(L"{} · {} · delay scale {:.2f}{}", Widen(CommonLogic::FormatClock(_now, CommonLogic::SimDuration::Hours(RUN_START_HOUR))),
                _marks.counting ? L"this run counts" : L"this run does not count",
                static_cast<double>(_marks.delayScaleHundredths) / static_cast<double>(REAL_DELAY_SCALE_HUNDREDTHS),
                _marks.ComparisonArm() ? L" (a comparison arm)" : L"");
  top += _ui.Label({inside.left, top, inside.right, inside.bottom}, state, _ui.Body(), theme.mutedText) + spacing;
  top += _ui.Label({inside.left, top, inside.right, inside.bottom}, L"Any control used here marks the run as not counting.", _ui.Body(),
                   theme.mutedText) +
         spacing;

  // Speed.
  const auto current = std::ranges::find(DEV_SPEED_FACTORS, _speedFactor);
  std::size_t speed = current == DEV_SPEED_FACTORS.end() ? 0 : static_cast<std::size_t>(current - DEV_SPEED_FACTORS.begin());
  if (_ui.Choice(NeuronClient::MakeId("dev-speed"), {inside.left, top, right, top + target}, SPEED_NAMES, speed))
  {
    action.speedFactor = DEV_SPEED_FACTORS[speed];
  }
  top += target + spacing;

  // Jump ahead.
  const std::array<NeuronClient::WidgetId, DEV_JUMP_HOURS.size()> jumpIds = {NeuronClient::MakeId("dev-jump-hour"),
                                                                             NeuronClient::MakeId("dev-jump-day")};
  const float jumpWidth = (right - inside.left - spacing) / static_cast<float>(DEV_JUMP_HOURS.size());
  for (std::size_t index = 0; index < DEV_JUMP_HOURS.size(); ++index)
  {
    const float left = inside.left + static_cast<float>(index) * (jumpWidth + spacing);
    if (_ui.Button(jumpIds[index], {left, top, left + jumpWidth, top + target}, JUMP_NAMES[index]))
    {
      action.jump = CommonLogic::SimDuration::Hours(DEV_JUMP_HOURS[index]);
    }
  }
  top += target + spacing * 3.0f;

  // A new run.
  top += _ui.Label({inside.left, top, inside.right, inside.bottom}, L"A new run", _ui.Heading(), theme.text) + spacing;
  static_cast<void>(_ui.Choice(NeuronClient::MakeId("dev-scale"), {inside.left, top, right, top + target}, SCALE_NAMES, m_scale));
  top += target + spacing;
  static_cast<void>(_ui.Toggle(NeuronClient::MakeId("dev-raids"), {inside.left, top, right, top + target}, L"Raids generated from a seed",
                               m_generatedRaids));
  top += target + spacing;
  if (m_generatedRaids)
  {
    const float seedButton = _ui.Pixels(SEED_BUTTON_MILLIMETERS);
    if (_ui.Button(NeuronClient::MakeId("dev-seed-down"), {inside.left, top, inside.left + seedButton, top + target}, L"−") &&
        m_raidSeed > 1)
    {
      --m_raidSeed;
    }
    if (_ui.Button(NeuronClient::MakeId("dev-seed-up"), {right - seedButton, top, right, top + target}, L"+"))
    {
      ++m_raidSeed;
    }
    NeuronClient::TextStyle style = _ui.Body();
    style.align = NeuronClient::TextAlign::Center;
    const std::wstring seed = std::format(L"Seed {}", m_raidSeed);
    const float seedHeight = _ui.Measure(seed, style, right - inside.left).height;
    _ui.Label({inside.left + seedButton, top + std::max(0.0f, (target - seedHeight) * 0.5f), right - seedButton, top + target}, seed, style,
              theme.text);
    top += target + spacing;
  }
  else
  {
    top += _ui.Label({inside.left, top, right, inside.bottom}, L"Without a seed, the new run has one raid: the test scenario of S4.8.",
                     _ui.Body(), theme.mutedText) +
           spacing;
  }
  if (_ui.Button(NeuronClient::MakeId("dev-new-run"), {inside.left, top, right, top + target}, L"Start a new run"))
  {
    NewRunRequest request;
    request.delayScaleHundredths = DEV_DELAY_SCALES_HUNDREDTHS[m_scale];
    if (m_generatedRaids)
    {
      request.raidSeed = m_raidSeed;
    }
    action.newRun = request;
  }
  top += target + spacing * 3.0f;

  // The base view and its rail, over the fixture that stands in for stage A's base model (ADR-030).
  if (_ui.Button(NeuronClient::MakeId("dev-base"), {inside.left, top, right, top + target}, L"Open the base view (fixture)"))
  {
    action.openBase = true;
  }
  top += target + spacing * 3.0f;

  // The reveal: the server writes the truth beside Events.log; nothing of it is drawn (ADR-015).
  if (_ui.Button(NeuronClient::MakeId("dev-reveal"), {inside.left, top, right, top + target}, L"Write the truth to the run folder"))
  {
    action.revealTruth = true;
  }
  top += target + spacing * 3.0f;

  if (!_status.empty())
  {
    top += _ui.Label({inside.left, top, inside.right, inside.bottom}, _status, _ui.Body(), theme.text) + spacing;
  }

  if (_ui.Button(NeuronClient::MakeId("dev-close"), {inside.left, top, right, top + target}, L"Close") || _ui.EscapePressed())
  {
    action.close = true;
  }
  return action;
}

} // namespace GameApp
