#pragma once

#include "Framing.h"
#include "MapCamera.h"
#include "MapMarks.h"
#include "PlaceView.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Ui.h"

#include <optional>
#include <span>
#include <vector>

namespace GameApp
{

/// The map of beliefs (MvpPlan 3.10, S5.1, S5.2): Arden's orbits and bodies, the seat, the seat's
/// own forces along the plans it last heard of, and the tracks of its view in their four states.
/// It opens on one of the three fixed framings of S2.5; the wheel, a pinch and two buttons zoom it
/// freely from MAP_NARROWEST_VIEW_METERS to MAP_WIDEST_VIEW_METERS across, and a drag pans it.
/// Every mark has a 9 mm target; a touch that two or more targets hold opens a chooser that names
/// them, and the one chosen is described above the map.
class MapScreen
{
public:
  /// Draws the map of _feed in _area and handles the input of the frame. It reads the seat's view,
  /// where the seat is, the client's Arden and clock, and the names of the brief's forces, and
  /// nothing else (MvpPlan 3.5). Returns how many seconds of sim time may pass before it must be
  /// drawn again.
  [[nodiscard]] double Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed);

  /// The next frame puts the view on _kind.
  void Frame(FramingKind _kind) noexcept
  {
    m_pendingFraming = _kind;
  }

  /// The fixed framing the view is on, or nothing once it has been zoomed or panned freely.
  [[nodiscard]] std::optional<FramingKind> Framed() const noexcept
  {
    return m_framing;
  }

  [[nodiscard]] const MapCamera& View() const noexcept
  {
    return m_camera;
  }

  /// The mark described above the map, if any.
  [[nodiscard]] std::optional<MapMark> Selected() const noexcept
  {
    return m_selected;
  }

  /// Whether the chooser is open, and what it offers.
  [[nodiscard]] std::span<const MapMark> Choices() const noexcept
  {
    return m_choices;
  }

private:
  MapCamera m_camera;
  std::optional<FramingKind> m_pendingFraming = FramingKind::Neighborhood;
  std::optional<FramingKind> m_framing;
  std::vector<MapMark> m_marks;   // as drawn on the last frame, which is what a touch is matched against
  std::vector<MapMark> m_choices; // the chooser is open while this holds anything
  std::optional<MapMark> m_selected;
  bool m_panning = false;
};

} // namespace GameApp
