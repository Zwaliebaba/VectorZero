#include "pch.h"

#include "ScreenMetrics.h"

#include <algorithm>
#include <cmath>

namespace NeuronClient
{

double NominalPixelsPerMillimeter(float _dpiScale) noexcept
{
  return static_cast<double>(_dpiScale) * NOMINAL_DOTS_PER_INCH / MILLIMETERS_PER_INCH;
}

ScreenMetrics MetricsFor(std::optional<EdidSize> _size, std::uint32_t _widthPixels, std::uint32_t _heightPixels, float _dpiScale) noexcept
{
  ScreenMetrics metrics;
  metrics.pixelsPerMillimeter = NominalPixelsPerMillimeter(_dpiScale);

  if (!_size.has_value() || _widthPixels == 0 || _heightPixels == 0)
  {
    return metrics;
  }

  const double diagonalPixels = std::hypot(static_cast<double>(_widthPixels), static_cast<double>(_heightPixels));
  const double diagonalMillimeters =
    std::hypot(static_cast<double>(_size->widthMillimeters), static_cast<double>(_size->heightMillimeters));
  const double physical = diagonalPixels / diagonalMillimeters;
  if (physical < SMALLEST_PHYSICAL_PIXELS_PER_MILLIMETER || physical > LARGEST_PHYSICAL_PIXELS_PER_MILLIMETER)
  {
    return metrics;
  }

  metrics.physicalSizeKnown = true;
  metrics.pixelsPerMillimeter = std::max(physical, metrics.pixelsPerMillimeter);
  return metrics;
}

} // namespace NeuronClient
