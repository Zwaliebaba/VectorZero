#pragma once

#include "Geometry.h"
#include "ScreenMetrics.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronClient
{

/// The two minimum sizes of MvpPlan 3.9. A touch target is never smaller than this, whatever is
/// drawn on it; body text never has a smaller em.
inline constexpr double MINIMUM_TARGET_MILLIMETERS = 9.0;
inline constexpr double MINIMUM_BODY_EM_MILLIMETERS = 3.5;

/// The size classes, by the width of the client area: one column below the first, two panes up to
/// the second, three above it (MvpPlan 3.9). The one-column layout is designed first.
inline constexpr double ONE_COLUMN_BELOW_MILLIMETERS = 180.0;
inline constexpr double TWO_PANES_UP_TO_MILLIMETERS = 290.0;

/// Used with a keyboard and a pointer, three panes start at this width instead (ADR-048): a laptop
/// of 12.4 to 13.5 inches is 260 to 290 mm wide, as wide as a tablet, but it is read from further
/// away and not held, and its owner expects the desktop's layout on it.
inline constexpr double MOUSE_THREE_PANES_FROM_MILLIMETERS = 250.0;

enum class SizeClass : std::uint8_t
{
  OneColumn,
  TwoPanes,
  ThreePanes
};

[[nodiscard]] SizeClass SizeClassFor(float _widthPixels, const ScreenMetrics& _metrics) noexcept;

/// The number of panes a size class lays out side by side.
[[nodiscard]] std::size_t PaneCount(SizeClass _sizeClass) noexcept;

/// The rectangle that takes touches for something drawn as _visual: the visual itself, grown
/// about its centre to at least _minimumPixels in each direction.
[[nodiscard]] Rect TargetFor(const Rect& _visual, float _minimumPixels) noexcept;

/// The drawing layers a target can be on (ADR-022). The overlay is drawn after the page, and its
/// targets are tested before the page's: what an open popover or a coach mark covers takes no touch.
enum class HitLayer : std::uint8_t
{
  Page,          // everything a screen draws
  OverlayCover,  // what an overlay covers: a popover's panel, a coach mark's veil, the tap that closes
  OverlayContent // what is drawn inside an overlay: its buttons and options
};

/// Something that can be touched: what is drawn, and the larger rectangle that takes the touch.
struct HitTarget
{
  std::uint64_t id = 0;
  Rect visual;
  Rect target;
  HitLayer layer = HitLayer::Page;
};

/// Which target a touch at _point is for. Only the targets of the highest layer that has one
/// containing the point are considered, so a target under an overlay takes no touch. Of those, the
/// one whose visual is nearest to the point wins, so two small marks close together each keep the
/// touches nearer to them; on a tie, the one drawn last, which is on top. Nothing when no target
/// contains the point.
[[nodiscard]] std::optional<std::uint64_t> HitTest(std::span<const HitTarget> _targets, Point _point) noexcept;

/// Splits rows of the given heights into pages no taller than _pageHeight, with _gapPixels between
/// rows, keeping every row whole. Returns the index of the first row of each page. A row taller
/// than a page has a page of its own. There is always at least one page, even with no rows.
[[nodiscard]] std::vector<std::size_t> Paginate(std::span<const float> _rowHeights, float _pageHeight, float _gapPixels);

/// _area divided into _count columns of equal width with _gapPixels between them.
[[nodiscard]] std::vector<Rect> Columns(const Rect& _area, std::size_t _count, float _gapPixels);

/// _area divided into a grid of _columns × _rows equal cells with _gapPixels between them, row by
/// row from the top left.
[[nodiscard]] std::vector<Rect> GridCells(const Rect& _area, std::size_t _columns, std::size_t _rows, float _gapPixels);

} // namespace NeuronClient
