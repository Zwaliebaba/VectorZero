#include "pch.h"

#include "StrikeSheet.h"

#include "SeatText.h"
#include "ShipKind.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cwctype>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

using CommonLogic::AcceptedOdds;
using CommonLogic::EndCondition;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;

// What the sheet takes laid out in full, in targets and in lines; with less, as on a phone, each choice
// stands beside its label and the words are fewer.
constexpr float FULL_TARGETS = 6.0f;
constexpr float FULL_LINES = 17.0f;
constexpr float COMPACT_LABEL_SHARE = 0.3f;

constexpr std::array<AcceptedOdds, 4> ODDS = {AcceptedOdds::Evens, AcceptedOdds::ThreeToTwo, AcceptedOdds::TwoToOne, AcceptedOdds::Any};
constexpr std::array<std::wstring_view, 4> ODDS_LABELS = {L"Evens", L"3 to 2", L"2 to 1", L"Any"};
constexpr std::array<EndCondition, 2> ENDS = {EndCondition::ReturnAfterEngagement, EndCondition::Stay};
constexpr std::array<std::wstring_view, 2> END_LABELS = {L"Come home", L"Stay there"};

[[nodiscard]] std::wstring Upper(std::wstring _text)
{
  std::ranges::transform(_text, _text.begin(), [](wchar_t _letter) { return static_cast<wchar_t>(std::towupper(_letter)); });
  return _text;
}

[[nodiscard]] std::wstring Ships(std::size_t _count)
{
  return _count == 1 ? std::wstring(L"1 guard ship") : std::format(L"{} guard ships", _count);
}

/// What the odds mean for this strike: how many raiders it fights, and whether that covers the guard the
/// survey found.
[[nodiscard]] std::wstring OddsText(const StrikeOffer& _offer, const StrikeChoice& _choice, bool _compact, bool& _turnsBack)
{
  const std::optional<std::int32_t> most = MostFought(_choice.ships, _choice.odds, _choice.runsDark);
  _turnsBack = most.has_value() && *most < _offer.guardPoints;
  if (!most.has_value())
  {
    return L"They fight whatever they find.";
  }
  if (_compact)
  {
    return _turnsBack ? std::format(L"They would turn back from {}", _offer.guardPoints)
                      : std::format(L"They fight up to {}, no more", *most);
  }
  return _turnsBack ? std::format(L"They fight up to {}, so they would turn back from the guard of {}.", *most, _offer.guardPoints)
                    : std::format(L"They fight up to {} and turn back from more.", *most);
}

} // namespace

StrikeSheetResult StrikeSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, std::span<const StrikeOffer> _offers, const Preview& _preview,
                                    CommonLogic::SimTime _now, CommonLogic::SimDuration _startSinceMonday)
{
  StrikeSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("order-sheet"), _area, theme.panel, _ui.Pixels(0.5));
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const Rect inner = _area.Inflated(-_ui.Pixels(PADDING_MILLIMETERS));
  const NeuronClient::FooterLayout footer = _ui.PinnedFooter(inner, 1);
  const Rect page = footer.page;
  TextStyle small = _ui.Body();
  small.weight = NeuronClient::FontWeight::Bold;
  small.singleLine = true;
  const float smallHeight = _ui.Measure(L"0", small, page.Width()).height;
  float y = page.top;
  const auto finish = [&]
  {
    // The cross last, so that the keyboard reaches the choices first.
    result.close = _ui.CloseButton(NeuronClient::MakeId("strike-sheet-close"), inner) || _ui.EscapePressed();
    return result;
  };
  const auto say = [&](const std::wstring& _text, const NeuronClient::Color& _ink)
  { y += _ui.Label({page.left, y, page.right, page.bottom}, _text, _ui.Body(), _ink); };
  const bool compact = page.Height() < FULL_TARGETS * target + FULL_LINES * smallHeight;
  const auto section = [&](std::wstring_view _text)
  {
    y += spacing * 0.5f;
    if (!compact)
    {
      _ui.LabelLine({page.left, y, page.right, y + smallHeight}, _text, small, theme.mutedText);
      y += smallHeight;
    }
  };
  // A row of choices under its heading; compact, beside its label.
  const auto choose = [&](const char* _key, std::wstring_view _heading, std::wstring_view _label,
                          std::span<const std::wstring_view> _options, std::size_t& _selected)
  {
    section(_heading);
    Rect row = {page.left, y, page.right, y + target};
    if (compact)
    {
      row.left += page.Width() * COMPACT_LABEL_SHARE;
      _ui.LabelLine({page.left, y, row.left - spacing * 0.5f, row.bottom}, _label, small, theme.mutedText);
    }
    y += target;
    return _ui.Choice(NeuronClient::MakeId(_key), row, _options, _selected);
  };

  if (_offers.empty())
  {
    _ui.LabelLine({page.left, y, page.right - target - spacing, y + target}, L"PLAN A STRIKE", small, theme.mutedText);
    y += target;
    say(L"No guard ship is docked at a base of yours. A Shipyard builds them.", theme.text);
    return finish();
  }
  m_offer = std::min(m_offer, _offers.size() - 1);
  const auto most = [&] { return std::min(_offers[m_offer].ships.size(), CommonLogic::STRIKE_MOST_SHIPS); };
  if (!m_choice.has_value())
  {
    m_choice = StrikeChoice{.ships = most()};
  }
  StrikeChoice choice = *m_choice;

  _ui.LabelLine({page.left, y, page.right - target - spacing, y + target}, L"STRIKE " + Upper(_offers[m_offer].targetPlace), small,
                theme.mutedText);
  y += target;
  // What is known of it, and how old that is: the base's strength moves with every raid.
  const std::wstring guard =
    _offers[m_offer].guardPoints > 0 ? std::format(L"Guard {}", _offers[m_offer].guardPoints) : std::wstring(L"No guard");
  const std::wstring age = DurationText(std::max(CommonLogic::SimDuration{}, _now - _offers[m_offer].surveyed));
  say(_offers[m_offer].watched ? guard + (compact ? L", watched by your buoy" : L" now. Your buoy tells you when it changes.")
      : compact                ? std::format(L"{}, {} {} ago", guard, _offers[m_offer].struck ? L"struck" : L"surveyed", age)
                               : std::format(L"{} {}, {} ago. Raids may have left or come home since.", guard,
                              _offers[m_offer].struck ? L"after your last strike" : L"when surveyed", age),
      theme.text);

  // How many, and from where: − and + on the right, as a plan's.
  if (_offers.size() > 1)
  {
    std::vector<std::wstring_view> bases;
    bases.reserve(_offers.size());
    for (const StrikeOffer& offer : _offers)
    {
      bases.emplace_back(offer.fromPlace);
    }
    if (choose("strike-sheet-from", L"FROM", L"From", bases, m_offer))
    {
      choice.ships = most();
    }
  }
  section(L"GUARD SHIPS");
  const StrikeOffer& offer = _offers[m_offer];
  choice.ships = std::clamp<std::size_t>(choice.ships, 1, most());
  {
    const Rect line = {page.left, y, page.right, y + target};
    const Rect less = {line.right - 2.0f * target - spacing, line.top, line.right - target - spacing, line.bottom};
    const Rect more = {line.right - target, line.top, line.right, line.bottom};
    _ui.LabelLine({line.left, line.top, less.left - spacing, line.bottom},
                  std::format(L"{} of {} at {}", choice.ships, offer.ships.size(), offer.fromPlace), _ui.Body(), theme.text);
    if (_ui.Button(NeuronClient::MakeId("strike-sheet-ships", 0), less, L"−", NeuronClient::Emphasis::Quiet) && choice.ships > 1)
    {
      --choice.ships;
    }
    if (_ui.Button(NeuronClient::MakeId("strike-sheet-ships", 1), more, L"+", NeuronClient::Emphasis::Quiet) && choice.ships < most())
    {
      ++choice.ships;
    }
    y += target;
  }
  const std::size_t left = offer.ships.size() - choice.ships;
  say(left == 0 ? std::format(L"None is left to guard {}.", offer.fromPlace)
                : std::format(L"{} {} to guard {}.", Ships(left), left == 1 ? L"stays" : L"stay", offer.fromPlace),
      left == 0 ? theme.needs : theme.mutedText);

  const auto chosen = [](const auto& _values, const auto& _value)
  { return static_cast<std::size_t>(std::ranges::find(_values, _value) - _values.begin()); };
  // Their own thrust alone until the Low-thrust drive gives a choice (D425).
  // Dark, the last of them, once its drive is researched (D434).
  choice.runsDark = choice.runsDark && offer.canRunDark;
  if (std::size_t thrust = choice.runsDark ? offer.thrusts.size() : chosen(offer.thrusts, choice.thrustMilliG);
      offer.thrusts.size() > 1 || offer.canRunDark)
  {
    std::vector<std::wstring_view> labels;
    labels.reserve(offer.thrusts.size());
    std::ranges::transform(offer.thrusts, std::back_inserter(labels), ThrustLabel);
    if (offer.canRunDark)
    {
      labels.emplace_back(L"Dark");
    }
    if (choose("strike-sheet-thrust", L"THRUST", L"Thrust", labels, thrust))
    {
      choice.runsDark = thrust == offer.thrusts.size();
      choice.thrustMilliG = choice.runsDark ? CommonLogic::ShipThrustMilliG(CommonLogic::ShipKind::Guard) : offer.thrusts.at(thrust);
    }
    if (choice.runsDark)
    {
      say(compact ? std::wstring(L"Unseen, they fight as 1 more")
                  : std::format(L"They burn {} hours at each end and coast between. Unseen by the raiders, they fight as 1 ship more.",
                                CommonLogic::DARK_BURN_EACH_END_HOURS),
          theme.mutedText);
    }
  }

  std::size_t odds = chosen(ODDS, choice.odds);
  if (choose("strike-sheet-odds", L"FIGHT AT ODDS UP TO", L"Odds", ODDS_LABELS, odds))
  {
    choice.odds = ODDS.at(odds);
  }
  bool turnsBack = false;
  const std::wstring oddsText = OddsText(offer, choice, compact, turnsBack);
  say(oddsText, turnsBack ? theme.needs : theme.mutedText);

  std::size_t end = chosen(ENDS, choice.end);
  if (choose("strike-sheet-end", L"AFTER THE FIGHT", L"After", END_LABELS, end))
  {
    choice.end = ENDS.at(end);
  }
  m_choice = choice;

  // What to expect (D40): when they land, when word of it comes, and when they are home; and the price.
  section(L"WHAT TO EXPECT");
  const std::optional<CommonLogic::StrikePreview> expected = _preview(m_offer, choice);
  const bool isShort = expected.has_value() && expected->propellantTenths > offer.propellantSpareTenths;
  if (expected.has_value())
  {
    const std::wstring lands = L"Lands " + DayClockText(expected->arrives, _startSinceMonday);
    const std::wstring word = DayClockText(expected->wordDue, _startSinceMonday);
    if (compact)
    {
      say(lands, theme.text);
      say(L"Word of it " + word, theme.text);
    }
    else
    {
      say(std::format(L"{} · word of it {}", lands, word), theme.text);
    }
    say(expected->home.has_value() ? std::format(L"Home {}{}", DayClockText(*expected->home, _startSinceMonday),
                                                 compact ? L" after a fight" : L", if there is a fight as they land")
                                   : std::wstring(compact ? L"They stay until sent on" : L"They hold the place until you send them on"),
        theme.text);
    say(std::format(L"{} of {} propellant{}", TenthsText(expected->propellantTenths), TenthsText(offer.propellantSpareTenths),
                    compact ? L"" : L" above the reserve"),
        isShort ? theme.needs : theme.text);
  }
  else
  {
    say(L"No flight can be planned there now.", theme.needs);
  }

  const bool allowed = expected.has_value() && !isShort;
  if (_ui.Button(NeuronClient::MakeId("strike-sheet-send"), footer.footer, L"Send " + Ships(choice.ships),
                 allowed ? NeuronClient::Emphasis::Primary : NeuronClient::Emphasis::Quiet) &&
      allowed)
  {
    result.send = m_offer;
  }
  return finish();
}

} // namespace GameApp
