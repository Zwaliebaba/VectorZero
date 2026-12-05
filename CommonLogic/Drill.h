#pragma once

#include "Ids.h"
#include "PlaceView.h"
#include "SimTime.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace CommonLogic
{

// The drill of Interface.md 11: nine steps over a run of its own, the one-raid run, with the clock
// paused while each is explained and run ahead between them (ADR-023). This is its model: which
// step it is on, what the player must do to move on, how far the clock runs before a step, and the
// checks, read from the drill run's seat view and from what the screens report the player did. It
// knows nothing of the real run, and nothing of any screen.

/// The nine steps (Interface.md 11.2).
enum class DrillStep : std::uint8_t
{
  Briefing = 0,       // the headline: nothing has reached you yet
  AboardTheCourtShip, // the top bar: every report is old news
  RaidCard,           // the raid card of Home
  DelayBar,           // the two clocks
  Answers,            // choose an answer, and send it
  OrderOnItsWay,      // the In motion card, until the order is confirmed
  Siege,              // two days later: Tuve under siege, handled for you
  StandingOrders,     // change a standing order of Home, and send it
  RaidOver            // the raid is over: done for now
};

inline constexpr std::size_t DRILL_STEP_COUNT = 9;

/// What the player does to move on from a step.
enum class DrillAct : std::uint8_t
{
  Next,               // taps Next
  OpenRaidCard,       // opens the raid card
  SendAnswer,         // sends an answer to the drill's region
  OpenSiegeReport,    // opens the report of the siege
  SendStandingChange, // sends a change of standing order or of odds to the drill's region
  DoneForNow          // taps Done for now, and the end of the visit is shown
};

/// What the clock runs to before a step is shown.
enum class DrillWait : std::uint8_t
{
  None,
  RaidHeard,       // an open "unknown contact inbound" situation of the region has reached the seat
  AnswerConfirmed, // the answer sent at the answers step has been acknowledged
  SiegeHeard,      // standing orders are heard to have answered a siege in the region
  RaidOver         // a siege of the region is heard to have ended, or, with none, every inbound situation
};

struct DrillStepDesc
{
  DrillStep step = DrillStep::Briefing;
  DrillWait wait = DrillWait::None;
  DrillAct act = DrillAct::Next;
  SimDuration longest; // how far the clock may run for the wait; past it, the step is skipped
};

/// The steps in order, as Interface.md 11.2 lists them.
inline constexpr std::array<DrillStepDesc, DRILL_STEP_COUNT> DRILL_STEPS = {{
  {DrillStep::Briefing, DrillWait::None, DrillAct::Next, {}},
  {DrillStep::AboardTheCourtShip, DrillWait::None, DrillAct::Next, {}},
  {DrillStep::RaidCard, DrillWait::RaidHeard, DrillAct::OpenRaidCard, SimDuration::Days(1)},
  {DrillStep::DelayBar, DrillWait::None, DrillAct::Next, {}},
  {DrillStep::Answers, DrillWait::None, DrillAct::SendAnswer, {}},
  {DrillStep::OrderOnItsWay, DrillWait::AnswerConfirmed, DrillAct::Next, SimDuration::Days(1)},
  {DrillStep::Siege, DrillWait::SiegeHeard, DrillAct::OpenSiegeReport, SimDuration::Days(5)},
  {DrillStep::StandingOrders, DrillWait::None, DrillAct::SendStandingChange, {}},
  {DrillStep::RaidOver, DrillWait::RaidOver, DrillAct::DoneForNow, SimDuration::Days(5)},
}};

/// The clock runs ahead this far at a time while it waits.
inline constexpr SimDuration DRILL_CLOCK_STEP = SimDuration::Minutes(1);

/// What the screens report the player did on a frame.
struct DrillEvents
{
  bool next = false;
  bool raidCardOpened = false;
  bool siegeReportOpened = false;
  bool visitEnded = false;
};

/// The drill run, as the drill reaches it: the run's clock is run ahead by catchUp, and the seat's
/// view is read by view. Both are the drill run's, never the real run's.
struct DrillWorld
{
  std::function<void(SimTime)> catchUp;
  std::function<const PlaceView&()> view;
};

/// The drill's progress through its steps.
class Drill
{
public:
  /// A drill of the raid on _region, whose run starts at _start.
  Drill(PlaceId _region, SimTime _start) noexcept;

  /// The step being shown, or none once the drill has ended.
  [[nodiscard]] std::optional<DrillStep> Step() const noexcept;

  /// Its number, counted from 1, as "Step {n} of 9" shows it.
  [[nodiscard]] std::size_t StepNumber() const noexcept
  {
    return m_index + 1;
  }

  [[nodiscard]] bool Ended() const noexcept
  {
    return m_index >= DRILL_STEP_COUNT;
  }

  /// The drill's clock: where the drill run stands. It stands still while a step is shown.
  [[nodiscard]] SimTime Now() const noexcept
  {
    return m_now;
  }

  /// How far the clock ran ahead before the step being shown, which its text says.
  [[nodiscard]] SimDuration Skipped() const noexcept
  {
    return m_ranAhead;
  }

  /// The steps passed over because what they wait for did not happen in time: "This time the
  /// raiders turned away, so there is no siege to read."
  [[nodiscard]] const std::vector<DrillStep>& PassedOver() const noexcept
  {
    return m_passedOver;
  }

  /// The answer the player sent at the answers step, once sent.
  [[nodiscard]] std::optional<std::uint64_t> Answer() const noexcept
  {
    return m_answer;
  }

  /// Reads what the player did on this frame against the drill run, and moves on when the step's
  /// check passes: to the next step, running the clock through _world to what that step waits for.
  /// True when it moved on.
  bool Update(const DrillEvents& _events, const DrillWorld& _world);

private:
  [[nodiscard]] bool Passed(const DrillEvents& _events, const PlaceView& _view);
  [[nodiscard]] bool Waited(DrillWait _wait, const PlaceView& _view) const;
  void Enter(std::size_t _index, const DrillWorld& _world);

  PlaceId m_region;
  SimTime m_now;
  SimTime m_stepStarted;
  SimDuration m_ranAhead;
  std::size_t m_index = 0;
  std::optional<std::uint64_t> m_answer;
  std::vector<DrillStep> m_passedOver;
};

} // namespace CommonLogic
