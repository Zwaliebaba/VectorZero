#pragma once

#include "Drill.h"
#include "RunHost.h"
#include "SeatFeed.h"
#include "Ui.h"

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

/// Whether the drill is offered, and what the player chose (Interface.md 11.1). It is offered at the
/// first launch, which is a launch with no saved run, until the player begins it or skips it; and
/// it is always there in "⋯".
class DrillOffer
{
public:
  explicit DrillOffer(bool _firstLaunch) noexcept
    : m_offered(_firstLaunch)
  {
  }

  /// Whether the first card is shown now.
  [[nodiscard]] bool Offered() const noexcept
  {
    return m_offered;
  }

  /// "Skip for now": the first card goes, and the real run begins.
  void Skip() noexcept
  {
    m_offered = false;
  }

  /// "Begin the drill", or "⋯ › Run the drill again".
  void Take() noexcept
  {
    m_offered = false;
  }

private:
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

/// The band across the top of every drill screen (Interface.md 11.1): "DRILL · nothing here is
/// real · clock paused", in the motion violet, with a striped edge.
void ShowDrillBand(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, bool _clockRunning);
[[nodiscard]] float DrillBandHeight(const NeuronClient::Ui& _ui);
[[nodiscard]] std::wstring DrillBandText(bool _clockRunning);

} // namespace GameApp
