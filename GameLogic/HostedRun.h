#pragma once

#include "Ids.h"
#include "Ledger.h"
#include "OperationPlan.h"
#include "Order.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "RunLog.h"
#include "RunRecorder.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Universe.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameLogic
{

/// The seed and the stream the first run of VectorZero.exe is built from, and the stream of every
/// run a developer starts. A raid seed of its own replaces the seed's raids, not the run's dice.
inline constexpr std::uint64_t HOSTED_RUN_SEED = 20261205;
inline constexpr std::uint64_t HOSTED_RUN_STREAM = 1;

/// The three logs the server fills in the run folder (MvpPlan 3.8, section 15, ADR-019).
inline constexpr std::string_view CHOICES_FILE_NAME = "Choices.csv";
inline constexpr std::string_view EVENTS_FILE_NAME = "Events.log";
inline constexpr std::string_view BELIEFS_FILE_NAME = "Beliefs.log";

/// The file the reveal of the truth writes to in the run folder, beside Events.log (MvpPlan 3.8).
inline constexpr std::string_view TRUTH_FILE_NAME = "Truth.log";

/// The run the one-process server holds for the client (ADR-016): the Ruler's Desk of section 12,
/// with its convoys and its raids, caught up to the client's clock. What the client may read of it
/// is the seat's view, the seat's brief and where the seat is; what the client may do is draft and
/// send orders as the seat, start a new run, and ask for the truth to be written to a file.
class HostedRun
{
public:
  /// What kind of raids a run has.
  enum class Raids : std::uint8_t
  {
    Fortnight, // a fortnight drawn by the raid generator (section 14)
    OneRaid,   // the first raid of that fortnight alone: the test scenario of S4.8
    Drill      // that raid alone and no convoys: the drill's run (ADR-023), so the raid leads its Briefing
  };

  /// The first run: a generated fortnight from HOSTED_RUN_SEED, at the playtest's delay scale.
  HostedRun();

  /// Replaces the run with a new one at sim time 0: at _delayScaleHundredths, with _raids drawn from
  /// _raidSeed. False, and the run unchanged, when the run cannot be built.
  bool Begin(std::int32_t _delayScaleHundredths, std::uint64_t _raidSeed, Raids _raids);

  /// Fires every event due up to _now. A time before the run's own changes nothing.
  void CatchUp(CommonLogic::SimTime _now);

  [[nodiscard]] CommonLogic::SimTime Now() const noexcept
  {
    return m_desk->universe.Now();
  }
  [[nodiscard]] std::int32_t DelayScaleHundredths() const noexcept
  {
    return m_desk->universe.DelayScaleHundredths();
  }

  // ── What the seat may read ──────────────────────────────────────────────────────────────────────

  [[nodiscard]] const CommonLogic::PlaceView& View() const
  {
    return m_desk->universe.View(m_desk->seat);
  }
  [[nodiscard]] const CommonLogic::SeatBrief& Brief() const noexcept
  {
    return m_brief;
  }
  /// Where the seat is now, as it knows itself (D5): aboard the court ship, docked or on its flight.
  [[nodiscard]] CommonLogic::SeatLocation SeatNow() const;

  // ── What the seat may do ────────────────────────────────────────────────────────────────────────

  [[nodiscard]] std::optional<CommonLogic::OrderMoments> Draft(const CommonLogic::OrderRequest& _request) const;
  [[nodiscard]] std::optional<CommonLogic::OperationPreview> Preview(const CommonLogic::OrderRequest& _request) const;
  std::optional<std::uint64_t> Submit(const CommonLogic::OrderRequest& _request);

  // ── Saving (MvpPlan 3.7, ADR-006 run-file frame 1) ─────────────────────────────────────────────────

  /// The universe's own save, which Run.sav carries.
  [[nodiscard]] std::vector<std::byte> SaveBytes() const;

  /// Replaces the run with the universe _bytes hold, as LoadUniverse reads them. False, and the run
  /// unchanged, when they are refused. The save carries the raiders' base (ADR-006, universe format 7).
  bool Restore(std::vector<std::byte> _bytes, std::int32_t _delayScaleHundredths);

  // ── The logs (S4.9b, ADR-019) ──────────────────────────────────────────────────────────────────

  /// Appends to Choices.csv, Events.log and Beliefs.log in _runFolder what the run has recorded
  /// since the last call, each file started with its header when it is new. The first call after a
  /// run begins or is restored numbers its events after the last in Events.log. False when a file
  /// cannot be written.
  bool WriteLogs(const std::filesystem::path& _runFolder);

  /// Everything recorded since the run began or was restored, for checking that the logs agree.
  [[nodiscard]] const CommonLogic::RunLogs& Recorded() const noexcept
  {
    return m_recorder->Released();
  }

  // ── The developer's reveal (MvpPlan 3.8, ADR-015) ──────────────────────────────────────────────

  /// Appends the true state now to Truth.log in _runFolder. False when the file cannot be written.
  bool RevealTruth(const std::filesystem::path& _runFolder) const;

private:
  /// A recorder for the run in hand, given to its universe.
  void Attach();

  /// The row of Choices.csv for _request, sent by the seat now as _drafted, if it is a choice:
  /// an answer, a standing answer or an operation.
  [[nodiscard]] std::optional<CommonLogic::ChoiceRecord> InPersonChoice(const CommonLogic::OrderRequest& _request,
                                                                        const std::optional<CommonLogic::OrderMoments>& _drafted) const;

  std::unique_ptr<RulersDesk> m_desk;
  CommonLogic::SeatBrief m_brief;
  std::unique_ptr<RunRecorder> m_recorder;
  bool m_logsContinued = false; // the first WriteLogs since the recorder began has been made
};

/// The true state of _universe at its own time, as the lines of one reveal: a header line with the
/// time and the delay scale, then a line for each force, each settlement and each store, each line
/// ended by CR LF, and an empty line after them. Bodies are named as the universe's system names
/// them, the raiders' base included.
[[nodiscard]] std::string FormatTruth(const Universe& _universe);

/// The universe _bytes hold, as Universe::Load reads them, if its delay scale is
/// _delayScaleHundredths: Run.sav holds the scale twice, in the universe and in the client's marks,
/// and a file where the two differ is refused. Nothing when either check fails.
[[nodiscard]] std::optional<Universe> LoadUniverse(std::vector<std::byte> _bytes, std::int32_t _delayScaleHundredths);

/// Where the seat of _desk is now, as it knows itself (D5): aboard the court ship, docked or on its
/// flight.
[[nodiscard]] CommonLogic::SeatLocation SeatLocationOf(const RulersDesk& _desk);

/// What the seat of _desk knows of its own empire from the start of the run (ADR-016).
[[nodiscard]] CommonLogic::SeatBrief BriefOf(const RulersDesk& _desk);

} // namespace GameLogic
