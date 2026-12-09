#pragma once

namespace NeuronClient
{

// The design system's tokens that are not colours (Design/UIDesignSystem.md, ADR-047). The colours are the
// Theme's (Ui.h). A screen reads its durations, surfaces and measures from here, so that one change
// here changes every screen, and no screen invents a value of its own for one of these.

// Motion. Every motion in the interface says something about the world: the pulse is a thing under way
// now, the new mark is a thing not yet seen, the flash is a value that just changed. None loops faster
// than the pulse, and nothing flashes for good.
inline constexpr double MOTION_PULSE_PERIOD_SECONDS = 2.0;  // LIVE and the job being built (D201)
inline constexpr double MOTION_NEW_ITEM_SECONDS = 12.0;     // an operation the player has not seen stays marked
inline constexpr double MOTION_CHANGE_FLASH_SECONDS = 1.5;  // a figure that changed is lit, then eases back
inline constexpr double MOTION_ORBIT_PERIOD_SECONDS = 90.0; // a docked ship's slow turn round the base

// Surfaces laid over the world. A panel is translucent, so that the world shows under it; only a
// sheet that asks for a decision is close to opaque.
inline constexpr float SURFACE_OVERLAY_ALPHA = 0.80f; // a panel floating over the world
inline constexpr float SURFACE_CARD_ALPHA = 0.55f;    // a card inside a panel
inline constexpr float SURFACE_SHEET_ALPHA = 0.94f;   // a sheet that asks for a decision
inline constexpr float HAIRLINE_ALPHA = 0.25f;        // a rule or an outline that only separates

// Measures, in millimetres, so that they hold at every density (ADR-008).
inline constexpr double CORNER_MILLIMETERS = 0.5;
inline constexpr double PANEL_PADDING_MILLIMETERS = 2.5;
inline constexpr double METER_HEIGHT_MILLIMETERS = 0.7;

// A store's meter turns amber once it is this full while it still fills: it is near its limit, and what
// passes the limit is lost (D127).
inline constexpr float METER_NEAR_FULL_SHARE = 0.9f;

} // namespace NeuronClient
