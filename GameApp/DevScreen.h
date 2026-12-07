#pragma once

#include "DevControls.h"
#include "RunMarks.h"
#include "SimTime.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace GameApp
{

/// What the developer asked for on this frame. The client carries it out through DevControls.
struct DevAction
{
  std::optional<std::int64_t> speedFactor;
  std::optional<CommonLogic::SimDuration> jump;
  std::optional<NewRunRequest> newRun;
  bool revealTruth = false; // ask the server to write the truth to the run folder
  bool openBase = false;    // open the base view over its fixture (ADR-030)
  bool close = false;
};

/// The page of developer controls, behind --dev (MvpPlan 3.8): the speed, jump ahead, a new run at
/// a chosen delay scale, with a fortnight of raids generated from a seed or the one raid of S4.8's
/// test scenario, and the reveal of the truth, which the server writes to the run folder. The seed is
/// stepped with buttons, because there is no text entry anywhere (MvpPlan 3.10).
class DevScreen
{
public:
  [[nodiscard]] DevAction Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::int64_t _speedFactor, const RunMarks& _marks,
                               CommonLogic::SimTime _now, std::wstring_view _status);

private:
  std::size_t m_scale = 0;
  bool m_generatedRaids = false;
  std::uint64_t m_raidSeed = 1;
};

} // namespace GameApp
