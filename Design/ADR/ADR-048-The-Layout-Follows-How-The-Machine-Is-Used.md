# ADR-048 — The layout follows how the machine is used

Status: accepted for review, 9 December 2026. The owner's decision D211. It amends ADR-008's size classes and is the first use of C++/WinRT (ADR-028).

## Context

The size class is chosen from the client area's width in millimetres (ADR-008, MvpPlan 3.9):
- one column below 180 mm;
- two panes up to 290 mm;
- three panes above.

The millimetres are physical where the display's EDID says so, and Windows' scale otherwise.

The owner's 13-inch touch laptop got the tablet's two panes. That is the rule working as written:
- A 13.3-inch 16:10 panel is 286 mm wide.
- A 12.4- to 13.5-inch laptop is 260 to 290 mm.

A laptop is as wide as a tablet of the same diagonal. What differs is how it is used. A laptop is read at arm's length with a keyboard and a pointer, and its owner expects the desktop's layout. A tablet is held and touched.

**The owner proposed choosing by whether there is a touch screen.** On its own that would not have helped the owner's machine. Most Windows-on-ARM laptops, the devices the game ships for, have a touch screen, so they would all have stayed tablets. Windows has a better signal: its interaction mode, `UIViewSettings.UserInteractionMode`.
- It is Mouse on a machine used with its keyboard.
- It is Touch while a 2-in-1's keyboard is folded back or detached.
- Windows broadcasts a change in `WM_SETTINGCHANGE`.

## Decision

**`ScreenMetrics` carries an `InteractionMode`, Touch or Mouse,** and `SizeClassFor` reads it:
- Touch keeps ADR-008's widths.
- Mouse starts three panes at 250 mm (`MOUSE_THREE_PANES_FROM_MILLIMETERS`) instead of above 290 mm.
- The one-column bound does not move: a narrow window is a narrow window, however it is used.
- The default is Touch, so a test, the screen preview, or a Windows that cannot be asked lays out exactly as before.

**`Window` reads the mode** when the window is created, and again on `WM_SETTINGCHANGE` for `UserInteractionMode` or `ConvertibleSlateMode`. A change counts as a monitor change, so `Client::RefreshMetrics` works the metrics out again and the layout follows a 2-in-1 as it is folded. The reading is `ReadInteractionMode` in `NeuronClient/Window.cpp`:
- A machine with no touch screen (`SM_MAXIMUMTOUCHES` is 0) is Mouse.
- A machine with a touch screen takes Windows' own mode, read through `IUIViewSettingsInterop::GetForWindow`, since a desktop window has no `CoreWindow`.
- The interop factory is held in a `winrt::com_ptr`, at the owner's request, rather than WRL's `ComPtr`.
- Where Windows cannot be asked (the call throws), the mode is Touch: the layout as it was.

**This is the first file to include `winrt/` headers.** As ADR-028 requires, the lint learns where they are in the same change. `Build/RunClangTidy.py` generates the projection once, with the package's own `cppwinrt.exe -input sdk`, into `packages\Microsoft.Windows.CppWinRT.<version>\Projection\`, and passes it as a system include. That folder is restored output and never committed. The build itself already had the headers: the package's targets generate them in every project (ADR-028).

## What it forecloses

- **A touch laptop used with its keyboard gets the desktop's layout,** with targets still 9 mm. ADR-008's sizes are unchanged; only where the classes change is.
- **The mode is Windows', not the game's.** A player who wants the tablet's layout on a laptop cannot ask for it in the game. A setting would be a later decision.
- **A tablet that Windows reports as Mouse,** a slate with a keyboard paired over Bluetooth, say, gets three panes from 250 mm. That is what its owner told Windows they are doing.

## Not done here

- **The Windows half was not run here.** There is no Windows machine in this environment. `Window.cpp` and the projection compile in CI, and whether `UserInteractionMode` reads Mouse on the owner's laptop, and changes on a 2-in-1 folded back, is a run on the device.
- **Windows 11 has no "tablet mode" switch.** It sets the interaction mode from the posture where the hardware reports one. A convertible that does not report it stays Mouse with its keyboard folded back.
- **The pure half is tested:** `LayoutTests::UsedWithAPointerThreePanesStartNarrower`.
