#include "pch.h"

#include "Catalogue.h"
#include "RunLog.h"
#include "SimTime.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ChoiceMaker;
using CommonLogic::ChoiceOrigin;
using CommonLogic::ChoiceRecord;
using CommonLogic::RunLogs;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

/// The Ruler's Desk's clock, which these logs are read from: Monday 07:00.
constexpr SimDuration DESK = CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Arden);

constexpr std::int32_t SCALE = 100;

[[nodiscard]] SimTime At(std::int64_t _hours, std::int64_t _minutes = 0)
{
  return SimTime::Start() + SimDuration::Hours(_hours) + SimDuration::Minutes(_minutes);
}

/// The Farpoint example of MvpPlan 3.5, as the four logs would hold it. At Tuesday 02:00 the Pale
/// sees contacts at 20,000 km and doctrine answers: stand to. Both reach the seat, five
/// light-hours away, at 07:00, during the ruler's first visit of the day, and at 07:05 the ruler
/// sends an order. Each visit's order is a row of Orders.csv: the first an offer taken, the second
/// the ruler's own (C-01).
[[nodiscard]] RunLogs FarpointLogs()
{
  RunLogs logs;
  logs.delayScaleHundredths = SCALE;
  logs.events = {
    {1, At(19), "contacts", "Farpoint", "contacts at 20,000 km, drives off", {11}},
    {2, At(19), "doctrine", "Farpoint", "unknown contact inbound: stand to", {12}},
  };
  logs.beliefs = {
    {At(24), 11, "contacts at 20,000 km, drives off, seen Tue 02:00"},
    {At(24), 12, "doctrine answered at Farpoint: stand to"},
  };
  logs.visits = {
    {1, At(1), At(1, 20), 1, true, true, true, SCALE},
    {2, At(24), At(24, 30), 1, true, std::nullopt, true, SCALE},
  };

  ChoiceRecord doctrine;
  doctrine.at = At(19);
  doctrine.region = "The Pale";
  doctrine.situation = CommonLogic::SituationKind::UnknownContactInbound;
  doctrine.situationId = 0;
  doctrine.choice = CommonLogic::ResponseWord(CommonLogic::Response::StandTo);
  doctrine.origin = ChoiceOrigin::Report;
  doctrine.maker = ChoiceMaker::Doctrine;
  doctrine.window = SimDuration::Minutes(34);
  doctrine.orderInTime = false;
  doctrine.orderInTimeWithoutDelay = true;
  doctrine.standingWasDefault = true;
  doctrine.message = 12;
  doctrine.delayScaleHundredths = SCALE;

  ChoiceRecord order;
  order.at = At(24, 5);
  order.region = "The Pale";
  order.choice = "reinforce";
  order.origin = ChoiceOrigin::Player;
  order.maker = ChoiceMaker::InPerson;
  order.thrustMilliG = 1'000;
  order.alternativeThrustsMilliG = {300, 100};
  order.delayScaleHundredths = SCALE;

  logs.choices = {doctrine, order};
  logs.orders = {
    {At(1, 10), CommonLogic::OrderKind::TakeOpportunity, CommonLogic::OrderOrigin::Offer, 2, SCALE},
    {At(24, 5), CommonLogic::OrderKind::Operation, CommonLogic::OrderOrigin::Player, 3, SCALE},
  };
  return logs;
}

} // namespace

// MvpPlan 3.8 and section 15: the four logs of a run, their lines, and their agreement (ADR-014).
TEST_CLASS(RunLogTests)
{
public:
  TEST_METHOD(ARunTimeIsExactAndReadsAsAClock)
  {
    Assert::AreEqual("+0d 00:00:00.000 Mon 07:00", CommonLogic::FormatRunTime(SimTime::Start(), DESK).c_str());
    Assert::AreEqual("+0d 19:00:00.000 Tue 02:00", CommonLogic::FormatRunTime(At(19), DESK).c_str());
    Assert::AreEqual("+3d 01:02:03.004 Thu 08:02",
                     CommonLogic::FormatRunTime(At(73, 2) + SimDuration::Seconds(3) + SimDuration::Milliseconds(4), DESK).c_str());
    Assert::AreEqual("-0d 05:00:00.000 Mon 02:00", CommonLogic::FormatRunTime(At(-5), DESK).c_str());
  }

  TEST_METHOD(TheFirstWeeksRunTimeReadsFromItsOwnStart)
  {
    // The first week starts at 19:00 on its first day (ADR-035): the exact part is the same, the clock is its own.
    const SimDuration week = CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Valen);
    Assert::AreEqual("+0d 00:00:00.000 Mon 19:00", CommonLogic::FormatRunTime(SimTime::Start(), week).c_str());
    Assert::AreEqual("+0d 05:00:00.000 Tue 00:00", CommonLogic::FormatRunTime(At(5), week).c_str());
    Assert::AreEqual("+1d 19:00:00.000 Wed 14:00", CommonLogic::FormatRunTime(At(43), week).c_str());

    RunLogs logs = FarpointLogs();
    logs.startSinceMonday = week;
    const auto files = CommonLogic::FormatRunLogs(logs);
    Assert::IsTrue(files[0].text.find(CommonLogic::FormatVisit(logs.visits[0], week)) != std::string::npos);
    Assert::IsTrue(files[0].text.find(CommonLogic::FormatVisit(logs.visits[0], DESK)) == std::string::npos);
  }

  TEST_METHOD(EachResponseAndSituationHasItsOwnWord)
  {
    std::vector<std::string> words;
    words.reserve(CommonLogic::RESPONSE_COUNT + CommonLogic::SITUATION_KIND_COUNT);
    for (std::uint8_t response = 0; response < CommonLogic::RESPONSE_COUNT; ++response)
    {
      words.emplace_back(CommonLogic::ResponseWord(static_cast<CommonLogic::Response>(response)));
    }
    for (std::uint8_t situation = 0; situation < CommonLogic::SITUATION_KIND_COUNT; ++situation)
    {
      words.emplace_back(CommonLogic::SituationWord(static_cast<CommonLogic::SituationKind>(situation)));
    }
    for (std::size_t a = 0; a < words.size(); ++a)
    {
      Assert::IsFalse(words[a].empty() || words[a] == "unknown" || words[a].find(',') != std::string::npos);
      for (std::size_t b = a + 1; b < words.size(); ++b)
      {
        Assert::IsFalse(words[a] == words[b]);
      }
    }
    Assert::AreEqual("relieve-at-once", std::string(CommonLogic::ResponseWord(CommonLogic::Response::RelieveAtOnce)).c_str());
  }

  // SA.10: a visit's wall time as the player's local time, with its offset, so a day is read off it
  // as the player lived it.
  TEST_METHOD(AWallTimeIsWrittenAsTheLocalTimeWithItsOffset)
  {
    // 2026-12-08 06:31:05 UTC, and 2026-12-08 03:00:00 UTC.
    constexpr std::int64_t MORNING = 1'796'711'465'000;
    constexpr std::int64_t NIGHT = 1'796'698'800'000;
    Assert::AreEqual("2026-12-08T07:31:05+01:00", CommonLogic::FormatLocalTime(MORNING, 60).c_str());
    Assert::AreEqual("2026-12-08T06:31:05+00:00", CommonLogic::FormatLocalTime(MORNING, 0).c_str());
    // Five hours behind UTC, 03:00 UTC is still the evening before.
    Assert::AreEqual("2026-12-07T22:00:00-05:00", CommonLogic::FormatLocalTime(NIGHT, -300).c_str());
    Assert::AreEqual("2026-12-08T08:30:00+05:30", CommonLogic::FormatLocalTime(NIGHT, 330).c_str());
    Assert::IsTrue(CommonLogic::FormatLocalTime(0, 60).empty(), L"A wall time that is not known is an empty field");
  }

  TEST_METHOD(AVisitIsARowOfVisitsCsv)
  {
    const RunLogs logs = FarpointLogs();
    Assert::AreEqual("1,+0d 01:00:00.000 Mon 08:00,+0d 01:20:00.000 Mon 08:20,1200.000,1,yes,yes,yes,100,,",
                     CommonLogic::FormatVisit(logs.visits[0], DESK).c_str());
    // A question left unanswered is an empty field.
    Assert::AreEqual("2,+1d 00:00:00.000 Tue 07:00,+1d 00:30:00.000 Tue 07:30,1800.000,1,yes,,yes,100,,",
                     CommonLogic::FormatVisit(logs.visits[1], DESK).c_str());
  }

  TEST_METHOD(AChoiceIsARowOfChoicesCsv)
  {
    RunLogs logs = FarpointLogs();
    Assert::AreEqual("+0d 19:00:00.000 Tue 02:00,The Pale,unknown-contact-inbound,0,stand-to,report,doctrine,2040.000,no,yes,,,yes,12,100",
                     CommonLogic::FormatChoice(logs.choices[0], DESK).c_str());
    Assert::AreEqual("+1d 00:05:00.000 Tue 07:05,The Pale,,,reinforce,player,in-person,,,,1000,300;100,,,100",
                     CommonLogic::FormatChoice(logs.choices[1], DESK).c_str());

    // C-01: a choice a hint prompted says so; one a card began is a report's.
    logs.choices[1].origin = ChoiceOrigin::Hint;
    Assert::IsTrue(CommonLogic::FormatChoice(logs.choices[1], DESK).find(",hint,in-person,") != std::string::npos);
    Assert::IsTrue(CommonLogic::ChoiceOriginOf(CommonLogic::OrderOrigin::Request) == ChoiceOrigin::Report);
    Assert::IsTrue(CommonLogic::ChoiceOriginOf(CommonLogic::OrderOrigin::Player) == ChoiceOrigin::Player);
    logs.choices[1].origin = ChoiceOrigin::Player;

    // A field with a comma or a quote is quoted, its quotes doubled.
    logs.choices[1].region = "Home, \"the moons\"";
    const std::string row = CommonLogic::FormatChoice(logs.choices[1], DESK);
    Assert::IsTrue(row.find(",\"Home, \"\"the moons\"\"\",") != std::string::npos);
  }

  // C-01: every order kind and origin has a word of its own, as Orders.csv names them.
  TEST_METHOD(EachOrderKindAndOriginHasItsOwnWord)
  {
    std::vector<std::string> words;
    words.reserve(CommonLogic::ORDER_KIND_COUNT + CommonLogic::ORDER_ORIGIN_COUNT);
    for (std::uint8_t kind = 0; kind < CommonLogic::ORDER_KIND_COUNT; ++kind)
    {
      words.emplace_back(CommonLogic::OrderKindWord(static_cast<CommonLogic::OrderKind>(kind)));
    }
    for (std::uint8_t origin = 0; origin < CommonLogic::ORDER_ORIGIN_COUNT; ++origin)
    {
      words.emplace_back(CommonLogic::OrderOriginWord(static_cast<CommonLogic::OrderOrigin>(origin)));
    }
    for (std::size_t a = 0; a < words.size(); ++a)
    {
      Assert::IsFalse(words[a].empty() || words[a] == "unknown" || words[a].find(',') != std::string::npos);
      for (std::size_t b = a + 1; b < words.size(); ++b)
      {
        Assert::IsFalse(words[a] == words[b]);
      }
    }
    Assert::AreEqual("send-cargo", std::string(CommonLogic::OrderKindWord(CommonLogic::OrderKind::SendCargo)).c_str());
    Assert::AreEqual("request", std::string(CommonLogic::OrderOriginWord(CommonLogic::OrderOrigin::Request)).c_str());
  }

  // C-01: an order the seat sent, with what prompted it.
  TEST_METHOD(AnOrderIsARowOfOrdersCsv)
  {
    const RunLogs logs = FarpointLogs();
    Assert::AreEqual("at,kind,origin,order,delay_scale_hundredths", std::string(CommonLogic::OrdersHeader()).c_str());
    Assert::AreEqual("+0d 01:10:00.000 Mon 08:10,take-opportunity,offer,2,100", CommonLogic::FormatSentOrder(logs.orders[0], DESK).c_str());
    Assert::AreEqual("+1d 00:05:00.000 Tue 07:05,operation,player,3,100", CommonLogic::FormatSentOrder(logs.orders[1], DESK).c_str());
  }

  TEST_METHOD(AnEventAndABeliefAreLinesOfTheirLogs)
  {
    RunLogs logs = FarpointLogs();
    Assert::AreEqual("+0d 19:00:00.000 Tue 02:00\t#1\tcontacts\tFarpoint\tcontacts at 20,000 km, drives off\ttold 11",
                     CommonLogic::FormatTrueEvent(logs.events[0], DESK).c_str());
    Assert::AreEqual("+1d 00:00:00.000 Tue 07:00\tmessage 12\tdoctrine answered at Farpoint: stand to",
                     CommonLogic::FormatBelief(logs.beliefs[1], DESK).c_str());

    // A tab or a line break inside a field cannot split the line; an empty field is a dash.
    logs.events[0].detail = "two\tlines\r\nof it";
    logs.events[0].where.clear();
    logs.events[0].told = {11, 13};
    Assert::AreEqual("+0d 19:00:00.000 Tue 02:00\t#1\tcontacts\t-\ttwo lines  of it\ttold 11,13",
                     CommonLogic::FormatTrueEvent(logs.events[0], DESK).c_str());
  }

  TEST_METHOD(ARunWritesFourFilesEachWithAHeaderAndALinePerRecord)
  {
    const RunLogs logs = FarpointLogs();
    const auto files = CommonLogic::FormatRunLogs(logs);
    const char* names[] = {"Visits.csv", "Choices.csv", "Events.log", "Beliefs.log"};
    const std::size_t records[] = {logs.visits.size(), logs.choices.size(), logs.events.size(), logs.beliefs.size()};
    for (std::size_t index = 0; index < files.size(); ++index)
    {
      Assert::AreEqual(names[index], std::string(files[index].name).c_str());
      std::size_t lines = 0;
      for (std::size_t at = files[index].text.find("\r\n"); at != std::string::npos; at = files[index].text.find("\r\n", at + 2))
      {
        ++lines;
      }
      Assert::AreEqual(records[index] + 1, lines);
      Assert::IsTrue(files[index].text.ends_with("\r\n"));
    }
    Assert::IsTrue(files[0].text.starts_with(std::string(CommonLogic::VisitsHeader()) + "\r\n"));
    Assert::IsTrue(files[2].text.starts_with("# Events.log: the true course of events. Delay scale 100.\r\n"));
    Assert::IsTrue(files[3].text.find("Delay scale 100.") != std::string::npos);
  }

  TEST_METHOD(TheFarpointExampleAgreesWithItself)
  {
    Assert::AreEqual(std::size_t{0}, CommonLogic::Disagreements(FarpointLogs()).size());
  }

  TEST_METHOD(EachWayTheLogsCanDisagreeIsFound)
  {
    const auto once = [](const RunLogs& _logs) { Assert::AreEqual(std::size_t{1}, CommonLogic::Disagreements(_logs).size()); };

    RunLogs early = FarpointLogs(); // news faster than light
    early.beliefs[0].received = At(18);
    once(early);

    RunLogs untold = FarpointLogs(); // a belief no true event sent
    untold.beliefs[0].message = 99;
    once(untold);

    RunLogs twice = FarpointLogs(); // one message told by two events
    twice.events[1].told = {11};
    twice.choices[0].message = 11;
    twice.beliefs.pop_back();
    once(twice);

    RunLogs disorder = FarpointLogs();
    disorder.events[1].id = 1;
    once(disorder);

    RunLogs absent = FarpointLogs(); // an order given in person while nobody was there
    absent.choices[1].at = At(24, 40);
    once(absent);

    RunLogs unheard = FarpointLogs(); // doctrine the seat never heard of
    unheard.choices[0].message = 77;
    once(unheard);

    RunLogs foreseen = FarpointLogs(); // doctrine heard of before it was applied
    foreseen.choices[0].at = At(24, 1);
    once(foreseen);

    RunLogs overlap = FarpointLogs();
    overlap.visits[0].end = At(24, 1);
    once(overlap);

    RunLogs resumed = FarpointLogs(); // a run that stopped counting counts again
    resumed.visits[0].counts = false;
    once(resumed);

    RunLogs scale = FarpointLogs(); // a comparison arm logged as the real one
    scale.visits[1].delayScaleHundredths = 500;
    once(scale);

    RunLogs away = FarpointLogs(); // an order sent while nobody was there
    away.orders[1].at = At(24, 40);
    once(away);

    RunLogs reordered = FarpointLogs();
    reordered.orders[0].at = At(24, 10);
    once(reordered);

    RunLogs orderScale = FarpointLogs();
    orderScale.orders[0].delayScaleHundredths = 500;
    once(orderScale);
  }
};

} // namespace CommonLogicTests
