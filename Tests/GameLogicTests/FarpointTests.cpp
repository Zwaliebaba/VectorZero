#include "pch.h"

#include "Catalogue.h"
#include "Desk.h"
#include "Flight.h"
#include "Ledger.h"
#include "Order.h"
#include "PlaceView.h"
#include "ResponseBudget.h"
#include "RulersDesk.h"
#include "SimTime.h"
#include "Situation.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ForceId;
using CommonLogic::LedgerRow;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using CommonLogic::SituationKind;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261205;
constexpr std::uint64_t STREAM = 11;

// Arden's bodies, in the order MakeArden adds them.
constexpr BodyId HALLA{0};
constexpr BodyId VESPER_WORKS{3};
constexpr BodyId ASHFALL{5};
constexpr BodyId PALE_HARBOR{6};
constexpr BodyId FARPOINT{7};

/// Tuesday at _hours:_minutes, in the run that starts on Monday at 07:00.
[[nodiscard]] SimTime Tuesday(std::int64_t _hours, std::int64_t _minutes, std::int64_t _seconds = 0)
{
  return SimTime::Start() + SimDuration::Hours(_hours + 17) + SimDuration::Minutes(_minutes) + SimDuration::Seconds(_seconds);
}

/// A moment as MvpPlan 3.5 writes it, and as the game draws it: to the minute, rounded down.
[[nodiscard]] std::string Clock(SimTime _time)
{
  return CommonLogic::FormatClock(_time, SimDuration::Hours(7));
}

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

/// Raiders that coast past the edge of Farpoint's coasting reach, 20,000 km out, at Tuesday 02:00:05,
/// with their drives off: they left Pale Harbor on Monday, burned for 20 minutes at 1 g, and brake
/// for 20 minutes at the end. They are placed in mid-coast, beyond every sensor's reach of a dark
/// ship, once their first burn is long over.
[[nodiscard]] ForceId RaidersOnTheFarpointLine(GameLogic::Universe& _universe)
{
  const CommonLogic::FlightProfile dark{CommonLogic::MILLI_G_PER_G, SimDuration::Minutes(20)};
  const std::optional<CommonLogic::Flight> plan =
    CommonLogic::PlanFlight(_universe.System(), PALE_HARBOR, FARPOINT, SimTime::Start(), dark);
  if (!plan.has_value())
  {
    throw std::logic_error("The flight cannot be flown.");
  }
  const double peakMetersPerSecond = plan->PeakSpeedMetersPerSecond();
  const double brakingMeters = 0.5 * plan->accelerationMetersPerSecondSquared * plan->burnSeconds * plan->burnSeconds;
  const double edgeMeters = CommonLogic::FARPOINT_COASTING_REACH_KILOMETERS * CommonLogic::METERS_PER_KILOMETER;
  const double edgeBeforeArrivalSeconds = plan->burnSeconds + (edgeMeters - brakingMeters) / peakMetersPerSecond;
  const double departureSeconds = Tuesday(2, 0, 5).InSeconds() + edgeBeforeArrivalSeconds - plan->FlightSeconds();
  const SimTime departure = SimTime::Milliseconds(std::llround(departureSeconds * 1000.0));

  static_cast<void>(_universe.AdvanceTo(departure + SimDuration::Hours(2)));
  const std::optional<ForceId> raiders = _universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, 3, PALE_HARBOR, FARPOINT, departure, dark);
  if (!raiders.has_value() || !_universe.SetHome(*raiders, ASHFALL))
  {
    throw std::logic_error("The raiders could not be placed.");
  }
  return *raiders;
}

} // namespace

// MvpPlan S4.7: the Farpoint example of 3.5, played by the engine and read at a seat at Halla.
TEST_CLASS(FarpointTests)
{
public:
  TEST_METHOD(TheEngineGivesTheFarpointLedger)
  {
    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    GameLogic::Universe& universe = desk.universe;
    const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(GameLogic::PLAYER_EMPIRE, HALLA);
    Assert::IsTrue(seat.has_value());
    const CommonLogic::SeatId halla = seat.value_or(CommonLogic::SeatId{});
    const ForceId raiders = RaidersOnTheFarpointLine(universe);
    const CommonLogic::SituationSubject about{SituationKind::UnknownContactInbound, FARPOINT.index};

    static_cast<void>(universe.AdvanceTo(Tuesday(7, 5)));
    const CommonLogic::PlaceView& view = universe.View(halla);
    const CommonLogic::SituationReading* reading = nullptr;
    for (const CommonLogic::SituationReading& heard : view.Situations())
    {
      if (heard.report.region == desk.pale && heard.report.situation.about == about)
      {
        reading = &heard;
      }
    }
    Assert::IsTrue(reading != nullptr);
    if (reading == nullptr)
    {
      return;
    }

    const CommonLogic::SeatLink link{{HALLA, std::nullopt}, PALE_HARBOR, universe.DelayScaleHundredths()};
    const CommonLogic::LedgerInputs inputs{universe.Now(), link, CommonLogic::SettlementKind::Outpost};
    const CommonLogic::Ledger ledger = CommonLogic::ReadLedger(view, *reading, universe.System(), inputs);
    const std::vector<std::string> expected = {
      "Opened | Tue 02:00 | Tue 07:00 | known",
      "Answered | Tue 02:00 | Tue 07:00 | known",
      "Arrived | from Tue 02:33 | from Tue 07:33 | not yet heard",
      "Assault | from Tue 03:33 | from Tue 08:33 | not yet heard",
      "Lands | Tue 12:05 | Tue 07:05 | ahead",
      "ResultKnown | - | Tue 17:05 | ahead",
      "Falls | from Wed 02:33 | from Wed 07:33 | ahead",
    };
    Assert::AreEqual(expected.size(), ledger.rows.size());
    for (std::size_t index = 0; index < expected.size(); ++index)
    {
      Assert::AreEqual(expected[index].c_str(), Row(ledger.rows[index]).c_str());
    }
    Assert::IsTrue(ledger.rows[1].response == CommonLogic::Response::StandTo && !ledger.rows[1].byOrder);
    Assert::IsTrue(ledger.reaches == std::optional<std::size_t>{6});
    Assert::AreEqual("14 h 28 min", CommonLogic::FormatDuration(ledger.Margin().value_or(SimDuration{})).c_str());

    // The rows the seat has heard are where the engine put them: the report reached Halla then.
    Assert::AreEqual(0.0, (ledger.rows[1].here - reading->received).InSeconds(), 0.001);

    // An answer sent now has the moments the facade drafts for it.
    CommonLogic::OrderRequest answer{CommonLogic::OrderKind::Answer, desk.pale};
    answer.premise = about;
    const std::optional<CommonLogic::OrderMoments> drafted = universe.Draft(halla, answer);
    Assert::IsTrue(drafted.has_value());
    const CommonLogic::OrderMoments moments = drafted.value_or(CommonLogic::OrderMoments{});
    Assert::IsTrue(ledger.order.lands == moments.lands && ledger.order.acknowledged == moments.acknowledged &&
                   ledger.order.done == moments.done && ledger.order.resultKnown == moments.resultKnown);

    // The seat has no track of the raiders yet: a far region sends tracks in its daily summary
    // (S4.10), and the Pale's of 07:00 reaches Halla at about 12:00. The situation's report carries
    // the reading the governor raised it from, so "at 20,000 km, drives off" is read at 07:05. The
    // engine's first sighting falls inside the reach, at 19,942 km, which the plan rounds.
    Assert::IsTrue(view.Find(raiders) == nullptr);
    Assert::AreEqual(20'000.0, ledger.rows[0].rangeMeters.value_or(0.0) / CommonLogic::METERS_PER_KILOMETER, 100.0);
    Assert::IsTrue(ledger.rows[0].brightness == CommonLogic::Brightness::Coasting);

    // On the desk the sighting is doctrine's, handled, and so is the threat it raised: it waits on a
    // clock that could have started 34 minutes after the sighting, too short a window to wait for the
    // seat. Word of a siege begun then could not reach Halla before 07:33, so at 07:05 no news is no
    // news and the threat is not yet watched (the owner's decision of 5 December 2026). Nothing needs
    // the seat.
    const std::array<CommonLogic::DeskRegion, 3> regions = {CommonLogic::DeskRegion{desk.home, HALLA},
                                                            CommonLogic::DeskRegion{desk.vesper, VESPER_WORKS},
                                                            CommonLogic::DeskRegion{desk.pale, PALE_HARBOR}};
    const auto threatOf = [&](CommonLogic::RegionReportKind _expected, CommonLogic::LedgerMark _mark)
    {
      const CommonLogic::DeskInputs deskInputs{universe.Now(), {HALLA, std::nullopt}, universe.DelayScaleHundredths(), regions, {}, {}};
      const CommonLogic::Desk read = CommonLogic::ReadDesk(view, universe.System(), deskInputs);
      Assert::AreEqual(std::size_t{1}, read.entries.size());
      Assert::IsFalse(read.nothingNeedsYouBefore.has_value());
      const CommonLogic::RegionLine& pale = std::get<CommonLogic::RegionLine>(read.entries[0]);
      Assert::IsTrue(pale.region == desk.pale);
      std::size_t threats = 0;
      for (const CommonLogic::RegionReport& report : pale.reports)
      {
        const CommonLogic::SituationReading& heard = view.Situations()[report.reading];
        if (heard.report.situation.about == about)
        {
          Assert::IsTrue(report.kind == CommonLogic::RegionReportKind::DoctrineApplied && report.OpensInFull());
          continue;
        }
        Assert::IsTrue(heard.report.situation.about.kind == SituationKind::SettlementThreatened);
        Assert::IsTrue(report.kind == _expected);
        ++threats;

        // Its ledger's row for doctrine's answer reads the same.
        const CommonLogic::LedgerInputs now{universe.Now(), link, CommonLogic::SettlementKind::Outpost};
        const CommonLogic::Ledger threat = CommonLogic::ReadLedger(view, heard, universe.System(), now);
        const auto answered = std::ranges::find(threat.rows, CommonLogic::LedgerEvent::Answered, &LedgerRow::event);
        Assert::IsTrue(answered != threat.rows.end() && answered->mark == _mark);
      }
      Assert::AreEqual(std::size_t{1}, threats);
    };
    threatOf(CommonLogic::RegionReportKind::ShortWindow, CommonLogic::LedgerMark::NotYetHeard);

    // At 07:34 word of a siege begun at the bound could have come, and none has: watched, "no siege
    // heard", and standing orders hold.
    static_cast<void>(universe.AdvanceTo(Tuesday(7, 34)));
    threatOf(CommonLogic::RegionReportKind::NoSiegeHeard, CommonLogic::LedgerMark::NoSiegeHeard);
  }
};

} // namespace GameLogicTests
