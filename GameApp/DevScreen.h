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
  bool revealTruth = false;   // ask the server to write the truth to the run folder
  bool measureLights = false; // run the measure of the lamps' lights, which writes into the run folder (ADR-078)
  bool close = false;
};

/// The page of developer controls, behind --dev (MvpPlan 3.8): the speed, jump ahead, a new first
/// week at a chosen delay scale, and the reveal of the truth, which the server writes to the run
/// folder. The Ruler's Desk's runs, with raids from a seed, went with it (SA.9).
class DevScreen
{
public:
  [[nodiscard]] DevAction Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, std::int64_t _speedFactor, const RunMarks& _marks,
                               CommonLogic::SimTime _now, std::wstring_view _status);

private:
  std::size_t m_scale = 0;
};

} // namespace GameApp
