#include "pch.h"

#include "Colony.h"
#include "FirstWeek.h"
#include "GovernorRequest.h"
#include "Module.h"
#include "Order.h"
#include "Outpost.h"
#include "PlaceView.h"
#include "Pool.h"
#include "RaidPlan.h"
#include "RequestDraft.h"
#include "ResearchTree.h"
#include "RulersDesk.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Temperament.h"
#include "Tending.h"
#include "Tuning.h"
#include "Units.h"
#include "Universe.h"
#include "Valen.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::RequestAnswer;
using CommonLogic::RequestKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace GameLogicTests
{

namespace
{

// D272 and N-09: open question 18 asked of Valen. A governed colony at Tessaly Reach, 34.8 AU outside
// Hollin and 4.8 hours of light from the seat at Cradle, is run for a fortnight from its founding with
// the light delay on, at the game's scale, and off. A fixed ruler answers its governor's requests,
// and the requests answered differently are counted (Design/Playtests/Rules1-Checks.md).
constexpr std::uint64_t SEED = 20261211;
constexpr std::array<std::uint64_t, 3> STREAMS = {5, 6, 7};
constexpr std::array<std::int32_t, 2> DELAY_SCALES = {CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, 0};

// The run from the founding, and B's raid on the colony (SB.10) aimed at Tessaly Reach. A raid from
// the base takes about 17 days to fly there at 1 g, so it leaves 20 days after the start, before the
// colony is founded, and lands in the fortnight.
constexpr SimDuration SPAN = SimDuration::Days(14);
constexpr SimDuration RAID_LEAVES = SimDuration::Days(20);

// The home of RequestTests, with a Shipyard 3 to build the guard and the freighter the requests draft.
constexpr std::int64_t HOME_MATERIALS_UNITS = 150;
constexpr std::int64_t HOME_PROPELLANT_UNITS = 60;
constexpr std::int32_t SHIPYARD_LEVEL = 3;

// The ruler looks at the normal pattern of the pacing model: 08:00, 12:30, 18:00 and 22:30.
constexpr std::int64_t MINUTES_PER_HOUR = 60;
constexpr std::int64_t MINUTES_PER_DAY = 24 * MINUTES_PER_HOUR;
constexpr std::array<std::int64_t, 4> LOOK_MINUTE_OF_DAY = {8 * MINUTES_PER_HOUR, 12 * MINUTES_PER_HOUR + 30, 18 * MINUTES_PER_HOUR,
                                                            22 * MINUTES_PER_HOUR + 30};

// G1's line: the delay is decoration where fewer than one decision in five differs (MvpPlan section 15).
constexpr std::int64_t LINE_ONE_IN = 5;

/// A request as the run ends: what the governor asked, when, and what the ruler answered.
struct Asked
{
  RequestKind kind = RequestKind::Reinforcements;
  SimTime drafted;
  std::optional<SimTime> answered; // when the ruler sent the answer
  RequestAnswer answer = RequestAnswer::None;
  CommonLogic::ModuleKind module = CommonLogic::ModuleKind::Command; // a project's
  std::int32_t level = 0;
  CommonLogic::Resource good = CommonLogic::Resource::Materials; // goods'

  /// Whether the two were answered alike: the same answer to the same ask.
  [[nodiscard]] bool SameAs(const Asked& _other) const noexcept
  {
    return answer == _other.answer && module == _other.module && level == _other.level && good == _other.good;
  }
};

/// The ruler's slot that _time falls in: the looks since day 1 at 00:00 at or before it.
[[nodiscard]] std::int64_t Slot(SimTime _time) noexcept
{
  const std::int64_t minutes = (_time - GameLogic::FirstWeekTime(1, 0)).InMilliseconds() / CommonLogic::MILLISECONDS_PER_MINUTE;
  const std::int64_t within = minutes % MINUTES_PER_DAY;
  return minutes / MINUTES_PER_DAY * static_cast<std::int64_t>(LOOK_MINUTE_OF_DAY.size()) +
         std::ranges::count_if(LOOK_MINUTE_OF_DAY, [within](std::int64_t _look) { return _look <= within; });
}

/// The ruler's books, each read from the seat's view and nothing else, and each the same in both arms,
/// so a request is answered differently only through the delay. Both refuse leave to found, since
/// stage B holds one colony (D143).
enum class Book : std::uint8_t
{
  // Any other request is answered by sending the order its governor drafted, once the seat can send
  // it; until then it waits for a later look. A request the seat can answer is always sent, so no
  // delay can change an answer, only when it is given.
  SendsTheDraft,
  // The pacing model's greedy book made to read the seat's view at the look (the owner's decision of
  // 14 December 2026). A project is sent only if the colony's stores, as the seat last heard them,
  // cover its cost above their reserves; reinforcements only if the seat has heard of the raid and a
  // guard is docked at home; goods only if a freighter is home and home's stores spare a load. Any of
  // them is otherwise refused.
  ReadsTheView
};

constexpr std::array<Book, 2> BOOKS = {Book::SendsTheDraft, Book::ReadsTheView};

/// Whether the colony's stores, as the seat last heard them, cover _report's project above their
/// reserves.
[[nodiscard]] bool ColonyCanPay(const CommonLogic::PlaceView& _view, const CommonLogic::RequestReport& _report)
{
  for (const CommonLogic::OutpostReading& reading : _view.Outposts())
  {
    if (reading.report.body != _report.body)
    {
      continue;
    }
    const CommonLogic::ModuleCost cost = CommonLogic::BuildCost(_report.about.module, _report.about.level);
    const CommonLogic::StoreReport* materials = reading.report.Store(CommonLogic::Resource::Materials);
    const CommonLogic::StoreReport* propellant = reading.report.Store(CommonLogic::Resource::Propellant);
    return materials != nullptr && propellant != nullptr && materials->amountTenths - materials->reserveTenths >= cost.materialsTenths &&
           propellant->amountTenths - propellant->reserveTenths >= cost.propellantTenths;
  }
  return false;
}

/// Each request the seat has heard of and the ruler has not answered is answered by _book, and the
/// time of its answer kept in _answered.
void Look(GameLogic::Universe& _universe, CommonLogic::SeatId _seat, Book _book, std::vector<std::optional<SimTime>>& _answered)
{
  _answered.resize(_universe.Requests().size());
  std::vector<CommonLogic::RequestReport> open;
  for (const CommonLogic::RequestReading& reading : _universe.View(_seat).Requests())
  {
    if (reading.report.request < _answered.size() && !_answered[reading.report.request].has_value())
    {
      open.push_back(reading.report);
    }
  }
  const auto answer = [&](const CommonLogic::RequestReport& _report, RequestAnswer _answer)
  {
    const std::optional<CommonLogic::OrderRequest> order = CommonLogic::AnswerOrderFor(_report, _answer);
    if (!order.has_value() || !_universe.Submit(_seat, *order).has_value())
    {
      throw std::logic_error("A request's answer was not taken.");
    }
    _answered[_report.request] = _universe.Now();
  };
  // Answered once the view has been read: each order the seat sends is recorded in its own view.
  for (const CommonLogic::RequestReport& report : open)
  {
    if (report.about.kind == RequestKind::Found)
    {
      answer(report, RequestAnswer::Refused);
      continue;
    }
    const CommonLogic::PlaceView& view = _universe.View(_seat);
    bool reads = true;
    if (_book == Book::ReadsTheView && report.about.kind == RequestKind::Project)
    {
      reads = ColonyCanPay(view, report);
    }
    else if (_book == Book::ReadsTheView && report.about.kind == RequestKind::Reinforcements)
    {
      reads = view.Find(report.about.contact) != nullptr;
    }
    // The draft is there only while a guard is docked at home, or a freighter is home and home's
    // stores spare a load (RequestDraft.h): what the reading book asks of those two.
    const std::optional<CommonLogic::OrderRequest> drafted =
      reads ? CommonLogic::DraftedOrderFor(report, view, _universe.System(), _universe.Now()) : std::nullopt;
    if (drafted.has_value() && _universe.Submit(_seat, *drafted).has_value())
    {
      answer(report, RequestAnswer::Sent);
    }
    else if (_book == Book::ReadsTheView)
    {
      answer(report, RequestAnswer::Refused);
    }
  }
}

/// One arm: the colony at Tessaly Reach on _stream, with the delay at _delayScaleHundredths, its
/// requests answered by _book, run for the span from its founding. Its requests, in the order drafted.
[[nodiscard]] std::vector<Asked> Arm(std::uint64_t _stream, std::int32_t _delayScaleHundredths, Book _book)
{
  GameLogic::Universe universe{CommonLogic::SystemKind::Valen, SEED, _stream, _delayScaleHundredths};
  const std::optional<CommonLogic::BodyId> cradle = universe.System().FindBody("Cradle");
  const std::optional<CommonLogic::BodyId> tessaly = universe.System().FindBody("Tessaly Reach");
  if (!cradle.has_value() || !tessaly.has_value())
  {
    throw std::logic_error("Valen is not as stage B has it.");
  }
  const CommonLogic::PlaceId region = universe.AddRegion(GameLogic::PLAYER_EMPIRE, *cradle);
  const std::uint32_t materials =
    universe.AddPool(HOME_MATERIALS_UNITS * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  const std::uint32_t propellant =
    universe.AddPool(HOME_PROPELLANT_UNITS * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(region, materials) && universe.AssignPool(region, propellant);
  const std::optional<GameLogic::SettlementId> home =
    universe.AddSettlement(GameLogic::PLAYER_EMPIRE, *cradle, region, CommonLogic::SettlementKind::Home, {});
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(GameLogic::PLAYER_EMPIRE, *cradle);
  if (!assigned || !home.has_value() || !seat.has_value() ||
      !universe.AddSensor(GameLogic::PLAYER_EMPIRE, *cradle, region, GameLogic::PaleHarborReach()).has_value())
  {
    throw std::logic_error("The home was refused.");
  }
  const std::optional<std::uint32_t> outpost =
    universe.AddOutpost({*home, 0, 5, GameLogic::ModuleLevels{2, 1, 1, 0, 0, 0, SHIPYARD_LEVEL, 0, 0, 1}});
  if (!outpost.has_value())
  {
    throw std::logic_error("The outpost was refused.");
  }
  for (const CommonLogic::ResearchItem item : {CommonLogic::ResearchItem::SettlerShip, CommonLogic::ResearchItem::GuardShip,
                                               CommonLogic::ResearchItem::Freighter, CommonLogic::ResearchItem::GovernorsCharter})
  {
    if (!universe.AddResearched(GameLogic::PLAYER_EMPIRE, item))
    {
      throw std::logic_error("The research was refused.");
    }
  }
  universe.SetHostile(GameLogic::PLAYER_EMPIRE, GameLogic::RAIDER_EMPIRE);
  GameLogic::RaidPlan plan = GameLogic::FirstWeekRaidPlan(universe.System(), SEED);
  GameLogic::Raid raid = plan.raids.at(GameLogic::FIRST_WEEK_COLONY_RAID);
  raid.target = *tessaly;
  raid.start = SimTime::Start() + RAID_LEAVES;
  plan.raids = {raid};
  static_cast<void>(GameLogic::ApplyFirstWeekRaids(universe, plan));

  // The settler leaves for Tessaly Reach in the first session, under a steady governor, and the guard
  // is built behind it. The freighter is ordered as soon as the home's stores pay for it above their
  // reserves, tried each hour. Both are there for the requests that draft them.
  if (!universe.OrderShip(*outpost, CommonLogic::ShipKind::Settler).has_value() ||
      !universe.AdvanceTo(SimTime::Start() + CommonLogic::ShipBuildDuration(CommonLogic::ShipKind::Settler)))
  {
    throw std::logic_error("The settler was refused.");
  }
  const auto lands = universe.SendShip(0, *tessaly, CommonLogic::ShipErrand::Found, CommonLogic::Temperament::Steady);
  if (!lands.has_value() || !universe.OrderShip(*outpost, CommonLogic::ShipKind::Guard).has_value())
  {
    throw std::logic_error("The settler or the guard was refused.");
  }
  // The ruler sets the home's runs at each look, to last until the next (C-59): TendTo does it.
  const SimTime founded = *lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
  bool freighter = false;
  for (SimTime at = universe.Now(); !freighter && at < founded; at = at + SimDuration::Hours(1))
  {
    TendTo(universe, *outpost, at);
    freighter = universe.OrderShip(*outpost, CommonLogic::ShipKind::Freighter).has_value();
  }
  TendTo(universe, *outpost, founded);
  if (!freighter || universe.Colonies().empty())
  {
    throw std::logic_error("The freighter was refused, or the colony was not founded at Tessaly Reach.");
  }

  std::vector<std::optional<SimTime>> answered;
  const SimTime end = founded + SPAN;
  for (std::int64_t day = 1; GameLogic::FirstWeekTime(day, 0) < end; ++day)
  {
    for (const std::int64_t minute : LOOK_MINUTE_OF_DAY)
    {
      const SimTime look = GameLogic::FirstWeekTime(day, 0, minute);
      if (look >= founded && look < end)
      {
        TendTo(universe, *outpost, look);
        Look(universe, *seat, _book, answered);
      }
    }
  }
  TendTo(universe, *outpost, end);

  std::vector<Asked> asked;
  const std::span<const CommonLogic::GovernorRequest> requests = universe.Requests();
  for (std::size_t index = 0; index < requests.size(); ++index)
  {
    const CommonLogic::GovernorRequest& request = requests[index];
    asked.push_back({request.kind, request.drafted, index < answered.size() ? answered[index] : std::nullopt, request.answer,
                     request.kind == RequestKind::Project ? request.module : CommonLogic::ModuleKind::Command,
                     request.kind == RequestKind::Project ? request.level : 0,
                     request.kind == RequestKind::Goods ? request.good : CommonLogic::Resource::Materials});
  }
  return asked;
}

/// How the requests of two arms compare.
struct Comparison
{
  std::int32_t same = 0;           // matched, and answered alike
  std::int32_t different = 0;      // matched, and answered differently
  std::int32_t oneArmOnly = 0;     // raised in one arm and not matched in the other
  std::int32_t raised = 0;         // every request raised, in either arm, a matched pair counted once
  std::int32_t moved = 0;          // of those in one arm only, matched within MOVED_SLOTS, and answered alike
  std::int32_t movedDifferent = 0; // the same, answered differently
  std::int32_t beyond = 0;         // in one arm only, and not matched within MOVED_SLOTS either
  std::int32_t ordinalDiffers = 0; // matched instead by kind and ordinal: the pairs and the unpaired that differ
  std::int32_t ordinalRaised = 0;  // the requests the ordinal match counts, a pair counted once

  /// The slot rule's figure: answered differently, or raised in one arm only.
  [[nodiscard]] std::int32_t Differing() const noexcept
  {
    return different + oneArmOnly;
  }
  /// The same, with a request moved by up to MOVED_SLOTS counted as moved and not as two.
  [[nodiscard]] std::int32_t DifferingMoved() const noexcept
  {
    return different + movedDifferent + beyond;
  }
  [[nodiscard]] std::int32_t RaisedMoved() const noexcept
  {
    return same + different + moved + movedDifferent + beyond;
  }
  Comparison& operator+=(const Comparison& _other) noexcept
  {
    same += _other.same;
    different += _other.different;
    oneArmOnly += _other.oneArmOnly;
    raised += _other.raised;
    moved += _other.moved;
    movedDifferent += _other.movedDifferent;
    beyond += _other.beyond;
    ordinalDiffers += _other.ordinalDiffers;
    ordinalRaised += _other.ordinalRaised;
    return *this;
  }
};

// A request raised in both arms of the same kind, within this many of the ruler's slots, is one
// request moved by the delay, where the slot rule's one slot would count it twice.
constexpr std::int64_t MOVED_SLOTS = 3;

/// Pairs the requests of _on and _off not yet taken, of the same kind and raised within _slots of the
/// ruler's slots of each other, the nearest first, and hands each pair to _pair.
template <typename Fn>
void Pair(const std::vector<Asked>& _on, const std::vector<Asked>& _off, std::int64_t _slots, std::vector<bool>& _onTaken,
          std::vector<bool>& _offTaken, Fn _pair)
{
  struct Candidate
  {
    std::int64_t apartMilliseconds;
    std::size_t on;
    std::size_t off;
  };
  std::vector<Candidate> candidates;
  for (std::size_t on = 0; on < _on.size(); ++on)
  {
    for (std::size_t off = 0; off < _off.size(); ++off)
    {
      if (!_onTaken[on] && !_offTaken[off] && _on[on].kind == _off[off].kind &&
          std::llabs(Slot(_on[on].drafted) - Slot(_off[off].drafted)) <= _slots)
      {
        candidates.push_back({std::llabs((_on[on].drafted - _off[off].drafted).InMilliseconds()), on, off});
      }
    }
  }
  std::ranges::stable_sort(candidates, {}, &Candidate::apartMilliseconds);
  for (const Candidate& candidate : candidates)
  {
    if (_onTaken[candidate.on] || _offTaken[candidate.off])
    {
      continue;
    }
    _onTaken[candidate.on] = true;
    _offTaken[candidate.off] = true;
    _pair(_on[candidate.on], _off[candidate.off]);
  }
}

/// Matches each request of _on to one of _off of the same kind raised within one of the ruler's slots
/// of it, the nearest pairs first; then those left within MOVED_SLOTS; and, beside it, by kind and
/// ordinal.
[[nodiscard]] Comparison Compare(const std::vector<Asked>& _on, const std::vector<Asked>& _off)
{
  std::vector<bool> onTaken(_on.size(), false);
  std::vector<bool> offTaken(_off.size(), false);
  Comparison comparison;
  Pair(_on, _off, 1, onTaken, offTaken,
       [&comparison](const Asked& _a, const Asked& _b) { (_a.SameAs(_b) ? comparison.same : comparison.different) += 1; });
  comparison.oneArmOnly = static_cast<std::int32_t>(std::ranges::count(onTaken, false) + std::ranges::count(offTaken, false));
  comparison.raised = comparison.same + comparison.different + comparison.oneArmOnly;
  Pair(_on, _off, MOVED_SLOTS, onTaken, offTaken,
       [&comparison](const Asked& _a, const Asked& _b) { (_a.SameAs(_b) ? comparison.moved : comparison.movedDifferent) += 1; });
  comparison.beyond = static_cast<std::int32_t>(std::ranges::count(onTaken, false) + std::ranges::count(offTaken, false));

  for (std::uint8_t kind = 0; kind < CommonLogic::REQUEST_KIND_COUNT; ++kind)
  {
    std::vector<const Asked*> on;
    std::vector<const Asked*> off;
    for (const Asked& asked : _on)
    {
      if (static_cast<std::uint8_t>(asked.kind) == kind)
      {
        on.push_back(&asked);
      }
    }
    for (const Asked& asked : _off)
    {
      if (static_cast<std::uint8_t>(asked.kind) == kind)
      {
        off.push_back(&asked);
      }
    }
    const std::size_t both = std::min(on.size(), off.size());
    for (std::size_t index = 0; index < both; ++index)
    {
      comparison.ordinalDiffers += on[index]->SameAs(*off[index]) ? 0 : 1;
    }
    const std::size_t unpaired = std::max(on.size(), off.size()) - both;
    comparison.ordinalDiffers += static_cast<std::int32_t>(unpaired);
    comparison.ordinalRaised += static_cast<std::int32_t>(both + unpaired);
  }
  return comparison;
}

/// One line for each request of an arm: its kind, when it was drafted, by day and hour of the run,
/// what it asked and how it was answered.
void LogArm(const char* _name, const std::vector<Asked>& _asked)
{
  constexpr std::array<const char*, CommonLogic::REQUEST_KIND_COUNT> KINDS = {"reinforcements", "project", "goods", "found"};
  constexpr std::array<const char*, CommonLogic::REQUEST_ANSWER_COUNT> ANSWERS = {"unanswered", "sent", "refused", "granted", "taken"};
  for (const Asked& asked : _asked)
  {
    const double day = (asked.drafted - GameLogic::FirstWeekTime(1, 0)).InHours() / 24.0 + 1.0;
    const std::string line =
      std::format("  {}: {} drafted on day {:.2f} (slot {}), module {} level {}, {}{}", _name, KINDS[static_cast<std::size_t>(asked.kind)],
                  day, Slot(asked.drafted), static_cast<int>(asked.module), asked.level, ANSWERS[static_cast<std::size_t>(asked.answer)],
                  asked.answered.has_value() ? std::format(" after {:.1f} h", (*asked.answered - asked.drafted).InHours()) : std::string());
    Logger::WriteMessage(line.c_str());
  }
}

/// The median wait, in hours, from a request's drafting to the ruler's answer, over those answered.
[[nodiscard]] double MedianWaitHours(const std::vector<Asked>& _asked)
{
  std::vector<double> waits;
  for (const Asked& asked : _asked)
  {
    if (asked.answered.has_value())
    {
      waits.push_back((*asked.answered - asked.drafted).InHours());
    }
  }
  if (waits.empty())
  {
    return 0.0;
  }
  std::ranges::sort(waits);
  return waits[waits.size() / 2];
}

// The figures as measured for each book on each stream, held as measured
// (Design/Playtests/Rules1-Checks.md). They are the same on every stream: the stream sets the dice and
// the sensors' band, and nothing in the fortnight turns on either. Under either book, no request is
// answered differently. The delay moves when: Defences 2 is asked about a day later with it, Defences
// 1 having landed later, which the slot rule counts once in each arm and the moved count as one.
struct Measured
{
  std::int32_t raisedOn;
  std::int32_t raisedOff;
  std::int32_t same;
  std::int32_t different;
  std::int32_t oneArmOnly;
  std::int32_t moved;
  std::int32_t movedDifferent;
  std::int32_t ordinalDiffers;
};

constexpr std::array<std::array<Measured, STREAMS.size()>, BOOKS.size()> MEASURED = {{
  {{{5, 5, 4, 0, 2, 1, 0, 0}, {5, 5, 4, 0, 2, 1, 0, 0}, {5, 5, 4, 0, 2, 1, 0, 0}}}, // sends the draft
  {{{5, 5, 4, 0, 2, 1, 0, 0}, {5, 5, 4, 0, 2, 1, 0, 0}, {5, 5, 4, 0, 2, 1, 0, 0}}}, // reads the view
}};

} // namespace

// D272, open question 18: the requests a governed colony at Tessaly Reach raises in the span from its
// founding, under the delay at the game's scale and with none, answered by each of the ruler's books.
// Each request is matched across the two arms by its kind and by being raised within one of the
// ruler's slots of the other, nearest first; those left, within MOVED_SLOTS, count as moved. The share
// answered differently, or raised in one arm only, is logged against G1's line of one in five both
// ways, with the count by kind and ordinal beside it; whether it answers question 18 is the owner's
// call.
TEST_CLASS(TessalyTests)
{
public:
  // Split by book, so that each book's six runs are a test of their own and a CI shard of their own.
  static_assert(BOOKS.size() == 2, "Each book of BOOKS needs a test method of its own below.");
  TEST_METHOD(TheDelayAtTessalyKeepsItsMeasuredCountWhenTheBookSendsTheDraft)
  {
    TheDelayKeepsItsMeasuredCount(0);
  }

  TEST_METHOD(TheDelayAtTessalyKeepsItsMeasuredCountWhenTheBookReadsTheView)
  {
    TheDelayKeepsItsMeasuredCount(1);
  }

private:
  /// Both arms on every stream, answered by the book at _book of BOOKS.
  static void TheDelayKeepsItsMeasuredCount(std::size_t _book)
  {
    const char* bookName = BOOKS[_book] == Book::SendsTheDraft ? "the book that sends the draft" : "the book that reads the view";
    Comparison total;
    for (std::size_t stream = 0; stream < STREAMS.size(); ++stream)
    {
      const std::vector<Asked> on = Arm(STREAMS[stream], DELAY_SCALES[0], BOOKS[_book]);
      const std::vector<Asked> off = Arm(STREAMS[stream], DELAY_SCALES[1], BOOKS[_book]);
      const Comparison comparison = Compare(on, off);
      const std::string line = std::format(
        "Tessaly Reach, {}, stream {}: raised {} with the delay and {} without; matched and alike {}, matched and answered "
        "differently {}, in one arm only {} (of them moved and alike {}, moved and answered differently {}); differing {} of {} "
        "by the slot rule, {} of {} counting the moved; by kind and ordinal {} of {}; median wait to an answer {:.1f} h and "
        "{:.1f} h",
        bookName, STREAMS[stream], on.size(), off.size(), comparison.same, comparison.different, comparison.oneArmOnly, comparison.moved,
        comparison.movedDifferent, comparison.Differing(), comparison.raised, comparison.DifferingMoved(), comparison.RaisedMoved(),
        comparison.ordinalDiffers, comparison.ordinalRaised, MedianWaitHours(on), MedianWaitHours(off));
      Logger::WriteMessage(line.c_str());
      LogArm("with the delay", on);
      LogArm("without", off);

      const Measured& measured = MEASURED[_book][stream];
      Assert::AreEqual(measured.raisedOn, static_cast<std::int32_t>(on.size()), L"The colony raised other than the measured requests.");
      Assert::AreEqual(measured.raisedOff, static_cast<std::int32_t>(off.size()), L"The colony raised other than the measured requests.");
      Assert::AreEqual(measured.same, comparison.same, L"The requests answered alike are not as measured.");
      Assert::AreEqual(measured.different, comparison.different, L"The requests answered differently are not as measured.");
      Assert::AreEqual(measured.oneArmOnly, comparison.oneArmOnly, L"The requests raised in one arm only are not as measured.");
      Assert::AreEqual(measured.moved, comparison.moved, L"The requests moved are not as measured.");
      Assert::AreEqual(measured.movedDifferent, comparison.movedDifferent, L"The requests moved are not as measured.");
      Assert::AreEqual(measured.ordinalDiffers, comparison.ordinalDiffers, L"The count by ordinal is not as measured.");
      total += comparison;
    }
    const std::string line =
      std::format("Tessaly Reach, {}, every stream: by the slot rule {} of {} requests differ ({} answered differently, {} in one "
                  "arm only); counting the moved, {} of {}; by kind and ordinal {} of {}; against G1's line of 1 in {}",
                  bookName, total.Differing(), total.raised, total.different, total.oneArmOnly, total.DifferingMoved(), total.RaisedMoved(),
                  total.ordinalDiffers, total.ordinalRaised, LINE_ONE_IN);
    Logger::WriteMessage(line.c_str());
  }
};

} // namespace GameLogicTests
