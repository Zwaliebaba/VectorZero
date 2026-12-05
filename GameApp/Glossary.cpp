#include "pch.h"

#include "Glossary.h"

#include <algorithm>
#include <array>
#include <cwctype>
#include <format>
#include <string>
#include <vector>

namespace GameApp
{

namespace
{

/// Interface.md 2.1, word for word, with the five terms 10.3 adds from GameDesign.md's glossary.
constexpr std::array<GlossaryEntry, 58> ENTRIES = {{
  {L"standing orders",
   L"What your commanders do when no order from you can reach them in time. You set them in advance, one per kind of situation, for each "
   L"region.",
   L"doctrine"},
  {L"standing order", L"One of a region's standing orders: what it does in one kind of situation.", L"standing answer"},
  {L"the default", L"What a region does if you never set a standing order. It is the safest answer the rules know.",
   L"the governor's default"},
  {L"Briefing", L"Your first page: what needs you, what is moving, and what was handled for you.", L"desk"},
  {L"Needs you", L"A situation an order from you can still reach, with time to think.", L"Decide (desk group)"},
  {L"Yours to change",
   L"Standing orders will handle this, because it came up too fast to wait for you; a change you send now still arrives in time.",
   L"a short window still in reach"},
  {L"In motion", L"Operations and orders you sent that have not yet reported back.", L"In motion"},
  {L"Handled for you", L"What standing orders did, and what you could no longer reach in time.", L"Handled by doctrine"},
  {L"Worth a look", L"Something you may do, already filled in.", L"Optional (opportunities)"},
  {L"What's coming", L"Everything you expect to hear, and everything due to happen, in time order.", L"Expected, and the timeline"},
  {L"Done for now", L"Ends this visit and tells you when the next news is due.", L"End visit"},
  {L"standing orders act", L"The moment the commander there stops waiting for you and does what the standing order says.", L"act-by"},
  {L"change by, decide by", L"The last moment an order can leave you and still arrive before standing orders act.", L"leave-by"},
  {L"arrives there", L"When your order reaches the place it is for.", L"lands"},
  {L"confirmed", L"When word that your order arrived reaches you.", L"acknowledged"},
  {L"you hear the result", L"The earliest you can know what your order did.", L"result known"},
  {L"there, here", L"\"There\" is the clock where it happens; \"here\" is when the news reaches you.", L"there, here"},
  {L"old news", L"Everything you see is as old as the light that carried it. The further away, the older.", L"old light"},
  {L"where you are", L"You are in one place, a settlement or a ship. Every delay is measured from there.", L"seat of command"},
  {L"fight only at …", L"How far outnumbered a region's forces may be and still fight. Worse than this, they refuse battle.",
   L"accepted odds"},
  {L"even odds or better", L"Fight only if not outnumbered.", L"evens"},
  {L"up to 3 to 2 against", L"Fight when outnumbered by up to half again.", L"3:2"},
  {L"up to 2 to 1 against", L"Fight when outnumbered by up to twice.", L"2:1"},
  {L"at any odds", L"Always fight.", L"any"},
  {L"Unknown ships heading for …", L"Ships nobody has identified could reach one of your places within a day.", L"unknown contact inbound"},
  {L"… under siege", L"Raiders are at the place and its clock is running.", L"settlement under assault"},
  {L"Help for …", L"Whether the region's reserve goes to a threatened place, and when.", L"settlement threatened"},
  {L"… in danger", L"Something is waiting in the approach your convoy is about to enter.", L"convoy threatened"},
  {L"the … – … convoy",
   L"A convoy is named by its route, from where it loaded to where it is bound; where two share a route, by when it left as well. Its "
   L"two ends are the bodies it loads at and is bound for, not their regions.",
   L"convoy"},
  {L"… running low on …", L"A store will run dry within 10 days.", L"supply low"},
  {L"raise the alert", L"Freighters stay in port and the guard stays home; the place makes a quarter less until it is over.", L"stand to"},
  {L"scout them", L"One ship flies past them without stopping and reports who they are and how strong.", L"shadow"},
  {L"meet them outside", L"The guard goes out and fights them on their way in, if the odds allow.", L"cover the approach"},
  {L"hold out", L"The place waits for help.", L"hold"},
  {L"evacuate and burn the stores", L"In the siege's last six hours, everyone leaves and the stores are destroyed.",
   L"evacuate and scuttle"},
  {L"pay them to leave", L"Raiders only. They take the payment and go.", L"buy them off"},
  {L"send help once the siege starts", L"The reserve leaves when a siege begins, so a feint cannot draw it off.",
   L"relieve when the clock starts"},
  {L"send help at once", L"The reserve leaves as soon as the ships are seen.", L"relieve at once"},
  {L"keep help at home", L"The reserve moves only on your order.", L"stay (relief)"},
  {L"keep going", L"The convoy arrives as planned.", L"press on"},
  {L"wait outside a day", L"The convoy holds back and arrives up to a day late.", L"stand off"},
  {L"turn back", L"The convoy flies home with its cargo.", L"turn back"},
  {L"ration", L"Use and output are halved until the next delivery.", L"ration"},
  {L"rush a delivery", L"The nearest region with stock sends its spare freighter fast.", L"emergency run"},
  {L"buy from the trader", L"The trader sells propellant for materials, delivered at its next call.", L"buy (supply)"},
  {L"in sight", L"Seen now, burning; its course is known.", L"Held"},
  {L"dark, course known", L"Its drive is off where a sensor would have seen it burn, so it is still on its line.", L"On rails"},
  {L"dark, area known", L"Its drive is off; it is somewhere inside the circle drawn.", L"Bounded"},
  {L"lost", L"Out of all sensor cover since the time shown.", L"Lost"},
  {L"not yet confirmed", L"An order to it should have arrived, and you have not heard that it did.", L"presumed"},
  {L"holds without you", L"It can hold out until help arrives without an order from you.", L"holds without you"},
  {L"help can reach it", L"Help needs this long, counting the news reaching you and your order going back.", L"in reach: help"},
  {L"on its own", L"Help cannot arrive before it could fall.", L"cannot be relieved"},
  {L"ships, contact", L"Something seen that is not yours.", L"contact"},
  {L"strength … to …", L"What is seen of a burning force is its size times its thrust, so its strength is known within a point either way.",
   L"strength"},
  {L"4X",
   L"A strategy genre named for its four activities: explore, expand, exploit, exterminate. The player grows an empire from a single "
   L"settlement.",
   L"4X"},
  {L"AU", L"Astronomical unit, the distance from the Sun to the Earth, about 150 million km.", L"AU"},
  {L"g",
   L"The acceleration of gravity at the Earth's surface, 9.81 m/s². A ship thrusting at 1 g gains about 35 km/h of speed every second.",
   L"g"},
}};

/// The glossary also names light-minutes and propellant (10.3); they join the sorted list.
constexpr std::array<GlossaryEntry, 2> MORE = {{
  {L"light-minute",
   L"The distance light travels in a minute. A station four light-hours away hears a message four hours after it was sent.",
   L"light-minute"},
  {L"propellant", L"Comes from ice and is spent on industry, on the upkeep of forces and on flight.", L"propellant"},
}};

[[nodiscard]] std::wstring Folded(std::wstring_view _text)
{
  std::wstring folded;
  folded.reserve(_text.size());
  for (const wchar_t character : _text)
  {
    if (character != L'…' && character != L' ' && character != L'\'')
    {
      folded.push_back(static_cast<wchar_t>(std::towlower(static_cast<wint_t>(character))));
    }
  }
  return folded;
}

constexpr double POPOVER_MILLIMETERS = 70.0;
constexpr double BACK_MILLIMETERS = 30.0;

} // namespace

std::span<const GlossaryEntry> GlossaryEntries()
{
  static const std::vector<GlossaryEntry> SORTED = []
  {
    std::vector<GlossaryEntry> sorted(ENTRIES.begin(), ENTRIES.end());
    sorted.insert(sorted.end(), MORE.begin(), MORE.end());
    std::ranges::stable_sort(sorted, {}, [](const GlossaryEntry& _entry) { return Folded(_entry.name); });
    return sorted;
  }();
  return SORTED;
}

const GlossaryEntry* FindTerm(std::wstring_view _name)
{
  const std::wstring wanted = Folded(_name);
  for (const GlossaryEntry& entry : GlossaryEntries())
  {
    if (Folded(entry.name) == wanted)
    {
      return &entry;
    }
  }
  return nullptr;
}

bool Explain(NeuronClient::Ui& _ui, NeuronClient::WidgetId _id, const NeuronClient::Rect& _visual, std::wstring_view _term)
{
  const GlossaryEntry* entry = FindTerm(_term);
  if (entry == nullptr)
  {
    return false;
  }
  const NeuronClient::WidgetId popover = NeuronClient::ChildId(_id, 1);
  if (_ui.Button(_id, _visual, L"?", NeuronClient::Emphasis::Quiet))
  {
    _ui.OpenPopover(popover);
  }
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float width = std::min(_ui.Pixels(POPOVER_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
  NeuronClient::TextStyle bold = _ui.Body();
  bold.weight = NeuronClient::FontWeight::Bold;
  const std::wstring name(entry->name);
  const std::wstring design = std::format(L"In the design: {}", entry->design);
  const float height = _ui.Measure(name, bold, width).height + _ui.Measure(entry->explainer, _ui.Body(), width).height +
                       _ui.Measure(design, _ui.Body(), width).height + spacing * 1.5f + _ui.TargetPixels();
  bool glossary = false;
  _ui.Popover(popover, _visual, {width, height},
              [&](NeuronClient::Ui& _inner, const NeuronClient::Rect& _area)
              {
                float top = _area.top;
                top += _inner.Label({_area.left, top, _area.right, _area.bottom}, name, bold, theme.text);
                top +=
                  _inner.Label({_area.left, top, _area.right, _area.bottom}, entry->explainer, _inner.Body(), theme.text) + spacing * 0.5f;
                top += _inner.Label({_area.left, top, _area.right, _area.bottom}, design, _inner.Body(), theme.mutedText) + spacing;
                const NeuronClient::Rect link = {_area.left, top, std::min(_area.right, _area.left + _inner.Pixels(BACK_MILLIMETERS)),
                                                 top + _inner.TargetPixels()};
                if (_inner.Button(NeuronClient::ChildId(_id, 2), link, L"Glossary ›", NeuronClient::Emphasis::Quiet))
                {
                  glossary = true;
                  _inner.ClosePopover();
                }
              });
  return glossary;
}

bool GlossaryPage::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area)
{
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  bool leave = _ui.EscapePressed();
  const NeuronClient::Rect back = {_area.left, _area.top, std::min(_area.right, _area.left + _ui.Pixels(BACK_MILLIMETERS)),
                                   _area.top + target};
  if (_ui.Button(NeuronClient::MakeId("glossary-back"), back, L"‹ Back", NeuronClient::Emphasis::Quiet))
  {
    leave = true;
  }
  float top = back.bottom + spacing;
  top += _ui.Label({_area.left, top, _area.right, _area.bottom}, L"Glossary", _ui.Heading(), _ui.Colors().text) + spacing;
  std::vector<std::wstring> rows;
  for (const GlossaryEntry& entry : GlossaryEntries())
  {
    rows.push_back(std::format(L"{} — {} In the design: {}.", entry.name, entry.explainer, entry.design));
  }
  static_cast<void>(_ui.PagedList(NeuronClient::MakeId("glossary"), {_area.left, top, _area.right, _area.bottom}, rows, m_list));
  return leave;
}

} // namespace GameApp
