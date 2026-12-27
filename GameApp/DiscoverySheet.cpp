#include "pch.h"

#include "DiscoverySheet.h"

#include "Discovery.h"
#include "SeatText.h"
#include "StrikeReport.h"
#include "Tuning.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <utility>

namespace GameApp
{

namespace
{

using CommonLogic::BodyId;
using CommonLogic::DiscoveryReading;
using CommonLogic::DiscoveryRecord;
using CommonLogic::PlaceView;
using CommonLogic::SimDuration;
using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;

/// The records in the order the seat heard them, which is the order the sheet turns through them.
[[nodiscard]] std::vector<const DiscoveryReading*> InOrderHeard(const PlaceView& _view)
{
  std::vector<const DiscoveryReading*> heard;
  for (const DiscoveryReading& reading : _view.Discoveries())
  {
    heard.push_back(&reading);
  }
  std::ranges::stable_sort(heard, {}, [](const DiscoveryReading* _reading) { return _reading->received; });
  return heard;
}

/// The newest record made at _body.
[[nodiscard]] const DiscoveryReading* LastAt(const PlaceView& _view, BodyId _body)
{
  const DiscoveryReading* last = nullptr;
  for (const DiscoveryReading& reading : _view.Discoveries())
  {
    if (reading.report.body == _body && (last == nullptr || reading.received >= last->received))
    {
      last = &reading;
    }
  }
  return last;
}

[[nodiscard]] std::wstring Name(const SeatFeed& _feed, BodyId _body)
{
  return _body.index < _feed.system->BodyCount() ? BodyName(*_feed.system, _body) : std::wstring{};
}

[[nodiscard]] std::wstring_view SiteName(DiscoveryRecord _site) noexcept
{
  return _site == DiscoveryRecord::Mount      ? L"Dark ship"
         : _site == DiscoveryRecord::Crate    ? L"Service rack"
         : _site == DiscoveryRecord::Hull     ? L"Dark hull"
         : _site == DiscoveryRecord::Notebook ? L"The shelter"
                                              : L"The door";
}

/// What is known of a site before it is inspected.
[[nodiscard]] std::wstring_view SiteText(DiscoveryRecord _site) noexcept
{
  return _site == DiscoveryRecord::Mount   ? L"We passed this ship on approach. No lights. No answer."
         : _site == DiscoveryRecord::Crate ? L"The signal comes from here. No ship is alongside."
         : _site == DiscoveryRecord::Hull  ? L"It lies behind the landing pad, beside the empty crate. No lights. No answer."
         : _site == DiscoveryRecord::Notebook
           ? L"It was built for one. A notebook lies on the sill, inside the glass."
           : L"No watch stands here, and no chart of ours shows it. Something small drifts in front of it.";
}

/// The words that open a site, on its body's card and on the record that leads to it.
[[nodiscard]] std::wstring_view LookText(DiscoveryRecord _site) noexcept
{
  return _site == DiscoveryRecord::Mount      ? L"Look at the dark ship"
         : _site == DiscoveryRecord::Crate    ? L"Look at the service rack"
         : _site == DiscoveryRecord::Hull     ? L"Look at the dark hull"
         : _site == DiscoveryRecord::Notebook ? L"Look inside the shelter"
                                              : L"Look at the door";
}

/// The head both views share: what the sheet is of, its title, and its text. Returns where it ends.
[[nodiscard]] float ShowHead(NeuronClient::Ui& _ui, const Rect& _page, std::wstring_view _title, const std::wstring& _under,
                             std::wstring_view _text)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  TextStyle small = _ui.Body();
  small.weight = NeuronClient::FontWeight::Bold;
  small.singleLine = true;
  TextStyle head = _ui.Body();
  head.weight = NeuronClient::FontWeight::Bold;
  head.emPixels *= 1.25f;
  float y = _page.top;
  _ui.LabelLine({_page.left, y, _page.right - target - spacing, y + target}, L"THE FIRST EXPEDITION", small, theme.mutedText);
  y += target;
  y += _ui.Label({_page.left, y, _page.right, _page.bottom}, _title, head, theme.text) + spacing * 0.25f;
  y += _ui.Label({_page.left, y, _page.right, _page.bottom}, _under, _ui.Body(), theme.mutedText) + spacing;
  y += _ui.Label({_page.left, y, _page.right, _page.bottom}, _text, _ui.Body(), theme.text) + spacing;
  return y;
}

} // namespace

DiscoveryText DiscoveryTextOf(DiscoveryRecord _record) noexcept
{
  switch (_record)
  {
  case DiscoveryRecord::Mount:
    return {L"Four clean bolts", L"The dark ship is Lark. Somebody took her radio out with care.",
            L"Four bolts lie in a neat row beside an empty radio mount. The ship's log gives her call sign as Lark. Her last maintenance "
            L"entry says the radio was due for a test above Veil."};
  case DiscoveryRecord::Signal:
    return {L"A voice above Veil", L"A signal repeats above Veil. No ship is there.",
            L"A signal repeats above Veil. “Lark, radio test, one, two.” The pause after “two” is exactly eleven seconds, every time. The "
            L"signal comes from a service rack in orbit. No ship is alongside."};
  case DiscoveryRecord::Crate:
    return {L"Six empty sockets", L"The rack plays an old test. Its six radios went into one crate.",
            L"The rack plays a test it recorded long ago. All six radio sockets are empty. The loading camera shows six StarWatch radios "
            L"going into one crate. The last line on the dispatch slip reads “Marrow”."};
  case DiscoveryRecord::Pad:
    return {
      L"A crate on Marrow", L"A StarWatch crate lies open by a landing pad. It is empty.",
      L"A StarWatch crate lies open beside a cold landing pad. It has room for six radios and holds none. Its lock was cut. Behind the "
      L"pad lies a hull. No lights. No answer."};
  case DiscoveryRecord::Hull:
    return {L"Lark called first", L"The hull is Errand. She opened her lock to Lark's call sign.",
            L"The hull is Errand, stripped bare. Her log ends at the lock: “Lark hails us and asks us to open.” Lark had no radio: it came "
            L"here in the crate. Errand's own is gone too. It was cut out, not unbolted."};
  case DiscoveryRecord::Tally:
    return {L"They were counting", L"The walls of the raiders' base hold tallies of us. A course on the chart table ends at Tessaly Reach.",
            L"The walls hold tallies: what Cradle stores, how fast its help comes, at what odds it fights. They were "
            L"counting. One course is worn into the chart table. It ends at Tessaly Reach."};
  case DiscoveryRecord::Door:
    return {L"A door at Tessaly Reach", L"A door stands at Tessaly Reach, like the one we came to Valen by. No chart shows it.",
            L"A door stands off Tessaly Reach. It is old, and we did not make it. It is like the one we came to Valen by. That one has a "
            L"watch. This one has none, and no chart of ours shows it."};
  case DiscoveryRecord::Threshold:
    return {L"It stands open", L"The door at Tessaly Reach is open. Empty crates marked Cradle lead into it.",
            L"The door is open, and it leads on, away from home. Empty crates drift before it in a line, marked Cradle. The line ends at "
            L"the door. No light comes out. Nobody shut it behind them."};
  case DiscoveryRecord::Minute:
    return {L"A minute's silence", L"The station's archive is open. One date in it is marked, for an old war.",
            L"Our first research opened the station's archive. One date is marked in it, for every outpost: a minute's silence for the old "
            L"war. It does not say which war. The duty log for that day reads: “Skipped. Radio test above Veil.”"};
  case DiscoveryRecord::Drill:
    return {
      L"Drill nine", L"The Shield's desk holds the station's old drill book. One page was never used.",
      L"The Shield's desk still holds the station's drill book. Drill nine: never open to a name, ask for a voice. In the margin: “For "
      L"the ceremony only. Nobody has needed this since the war.” The crew bound for Marrow never signed for it."};
  case DiscoveryRecord::Half:
    return {L"Their half", L"The trader asked whether they had come for their half yet.",
            L"“Have they come for their half yet?” the trader asked. They took half from the station before ours, it says, and never what "
            L"kept it running. Long after the station went dark, a lamp still burned beside Marrow. We have only the trader's word."};
  case DiscoveryRecord::Shelter:
    return {L"A shelter on Splint", L"A StarWatch shelter for one stands on Splint. Its window faces Marrow.",
            L"A StarWatch shelter for one stands on Splint, its lamp burned out. The window faces the landing pad on Marrow. Nineteen days "
            L"are scratched beside it. Nobody is here. Through the glass we can see a notebook."};
  case DiscoveryRecord::Notebook:
    return {L"Read before", L"The survey officer counted what the ships took. The last page is cut out.",
            L"The first expedition's survey officer sat here and counted: each ship that set down on Marrow, and what it carried. Half a "
            L"store, every time. The last line reads: “I have read this before.” The page after it is cut out."};
  }
  return {};
}

std::optional<DiscoveryRecord> KnownSiteAt(const PlaceView& _view, CommonLogic::SystemKind _system, BodyId _body)
{
  return CommonLogic::IsValen(_system) && !_view.Outposts().empty()
           ? CommonLogic::SiteToInspect(_view, _body, _view.Outposts().front().report.body)
           : std::nullopt;
}

std::wstring DiscoveryLabel(const PlaceView& _view, CommonLogic::SystemKind _system, BodyId _body)
{
  if (const std::optional<DiscoveryRecord> site = KnownSiteAt(_view, _system, _body); site.has_value())
  {
    return std::wstring(LookText(*site));
  }
  return LastAt(_view, _body) != nullptr ? L"What we found here" : L"";
}

void AppendDiscoveryNews(std::vector<RailItem>& _items, const SeatFeed& _feed)
{
  for (const DiscoveryReading& reading : _feed.view->Discoveries())
  {
    const DiscoveryText text = DiscoveryTextOf(reading.report.record);
    RailItem item;
    item.section = RailSection::News;
    item.title = text.title;
    item.detail = text.news;
    item.at = reading.received;
    item.headline = _feed.now - reading.received < HEADLINE_FOR;
    item.jump = {RailJump::Kind::Discovery, static_cast<std::uint32_t>(reading.report.record), reading.report.body};
    _items.push_back(std::move(item));
  }
  // The dark ship of the arrival, once there is a ship to send to it.
  if (_feed.view->Outposts().empty())
  {
    return;
  }
  const CommonLogic::OutpostReport& home = _feed.view->Outposts().front().report;
  if (KnownSiteAt(*_feed.view, _feed.brief->system, home.body) == DiscoveryRecord::Mount &&
      std::ranges::any_of(home.fleet, [&](const CommonLogic::ShipReport& _ship) { return CommonLogic::CanInspectFrom(_ship, home.body); }))
  {
    RailItem item;
    item.section = RailSection::News;
    item.title = L"A dark ship near " + Name(_feed, home.body);
    item.detail = L"We passed it on approach. The survey ship can take a closer look.";
    item.jump = {RailJump::Kind::Discovery, 0, home.body};
    _items.push_back(std::move(item));
  }
}

DiscoverySheetResult DiscoverySheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const SeatFeed& _feed, const InspectOffer& _offer,
                                          SimDuration _startSinceMonday)
{
  DiscoverySheetResult result;
  if (!m_body.has_value())
  {
    return result;
  }
  const std::optional<DiscoveryRecord> site = m_record.has_value() ? std::nullopt : KnownSiteAt(*_feed.view, _feed.brief->system, *m_body);
  const DiscoveryReading* const record = site.has_value()       ? nullptr
                                         : m_record.has_value() ? _feed.view->FindDiscovery(*m_record)
                                                                : LastAt(*_feed.view, *m_body);
  if (!site.has_value() && record == nullptr)
  {
    result.close = true;
    return result;
  }
  _ui.Sheet(NeuronClient::MakeId("discovery-sheet"), _area, _ui.Colors().panel, _ui.Pixels(0.5));
  const Rect page = _area.Inflated(-_ui.Pixels(PADDING_MILLIMETERS));
  if (site.has_value())
  {
    ShowSite(_ui, page, *site, _feed, _offer, _startSinceMonday, result);
  }
  else
  {
    ShowRecord(_ui, page, *record, _feed, _startSinceMonday, result);
  }
  result.close = _ui.CloseButton(NeuronClient::MakeId("discovery-sheet-close"), page) || _ui.EscapePressed();
  return result;
}

void DiscoverySheet::ShowSite(NeuronClient::Ui& _ui, const Rect& _page, DiscoveryRecord _site, const SeatFeed& _feed,
                              const InspectOffer& _offer, SimDuration _startSinceMonday, DiscoverySheetResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const std::wstring place = Name(_feed, m_body.value_or(BodyId{}));
  float y = ShowHead(_ui, _page, SiteName(_site),
                     (_site == DiscoveryRecord::Hull || _site == DiscoveryRecord::Notebook ? L"On " : L"Near ") + place, SiteText(_site));
  const auto say = [&](const std::wstring& _text, const NeuronClient::Color& _ink)
  { y += _ui.Label({_page.left, y, _page.right, _page.bottom}, _text, _ui.Body(), _ink) + spacing; };
  if (_offer.ends.has_value())
  {
    say(L"The survey ship is at work there. It is done at " + DayClockText(*_offer.ends, _startSinceMonday) + L".", theme.text);
  }
  else if (!_offer.ship.has_value())
  {
    say(std::format(L"It takes a survey ship docked at {}.", place), theme.text);
  }
  else
  {
    const bool tooDear = _offer.propellantSpareTenths < CommonLogic::INSPECTION_PROPELLANT_TENTHS;
    say(std::format(L"The survey ship docked at {} goes over, looks and comes back. {} min · {} propellant.", place,
                    CommonLogic::INSPECTION_MINUTES, TenthsText(CommonLogic::INSPECTION_PROPELLANT_TENTHS)),
        theme.text);
    if (tooDear)
    {
      say(L"There is not that much propellant above the reserve.", theme.needs);
    }
    else
    {
      if (_ui.Button(NeuronClient::MakeId("discovery-inspect"), {_page.left, y, _page.right, y + target}, L"Inspect it",
                     NeuronClient::Emphasis::Primary))
      {
        _result.inspect = _offer.ship;
      }
      y += target + spacing;
    }
  }
  if (const std::vector<const DiscoveryReading*> heard = InOrderHeard(*_feed.view);
      !heard.empty() &&
      _ui.Button(NeuronClient::MakeId("discovery-earlier"), {_page.left, y, _page.right, y + target}, L"What we know so far"))
  {
    m_record = heard.back()->report.record;
  }
}

void DiscoverySheet::ShowRecord(NeuronClient::Ui& _ui, const Rect& _page, const DiscoveryReading& _reading, const SeatFeed& _feed,
                                SimDuration _startSinceMonday, DiscoverySheetResult& _result)
{
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const DiscoveryText text = DiscoveryTextOf(_reading.report.record);
  // Its source and both its times, as any report's (Game/Story.md, section 4, rule 3); one when they read the same.
  const std::wstring seen = DayClockText(_reading.report.observed, _startSinceMonday);
  const std::wstring heardAt = DayClockText(_reading.received, _startSinceMonday);
  std::wstring under = Name(_feed, _reading.report.body) + L" · seen " + seen;
  if (heardAt != seen)
  {
    under += L" · heard " + heardAt;
  }
  float y = ShowHead(_ui, _page, text.title, under, text.body);

  // Where it leads: a site still to inspect, or a place to look at. It sends nothing by itself.
  struct Lead
  {
    std::wstring text;
    BodyId body;
    bool opens = false; // the site at the body, rather than the body on the map
  };
  const auto show = [&](DiscoveryRecord _next, std::string_view _place) -> std::optional<Lead>
  {
    const std::optional<BodyId> body = _feed.system->FindBody(_place);
    return body.has_value() && _feed.view->FindDiscovery(_next) == nullptr ? std::optional{Lead{L"Show " + Name(_feed, *body), *body}}
                                                                           : std::nullopt;
  };
  const auto lead = [&]() -> std::optional<Lead>
  {
    switch (_reading.report.record)
    {
    case DiscoveryRecord::Mount:
    case DiscoveryRecord::Minute:
      return show(DiscoveryRecord::Signal, "Veil");
    case DiscoveryRecord::Crate:
    case DiscoveryRecord::Drill:
      return show(DiscoveryRecord::Pad, "Marrow");
    case DiscoveryRecord::Tally:
      return show(DiscoveryRecord::Door, "Tessaly Reach");
    case DiscoveryRecord::Half:
      return show(DiscoveryRecord::Shelter, "Splint"); // once Splint is on the map (D248)
    case DiscoveryRecord::Signal:
    case DiscoveryRecord::Pad:
    case DiscoveryRecord::Door:
    case DiscoveryRecord::Shelter:
      if (const std::optional<DiscoveryRecord> site = KnownSiteAt(*_feed.view, _feed.brief->system, _reading.report.body); site.has_value())
      {
        return Lead{std::wstring(LookText(*site)), _reading.report.body, true};
      }
      break;
    case DiscoveryRecord::Hull:
    case DiscoveryRecord::Notebook:
      // Somebody answers in the expedition's names. Once a raid is traced and its source is on the map, the
      // seat knows from where.
      if (const auto sources = _feed.view->RaidSources(); !sources.empty() && sources.back().report.body.index < _feed.system->BodyCount())
      {
        return Lead{L"Show where the raiders fly from", sources.back().report.body};
      }
      break;
    case DiscoveryRecord::Threshold:
      break;
    }
    return std::nullopt;
  }();
  if (lead.has_value())
  {
    if (_ui.Button(NeuronClient::MakeId("discovery-lead"), {_page.left, y, _page.right, y + target}, lead->text,
                   NeuronClient::Emphasis::Primary))
    {
      if (lead->opens)
      {
        Open(lead->body);
      }
      else
      {
        _result.show = lead->body;
      }
    }
    y += target + spacing;
  }

  const std::vector<const DiscoveryReading*> heard = InOrderHeard(*_feed.view);
  const auto here = std::ranges::find(heard, _reading.report.record, [](const DiscoveryReading* _held) { return _held->report.record; });
  const float half = (_page.Width() - spacing) * 0.5f;
  if (here != heard.begin() &&
      _ui.Button(NeuronClient::MakeId("discovery-before"), {_page.left, y, _page.left + half, y + target}, L"‹ Earlier"))
  {
    OpenRecord((*std::prev(here))->report.body, (*std::prev(here))->report.record);
  }
  if (std::next(here) != heard.end() &&
      _ui.Button(NeuronClient::MakeId("discovery-after"), {_page.right - half, y, _page.right, y + target}, L"Later ›"))
  {
    OpenRecord((*std::next(here))->report.body, (*std::next(here))->report.record);
  }
}

} // namespace GameApp
