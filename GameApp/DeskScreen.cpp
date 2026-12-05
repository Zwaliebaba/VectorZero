#include "pch.h"

#include "DeskScreen.h"

#include "Catalogue.h"
#include "Ledger.h"
#include "OperationPlan.h"
#include "Order.h"
#include "SeatReading.h"
#include "SeatText.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace GameApp
{

namespace
{

/// Below this width a ledger's four columns are drawn as one line each.
constexpr double LEDGER_COLUMNS_MILLIMETERS = 150.0;
constexpr double BACK_BUTTON_MILLIMETERS = 30.0;

/// The ledger's columns, as shares of its width: there, here, what, and the mark.
constexpr std::array<float, 4> LEDGER_COLUMN_SHARES = {0.16f, 0.16f, 0.38f, 0.30f};

[[nodiscard]] std::wstring OperationLine(const CommonLogic::MotionLine& _line, const SeatFeed& _feed)
{
  const CommonLogic::OrderRecord* record = _feed.view->FindOrder(_line.item.operation);
  std::wstring what = std::format(L"operation {}", _line.item.operation);
  if (record != nullptr)
  {
    what = std::format(L"{}: {} {}", Capitalized(RecipientName(*_feed.brief, record->order.recipient)),
                       AimName(record->order.operation.aim), BodyName(*_feed.system, record->order.operation.target));
  }
  std::wstring next = L"no report expected";
  if (record != nullptr && _line.item.due.has_value())
  {
    const CommonLogic::Expectation* mark = record->NextExpected();
    next =
      std::format(L"word it {} due {}", mark != nullptr ? MomentName(mark->moment) : L"reports", ClockText(*_line.item.due, _feed.now));
  }
  return std::format(L"In motion · {} — {}{}", what, next, _line.overdue ? L" · OVERDUE" : L"");
}

[[nodiscard]] const CommonLogic::SituationReading* ReadingAt(const SeatFeed& _feed, std::size_t _index) noexcept
{
  const std::span<const CommonLogic::SituationReading> readings = _feed.view->Situations();
  return _index < readings.size() ? &readings[_index] : nullptr;
}

[[nodiscard]] std::wstring RegionName(const SeatFeed& _feed, CommonLogic::PlaceId _region)
{
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, _region);
  return region != nullptr ? Widen(region->name) : std::format(L"region {}", _region.index);
}

[[nodiscard]] std::wstring ReportKindText(CommonLogic::RegionReportKind _kind)
{
  switch (_kind)
  {
  case CommonLogic::RegionReportKind::DoctrineApplied:
    return L"doctrine answered";
  case CommonLogic::RegionReportKind::AnsweredByOrder:
    return L"your order answered";
  case CommonLogic::RegionReportKind::AnswerSent:
    return L"your answer is on its way";
  case CommonLogic::RegionReportKind::ShortWindow:
    return L"too short a window: doctrine's, keep or change";
  case CommonLogic::RegionReportKind::TooLate:
    return L"no order can land in time: doctrine's, keep or change";
  case CommonLogic::RegionReportKind::EndedUnanswered:
    return L"ended unanswered";
  case CommonLogic::RegionReportKind::LastTransmission:
    return L"last transmission";
  case CommonLogic::RegionReportKind::NoSiegeHeard:
    return L"Watch: no siege heard";
  }
  return {};
}

/// A report of a region's line, as a button names it.
[[nodiscard]] std::wstring ReportTitle(const CommonLogic::RegionReport& _report, const SeatFeed& _feed)
{
  if (_report.kind == CommonLogic::RegionReportKind::LastTransmission)
  {
    const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
    if (_report.reading < last.size())
    {
      return std::format(L"{}: last transmission", BodyName(*_feed.system, last[_report.reading].transmission.settlement));
    }
    return L"A last transmission";
  }
  const CommonLogic::SituationReading* reading = ReadingAt(_feed, _report.reading);
  if (reading == nullptr)
  {
    return ReportKindText(_report.kind);
  }
  const CommonLogic::Situation& situation = reading->report.situation;
  return std::format(L"{} at {}: {}", Capitalized(std::wstring(SituationName(situation.about.kind))),
                     SubjectText(*_feed.system, situation.about), ReportKindText(_report.kind));
}

/// The settlement kind that sets the clock of a situation about a settlement of _region.
[[nodiscard]] CommonLogic::SettlementKind KindOf(const CommonLogic::BriefRegion& _region, const CommonLogic::SituationSubject& _subject)
{
  for (const CommonLogic::BriefSettlement& settlement : _region.settlements)
  {
    if (settlement.body.index == _subject.subject)
    {
      return settlement.kind;
    }
  }
  return CommonLogic::SettlementKind::Outpost;
}

/// The rows of a ledger, as four columns or, when narrow, one line each. Returns the bottom.
float DrawLedger(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, float _top, const std::vector<LedgerRowText>& _rows)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const NeuronClient::TextStyle body = _ui.Body();
  if (_area.Width() < _ui.Pixels(LEDGER_COLUMNS_MILLIMETERS))
  {
    for (const LedgerRowText& row : _rows)
    {
      std::wstring line = row.there.empty() ? row.here : std::format(L"{} there · {} here", row.there, row.here);
      line += L" — ";
      line += row.what;
      if (!row.mark.empty())
      {
        line += L" — ";
        line += row.mark;
      }
      _top += _ui.Label({_area.left, _top, _area.right, _area.bottom}, line, body, theme.text) + spacing * 0.5f;
    }
    return _top;
  }

  std::array<float, LEDGER_COLUMN_SHARES.size() + 1> edges{};
  edges[0] = _area.left;
  for (std::size_t column = 0; column < LEDGER_COLUMN_SHARES.size(); ++column)
  {
    edges[column + 1] = edges[column] + _area.Width() * LEDGER_COLUMN_SHARES[column];
  }
  const auto cell = [&](std::size_t _column, float _rowTop, std::wstring_view _text, NeuronClient::Color _color)
  { return _ui.Label({edges[_column], _rowTop, edges[_column + 1] - spacing, _area.bottom}, _text, body, _color); };

  NeuronClient::TextStyle heading = body;
  heading.weight = NeuronClient::FontWeight::Bold;
  float headerHeight = 0.0f;
  const std::array<std::wstring_view, 4> headers = {L"There", L"Here", L"", L""};
  for (std::size_t column = 0; column < headers.size(); ++column)
  {
    headerHeight = std::max(
      headerHeight, _ui.Label({edges[column], _top, edges[column + 1] - spacing, _area.bottom}, headers[column], heading, theme.mutedText));
  }
  _top += headerHeight + spacing * 0.5f;
  for (const LedgerRowText& row : _rows)
  {
    float height = cell(0, _top, row.there, theme.text);
    height = std::max(height, cell(1, _top, row.here, theme.text));
    height = std::max(height, cell(2, _top, row.what, theme.text));
    height = std::max(height, cell(3, _top, row.mark, row.mark == L"known" ? theme.mutedText : theme.text));
    _top += height + spacing * 0.5f;
  }
  return _top;
}

} // namespace

std::vector<std::wstring> DeskScreen::Lines(const CommonLogic::Desk& _desk, const SeatFeed& _feed)
{
  std::vector<std::wstring> lines;
  lines.reserve(_desk.entries.size());
  for (const CommonLogic::DeskEntry& entry : _desk.entries)
  {
    if (const auto* motion = std::get_if<CommonLogic::MotionLine>(&entry); motion != nullptr)
    {
      lines.push_back(OperationLine(*motion, _feed));
    }
    else if (const auto* decision = std::get_if<CommonLogic::DecisionLine>(&entry); decision != nullptr)
    {
      const CommonLogic::SituationReading* reading = ReadingAt(_feed, decision->reading);
      const std::wstring about = reading != nullptr ? std::format(L"{} at {}", SituationName(reading->report.situation.about.kind),
                                                                  SubjectText(*_feed.system, reading->report.situation.about))
                                                    : std::wstring(L"a situation");
      const std::wstring when = decision->leaveBy.has_value()
                                  ? std::format(L"an order must leave by {}", ClockText(*decision->leaveBy, _feed.now))
                                  : std::format(L"an order sent now lands {}", ClockText(decision->lands, _feed.now));
      lines.push_back(std::format(L"Decide · {}: {} — {}", Capitalized(RegionName(_feed, decision->region)), about, when));
    }
    else if (const auto* region = std::get_if<CommonLogic::RegionLine>(&entry); region != nullptr)
    {
      const std::size_t full = static_cast<std::size_t>(
        std::ranges::count_if(region->reports, [](const CommonLogic::RegionReport& _report) { return _report.OpensInFull(); }));
      lines.push_back(std::format(L"Handled by doctrine · {}: {} report{}{}", Capitalized(RegionName(_feed, region->region)),
                                  region->reports.size(), region->reports.size() == 1 ? L"" : L"s",
                                  full > 0 ? std::format(L", {} to read in full", full) : std::wstring()));
    }
    else if (const auto* opportunity = std::get_if<CommonLogic::OpportunityLine>(&entry); opportunity != nullptr)
    {
      lines.push_back(std::format(L"Optional · operation {}, already filled in", opportunity->opportunity.operation));
    }
  }
  return lines;
}

DeskScreen::EntryKey DeskScreen::KeyOf(const CommonLogic::DeskEntry& _entry) noexcept
{
  EntryKey key;
  key.group = CommonLogic::GroupOf(_entry);
  if (const auto* motion = std::get_if<CommonLogic::MotionLine>(&_entry); motion != nullptr)
  {
    key.first = motion->item.operation;
  }
  else if (const auto* decision = std::get_if<CommonLogic::DecisionLine>(&_entry); decision != nullptr)
  {
    key.first = decision->region.index;
    key.second = decision->situation;
  }
  else if (const auto* region = std::get_if<CommonLogic::RegionLine>(&_entry); region != nullptr)
  {
    key.first = region->region.index;
  }
  else if (const auto* opportunity = std::get_if<CommonLogic::OpportunityLine>(&_entry); opportunity != nullptr)
  {
    key.first = opportunity->opportunity.operation;
  }
  return key;
}

DeskResult DeskScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders)
{
  DeskResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  if (!_feed.Ready())
  {
    _ui.Label(_area, L"The seat has nothing to read yet.", _ui.Body(), theme.mutedText);
    return result;
  }

  const CommonLogic::Desk desk = ReadSeatDesk(_feed);
  const std::vector<std::wstring> lines = Lines(desk, _feed);

  // The opened entry, wherever it stands on the desk now.
  std::optional<std::size_t> open;
  if (m_open.has_value())
  {
    for (std::size_t index = 0; index < desk.entries.size(); ++index)
    {
      if (KeyOf(desk.entries[index]) == *m_open)
      {
        open = index;
      }
    }
  }
  m_list.selected = open;

  // The line that ends the desk.
  const std::wstring footer = desk.nothingNeedsYouBefore.has_value()
                                ? std::format(L"Nothing known needs you before {}.", ClockText(*desk.nothingNeedsYouBefore, _feed.now))
                                : std::wstring(L"Nothing known needs you.");
  const float footerHeight = _ui.Measure(footer, _ui.Body(), _area.Width()).height;
  const NeuronClient::Rect content = {_area.left, _area.top, _area.right, _area.bottom - footerHeight - spacing};
  _ui.Label({_area.left, content.bottom + spacing, _area.right, _area.bottom}, footer, _ui.Body(), theme.text);

  const auto choose = [&](std::optional<std::size_t> _chosen)
  {
    if (_chosen.has_value() && *_chosen < desk.entries.size())
    {
      const EntryKey key = KeyOf(desk.entries[*_chosen]);
      if (!m_open.has_value() || !(*m_open == key))
      {
        m_report = 0;
        m_status.clear();
      }
      m_open = key;
      open = _chosen;
      result.entryOpened = true;
      return true;
    }
    return false;
  };

  if (_ui.Class() == NeuronClient::SizeClass::OneColumn)
  {
    if (m_entryShown && open.has_value())
    {
      ShowEntry(_ui, content, desk.entries[*open], _feed, _orders, true, result);
      if (_ui.EscapePressed())
      {
        m_entryShown = false;
      }
      return result;
    }
    m_entryShown = false;
    if (choose(_ui.PagedList(NeuronClient::MakeId("desk"), content, lines, m_list)))
    {
      m_entryShown = true;
    }
    return result;
  }

  // Two or three panes: the desk beside its opened entry.
  const std::vector<NeuronClient::Rect> panes = NeuronClient::Columns(content, NeuronClient::PaneCount(_ui.Class()), spacing * 2.0f);
  static_cast<void>(choose(_ui.PagedList(NeuronClient::MakeId("desk"), panes.front(), lines, m_list)));
  const NeuronClient::Rect entryArea = {panes[1].left, content.top, content.right, content.bottom};
  if (open.has_value())
  {
    ShowEntry(_ui, entryArea, desk.entries[*open], _feed, _orders, false, result);
    if (_ui.EscapePressed())
    {
      m_open.reset();
    }
  }
  else
  {
    _ui.Panel(entryArea);
    _ui.Label(entryArea.Inflated(-spacing), desk.entries.empty() ? L"The desk is empty." : L"Choose a line of the desk.", _ui.Body(),
              theme.mutedText);
  }
  return result;
}

void DeskScreen::ShowEntry(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const CommonLogic::DeskEntry& _entry,
                           const SeatFeed& _feed, const SeatOrders& _orders, bool _withBack, DeskResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  _ui.Panel(_area);
  const NeuronClient::Rect inside = _area.Inflated(-spacing);
  float top = inside.top;

  if (_withBack)
  {
    const NeuronClient::Rect back = {inside.left, top, std::min(inside.right, inside.left + _ui.Pixels(BACK_BUTTON_MILLIMETERS)),
                                     top + target};
    if (_ui.Button(NeuronClient::MakeId("desk-back"), back, L"← Desk"))
    {
      m_entryShown = false;
    }
    top = back.bottom + spacing;
  }

  if (const auto* motion = std::get_if<CommonLogic::MotionLine>(&_entry); motion != nullptr)
  {
    top += _ui.Label({inside.left, top, inside.right, inside.bottom}, OperationLine(*motion, _feed), _ui.Heading(), theme.text) + spacing;
    const CommonLogic::OrderRecord* record = _feed.view->FindOrder(motion->item.operation);
    if (record == nullptr)
    {
      return;
    }
    top += _ui.Label({inside.left, top, inside.right, inside.bottom},
                     std::format(L"Sent {} at {}, by {}.", ClockText(record->order.sent, _feed.now),
                                 ThrustText(record->order.operation.thrustMilliG), EndName(record->order.operation.end)),
                     _ui.Body(), theme.mutedText) +
           spacing;
    for (const CommonLogic::Expectation& mark : record->expected)
    {
      std::wstring state = L"expected";
      if (mark.heard.has_value())
      {
        state = std::format(L"heard {}{}", ClockText(*mark.heard, _feed.now), mark.failed ? L": it could not be done" : L"");
      }
      else if (mark.due < _feed.now)
      {
        state = L"OVERDUE";
      }
      top += _ui.Label({inside.left, top, inside.right, inside.bottom},
                       std::format(L"It {}: there {}, word due here {} — {}", MomentName(mark.moment), ClockText(mark.at, _feed.now),
                                   ClockText(mark.due, _feed.now), state),
                       _ui.Body(), theme.text) +
             spacing * 0.5f;
    }
    if (const std::optional<CommonLogic::Overdue> overdue = record->OverdueAt(_feed.now); overdue.has_value())
    {
      top += spacing;
      _ui.Label({inside.left, top, inside.right, inside.bottom},
                std::format(L"Overdue: no word since {}.", ClockText(overdue->noWordSince, _feed.now)), _ui.Body(), theme.text);
    }
    return;
  }

  if (const auto* decision = std::get_if<CommonLogic::DecisionLine>(&_entry); decision != nullptr)
  {
    if (const CommonLogic::SituationReading* reading = ReadingAt(_feed, decision->reading); reading != nullptr)
    {
      static_cast<void>(ShowReport(_ui, inside, top, *reading, true, _feed, _orders, _result));
    }
    return;
  }

  if (const auto* region = std::get_if<CommonLogic::RegionLine>(&_entry); region != nullptr)
  {
    top += _ui.Label({inside.left, top, inside.right, inside.bottom},
                     std::format(L"{}: handled by doctrine", Capitalized(RegionName(_feed, region->region))), _ui.Heading(), theme.text) +
           spacing;
    if (region->reports.empty())
    {
      _ui.Label({inside.left, top, inside.right, inside.bottom}, L"No reports.", _ui.Body(), theme.mutedText);
      return;
    }
    // A button for each report; the one chosen opens below them.
    m_report = std::min(m_report, region->reports.size() - 1);
    for (std::size_t index = 0; index < region->reports.size(); ++index)
    {
      const std::wstring title = std::format(L"{}{}", index == m_report ? L"▸ " : L"", ReportTitle(region->reports[index], _feed));
      if (_ui.Button(NeuronClient::MakeId("desk-report", index), {inside.left, top, inside.right, top + target}, title))
      {
        m_report = index;
        m_status.clear();
      }
      top += target + spacing * 0.5f;
    }
    top += spacing;
    const CommonLogic::RegionReport& report = region->reports[m_report];
    if (report.kind == CommonLogic::RegionReportKind::LastTransmission)
    {
      const std::span<const CommonLogic::LastTransmissionReading> last = _feed.view->LastTransmissions();
      if (report.reading < last.size())
      {
        const CommonLogic::LastTransmission& transmission = last[report.reading].transmission;
        const std::wstring text = std::format(
          L"{} {} at {}, heard {}: {} points came; {} materials and {} propellant were taken; {} points of the garrison were lost.",
          BodyName(*_feed.system, transmission.settlement),
          transmission.plundered ? L"was plundered" : (transmission.scuttled ? L"was scuttled" : L"fell"),
          ClockText(transmission.fell, _feed.now), ClockText(last[report.reading].received, _feed.now), transmission.attackerPoints,
          TenthsText(transmission.materialsTakenTenths), TenthsText(transmission.propellantTakenTenths), transmission.garrisonLostPoints);
        _ui.Label({inside.left, top, inside.right, inside.bottom}, text, _ui.Body(), theme.text);
      }
      return;
    }
    if (const CommonLogic::SituationReading* reading = ReadingAt(_feed, report.reading); reading != nullptr)
    {
      static_cast<void>(ShowReport(_ui, inside, top, *reading, false, _feed, _orders, _result));
    }
    return;
  }

  if (const auto* opportunity = std::get_if<CommonLogic::OpportunityLine>(&_entry); opportunity != nullptr)
  {
    _ui.Label({inside.left, top, inside.right, inside.bottom},
              std::format(L"Operation {} is filled in and waits for you to send it.", opportunity->opportunity.operation), _ui.Body(),
              theme.text);
  }
}

float DeskScreen::ShowReport(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, float _top,
                             const CommonLogic::SituationReading& _reading, bool _decide, const SeatFeed& _feed, const SeatOrders& _orders,
                             DeskResult& _result)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const CommonLogic::Situation& situation = _reading.report.situation;
  const CommonLogic::BriefRegion* region = FindRegion(*_feed.brief, _reading.report.region);
  if (region == nullptr)
  {
    return _top;
  }
  const std::wstring subject = SubjectText(*_feed.system, situation.about);
  _top += _ui.Label({_area.left, _top, _area.right, _area.bottom},
                    std::format(L"{}: {} at {}", Capitalized(Widen(region->name)), SituationName(situation.about.kind), subject),
                    _ui.Heading(), theme.text) +
          spacing;

  // The ledger (MvpPlan 3.5).
  CommonLogic::LedgerInputs inputs;
  inputs.now = _feed.now;
  inputs.link = _feed.LinkTo(*region);
  inputs.settlementKind = KindOf(*region, situation.about);
  const CommonLogic::Ledger ledger = CommonLogic::ReadLedger(*_feed.view, _reading, *_feed.system, inputs);
  _top = DrawLedger(_ui, _area, _top, LedgerText(ledger, _feed.now, subject)) + spacing;

  // The answers. On the desk's second group the order answers the situation; on the third, doctrine
  // already has it, and the answers keep or change the standing answer.
  const KnownDoctrine known = KnownDoctrineOf(*region, *_feed.view);
  const CommonLogic::Response standing = known.doctrine.AnswerTo(situation.about.kind);
  _top += _ui.Label({_area.left, _top, _area.right, _area.bottom},
                    _decide ? std::format(L"Answer now (the standing answer is {}):", ResponseName(standing))
                            : std::format(L"Keep or change the standing answer, now {}:", ResponseName(standing)),
                    _ui.Body(), theme.mutedText) +
          spacing * 0.5f;
  const std::array<CommonLogic::Response, CommonLogic::RESPONSES_PER_SITUATION> responses = CommonLogic::ResponsesTo(situation.about.kind);
  const bool wide = _area.Width() >= _ui.Pixels(LEDGER_COLUMNS_MILLIMETERS);
  const float buttonWidth = wide ? (_area.Width() - spacing * 2.0f) / 3.0f : _area.Width();
  std::optional<CommonLogic::Response> chosen;
  for (std::size_t index = 0; index < responses.size(); ++index)
  {
    const float left = wide ? _area.left + static_cast<float>(index) * (buttonWidth + spacing) : _area.left;
    const std::wstring label = Capitalized(std::wstring(ResponseName(responses[index])));
    if (_ui.Button(NeuronClient::MakeId(_decide ? "desk-answer" : "desk-standing", index), {left, _top, left + buttonWidth, _top + target},
                   label))
    {
      chosen = responses[index];
    }
    if (!wide)
    {
      _top += target + spacing * 0.5f;
    }
  }
  if (wide)
  {
    _top += target + spacing;
  }
  if (_decide)
  {
    static_cast<void>(_ui.Toggle(NeuronClient::MakeId("desk-make-standing"), {_area.left, _top, _area.right, _top + target},
                                 L"Make standing for this region", m_makeStanding));
    _top += target + spacing;
  }

  if (chosen.has_value())
  {
    CommonLogic::OrderRequest request;
    request.recipient = region->region;
    request.response = *chosen;
    request.premise = situation.about;
    request.kind = _decide ? CommonLogic::OrderKind::Answer : CommonLogic::OrderKind::SetStandingAnswer;
    const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(request);
    if (_orders.Submit(request).has_value())
    {
      ++_result.ordersSent;
      m_status = moments.has_value() ? std::format(L"Sent: {} lands there {}, and its result can be known here {}.", ResponseName(*chosen),
                                                   ClockText(moments->lands, _feed.now), ClockText(moments->resultKnown, _feed.now))
                                     : std::wstring(L"Sent.");
    }
    else
    {
      m_status = L"The order could not be sent.";
    }
    if (_decide && m_makeStanding)
    {
      request.kind = CommonLogic::OrderKind::SetStandingAnswer;
      if (_orders.Submit(request).has_value())
      {
        ++_result.ordersSent;
        m_status += L" It is made standing for the region.";
      }
    }
  }
  if (!m_status.empty())
  {
    _top += _ui.Label({_area.left, _top, _area.right, _area.bottom}, m_status, _ui.Body(), theme.text) + spacing;
  }
  return _top;
}

} // namespace GameApp
