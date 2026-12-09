#include "pch.h"

#include "Layout.h"

#include <algorithm>

namespace NeuronClient
{
SizeClass SizeClassFor(float _widthPixels, const ScreenMetrics& _metrics) noexcept
{
  const double widthMillimeters = _metrics.Millimeters(_widthPixels);
  if (widthMillimeters < ONE_COLUMN_BELOW_MILLIMETERS)
    return SizeClass::OneColumn;
  const bool twoPanes = _metrics.interaction == InteractionMode::Mouse ? widthMillimeters < MOUSE_THREE_PANES_FROM_MILLIMETERS
                                                                       : widthMillimeters <= TWO_PANES_UP_TO_MILLIMETERS;
  if (twoPanes)
    return SizeClass::TwoPanes;
  return SizeClass::ThreePanes;
}

std::size_t PaneCount(SizeClass _sizeClass) noexcept
{
  switch (_sizeClass)
  {
  case SizeClass::OneColumn:
    return 1;
  case SizeClass::TwoPanes:
    return 2;
  case SizeClass::ThreePanes:
    return 3;
  }
  return 1;
}

Rect TargetFor(const Rect& _visual, float _minimumPixels) noexcept
{
  const float growX = std::max(0.0f, (_minimumPixels - _visual.Width()) * 0.5f);
  const float growY = std::max(0.0f, (_minimumPixels - _visual.Height()) * 0.5f);

  return {_visual.left - growX, _visual.top - growY, _visual.right + growX, _visual.bottom + growY};
}

std::optional<std::uint64_t> HitTest(std::span<const HitTarget> _targets, Point _point) noexcept
{
  std::optional<std::uint64_t> best;
  HitLayer bestLayer = HitLayer::Page;
  float bestDistance = 0.0f;

  for (const HitTarget& target : _targets)
  {
    if (!target.target.Contains(_point))
      continue;
    if (best.has_value() && target.layer < bestLayer)
      continue;
    const float distance = DistanceTo(target.visual, _point);
    if (!best.has_value() || target.layer > bestLayer || distance <= bestDistance)
    {
      best = target.id;
      bestLayer = target.layer;
      bestDistance = distance;
    }
  }
  return best;
}

std::vector<std::size_t> Paginate(std::span<const float> _rowHeights, float _pageHeight, float _gapPixels)
{
  std::vector<std::size_t> firstRows = {0};
  float used = 0.0f;
  for (std::size_t row = 0; row < _rowHeights.size(); ++row)
  {
    const bool pageIsEmpty = firstRows.back() == row;
    const float needed = pageIsEmpty ? _rowHeights[row] : used + _gapPixels + _rowHeights[row];
    if (!pageIsEmpty && needed > _pageHeight)
    {
      firstRows.push_back(row);
      used = _rowHeights[row];
      continue;
    }
    used = needed;
  }
  return firstRows;
}

std::vector<Rect> Columns(const Rect& _area, std::size_t _count, float _gapPixels)
{
  return GridCells(_area, _count, 1, _gapPixels);
}

std::vector<Rect> GridCells(const Rect& _area, std::size_t _columns, std::size_t _rows, float _gapPixels)
{
  std::vector<Rect> cells;
  if (_columns == 0 || _rows == 0)
    return cells;
  const auto columns = static_cast<float>(_columns);
  const auto rows = static_cast<float>(_rows);
  const float width = (_area.Width() - _gapPixels * (columns - 1.0f)) / columns;
  const float height = (_area.Height() - _gapPixels * (rows - 1.0f)) / rows;
  cells.reserve(_columns * _rows);
  for (std::size_t row = 0; row < _rows; ++row)
  {
    const float top = _area.top + static_cast<float>(row) * (height + _gapPixels);
    for (std::size_t column = 0; column < _columns; ++column)
    {
      const float left = _area.left + static_cast<float>(column) * (width + _gapPixels);
      cells.push_back({left, top, left + width, top + height});
    }
  }
  return cells;
}
} // namespace NeuronClient
