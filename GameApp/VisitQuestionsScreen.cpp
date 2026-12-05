#include "pch.h"

#include "VisitQuestionsScreen.h"

#include "SimTime.h"

#include <algorithm>
#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace GameApp
{

namespace
{

constexpr double ROW_WIDTH_MILLIMETERS = 120.0;

[[nodiscard]] std::wstring_view AnswerName(Answer _answer) noexcept
{
  return _answer == Answer::Yes ? L"Yes" : L"No";
}

/// The ASCII of FormatDuration.
[[nodiscard]] std::wstring Widen(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

/// One question: its text, then a Yes and a No, or the answer once it has been given. Returns the
/// answer tapped on this frame, if any, and moves _top past what it drew.
[[nodiscard]] std::optional<Answer> Question(NeuronClient::Ui& _ui, const char* _name, std::wstring_view _text, Answer _given, float _left,
                                             float _right, float& _top)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  _top += _ui.Label({_left, _top, _right, _top + target * 4.0f}, _text, _ui.Body(), theme.text) + spacing;
  if (_given != Answer::NotAnswered)
  {
    _top += _ui.Label({_left, _top, _right, _top + target}, std::format(L"Answered: {}", AnswerName(_given)), _ui.Body(), theme.mutedText) +
            spacing * 2.0f;
    return std::nullopt;
  }

  std::optional<Answer> tapped;
  const float half = (_right - _left - spacing) * 0.5f;
  if (_ui.Button(NeuronClient::MakeId(_name, 0), {_left, _top, _left + half, _top + target}, L"Yes"))
  {
    tapped = Answer::Yes;
  }
  if (_ui.Button(NeuronClient::MakeId(_name, 1), {_right - half, _top, _right, _top + target}, L"No"))
  {
    tapped = Answer::No;
  }
  _top += target + spacing * 2.0f;
  return tapped;
}

} // namespace

void VisitQuestionsScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, VisitTracker& _visits, std::wstring_view _sheet)
{
  const std::optional<Visit>& asking = _visits.Asking();
  if (!asking.has_value())
  {
    return;
  }
  // Copied: an answer below can finish the visit and clear what the tracker is asking.
  const Visit visit = *asking;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const NeuronClient::Rect inside = _area.Inflated(-spacing);
  const float left = inside.left;
  const float right = std::min(inside.right, inside.left + _ui.Pixels(ROW_WIDTH_MILLIMETERS));
  float top = inside.top;

  if (!_sheet.empty())
  {
    top += _ui.Label({left, top, inside.right, inside.bottom}, _sheet, _ui.Body(), theme.text) + spacing * 2.0f;
  }
  top += _ui.Label({left, top, inside.right, inside.bottom}, L"Your visit has ended", _ui.Heading(), theme.text) + spacing;
  const CommonLogic::SimDuration length = CommonLogic::SimDuration::Milliseconds(visit.end.wallMilliseconds - visit.start.wallMilliseconds);
  top += _ui.Label({left, top, inside.right, inside.bottom}, std::format(L"It lasted {}.", Widen(CommonLogic::FormatDuration(length))),
                   _ui.Body(), theme.mutedText) +
         spacing * 2.0f;

  if (const std::optional<Answer> answer =
        Question(_ui, "visit-wanted-this", L"Did you want this visit?", visit.wantedThis, left, right, top);
      answer.has_value())
  {
    _visits.AnswerWantedThis(*answer);
  }
  if (const std::optional<Answer> answer =
        Question(_ui, "visit-wants-next", L"Do you want the next one?", visit.wantsNext, left, right, top);
      answer.has_value())
  {
    _visits.AnswerWantsNext(*answer);
  }

  if (_ui.Button(NeuronClient::MakeId("visit-not-now"), {left, top, right, top + target}, L"Not now"))
  {
    _visits.Dismiss();
  }
}

} // namespace GameApp
