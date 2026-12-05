#include "pch.h"

#include "Arden.h"
#include "Catalogue.h"
#include "Ledger.h"
#include "Message.h"
#include "PlaceView.h"
#include "Report.h"
#include "ResponseBudget.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Units.h"
#include "Vec2.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::LedgerEvent;
using CommonLogic::LedgerMark;
using CommonLogic::LedgerRow;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

constexpr CommonLogic::PlaceId PALE{2};
constexpr CommonLogic::ForceId RAIDERS{9};

/// Tuesday at _hours:_minutes, in the run that starts on Monday at 07:00.
[[nodiscard]] SimTime Tuesday(std::int64_t _hours, std::int64_t _minutes, std::int64_t _seconds = 0)
{
  return SimTime::Start() + SimDuration::Hours(_hours + 17) + SimDuration::Minutes(_minutes) + SimDuration::Seconds(_seconds);
}

[[nodiscard]] BodyId Body(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Arden has no such body.");
  }
  return *body;
}

/// A moment as MvpPlan 3.5 writes it, and as the game draws it: to the minute, rounded down.
[[nodiscard]] std::string Clock(SimTime _time)
{
  return CommonLogic::FormatClock(_time, SimDuration::Hours(7));
}

[[nodiscard]] std::string Span(SimDuration _duration)
{
  return CommonLogic::FormatDuration(_duration);
}

/// The seat's view at Halla on the morning of the Farpoint example (MvpPlan 3.5): at 02:00 Farpoint
/// saw contacts at 20,000 km with their drives off, and the Pale's governor stood to at once. Both
/// were heard at 07:00. With _withTrack the seat also holds the reading the governor raised it from.
class Farpoint
{
public:
  explicit Farpoint(bool _withTrack)
    : m_arden(CommonLogic::MakeArden()),
      m_halla(Body(m_arden, "Halla")),
      m_paleHarbor(Body(m_arden, "Pale Harbor")),
      m_farpoint(Body(m_arden, "Farpoint"))
  {
    namespace Cl = CommonLogic;
    constexpr double KILOMETER = Cl::METERS_PER_KILOMETER;
    m_view.SetCover(
      {Cl::SensorCover{m_paleHarbor,
                       {Cl::PALE_HARBOR_HARD_BURN_REACH_AU * Cl::METERS_PER_AU, Cl::PALE_HARBOR_LOW_BURN_REACH_AU * Cl::METERS_PER_AU,
                        Cl::PALE_HARBOR_COASTING_REACH_KILOMETERS * KILOMETER}},
       Cl::SensorCover{m_farpoint, {0.0, 0.0, Cl::FARPOINT_COASTING_REACH_KILOMETERS * KILOMETER}}});

    const SimTime seen = Tuesday(2, 0);
    if (_withTrack)
    {
      // On the line from Pale Harbor, 20,000 km out and coasting in at 11.8 km/s.
      const Cl::Vec2 farpoint = m_arden.BodyPositionAt(m_farpoint, seen.InSeconds());
      const Cl::Vec2 line = farpoint - m_arden.BodyPositionAt(m_paleHarbor, seen.InSeconds());
      const Cl::Vec2 inward = line * (1.0 / line.Length());
      Cl::TrackReport report;
      report.contact = RAIDERS;
      report.sensor = Cl::SensorId{3};
      report.inView = true;
      report.lightLeft = seen;
      report.positionMeters = farpoint - inward * (Cl::FARPOINT_COASTING_REACH_KILOMETERS * KILOMETER);
      report.velocityMetersPerSecond = inward * 11'800.0;
      m_view.Receive(report, Tuesday(7, 0));
    }

    Cl::Situation inbound;
    inbound.about = {Cl::SituationKind::UnknownContactInbound, m_farpoint.index};
    inbound.contact = RAIDERS;
    if (_withTrack)
    {
      const Cl::Vec2 farpoint = m_arden.BodyPositionAt(m_farpoint, seen.InSeconds());
      const Cl::Vec2 line = farpoint - m_arden.BodyPositionAt(m_paleHarbor, seen.InSeconds());
      inbound.observation = Cl::Observation{seen, farpoint - line * (Cl::FARPOINT_COASTING_REACH_KILOMETERS * KILOMETER / line.Length()),
                                            Cl::Brightness::Coasting, false};
    }
    inbound.opened = seen + SimDuration::Seconds(1);
    inbound.actBy = inbound.opened; // closer than two hours: at once (3.11)
    inbound.applied = Cl::Response::StandTo;
    Cl::Message message;
    message.payload = Cl::SituationReport{PALE, inbound};
    m_view.Receive(message, Tuesday(7, 0));
  }

  [[nodiscard]] CommonLogic::Ledger Read(SimTime _now) const
  {
    const CommonLogic::LedgerInputs inputs{_now, {{m_halla, std::nullopt}, m_paleHarbor}, CommonLogic::SettlementKind::Outpost};
    return CommonLogic::ReadLedger(m_view, m_view.Situations()[0], m_arden, inputs);
  }

  CommonLogic::PlaceView& View() noexcept
  {
    return m_view;
  }
  [[nodiscard]] BodyId FarpointBody() const noexcept
  {
    return m_farpoint;
  }

private:
  CommonLogic::StarSystem m_arden;
  BodyId m_halla;
  BodyId m_paleHarbor;
  BodyId m_farpoint;
  CommonLogic::PlaceView m_view;
};

/// The row's event, both clocks to the minute, and its mark, as one line to compare.
[[nodiscard]] std::string Row(const LedgerRow& _row)
{
  static constexpr std::array<const char*, 8> EVENTS = {"Opened",  "Answered", "Ended",       "Arrived",
                                                        "Assault", "Lands",    "ResultKnown", "Falls"};
  static constexpr std::array<const char*, 3> MARKS = {"known", "not yet heard", "ahead"};
  std::string text = EVENTS.at(static_cast<std::size_t>(_row.event));
  text += " | " + std::string(_row.earliest ? "from " : "") + (_row.there.has_value() ? Clock(*_row.there) : std::string("-"));
  text += " | " + std::string(_row.earliest ? "from " : "") + Clock(_row.here);
  text += " | " + std::string(MARKS.at(static_cast<std::size_t>(_row.mark)));
  return text;
}

void AssertTheFarpointLedger(const CommonLogic::Ledger& _ledger)
{
  // MvpPlan 3.5, row for row. The order's own rows carry no mark of hearing; "ahead" stands there.
  const std::vector<std::string> expected = {
    "Opened | Tue 02:00 | Tue 07:00 | known",
    "Answered | Tue 02:00 | Tue 07:00 | known",
    "Arrived | from Tue 02:33 | from Tue 07:33 | not yet heard",
    "Assault | from Tue 03:33 | from Tue 08:33 | not yet heard",
    "Lands | Tue 12:05 | Tue 07:05 | ahead",
    "ResultKnown | - | Tue 17:05 | ahead",
    "Falls | from Wed 02:33 | from Wed 07:33 | ahead",
  };
  Assert::AreEqual(expected.size(), _ledger.rows.size());
  for (std::size_t index = 0; index < expected.size(); ++index)
  {
    Assert::AreEqual(expected[index].c_str(), Row(_ledger.rows[index]).c_str());
  }
  Assert::IsTrue(_ledger.rows[1].response == CommonLogic::Response::StandTo && !_ledger.rows[1].byOrder);

  // "Still in reach: 14 h 28 min before Farpoint can fall."
  Assert::IsTrue(_ledger.reaches == std::optional<std::size_t>{6});
  Assert::AreEqual("14 h 28 min", Span(_ledger.Margin().value_or(SimDuration{})).c_str());
  Assert::AreEqual("Tue 17:05", Clock(_ledger.order.resultKnown).c_str());

  // "For the first answers an order would have had to leave Halla on Monday at 20:59": too late.
  Assert::AreEqual("Mon 20:59", Clock(_ledger.rows[1].leaveBy.value_or(SimTime{})).c_str());
  Assert::AreEqual("Mon 22:33", Clock(_ledger.rows[3].leaveBy.value_or(SimTime{})).c_str());
  Assert::AreEqual("Tue 21:33", Clock(_ledger.rows[6].leaveBy.value_or(SimTime{})).c_str());
}

} // namespace

// MvpPlan S4.7: the ledger of 3.5.
TEST_CLASS(LedgerTests)
{
public:
  // The Farpoint example, read at Halla as the order is sent at 07:05.
  TEST_METHOD(TheFarpointExampleIsReproducedRowForRow)
  {
    const Farpoint example(true);
    const CommonLogic::Ledger ledger = example.Read(Tuesday(7, 5));
    AssertTheFarpointLedger(ledger);
    Assert::AreEqual(20'000.0, ledger.rows[0].rangeMeters.value_or(0.0) / CommonLogic::METERS_PER_KILOMETER, 0.001);
    Assert::IsTrue(ledger.rows[0].brightness == CommonLogic::Brightness::Coasting);
  }

  // Without the reading behind the report or a track, the sighting and Farpoint's shortest warning of a dark
  // approach bound the arrival, and every row reads the same but for the range.
  TEST_METHOD(WithoutTheTrackTheShortestWarningBoundsTheArrival)
  {
    const Farpoint example(false);
    const CommonLogic::Ledger ledger = example.Read(Tuesday(7, 5));
    AssertTheFarpointLedger(ledger);
    Assert::IsFalse(ledger.rows[0].rangeMeters.has_value());
  }

  // What the seat hears moves a row from "not yet heard" to "known": here the siege and the answer
  // to the assault, then the last transmission.
  TEST_METHOD(WhatIsHeardBecomesKnown)
  {
    Farpoint example(true);
    CommonLogic::SettlementReport siege;
    siege.settlement = example.FarpointBody();
    siege.at = Tuesday(2, 40);
    siege.siegeSince = siege.at;
    siege.contacts = {RAIDERS}; // the besieger is the contact, so the siege is its arrival
    CommonLogic::Message arrived;
    arrived.payload = siege;
    example.View().Receive(arrived, Tuesday(7, 40));

    CommonLogic::Situation assault;
    assault.id = 1;
    assault.about = {CommonLogic::SituationKind::SettlementUnderAssault, example.FarpointBody().index};
    assault.opened = Tuesday(2, 40);
    assault.actBy = Tuesday(3, 40);
    assault.applied = CommonLogic::Response::Hold;
    CommonLogic::Message held;
    held.payload = CommonLogic::SituationReport{PALE, assault};
    example.View().Receive(held, Tuesday(8, 40));

    const CommonLogic::Ledger heard = example.Read(Tuesday(9, 0));
    Assert::AreEqual("Arrived | Tue 02:40 | Tue 07:40 | known", Row(heard.rows[2]).c_str());
    Assert::AreEqual("Assault | Tue 03:40 | Tue 08:40 | known", Row(heard.rows[3]).c_str());
    Assert::AreEqual("Falls | from Wed 02:40 | from Wed 07:40 | ahead", Row(heard.rows[6]).c_str());

    CommonLogic::LastTransmission last;
    last.settlement = example.FarpointBody();
    last.fell = Tuesday(26, 40); // Wednesday 02:40
    CommonLogic::Message fell;
    fell.payload = last;
    example.View().Receive(fell, Tuesday(31, 40));
    const CommonLogic::Ledger after = example.Read(Tuesday(32, 0));
    Assert::AreEqual("Falls | Wed 02:40 | Wed 07:40 | known", Row(after.rows[4]).c_str());
    Assert::IsFalse(after.reaches.has_value()); // too late for everything
  }

  // A siege is a contact's arrival only if the contact is the besieger (the owner's decision of
  // 5 December 2026). Farpoint besieged by another force leaves the raiders' arrival where their
  // track puts it, not yet heard; besieged by the raiders, it is known.
  TEST_METHOD(ASiegeIsTheArrivalOnlyOfItsBesieger)
  {
    Farpoint example(true);
    const auto besiege = [&](CommonLogic::ForceId _by, SimTime _at)
    {
      CommonLogic::SettlementReport siege;
      siege.settlement = example.FarpointBody();
      siege.at = _at;
      siege.siegeSince = Tuesday(2, 10);
      siege.contacts = {_by};
      CommonLogic::Message message;
      message.payload = siege;
      example.View().Receive(message, _at + SimDuration::Hours(5));
    };
    besiege(CommonLogic::ForceId{4}, Tuesday(2, 10));
    Assert::AreEqual("Arrived | from Tue 02:33 | from Tue 07:33 | not yet heard", Row(example.Read(Tuesday(7, 30)).rows[2]).c_str());

    besiege(RAIDERS, Tuesday(2, 20));
    Assert::AreEqual("Arrived | Tue 02:10 | Tue 07:10 | known", Row(example.Read(Tuesday(7, 30)).rows[2]).c_str());
  }

  // An answer sent now that lands after the fall reaches nothing.
  TEST_METHOD(AnAnswerThatLandsAfterTheFallIsTooLate)
  {
    const Farpoint example(true);
    const CommonLogic::Ledger ledger = example.Read(Tuesday(21, 40)); // Tuesday 21:40, landing Wednesday 02:40
    Assert::IsFalse(ledger.reaches.has_value());
    Assert::IsTrue(ledger.rows.back().event == LedgerEvent::ResultKnown);
    Assert::IsTrue(ledger.rows[ledger.rows.size() - 3].event == LedgerEvent::Falls);
  }
};

} // namespace CommonLogicTests
