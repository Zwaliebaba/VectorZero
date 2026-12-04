# ADR-008 — Physical millimetres

Status: accepted, 4 December 2026. Written with stage 2 of the MVP plan (S2.4).

## Context

MvpPlan 3.9 states the interface's two minimum sizes in millimetres: a touch target is never smaller than 9 mm, and body text is never smaller than a 3.5 mm em. Windows does not know how large a millimetre is. Its scale factor says how many pixels make a device-independent pixel, and a device-independent pixel is a nominal 1/96 inch. The scale is chosen by the device's maker and the player for comfort, not for accuracy, so nominal millimetres can be well off the real ones.

As arithmetic, not a measurement: a 13-inch tablet of 2880 × 1920 pixels on a 275 × 183 mm panel has about 10.5 pixels to the millimetre. At its default scale of 200%, Windows puts 7.56 there. A 9 mm target drawn in nominal millimetres would be 6.5 mm under the finger.

The owner chose physical millimetres, from the display's own report of its size, falling back to nominal ones where there is no report (4 December 2026). Stage 2 is the first place this lands, so it takes the next number. The plan's ADR for the tiers of knowledge moves from ADR-008 to ADR-009, as section 16 of the plan says it should when ADRs land out of order.

## Decision

**The size comes from the EDID.**

- `Monitor.cpp` takes the monitor the window is on (`MonitorFromWindow`) and finds its GDI device name (`GetMonitorInfoW`).
- It matches that name to an active display path (`QueryDisplayConfig`, `DisplayConfigGetDeviceInfo` with the source name), and reads the monitor's device interface path from the path's target.
- It opens that device through SetupAPI (`SetupDiOpenDeviceInterfaceW`, `SetupDiOpenDevRegKey`) and reads the `EDID` value its driver stored.
- `ParseEdidSize` checks the header and the checksum. It prefers the first detailed timing descriptor, which gives millimetres, and falls back to the basic block's centimetres.
- A size under 20 mm on either side is not a size. EDID 1.4 allows those bytes to hold an aspect ratio, and projectors give zero.

**The density is the diagonal's, and it is bounded.** Pixels per millimetre are the monitor's diagonal in pixels over its diagonal in millimetres, so a tablet turned on its side gives the same answer. A result outside 1.5 to 40 pixels per millimetre (38 to 1,016 per inch) is a wrong EDID, not a screen, and is not believed.

**It is never smaller than Windows' scale makes it.** The density used is the larger of the physical one and the nominal one (96 × scale per inch). A player who raised Windows' scale for comfort still gets a larger interface. No setting makes it smaller than the millimetres it is designed in.

**It is worked out again when it can change:**

- when the window moves to another monitor;
- when the DPI changes;
- when the displays are rearranged (`WM_DISPLAYCHANGE`).

Everything sized in millimetres follows: targets, text, spacing, and the gesture recognizer's 2 mm slop. The workbench shows the density and whether it came from the display or from Windows' scale.

## What it costs

- **An EDID can lie,** and a plausible lie is believed. The bounds catch the absurd ones, not a size off by ten per cent.
- **Remote sessions, virtual displays and most capture devices** have no EDID, and get nominal millimetres.
- **A display mirrored to two monitors** takes the first monitor's size.
- **SetupAPI is linked** (`setupapi.lib`, from the Windows SDK; R14).

## What it forecloses

- An interface scale setting that shrinks the interface below its millimetres. A setting that enlarges it can be added on top.
- Taking millimetres from `GetDeviceCaps(HORZSIZE)` or the DPI alone, which report nominal sizes.
