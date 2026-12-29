#pragma once

#include <cstdint>

namespace NeuronClient
{

// The design system's tokens that are not colours (Design/UIDesignSystem.md, ADR-047). The colours are the
// Theme's (Ui.h). A screen reads its durations, surfaces and measures from here, so that one change
// here changes every screen, and no screen invents a value of its own for one of these.

// Motion. Every motion in the interface says something about the world: the pulse is a thing under way
// now, the new mark is a thing not yet seen, the flash is a value that just changed. None loops faster
// than the pulse, and nothing flashes for good.
inline constexpr double MOTION_PULSE_PERIOD_SECONDS = 2.0; // LIVE and the job being built (D201)
inline constexpr double MOTION_NEW_ITEM_SECONDS = 12.0;    // an operation the player has not seen stays marked
inline constexpr double MOTION_CHANGE_FLASH_SECONDS = 1.5; // a figure that changed is lit, then eases back

inline constexpr std::int64_t FRAME_MILLISECONDS = 16;
inline constexpr std::int64_t PRESS_MILLISECONDS = 55;
inline constexpr std::int64_t RELEASE_MILLISECONDS = 90;
inline constexpr std::int64_t CANCEL_MILLISECONDS = 65;
inline constexpr std::int64_t TAB_MILLISECONDS = 160;
inline constexpr std::int64_t SWITCH_MILLISECONDS = 120;
inline constexpr std::int64_t SELECTION_MILLISECONDS = 180;
inline constexpr std::int64_t FOLD_MILLISECONDS = 200;
inline constexpr std::int64_t SHEET_MILLISECONDS = 170;
inline constexpr std::int64_t SHEET_CLOSE_MILLISECONDS = 120;
inline constexpr std::int64_t POPOVER_OPEN_MILLISECONDS = 110;
inline constexpr std::int64_t POPOVER_CLOSE_MILLISECONDS = 80;
inline constexpr std::int64_t OPTION_BAR_MILLISECONDS = 100;
inline constexpr std::int64_t COACH_MILLISECONDS = 140;
inline constexpr std::int64_t RULE_MILLISECONDS = 160;
inline constexpr std::int64_t EMPHASIS_MILLISECONDS = 800;
inline constexpr std::int64_t ERROR_HOLD_MILLISECONDS = 200;
inline constexpr std::int64_t ERROR_FADE_MILLISECONDS = 600;
inline constexpr std::int64_t NOTICE_MILLISECONDS = 2400;
inline constexpr std::int64_t CONFIRM_MILLISECONDS = 360;
inline constexpr double SHEET_EDGE_MILLIMETERS = 1.5;
inline constexpr double POPOVER_EDGE_MILLIMETERS = 0.6;
inline constexpr double CONFIRM_OFFSET_MILLIMETERS = 1.2;
inline constexpr double STROKE_MILLIMETERS = 0.25;
inline constexpr double PRESS_INSET_MILLIMETERS = 0.3;
inline constexpr double SELECTION_OFFSET_MILLIMETERS = 0.8;

[[nodiscard]] constexpr float Respond(float _u) noexcept
{
  const float left = 1.0f - _u;
  return 1.0f - left * left * left;
}

[[nodiscard]] constexpr float Settle(float _u) noexcept
{
  return _u * _u * (3.0f - 2.0f * _u);
}

// Surfaces laid over the world. A panel is translucent, so that the world shows under it; only a
// sheet that asks for a decision is close to opaque.
inline constexpr float SURFACE_OVERLAY_ALPHA = 0.80f; // a panel floating over the world
inline constexpr float SURFACE_CARD_ALPHA = 0.55f;    // a card inside a panel
inline constexpr float SURFACE_SHEET_ALPHA = 0.94f;   // a sheet that asks for a decision
inline constexpr float HAIRLINE_ALPHA = 0.25f;        // a rule or an outline that only separates
inline constexpr float PLATE_ALPHA = 0.88f;           // a plate over the world, light at its top (D459)
inline constexpr float PLATE_BOTTOM_SHARE = 0.55f;    // the share of the plate's colour left at its foot
inline constexpr float PLATE_EDGE_ALPHA = 0.30f;      // its edge, in the accent
inline constexpr float PLATE_TOP_ALPHA = 0.55f;       // its top edge, which catches the light

// Room between the letters, in ems: a heading's capitals, and a name's.
inline constexpr float HEADING_TRACKING_EMS = 0.08f;
inline constexpr float NAME_TRACKING_EMS = 0.22f;

// Measures, in millimetres, so that they hold at every density (ADR-008).
inline constexpr double CORNER_MILLIMETERS = 0.5;
inline constexpr double PANEL_PADDING_MILLIMETERS = 2.5;
inline constexpr double METER_HEIGHT_MILLIMETERS = 0.7;
inline constexpr double PLATE_TOP_MILLIMETERS = 0.14;

// A store's meter turns amber once it is this full while it still fills: it is near its limit, and what
// passes the limit is lost (D127).
inline constexpr float METER_NEAR_FULL_SHARE = 0.9f;

} // namespace NeuronClient
