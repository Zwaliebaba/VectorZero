#include "pch.h"

#include "RunLog.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <format>
#include <map>

namespace CommonLogic
{

namespace
{

constexpr std::array<std::string_view, RESPONSE_COUNT> RESPONSE_WORDS = {"stand-to",
                                                                         "shadow",
                                                                         "cover-the-approach",
                                                                         "hold",
                                                                         "evacuate-and-scuttle",
                                                                         "buy-them-off",
                                                                         "relieve-when-the-clock-starts",
                                                                         "relieve-at-once",
                                                                         "stay",
                                                                         "press-on",
                                                                         "stand-off",
                                                                         "turn-back",
                                                                         "ration",
                                                                         "emergency-run",
                                                                         "buy"};

constexpr std::array<std::string_view, SITUATION_KIND_COUNT> SITUATION_WORDS = {"unknown-contact-inbound", "settlement-under-assault",
                                                                                "settlement-threatened", "convoy-threatened", "supply-low"};

constexpr std::array<std::string_view, ORDER_KIND_COUNT> ORDER_KIND_WORDS = {
  "ask-for-detail",  "set-standing-answer", "set-accepted-odds",   "answer",         "operation",       "hold-convoy", "send-freighter",
  "build-strength",  "build-sensor",        "point-array",         "build",          "cancel-build",    "build-ship",  "cancel-ship",
  "send-ship",       "take-opportunity",    "decline-opportunity", "start-research", "cancel-research", "set-plan",    "set-supply-rule",
  "answer-request",  "send-cargo",          "move-works",          "move-foot",      "set-run",         "prospect",    "build-parts",
  "set-guard-orders"};

constexpr std::array<std::string_view, ORDER_ORIGIN_COUNT> ORDER_ORIGIN_WORDS = {"player", "offer", "request", "report", "hint"};

[[nodiscard]] std::string_view YesNo(bool _value) noexcept
{
  return _value ? "yes" : "no";
}

[[nodiscard]] std::string YesNo(const std::optional<bool>& _value)
{
  return _value.has_value() ? std::string(YesNo(*_value)) : std::string();
}

/// A field of a CSV row: quoted, with its quotes doubled, when it holds a comma, a quote or a line
/// break (RFC 4180).
[[nodiscard]] std::string CsvField(std::string_view _text)
{
  if (_text.find_first_of(",\"\r\n") == std::string_view::npos)
  {
    return std::string(_text);
  }
  std::string quoted = "\"";
  for (const char character : _text)
  {
    quoted += character;
    if (character == '"')
    {
      quoted += '"';
    }
  }
  return quoted + '"';
}

/// A field of a log line, which tabs separate: tabs and line breaks become spaces, and an empty
/// field is a dash.
[[nodiscard]] std::string LogField(std::string_view _text)
{
  if (_text.empty())
  {
    return "-";
  }
  std::string field(_text);
  std::ranges::replace_if(field, [](char _character) { return _character == '\t' || _character == '\r' || _character == '\n'; }, ' ');
  return field;
}

/// Milliseconds as seconds with three decimals: "93.250".
[[nodiscard]] std::string Seconds(SimDuration _duration)
{
  const std::int64_t milliseconds = _duration.InMilliseconds();
  const std::int64_t whole = milliseconds < 0 ? -milliseconds : milliseconds;
  return std::format("{}{}.{:03}", milliseconds < 0 ? "-" : "", whole / MILLISECONDS_PER_SECOND, whole % MILLISECONDS_PER_SECOND);
}

template <typename T> [[nodiscard]] std::string Joined(const std::vector<T>& _values, std::string_view _separator)
{
  std::string joined;
  for (const T& value : _values)
  {
    if (!joined.empty())
    {
      joined += _separator;
    }
    joined += std::format("{}", value);
  }
  return joined;
}

} // namespace

std::string_view ResponseWord(Response _response) noexcept
{
  const auto index = static_cast<std::size_t>(_response);
  return index < RESPONSE_WORDS.size() ? RESPONSE_WORDS[index] : std::string_view("unknown");
}

std::string_view SituationWord(SituationKind _situation) noexcept
{
  const auto index = static_cast<std::size_t>(_situation);
  return index < SITUATION_WORDS.size() ? SITUATION_WORDS[index] : std::string_view("unknown");
}

ChoiceOrigin ChoiceOriginOf(OrderOrigin _origin) noexcept
{
  switch (_origin)
  {
  case OrderOrigin::Player:
    return ChoiceOrigin::Player;
  case OrderOrigin::Hint:
    return ChoiceOrigin::Hint;
  case OrderOrigin::Offer:
  case OrderOrigin::Request:
  case OrderOrigin::Report:
    break;
  }
  return ChoiceOrigin::Report;
}

std::string_view OrderKindWord(OrderKind _kind) noexcept
{
  const auto index = static_cast<std::size_t>(_kind);
  return index < ORDER_KIND_WORDS.size() ? ORDER_KIND_WORDS[index] : std::string_view("unknown");
}

std::string_view OrderOriginWord(OrderOrigin _origin) noexcept
{
  const auto index = static_cast<std::size_t>(_origin);
  return index < ORDER_ORIGIN_WORDS.size() ? ORDER_ORIGIN_WORDS[index] : std::string_view("unknown");
}

std::string FormatRunTime(SimTime _time, SimDuration _startSinceMonday)
{
  const std::int64_t milliseconds = _time.InMilliseconds();
  const std::int64_t whole = milliseconds < 0 ? -milliseconds : milliseconds;
  return std::format("{}{}d {:02}:{:02}:{:02}.{:03} {}", milliseconds < 0 ? '-' : '+', whole / MILLISECONDS_PER_DAY,
                     whole % MILLISECONDS_PER_DAY / MILLISECONDS_PER_HOUR, whole % MILLISECONDS_PER_HOUR / MILLISECONDS_PER_MINUTE,
                     whole % MILLISECONDS_PER_MINUTE / MILLISECONDS_PER_SECOND, whole % MILLISECONDS_PER_SECOND,
                     FormatClock(_time, _startSinceMonday));
}

std::string_view VisitsHeader() noexcept
{
  return "visit,start,end,length_seconds,actions_taken,wanted_this_visit,wants_next_visit,counts,delay_scale_hundredths,start_local,"
         "end_local";
}

std::string_view ChoicesHeader() noexcept
{
  return "at,region,situation,situation_id,choice,origin,maker,window_seconds,order_in_time,order_in_time_without_delay,"
         "thrust_milli_g,alternative_thrusts_milli_g,standing_was_default,message,delay_scale_hundredths";
}

std::string EventsHeader(std::int32_t _delayScaleHundredths)
{
  return std::format("# Events.log: the true course of events. Delay scale {}.", _delayScaleHundredths);
}

std::string BeliefsHeader(std::int32_t _delayScaleHundredths)
{
  return std::format("# Beliefs.log: what the seat believed when each message reached it. Delay scale {}.", _delayScaleHundredths);
}

std::string FormatVisit(const VisitRecord& _visit, SimDuration _startSinceMonday)
{
  return std::format("{},{},{},{},{},{},{},{},{},{},{}", _visit.visit, FormatRunTime(_visit.start, _startSinceMonday),
                     FormatRunTime(_visit.end, _startSinceMonday), Seconds(_visit.end - _visit.start), _visit.actionsTaken,
                     YesNo(_visit.wantedThisVisit), YesNo(_visit.wantsNextVisit), YesNo(_visit.counts), _visit.delayScaleHundredths,
                     FormatLocalTime(_visit.startWallMilliseconds, _visit.startUtcOffsetMinutes),
                     FormatLocalTime(_visit.endWallMilliseconds, _visit.endUtcOffsetMinutes));
}

std::string FormatLocalTime(std::int64_t _wallMilliseconds, std::int32_t _utcOffsetMinutes)
{
  if (_wallMilliseconds == 0)
  {
    return {};
  }
  // The local time is UTC moved by the offset, and its calendar date is that moment's.
  const std::chrono::sys_seconds local = std::chrono::floor<std::chrono::seconds>(
    std::chrono::sys_time<std::chrono::milliseconds>(std::chrono::milliseconds(_wallMilliseconds)) +
    std::chrono::minutes(_utcOffsetMinutes));
  const std::chrono::sys_days day = std::chrono::floor<std::chrono::days>(local);
  const std::chrono::year_month_day date(day);
  const std::chrono::hh_mm_ss<std::chrono::seconds> time(local - day);
  const std::int32_t offset = std::abs(_utcOffsetMinutes);
  return std::format("{:04}-{:02}-{:02}T{:02}:{:02}:{:02}{}{:02}:{:02}", static_cast<int>(date.year()), static_cast<unsigned>(date.month()),
                     static_cast<unsigned>(date.day()), time.hours().count(), time.minutes().count(), time.seconds().count(),
                     _utcOffsetMinutes < 0 ? '-' : '+', offset / 60, offset % 60);
}

std::string_view MilestonesHeader() noexcept
{
  return "milestone,at,detail";
}

std::string FormatMilestone(const MilestoneRecord& _milestone, SimDuration _startSinceMonday)
{
  return std::format("{},{},{}", CsvField(_milestone.milestone), FormatRunTime(_milestone.at, _startSinceMonday),
                     CsvField(_milestone.detail));
}

std::string_view OrdersHeader() noexcept
{
  return "at,kind,origin,order,delay_scale_hundredths";
}

std::string FormatSentOrder(const SentOrderRecord& _order, SimDuration _startSinceMonday)
{
  return std::format("{},{},{},{},{}", FormatRunTime(_order.at, _startSinceMonday), OrderKindWord(_order.kind),
                     OrderOriginWord(_order.origin), _order.order, _order.delayScaleHundredths);
}

std::string FormatChoice(const ChoiceRecord& _choice, SimDuration _startSinceMonday)
{
  return std::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}", FormatRunTime(_choice.at, _startSinceMonday), CsvField(_choice.region),
                     _choice.situation.has_value() ? SituationWord(*_choice.situation) : std::string_view(),
                     _choice.situation.has_value() ? std::format("{}", _choice.situationId) : std::string(), CsvField(_choice.choice),
                     _choice.origin == ChoiceOrigin::Report ? "report"
                     : _choice.origin == ChoiceOrigin::Hint ? "hint"
                                                            : "player",
                     _choice.maker == ChoiceMaker::InPerson ? "in-person" : "doctrine",
                     _choice.window.has_value() ? Seconds(*_choice.window) : std::string(), YesNo(_choice.orderInTime),
                     YesNo(_choice.orderInTimeWithoutDelay),
                     _choice.thrustMilliG.has_value() ? std::format("{}", *_choice.thrustMilliG) : std::string(),
                     Joined(_choice.alternativeThrustsMilliG, ";"), YesNo(_choice.standingWasDefault),
                     _choice.message.has_value() ? std::format("{}", *_choice.message) : std::string(), _choice.delayScaleHundredths);
}

std::string FormatTrueEvent(const TrueEventRecord& _event, SimDuration _startSinceMonday)
{
  return std::format("{}\t#{}\t{}\t{}\t{}\ttold {}", FormatRunTime(_event.at, _startSinceMonday), _event.id, LogField(_event.kind),
                     LogField(_event.where), LogField(_event.detail), _event.told.empty() ? std::string("-") : Joined(_event.told, ","));
}

std::string FormatBelief(const BeliefRecord& _belief, SimDuration _startSinceMonday)
{
  return std::format("{}\tmessage {}\t{}", FormatRunTime(_belief.received, _startSinceMonday), _belief.message, LogField(_belief.belief));
}

std::array<RunLogFile, 4> FormatRunLogs(const RunLogs& _logs)
{
  constexpr std::string_view LINE_END = "\r\n";
  const auto file = [&](std::string_view _name, std::string_view _header, const auto& _records, const auto& _format)
  {
    RunLogFile made{_name, std::string(_header)};
    made.text += LINE_END;
    for (const auto& record : _records)
    {
      made.text += _format(record, _logs.startSinceMonday);
      made.text += LINE_END;
    }
    return made;
  };
  return {file("Visits.csv", VisitsHeader(), _logs.visits, FormatVisit), file("Choices.csv", ChoicesHeader(), _logs.choices, FormatChoice),
          file("Events.log", EventsHeader(_logs.delayScaleHundredths), _logs.events, FormatTrueEvent),
          file("Beliefs.log", BeliefsHeader(_logs.delayScaleHundredths), _logs.beliefs, FormatBelief)};
}

std::vector<std::string> Disagreements(const RunLogs& _logs)
{
  std::vector<std::string> found;

  // Events.log: in order, and each message told by one event.
  std::map<std::uint64_t, const TrueEventRecord*> teller;
  for (std::size_t index = 0; index < _logs.events.size(); ++index)
  {
    const TrueEventRecord& event = _logs.events[index];
    if (index > 0 && (event.id <= _logs.events[index - 1].id || event.at < _logs.events[index - 1].at))
    {
      found.push_back(std::format("Events.log: event #{} is out of order", event.id));
    }
    for (const std::uint64_t message : event.told)
    {
      if (!teller.emplace(message, &event).second)
      {
        found.push_back(std::format("Events.log: message {} is told by two events", message));
      }
    }
  }

  // Beliefs.log: in order, and each came by a message a true event sent, after it happened.
  std::map<std::uint64_t, SimTime> believed;
  for (std::size_t index = 0; index < _logs.beliefs.size(); ++index)
  {
    const BeliefRecord& belief = _logs.beliefs[index];
    if (index > 0 && belief.received < _logs.beliefs[index - 1].received)
    {
      found.push_back(std::format("Beliefs.log: message {} is out of order", belief.message));
    }
    const auto told = teller.find(belief.message);
    if (told == teller.end())
    {
      found.push_back(std::format("Beliefs.log: message {} was sent by no event in Events.log", belief.message));
    }
    else if (belief.received < told->second->at)
    {
      found.push_back(std::format("Beliefs.log: message {} was received before event #{} happened", belief.message, told->second->id));
    }
    believed.emplace(belief.message, belief.received);
  }

  // Visits.csv: numbered in order, not overlapping, and a run that stopped counting stays so.
  for (std::size_t index = 0; index < _logs.visits.size(); ++index)
  {
    const VisitRecord& visit = _logs.visits[index];
    if (visit.visit != index + 1 || visit.end < visit.start)
    {
      found.push_back(std::format("Visits.csv: visit {} is out of order", visit.visit));
    }
    if (index > 0)
    {
      const VisitRecord& before = _logs.visits[index - 1];
      if (visit.start < before.end)
      {
        found.push_back(std::format("Visits.csv: visit {} begins before visit {} ends", visit.visit, before.visit));
      }
      if (visit.counts && !before.counts)
      {
        found.push_back(std::format("Visits.csv: visit {} counts after the run stopped counting", visit.visit));
      }
    }
  }

  // Choices.csv: in order; in person inside a visit; by doctrine, told to the seat after it was applied.
  for (std::size_t index = 0; index < _logs.choices.size(); ++index)
  {
    const ChoiceRecord& choice = _logs.choices[index];
    const std::string at = FormatRunTime(choice.at, _logs.startSinceMonday);
    if (index > 0 && choice.at < _logs.choices[index - 1].at)
    {
      found.push_back(std::format("Choices.csv: the choice at {} is out of order", at));
    }
    if (choice.maker == ChoiceMaker::InPerson)
    {
      const bool inVisit = std::ranges::any_of(_logs.visits, [&choice](const VisitRecord& _visit)
                                               { return _visit.start <= choice.at && choice.at <= _visit.end; });
      if (!inVisit)
      {
        found.push_back(std::format("Choices.csv: the choice at {} was made in person outside every visit", at));
      }
      continue;
    }
    const auto heard = choice.message.has_value() ? believed.find(*choice.message) : believed.end();
    if (heard == believed.end())
    {
      found.push_back(std::format("Choices.csv: the choice at {} was made by doctrine and no belief tells of it", at));
    }
    else if (heard->second < choice.at)
    {
      found.push_back(std::format("Choices.csv: the choice at {} was believed before it was applied", at));
    }
  }

  // Orders.csv: in order, and each sent inside a visit.
  for (std::size_t index = 0; index < _logs.orders.size(); ++index)
  {
    const SentOrderRecord& order = _logs.orders[index];
    if (index > 0 && order.at < _logs.orders[index - 1].at)
    {
      found.push_back(std::format("Orders.csv: order {} is out of order", order.order));
    }
    const bool inVisit =
      std::ranges::any_of(_logs.visits, [&order](const VisitRecord& _visit) { return _visit.start <= order.at && order.at <= _visit.end; });
    if (!inVisit)
    {
      found.push_back(std::format("Orders.csv: order {} was sent outside every visit", order.order));
    }
  }

  // The run's delay scale, in every row that records it.
  const auto sameScale = [&](std::int32_t _scale, std::string_view _file)
  {
    if (_scale != _logs.delayScaleHundredths)
    {
      found.push_back(std::format("{}: a delay scale of {}, where the run's is {}", _file, _scale, _logs.delayScaleHundredths));
    }
  };
  for (const VisitRecord& visit : _logs.visits)
  {
    sameScale(visit.delayScaleHundredths, "Visits.csv");
  }
  for (const ChoiceRecord& choice : _logs.choices)
  {
    sameScale(choice.delayScaleHundredths, "Choices.csv");
  }
  for (const SentOrderRecord& order : _logs.orders)
  {
    sameScale(order.delayScaleHundredths, "Orders.csv");
  }
  return found;
}

} // namespace CommonLogic
