#pragma once

#include "Drill.h"
#include "RunHost.h"
#include "SeatFeed.h"
#include "Ui.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace GameApp
{

/// The drill's first card, offered at the first launch and from "⋯ › Run the drill again"
/// (Interface.md 11.1).
inline constexpr std::wstring_view DRILL_TITLE = L"The drill";
inline constexpr std::wstring_view DRILL_INVITATION =
  L"Before you take the seat, try a drill: one raid on Home, played on the real screens. The clock stops whenever there is something "
  L"to explain, and jumps ahead when you would only be waiting. Nothing you do here carries into your run.";
inline constexpr std::wstring_view DRILL_BEGIN = L"Begin the drill";
inline constexpr std::wstring_view DRILL_SKIP = L"Skip for now";

/// The drill's last card.
inline constexpr std::wstring_view DRILL_END_TITLE = L"End of the drill";
inline constexpr std::wstring_view DRILL_END =
  L"You read a raid, answered it in person, saw standing orders act while you were away, and changed them. In the real game, the "
  L"waits you skipped are real: hours near home, days at the edge. Your run starts at Monday 07:00.";
inline constexpr std::wstring_view DRILL_TAKE_THE_SEAT = L"Take the seat";
inline constexpr std::wstring_view DRILL_AGAIN = L"Run the drill again";

/// The drill's run, kept apart from the real run (ADR-023): a host of the drill run's own, with
/// nothing that reaches the run folder. _drill as beginDrill filled it, less its save, load, reveal,
/// new run and drill of its own, whatever it was given.
[[nodiscard]] RunHost DrillHostOf(RunHost _drill);

/// The file of the drill's own state in the run folder (ADR-023): beside the run's logs, and neither
/// in Run.sav nor one of the logs.
inline constexpr const wchar_t* DRILL_FILE_NAME = L"Drill.txt";

/// What became of the drill's offer, kept from one launch to the next.
enum class DrillState : std::uint8_t
{
  Unseen,  // never offered: no file, or one this build cannot read
  Offered, // offered, and neither begun to its end nor skipped
  Skipped, // "Skip for now"
  Done     // played to its last card at least once
};

/// The drill's state in _runFolder; Unseen when there is no file or it holds no state.
[[nodiscard]] DrillState ReadDrillState(const std::filesystem::path& _runFolder);

/// Writes _state to the drill's file in _runFolder, and nothing else. True when it did.
[[nodiscard]] bool WriteDrillState(const std::filesystem::path& _runFolder, DrillState _state);

/// Whether the drill is offered, and what the player chose (Interface.md 11.1). It is offered at the
/// first launch, which is a launch with no saved run, and at each launch after until the player
/// skips it or plays it to its end; and it is always there in "⋯". The caller writes State() to
/// the run folder when it changes.
class DrillOffer
{
public:
  DrillOffer(bool _firstLaunch, DrillState _state) noexcept
    : m_state(_state == DrillState::Unseen && _firstLaunch ? DrillState::Offered : _state),
      m_offered(m_state == DrillState::Offered)
  {
  }

  /// Whether the first card is shown now.
  [[nodiscard]] bool Offered() const noexcept
  {
    return m_offered;
  }

  [[nodiscard]] DrillState State() const noexcept
  {
    return m_state;
  }

  /// "Skip for now": the first card goes, and the real run goes on.
  void Skip() noexcept
  {
    m_offered = false;
    m_state = DrillState::Skipped;
  }

  /// "Begin the drill", or "⋯ › Run the drill again".
  void Take() noexcept
  {
    m_offered = false;
  }

  /// The drill's last card was reached.
  void Finish() noexcept
  {
    m_offered = false;
    m_state = DrillState::Done;
  }

private:
  DrillState m_state = DrillState::Unseen;
  bool m_offered = false;
};

/// What a step's coach mark says (Interface.md 11.2): its text, filled from the drill run, and
/// whether "Next" moves on or the player acts on the screen itself.
struct DrillCoach
{
  std::wstring title;
  std::wstring text;
  std::wstring stepOf; // "Step 3 of 9"
  bool next = true;    // "Next" is the primary button; otherwise the action on the screen moves on
};

/// The drill as the client runs it: its own run, reached through its own host, its own clock, and
/// its steps. While it runs, the real run is neither caught up nor saved, and its clock is not read.
class DrillSession
{
public:
  /// Begins a drill through _real's beginDrill. False, and nothing begun, when _real has none or it
  /// could not.
  bool Begin(const RunHost& _real);

  /// Ends the drill and lets its run go. The real run goes on from where it was.
  void End() noexcept;

  [[nodiscard]] bool Active() const noexcept
  {
    return m_drill.has_value();
  }

  /// The drill run's host, for the screens to read and send through while the drill runs.
  [[nodiscard]] const RunHost& Host() const noexcept
  {
    return m_host;
  }

  /// What the seat of the drill run may read, at the drill's clock.
  [[nodiscard]] SeatFeed Feed(const CommonLogic::StarSystem& _system) const;

  /// Moves the drill on from what the player did on this frame. True when it moved on.
  bool Update(const CommonLogic::DrillEvents& _events);

  [[nodiscard]] const std::optional<CommonLogic::Drill>& Model() const noexcept
  {
    return m_drill;
  }

  /// The coach mark of the step being shown, or none once the drill has ended.
  [[nodiscard]] std::optional<DrillCoach> Coach(const CommonLogic::StarSystem& _system) const;

private:
  RunHost m_host;
  std::optional<CommonLogic::Drill> m_drill;
};

/// Step 7's coach text (Interface.md 11.2): the siege at _place, which the raiders reached at _arrived
/// there and standing orders held, _skipped after the last step. When something needs the player
/// first, the headline leads with it, and the text says so and names it, read from _feed's Briefing.
[[nodiscard]] std::wstring DrillSiegeText(const SeatFeed& _feed, std::wstring_view _place, std::optional<CommonLogic::SimTime> _arrived,
                                          CommonLogic::SimDuration _skipped);

/// The band across the top of every drill screen (Interface.md 11.1): "DRILL · nothing here is
/// real · clock paused", in the motion violet, with a striped edge.
void ShowDrillBand(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, bool _clockRunning);
[[nodiscard]] float DrillBandHeight(const NeuronClient::Ui& _ui);
[[nodiscard]] std::wstring DrillBandText(bool _clockRunning);

} // namespace GameApp
