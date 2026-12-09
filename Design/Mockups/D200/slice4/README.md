# D200 slice 4: the 3D system view, from the game's own draw path

These are not mockups. They are the system screen's map as the game draws it, through `GameApp::SystemView` (ADR-045, slice 4). They were taken with `Tools/ScreenPreview` over a real HostedRun of the first week, on day 2 at 08:26, the mockups' moment.

They are software renders of the draw list, not GPU captures (AGENTS.md §3). The text is Inter, where the game uses Segoe UI.

| File | View | Preview shot |
|---|---|---|
| `1-full-system-*.png` | Full system, from the framing menu | `{d,t,p}-view-full` |
| `2-mid-hollin-*.png` | Home group, then six steps out: Hollin with Marrow's ring | `{d,t,p}-view-mid` |
| `3-hollin-group-*.png` | Home group, from the framing menu: its moons apart, side-on or up their line (D203), with compact pointers where the full ones have no room (D204) | `{d,t,p}-view-group` |
| `4-hollin-group-turned-*.png` | Home group, then a twist of 98° counter-clockwise and two presses of F, to 45°: a turned, tilted view (slice 5). Mockup 4's own look, Hollin above and its moons below and apart, is now the phone's Home group at the start of a game (D203) | `{d,t,p}-view-turned` |

Views 1 to 3 are at the default tilt, 55°. Views 2 and 3 start on the Home group's own turn (D203); view 1 has none.

To take them again:

```sh
python3 Tools/ScreenPreview/Shoot.py --only d-view-full d-view-mid d-view-group d-view-turned t-view-full t-view-mid t-view-group t-view-turned \
  p-view-full p-view-mid p-view-group p-view-turned
```
