# D200 slice 4: the 3D system view, from the game's own draw path

These are not mockups. They are the system screen's map as the game draws it, through `GameApp::SystemView` (ADR-045, slice 4). They were taken with `Tools/ScreenPreview` over a real HostedRun of the first week, on day 2 at 08:26, the mockups' moment.

They are software renders of the draw list, not GPU captures (AGENTS.md §3). The text is Inter, where the game uses Segoe UI.

| File | View | Preview shot |
|---|---|---|
| `1-full-system-*.png` | Full system, from the framing menu | `{d,t,p}-view-full` |
| `2-mid-hollin-*.png` | Home group, then five steps out: Hollin with Marrow's ring | `{d,t,p}-view-mid` |
| `3-hollin-group-*.png` | Home group, from the framing menu | `{d,t,p}-view-group` |

The mockups' fourth view is the group on a phone, turned 98° and tilted to 45°. Its framing is `3-hollin-group-phone.png`. Its turn and tilt come with slice 5's gestures and keys; until then every view is at the default tilt, 55°, with no turn.

To take them again:

```sh
python3 Tools/ScreenPreview/Shoot.py --only d-view-full d-view-mid d-view-group t-view-full t-view-mid t-view-group p-view-full p-view-mid p-view-group
```
