#pragma once

#include "Edid.h"

#include <cstdint>
#include <optional>

namespace NeuronClient
{

inline constexpr double MILLIMETERS_PER_INCH = 25.4;

/// The density Windows assumes for a scale of 100%: one device-independent pixel is 1/96 inch.
inline constexpr double NOMINAL_DOTS_PER_INCH = 96.0;

/// A physical density outside these bounds comes from an EDID that is wrong, not from a screen:
/// 38 to 1,016 pixels per inch.
inline constexpr double SMALLEST_PHYSICAL_PIXELS_PER_MILLIMETER = 1.5;
inline constexpr double LARGEST_PHYSICAL_PIXELS_PER_MILLIMETER = 40.0;

/// How the machine is being used, as Windows says it (ADR-048): Touch while it is held and touched,
/// as a tablet is, and Mouse while it is used with a keyboard and a pointer, as a laptop or a desktop
/// is. A 2-in-1 moves between the two as its keyboard is folded back or attached.
enum class InteractionMode : std::uint8_t
{
  Touch,
  Mouse
};

/// How many pixels make a millimetre on the screen the window is on (ADR-008). Every size the
/// interface states in millimetres goes through here.
struct ScreenMetrics
{
  double pixelsPerMillimeter = NOMINAL_DOTS_PER_INCH / MILLIMETERS_PER_INCH;
  bool physicalSizeKnown = false; // the display reported a size that was believed
  // How the screen is used. Touch where nothing says otherwise, which is the layout as it was before
  // the mode was read: a test, the preview, or a Windows that does not say (ADR-048).
  InteractionMode interaction = InteractionMode::Touch;

  [[nodiscard]] float Pixels(double _millimeters) const noexcept
  {
    return static_cast<float>(_millimeters * pixelsPerMillimeter);
  }
  [[nodiscard]] double Millimeters(float _pixels) const noexcept
  {
    return static_cast<double>(_pixels) / pixelsPerMillimeter;
  }
};

/// The density Windows' scale factor implies: 96 pixels per inch at 100%.
[[nodiscard]] double NominalPixelsPerMillimeter(float _dpiScale) noexcept;

/// The metrics of a monitor of _widthPixels × _heightPixels that reports _size, shown at Windows'
/// scale _dpiScale. The density is the physical one where the reported size is believable, and it
/// is never less than the nominal one: a player who raised Windows' scale gets a larger interface,
/// and no setting makes it smaller than the millimetres it is designed in. The diagonal is used, so
/// a tablet turned on its side gives the same answer.
[[nodiscard]] ScreenMetrics MetricsFor(std::optional<EdidSize> _size, std::uint32_t _widthPixels, std::uint32_t _heightPixels,
                                       float _dpiScale) noexcept;

} // namespace NeuronClient
