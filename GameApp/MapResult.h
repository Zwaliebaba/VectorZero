#pragma once

#include "Framing.h"
#include "Ids.h"
#include "MapSubject.h"

#include <optional>

namespace GameApp
{

/// What a frame of the system view asks of the screens round it.
struct MapResult
{
  double redrawAfterSimSeconds = LONGEST_REDRAW_SECONDS; // how much sim time may pass before it must be drawn again
  std::optional<MapSubject> chosen;                      // the player chose this on the map in this frame
  std::optional<CommonLogic::ForceId> openCard;          // "Open its card" was pressed for this contact
  bool starShown = false;                                // the star was drawn: its surface animates (ADR-043)
  bool moving = false;                                   // the system view still eases to where it was asked (Game/System-Map.md 2.19, M34)
  bool again = false; // the 3D system view: the selection tapped again, the view not moved since the tap that chose it (M15)
};

} // namespace GameApp
