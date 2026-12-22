#include "pch.h"

#include "StrikeReport.h"

#include "KnownSystem.h"
#include "SeatText.h"

#include <algorithm>
#include <cwctype>
#include <format>
#include <string_view>

namespace GameApp
{

namespace
{

using CommonLogic::EndCondition;
using CommonLogic::Expectation;
using CommonLogic::OperationMoment;
using CommonLogic::OrderRecord;
using CommonLogic::SimTime;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;
constexpr float PIP_TARGETS = 0.34f;    // a ship's mark, of a target
constexpr float PIP_GAP_SHARE = 0.35f;  // of the mark, between two
constexpr float LOST_PIP_ALPHA = 0.55f; // a ship lost: its outline alone

[[nodiscard]] bool IsStrike(const OrderRecord& _record) noexcept
{
  return _record.order.kind == CommonLogic::OrderKind::Operation && _record.order.operation.FliesTogether();
}

/// The last mark that tells how a strike went: that its ships are lost, a battle, or that it landed and
/// met nobody.
[[nodiscard]] const Expectation* LastTold(const OrderRecord& _record) noexcept
{
  const Expectation* told = nullptr;
  for (const Expectation& mark : _record.expected)
  {
    const bool tells = mark.heard.has_value() && (mark.lost || (mark.moment == OperationMoment::Acts && !mark.failed));
    // The marks a silence fills all say so: the first is the one whose word was due.
    if (tells && (told == nullptr || (!told->lost && (mark.lost || mark.at >= told->at))))
    {
      told = &mark;
    }
  }
  return told;
}

[[nodiscard]] const Expectation* HomeMark(const OrderRecord& _record) noexcept
{
  const auto home = std::ranges::find_if(_record.expected, [](const Expectation& _mark)
                                         { return _mark.moment == OperationMoment::Returns && _mark.heard.has_value() && !_mark.failed; });
  return home == _record.expected.end() ? nullptr : &*home;
}

[[nodiscard]] std::wstring Counted(std::int64_t _count, std::wstring_view _one, std::wstring_view _many)
{
  return std::format(L"{} {}", _count, _count == 1 ? _one : _many);
}

/// What those left do, by how it went and how they were sent.
[[nodiscard]] std::wstring AfterText(std::int64_t _left, bool _some, std::wstring_view _one, std::wstring_view _many)
{
  if (_left <= 0)
  {
    return {};
  }
  const std::wstring who = _some        ? std::format(L"The other {}", _left)
                           : _left == 1 ? std::wstring(L"The ship")
                                        : std::format(L"All {}", _left);
  return std::format(L"{} {}.", who, _left == 1 ? _one : _many);
}

/// "14 materials and 6.2 propellant", or the one there is.
[[nodiscard]] std::wstring LootText(const CommonLogic::BattleReport& _battle)
{
  std::wstring text;
  if (_battle.materialsTenths > 0)
  {
    text = TenthsText(_battle.materialsTenths) + L" materials";
  }
  if (_battle.propellantTenths > 0)
  {
    text += (text.empty() ? L"" : L" and ") + TenthsText(_battle.propellantTenths) + L" propellant";
  }
  return text;
}

[[nodiscard]] std::wstring_view MomentText(const Expectation& _mark, bool _runsDark) noexcept
{
  switch (_mark.moment)
  {
  case OperationMoment::Leaves:
    return L"Left";
  case OperationMoment::TurnsRound:
    return _runsDark ? L"Went dark" : L"Turned round";
  case OperationMoment::Arrives:
    return L"Landed";
  case OperationMoment::Acts:
    return !_mark.battle.has_value() ? L"Met nobody" : _mark.battle->fought ? L"Fought" : L"Met raiders";
  case OperationMoment::Returns:
    return L"Home";
  }
  return {};
}

} // namespace

std::optional<GuardHeard> GuardHeardAt(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body)
{
  std::optional<GuardHeard> guard;
  if (const CommonLogic::SurveyReading* survey = _view.FindSurvey(_body); survey != nullptr)
  {
    guard = GuardHeard{survey->report.guardPoints.value_or(0), survey->report.surveyed, false};
  }
  for (const OrderRecord& record : _view.Orders())
  {
    if (!IsStrike(record) || record.order.operation.target != _body)
    {
      continue;
    }
    const Expectation* told = LastTold(record);
    if (told != nullptr && !told->lost && (!guard.has_value() || told->at >= guard->at))
    {
      // Raiders that left, beaten or refusing battle, hold it no more.
      guard = GuardHeard{told->battle.has_value() && !told->battle->held ? told->battle->enemyLeft : 0, told->at, true};
    }
  }
  return guard;
}

std::optional<CommonLogic::SimTime> WatchedUntil(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body, CommonLogic::SimTime _now)
{
  // Its first word comes by light after its base has it landed there.
  const CommonLogic::SurveyReading* const survey = _view.FindSurvey(_body);
  if (survey == nullptr || survey->report.by != CommonLogic::Surveyor::Buoy)
  {
    return std::nullopt;
  }
  std::optional<CommonLogic::SimTime> until;
  for (const CommonLogic::OutpostReading& base : _view.Outposts())
  {
    for (const CommonLogic::ShipReport& ship : base.report.fleet)
    {
      if (ship.status == CommonLogic::ShipStatus::Watching && ship.body == _body && ship.ends.has_value() && *ship.ends > _now)
      {
        until = std::max(until.value_or(*ship.ends), *ship.ends);
      }
    }
  }
  return until;
}

bool BaseFellAt(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body)
{
  return std::ranges::any_of(_view.Orders(),
                             [&](const OrderRecord& _record)
                             {
                               return IsStrike(_record) && _record.order.operation.target == _body &&
                                      std::ranges::any_of(_record.expected,
                                                          [](const Expectation& _mark)
                                                          {
                                                            return _mark.heard.has_value() && _mark.battle.has_value() &&
                                                                   _mark.battle->fought && _mark.battle->held &&
                                                                   _mark.battle->enemyLeft == 0;
                                                          });
                             });
}

std::optional<StrikeStory> StrikeStoryOf(const OrderRecord& _record, const CommonLogic::StarSystem& _system,
                                         CommonLogic::SimDuration _startSinceMonday)
{
  const Expectation* const told = IsStrike(_record) ? LastTold(_record) : nullptr;
  if (told == nullptr || _record.order.operation.target.index >= _system.BodyCount())
  {
    return std::nullopt;
  }
  StrikeStory story;
  story.order = _record.order.id;
  story.target = _record.order.operation.target;
  // A fallen base was the raiders' base when it was struck.
  const std::string& name = _system.BodyAt(story.target).name;
  story.place = Widen(name == FALLEN_BASE_NAME ? RAIDER_BASE_NAME : std::string_view(name));
  story.sent = _record.order.operation.ships.size();
  story.at = told->at;
  story.heard = told->heard.value_or(told->due);
  for (const Expectation& mark : _record.expected)
  {
    if (mark.battle.has_value())
    {
      story.battle = mark.battle; // in the order they were fought
    }
  }
  if (const Expectation* const home = HomeMark(_record); home != nullptr)
  {
    story.home = home->heard;
  }

  if (told->lost)
  {
    story.lost = true;
    story.bad = true;
    story.headline = L"No word from " + story.place;
    const std::int64_t left = story.battle.has_value() ? story.battle->ownLeft : static_cast<std::int64_t>(story.sent);
    const std::wstring lost = left == 1 ? std::wstring(L"The guard ship is") : std::format(L"The {} guard ships are", left);
    story.detail = told->moment == OperationMoment::Arrives
                     ? std::format(L"It was due {}. {} counted lost.", DayClockText(told->due, _startSinceMonday), lost)
                     : std::format(L"{} silent, and counted lost.", lost);
    return story;
  }
  const bool returns = _record.order.operation.end != EndCondition::Stay;
  if (!told->battle.has_value())
  {
    story.headline = L"Nobody at " + story.place;
    story.detail = L"The strike landed and met no raiders.";
    story.after = AfterText(static_cast<std::int64_t>(story.sent), false, returns ? L"waits there for a fight" : L"holds the place",
                            returns ? L"wait there for a fight" : L"hold the place");
    return story;
  }

  const CommonLogic::BattleReport& battle = *told->battle;
  const std::int32_t ownLost = battle.ownPoints - battle.ownLeft;
  const std::int32_t enemyLost = battle.enemyPoints - battle.enemyLeft;
  const std::wstring ships = ownLost == 0 ? std::wstring(L"no ship lost") : Counted(ownLost, L"ship lost", L"ships lost");
  if (battle.held)
  {
    story.headline = (battle.fought ? L"Strike won at " : L"Raiders fled ") + story.place;
    story.detail = !battle.fought
                     ? L"They would not fight."
                     : std::format(L"{}, {}.",
                                   battle.enemyLeft == 0 ? Counted(battle.enemyPoints, L"raider destroyed", L"raiders destroyed")
                                                         : std::format(L"{} destroyed, {} fled", enemyLost, battle.enemyLeft),
                                   ships);
    if (battle.fought && _record.order.operation.runsDark)
    {
      story.detail = L"They never saw it coming. " + story.detail;
    }
    if (battle.fought && battle.enemyLeft == 0)
    {
      story.detail += L" The base has fallen.";
    }
    story.after = story.home.has_value() ? AfterText(battle.ownLeft, ownLost > 0, L"is home", L"are home")
                                         : AfterText(battle.ownLeft, ownLost > 0, returns ? L"is coming home" : L"holds the place",
                                                     returns ? L"are coming home" : L"hold the place");
    if (battle.HasLoot())
    {
      story.detail += L" They took back " + LootText(battle) + L".";
    }
    return story;
  }
  story.bad = true;
  story.headline = (battle.fought ? L"Strike thrown back from " : L"Strike turned back from ") + story.place;
  story.detail = battle.fought
                   ? std::format(L"{} of {} ships lost, {} destroyed. {} it.", ownLost, battle.ownPoints,
                                 Counted(enemyLost, L"raider", L"raiders"), Counted(battle.enemyLeft, L"still holds", L"still hold"))
                   : std::format(L"{} held it, more than the odds they were given.", Counted(battle.enemyPoints, L"raider", L"raiders"));
  story.after = AfterText(battle.ownLeft, ownLost > 0, L"is falling back", L"are falling back");
  return story;
}

const OrderRecord* LastStrikeOn(const CommonLogic::PlaceView& _view, CommonLogic::BodyId _body)
{
  const OrderRecord* last = nullptr;
  for (const OrderRecord& record : _view.Orders()) // in the order they were sent
  {
    if (IsStrike(record) && record.order.operation.target == _body && LastTold(record) != nullptr)
    {
      last = &record;
    }
  }
  return last;
}

void AppendStrikeNews(std::vector<RailItem>& _items, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday)
{
  for (const OrderRecord& record : _feed.view->Orders())
  {
    const std::optional<StrikeStory> story = StrikeStoryOf(record, *_feed.system, _startSinceMonday);
    if (!story.has_value())
    {
      continue;
    }
    RailItem item;
    item.section = RailSection::News;
    item.title = story->headline;
    item.detail = story->after.empty() || story->home.has_value() ? story->detail : story->detail + L" " + story->after;
    item.at = story->heard;
    item.threat = story->bad;
    item.headline = _feed.now - story->heard < HEADLINE_FOR;
    item.jump = {RailJump::Kind::Strike, static_cast<std::uint32_t>(story->order), story->target};
    _items.push_back(item);
    if (story->home.has_value() && !story->lost)
    {
      item.title = L"Strike home";
      const std::int64_t left = story->battle.has_value() ? story->battle->ownLeft : static_cast<std::int64_t>(story->sent);
      item.detail = Counted(left, L"guard ship", L"guard ships") + L" back from " + story->place +
                    (story->battle.has_value() && story->battle->HasLoot() ? L", with " + LootText(*story->battle) + L"." : L".");
      item.at = story->home;
      item.threat = false;
      item.headline = false;
      _items.push_back(std::move(item));
    }
  }
}

bool StrikeReportSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const OrderRecord& _record, const StrikeStory& _story,
                             CommonLogic::SimDuration _startSinceMonday) const
{
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("strike-report"), _area, theme.panel, _ui.Pixels(0.5));
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const Rect page = _area.Inflated(-_ui.Pixels(PADDING_MILLIMETERS));
  TextStyle small = _ui.Body();
  small.weight = NeuronClient::FontWeight::Bold;
  small.singleLine = true;
  TextStyle head = _ui.Body();
  head.weight = NeuronClient::FontWeight::Bold;
  head.emPixels *= 1.25f;
  TextStyle figure = small;
  figure.align = NeuronClient::TextAlign::Trailing;
  const float line = _ui.Measure(L"0", small, page.Width()).height;
  float y = page.top;
  const auto say = [&](const std::wstring& _text, const TextStyle& _style, const NeuronClient::Color& _ink)
  { y += _ui.Label({page.left, y, page.right, page.bottom}, _text, _style, _ink); };

  _ui.LabelLine({page.left, y, page.right - target - spacing, y + target}, L"STRIKE REPORT", small, theme.mutedText);
  y += target;
  say(_story.headline, head, _story.bad ? theme.needs : theme.text);
  y += spacing * 0.25f;
  say(_story.detail, _ui.Body(), theme.text);
  if (!_story.after.empty())
  {
    say(_story.after, _ui.Body(), theme.text);
  }

  // Each side as it was, a mark a ship: filled for one left, an outline for one lost.
  const auto side = [&](std::wstring_view _name, std::int32_t _before, std::int32_t _left, const NeuronClient::Color& _ink)
  {
    y += spacing;
    _ui.LabelLine({page.left, y, page.right, y + line}, _name, small, theme.mutedText);
    _ui.LabelLine({page.left, y, page.right, y + line}, std::format(L"{} → {}", _before, _left), figure, theme.text);
    y += line + spacing * 0.5f;
    const float step = std::min(target * PIP_TARGETS * (1.0f + PIP_GAP_SHARE), page.Width() / static_cast<float>(std::max(1, _before)));
    const float pip = step / (1.0f + PIP_GAP_SHARE);
    for (std::int32_t index = 0; index < _before; ++index)
    {
      const float left = page.left + step * static_cast<float>(index);
      const Rect mark = {left, y, left + pip, y + pip};
      if (index < _left)
      {
        _ui.Draw().FillRect(mark, _ink);
      }
      else
      {
        _ui.Draw().StrokeRect(mark, _ink.WithAlpha(LOST_PIP_ALPHA), std::max(1.0f, pip * 0.1f));
      }
    }
    y += pip;
  };
  const std::int32_t sent = _story.battle.has_value() ? _story.battle->ownPoints : static_cast<std::int32_t>(_story.sent);
  side(L"YOUR GUARD SHIPS", sent, _story.lost ? 0 : _story.battle.has_value() ? _story.battle->ownLeft : sent, theme.accent);
  if (_story.battle.has_value())
  {
    side(L"RAIDERS", _story.battle->enemyPoints, _story.battle->enemyLeft, theme.needs);
  }

  // Its moments, each when it happened there; as many as there is room for, the last first to stay.
  std::vector<const Expectation*> heard;
  for (const Expectation& mark : _record.expected)
  {
    if (mark.heard.has_value() && !mark.failed)
    {
      heard.push_back(&mark);
    }
  }
  std::ranges::stable_sort(heard, {}, [](const Expectation* _mark) { return _mark->at; });
  y += spacing;
  const auto room = static_cast<std::size_t>(std::max(0.0f, (page.bottom - y) / line));
  for (std::size_t index = heard.size() > room ? heard.size() - room : 0; index < heard.size(); ++index)
  {
    const Rect row = {page.left, y, page.right, y + line};
    TextStyle plain = _ui.Body();
    plain.singleLine = true;
    _ui.LabelLine(row, MomentText(*heard[index], _record.order.operation.runsDark), plain, theme.mutedText);
    plain.align = NeuronClient::TextAlign::Trailing;
    _ui.LabelLine(row, DayClockText(heard[index]->at, _startSinceMonday), plain, theme.text);
    y += line;
  }
  return _ui.CloseButton(NeuronClient::MakeId("strike-report-close"), page) || _ui.EscapePressed();
}

} // namespace GameApp
