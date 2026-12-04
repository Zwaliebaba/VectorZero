#pragma once

#include "WindowsHeaders.h"

#include "Edid.h"
#include "ScreenMetrics.h"

#include <optional>

namespace NeuronClient
{

/// The size the display behind _monitor reports in its EDID, read from the registry through the
/// display configuration and SetupAPI. Nothing when there is no EDID to read: a remote session, a
/// virtual display, or a display that does not say (ADR-008).
[[nodiscard]] std::optional<EdidSize> MonitorSize(HMONITOR _monitor);

/// How many pixels make a millimetre on _monitor, shown at Windows' scale _dpiScale (ADR-008).
[[nodiscard]] ScreenMetrics MonitorMetrics(HMONITOR _monitor, float _dpiScale);

} // namespace NeuronClient
