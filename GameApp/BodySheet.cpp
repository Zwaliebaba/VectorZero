#include "pch.h"

#include "BodySheet.h"

#include "MapCaption.h"
#include "Module.h"
#include "SeatText.h"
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
  TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.singleLine = true;
  return style;
}

/// "survey it", "found a base", "move there", as the errands line joins them.
[[nodiscard]] std::wstring ErrandWords(CommonLogic::ShipErrand _errand)
{
  switch (_errand)
  {
  case CommonLogic::ShipErrand::Survey:
    return L"survey it";
  case CommonLogic::ShipErrand::Found:
    return L"found a base";
  case CommonLogic::ShipErrand::Move:
    return L"move there";
  case CommonLogic::ShipErrand::Trade:
  case CommonLogic::ShipErrand::Leave:
    break;
  }
  return {};
}

} // namespace

BodyFacts ReadBodyFacts(const CommonLogic::StarSystem& _system, CommonLogic::BodyId _body, const CommonLogic::PlaceView& _view,
                        const CommonLogic::SeatBrief& _brief, const CommonLogic::SeatLocation& _seat, CommonLogic::SimTime _now,
                        std::int32_t _delayScaleHundredths, CommonLogic::SimDuration _startSinceMonday, CommonLogic::GroupId _homeGroup)
{
  BodyFacts facts;
  facts.body = _body;
  const MapCaption caption = CaptionForBody(_system, _body, _seat, _now, _delayScaleHundredths);
  facts.name = caption.name;
  facts.line = caption.summary;

  const CommonLogic::SurveyReading* survey = _view.FindSurvey(_body);
  facts.surveyed = survey != nullptr;
  bool settled = false;
  if (survey == nullptr)
  {
    facts.survey = L"Not surveyed yet. A survey ship finds out whether a base could stand here, and how large.";
  }
  else
  {
    const std::optional<CommonLogic::EmpireId>& settledBy = survey->report.settledBy;
    settled = settledBy.has_value();
    const std::wstring who = !settled                      ? std::wstring(L"No one has settled it.")
                             : *settledBy == _brief.empire ? std::wstring(L"You have settled it.")
                                                           : std::wstring(L"Another power has settled it.");
    facts.survey = std::format(L"Surveyed {}. {}", DayClockText(survey->report.surveyed, _startSinceMonday), who);
    // A base founded here is on a smaller body than the home: the rules a founding follows (ADR-032).
    facts.sitesAtCommandOne = CommonLogic::CommandSites(1) - CommonLogic::SMALL_BODY_FEWER_SITES;
    facts.highestCommand = CommonLogic::SMALL_BODY_COMMAND_HIGHEST_LEVEL;
    facts.sites =
      std::format(L"Room for {} build sites at Command 1, and Command up to level {}.", *facts.sitesAtCommandOne, *facts.highestCommand);
  }

  if (survey == nullptr)
  {
    facts.errands.push_back(CommonLogic::ShipErrand::Survey);
  }
  if (survey != nullptr && !settled && _system.BodyAt(_body).group == _homeGroup)
  {
    facts.errands.push_back(CommonLogic::ShipErrand::Found);
  }
  facts.errands.push_back(CommonLogic::ShipErrand::Move);

  std::wstring line = L"A ship could ";
  for (std::size_t index = 0; index < facts.errands.size(); ++index)
  {
    if (index > 0)
    {
      line += index + 1 == facts.errands.size() ? L", or " : L", ";
    }
    line += ErrandWords(facts.errands[index]);
  }
  facts.errandsLine = line + L".";
  return facts;
}

BodySheetResult BodySheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BodyFacts& _facts)
{
  BodySheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Panel(_area, false);
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const Rect inner = _area.Inflated(-padding);
  const NeuronClient::FooterLayout footer = _ui.PinnedFooter(inner, 1);
  const Rect page = footer.page;
  float y = page.top;

  // The heading: the body, and where it is.
  const float mark = _ui.TargetPixels();
  _ui.DrawGlyph(NeuronClient::Glyph::Disc, {page.left + mark * 0.2f, y + mark * 0.2f, page.left + mark * 0.8f, y + mark * 0.8f},
                theme.mutedText);
  const float textLeft = page.left + mark + spacing;
  const float titleHeight = _ui.Label({textLeft, y, page.right, page.bottom}, _facts.name, _ui.Heading(), theme.text);
  const TextStyle small = SmallBold(_ui);
  const float smallHeight = _ui.Measure(L"0", small, page.Width()).height;
  _ui.LabelLine({textLeft, y + titleHeight, page.right, y + titleHeight + smallHeight}, _facts.line, _ui.Body(), theme.mutedText);
  y += std::max(mark, titleHeight + smallHeight) + spacing;

  const auto section = [&](std::wstring_view _heading, std::wstring_view _text)
  {
    if (_text.empty() || y + smallHeight > page.bottom)
    {
      return;
    }
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, _heading, small, theme.mutedText);
    y += smallHeight * 1.3f;
    y += _ui.Label({page.left, y, page.right, page.bottom}, _text, _ui.Body(), theme.text) + spacing;
  };
  section(L"SURVEY", _facts.survey);
  section(L"BUILD SITES", _facts.sites);
  // No base here, so no planet screen (D164): only what a ship could be sent to do, and the way to send
  // one, D166's send sheet on this body.
  section(L"SHIPS", _facts.errandsLine);

  const float closeWidth = std::min(footer.footer.Width() * 0.35f, _ui.Pixels(30.0));
  const Rect close = {footer.footer.right - closeWidth, footer.footer.top, footer.footer.right, footer.footer.bottom};
  if (_ui.Button(NeuronClient::MakeId("body-sheet-send"),
                 {footer.footer.left, footer.footer.top, close.left - spacing, footer.footer.bottom}, L"Send a ship here",
                 NeuronClient::Emphasis::Primary))
  {
    result.sendShip = true;
  }
  if (_ui.Button(NeuronClient::MakeId("body-sheet-close"), close, L"Close", NeuronClient::Emphasis::Secondary) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
