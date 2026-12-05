#include "pch.h"

#include "DrillSession.h"

#include "Briefing.h"
#include "BriefingText.h"
#include "Ledger.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Situation.h"
#include "Track.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <array>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace GameApp
{

namespace
{

using CommonLogic::DrillStep;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

/// The band's stripes along its lower edge, as fractions of its height.
constexpr float BAND_STRIPE_SHARE = 0.15f;
constexpr float BAND_HEIGHT_EMS = 1.8f;

/// The region the drill's raid falls on: Home, the brief's first.
[[nodiscard]] const CommonLogic::BriefRegion* DrillRegion(const SeatFeed& _feed)
{
  return _feed.brief != nullptr && !_feed.brief->regions.empty() ? &_feed.brief->regions.front() : nullptr;
}

/// "17 min": how long word from _region takes to reach the seat now.
[[nodiscard]] std::wstring LightFrom(const SeatFeed& _feed, const CommonLogic::BriefRegion& _region)
{
  return DurationText(_feed.LinkTo(_region).Lands(*_feed.system, _feed.now) - _feed.now);
}

/// The raid card of the drill's region, if the seat has one.
[[nodiscard]] std::optional<CommonLogic::BriefingCard> RaidCard(const SeatFeed& _feed, CommonLogic::PlaceId _region)
{
  for (const CommonLogic::BriefingCard& card : ReadSeatBriefing(_feed).cards)
  {
    if (card.kind == CommonLogic::CardKind::Raid && card.region == _region)
    {
      return card;
    }
  }
  return std::nullopt;
}

/// The siege of the drill's region standing orders are heard to have answered, if any.
[[nodiscard]] const CommonLogic::Situation* SiegeOf(const SeatFeed& _feed, CommonLogic::PlaceId _region)
{
  const CommonLogic::Situation* siege = nullptr;
  for (const CommonLogic::SituationReading& reading : _feed.view->Situations())
  {
    const CommonLogic::Situation& situation = reading.report.situation;
    if (reading.report.region == _region && situation.about.kind == CommonLogic::SituationKind::SettlementUnderAssault &&
        situation.applied.has_value())
    {
      siege = &situation;
    }
  }
  return siege;
}

[[nodiscard]] std::wstring SettlementName(const SeatFeed& _feed, const CommonLogic::Situation& _situation)
{
  return BodyName(*_feed.system, CommonLogic::BodyId{static_cast<std::uint16_t>(_situation.about.subject)});
}

/// The words the drill's file holds, by DrillState.
constexpr std::array<std::string_view, 4> DRILL_STATE_WORDS = {"unseen", "offered", "skipped", "done"};

} // namespace

DrillState ReadDrillState(const std::filesystem::path& _runFolder)
{
  std::ifstream file(_runFolder / DRILL_FILE_NAME, std::ios::binary);
  if (!file)
  {
    return DrillState::Unseen;
  }
  std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  if (text.ends_with("\r\n"))
  {
    text.resize(text.size() - 2);
  }
  for (std::size_t each = 0; each < DRILL_STATE_WORDS.size(); ++each)
  {
    if (text == DRILL_STATE_WORDS[each])
    {
      return static_cast<DrillState>(each);
    }
  }
  return DrillState::Unseen;
}

bool WriteDrillState(const std::filesystem::path& _runFolder, DrillState _state)
{
  std::ofstream file(_runFolder / DRILL_FILE_NAME, std::ios::binary | std::ios::trunc);
  if (!file)
  {
    return false;
  }
  const std::string text = std::string(DRILL_STATE_WORDS[static_cast<std::size_t>(_state)]) + "\r\n";
  file.write(text.data(), static_cast<std::streamsize>(text.size()));
  return static_cast<bool>(file);
}

RunHost DrillHostOf(RunHost _drill)
{
  // Nothing of the drill reaches the run folder, starts a run, or begins a drill of its own.
  _drill.newRun = nullptr;
  _drill.revealTruth = nullptr;
  _drill.load = nullptr;
  _drill.save = nullptr;
  _drill.beginDrill = nullptr;
  return _drill;
}

bool DrillSession::Begin(const RunHost& _real)
{
  RunHost drill;
  if (!_real.beginDrill || !_real.beginDrill(drill) || !drill.seat || !drill.catchUp)
  {
    return false;
  }
  m_host = DrillHostOf(std::move(drill));
  const SeatFeed feed = m_host.seat();
  const CommonLogic::BriefRegion* region = DrillRegion(feed);
  if (region == nullptr)
  {
    End();
    return false;
  }
  m_drill.emplace(region->region, feed.now);
  return true;
}

void DrillSession::End() noexcept
{
  m_drill.reset();
  m_host = {};
}

SeatFeed DrillSession::Feed(const CommonLogic::StarSystem& _system) const
{
  if (!m_drill.has_value() || !m_host.seat)
  {
    return {};
  }
  SeatFeed feed = m_host.seat();
  feed.system = &_system;
  feed.now = m_drill->Now();
  return feed;
}

bool DrillSession::Update(const CommonLogic::DrillEvents& _events)
{
  if (!m_drill.has_value() || !m_host.seat || !m_host.catchUp)
  {
    return false;
  }
  // The drill run is reached through its host; the view a feed points at stays the run's own.
  const SeatFeed feed = m_host.seat();
  const CommonLogic::PlaceView* view = feed.view;
  if (view == nullptr)
  {
    return false;
  }
  CommonLogic::DrillWorld world;
  world.catchUp = m_host.catchUp;
  world.view = [view]() -> const CommonLogic::PlaceView& { return *view; };
  return m_drill->Update(_events, world);
}

std::optional<DrillCoach> DrillSession::Coach(const CommonLogic::StarSystem& _system) const
{
  if (!m_drill.has_value() || m_drill->Ended())
  {
    return std::nullopt;
  }
  const SeatFeed feed = Feed(_system);
  const CommonLogic::BriefRegion* region = DrillRegion(feed);
  if (!feed.Ready() || region == nullptr)
  {
    return std::nullopt;
  }
  const std::wstring name = Widen(region->name);
  const CommonLogic::Drill& drill = *m_drill;
  const std::size_t index = drill.StepNumber() - 1;
  DrillCoach coach;
  coach.stepOf = std::format(L"Step {} of {}", drill.StepNumber(), CommonLogic::DRILL_STEP_COUNT);
  coach.next = CommonLogic::DRILL_STEPS[index].act == CommonLogic::DrillAct::Next;
  const std::wstring skipped = std::format(L"The drill skipped ahead {} to {}. In the game, you would have waited.",
                                           DurationText(drill.Skipped()), ClockText(drill.Now(), drill.Now()));

  switch (CommonLogic::DRILL_STEPS[index].step)
  {
  case DrillStep::Briefing:
    coach.title = L"This is your Briefing.";
    coach.text = L"It opens on one sentence: what is happening and what you should do. Right now: nothing has reached you yet.";
    break;
  case DrillStep::AboardTheCourtShip:
  {
    coach.title = L"You are aboard the court ship.";
    std::wstring delays;
    for (const CommonLogic::BriefRegion& each : feed.brief->regions)
    {
      delays += std::format(L"{}from {} {}", delays.empty() ? L"" : L", ", Widen(each.name), LightFrom(feed, each));
    }
    coach.text = std::format(L"Every report reaches you at the speed of light: {}. Everything you see is old news.", delays);
    break;
  }
  case DrillStep::RaidCard:
  {
    coach.title = std::format(L"Raiders are heading for {}.", name);
    coach.text = skipped;
    if (const std::optional<CommonLogic::BriefingCard> raid = RaidCard(feed, region->region); raid.has_value())
    {
      if (const CommonLogic::Track* track = raid->contact.has_value() ? feed.view->Find(*raid->contact) : nullptr; track != nullptr)
      {
        const CommonLogic::TrackReport& seen = track->Current().report;
        coach.text += std::format(L" Ships of strength {} to {} were seen.", seen.strengthLowPoints, seen.strengthHighPoints);
      }
      if (raid->decideBy.has_value())
      {
        coach.text += std::format(L" Because they are far, you have time: decide by {}.", ClockText(*raid->decideBy, feed.now));
      }
    }
    coach.text += L" Open the card.";
    break;
  }
  case DrillStep::DelayBar:
  {
    const CommonLogic::OrderMoments order = feed.LinkTo(*region).Answer(*feed.system, feed.now);
    coach.title = L"Two clocks.";
    coach.text = std::format(L"Top: what happens at {}. Bottom: when you hear of it. Your order would arrive {} and you would hear the "
                             L"result from {}. Standing orders act if you don't decide.",
                             name, ClockText(order.lands, feed.now), ClockText(order.resultKnown, feed.now));
    break;
  }
  case DrillStep::Answers:
    coach.title = std::format(L"Choose how {} meets them.", name);
    coach.text = std::format(L"Each answer says what it does and what it risks. The ⛨ one is {}'s standing order: what happens if you do "
                             L"nothing. Choose one and send it.",
                             name);
    break;
  case DrillStep::OrderOnItsWay:
  {
    coach.title = L"Your order is on its way.";
    const std::optional<std::uint64_t> answer = drill.Answer();
    const CommonLogic::OrderRecord* record = answer.has_value() ? feed.view->FindOrder(*answer) : nullptr;
    coach.text = record != nullptr ? std::format(L"It arrived at {} at {}; word that it did reached you at {}. ", name,
                                                 ClockText(record->drafted.lands, feed.now),
                                                 ClockText(record->acknowledged.value_or(record->drafted.acknowledged), feed.now))
                                   : std::wstring();
    coach.text += skipped;
    break;
  }
  case DrillStep::Siege:
  {
    const CommonLogic::Situation* siege = SiegeOf(feed, region->region);
    const std::wstring place = siege != nullptr ? SettlementName(feed, *siege) : name;
    coach.title = std::format(L"{} later: {} is under siege.", Capitalized(DurationText(drill.Skipped())), place);
    coach.text = DrillSiegeText(feed, place, siege != nullptr ? std::optional(siege->opened) : std::nullopt, drill.Skipped());
    break;
  }
  case DrillStep::StandingOrders:
    coach.title = L"Standing orders are yours.";
    coach.text = std::format(L"Here is what {} does when you can't reach it in time. Change one, and send it.", name);
    break;
  case DrillStep::RaidOver:
    coach.title = L"The raid is over.";
    coach.text = std::format(L"You heard at {}. That is a visit: read, decide what needs you, set what you can, and go. When you tap Done "
                             L"for now, the game tells you when the next news is due.",
                             ClockText(feed.now, feed.now));
    break;
  }

  // A step the drill passed over says so on the step after it.
  if (std::ranges::find(drill.PassedOver(), DrillStep::Siege) != drill.PassedOver().end() &&
      index > static_cast<std::size_t>(DrillStep::Siege))
  {
    coach.text = L"This time the raiders turned away, so there is no siege to read. " + coach.text;
  }
  return coach;
}

std::wstring DrillSiegeText(const SeatFeed& _feed, std::wstring_view _place, std::optional<CommonLogic::SimTime> _arrived,
                            CommonLogic::SimDuration _skipped)
{
  std::wstring text;
  if (_feed.Ready())
  {
    // The headline leads with the first card that needs the player, not with the siege (the owner's
    // decision of 5 December 2026).
    const CommonLogic::Briefing briefing = ReadSeatBriefing(_feed);
    if (briefing.CountOf(CommonLogic::BriefingGroup::NeedsYou) > 0)
    {
      text = std::format(L"The headline leads with what needs you first: “{}” The siege at {} is handled for you below. ",
                         HeadlineOf(briefing, _feed, 0).title, _place);
    }
  }
  text += std::format(L"The raiders arrived at {} there. You weren't asked: standing orders held {}. In the game this was {} of waiting. "
                      L"Open it to see why.",
                      _arrived.has_value() ? ClockText(*_arrived, _feed.now) : std::wstring(L"some time"), _place, DurationText(_skipped));
  return text;
}

std::wstring DrillBandText(bool _clockRunning)
{
  return std::format(L"DRILL · nothing here is real · clock {}", _clockRunning ? L"running" : L"paused");
}

float DrillBandHeight(const NeuronClient::Ui& _ui)
{
  return _ui.Body().emPixels * BAND_HEIGHT_EMS;
}

void ShowDrillBand(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, bool _clockRunning)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  draw.FillRect(_area, theme.motion);
  // The striped edge: short slanted strokes along the bottom, so the band is not a colour alone.
  const float stripe = _area.Height() * BAND_STRIPE_SHARE;
  const int stripes = stripe > 0.0f ? static_cast<int>(std::ceil(_area.Width() / (stripe * 2.0f))) : 0;
  for (int each = 0; each < stripes; ++each)
  {
    const float x = _area.left + static_cast<float>(each) * stripe * 2.0f;
    draw.Line({x, _area.bottom}, {std::min(x + stripe, _area.right), _area.bottom - stripe}, 1.5f, theme.background);
  }
  NeuronClient::TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.align = NeuronClient::TextAlign::Center;
  const float textHeight = _ui.Measure(DrillBandText(_clockRunning), style, _area.Width()).height;
  const float top = _area.top + std::max(0.0f, (_area.Height() - stripe - textHeight) * 0.5f);
  draw.Text(DrillBandText(_clockRunning), style, {_area.left, top, _area.right, top + textHeight}, theme.accentText);
}

} // namespace GameApp
