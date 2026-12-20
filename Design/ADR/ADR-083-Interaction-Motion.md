# ADR-083 — Interaction motion

Status: accepted, 17 December 2026, for implementation with D331. The immediate-mode UI resolves events against the last displayed targets. A changing list can put another command at the same coordinates before release.

## Decision

The client supplies one monotonic sample, window activity and the Windows client animation preference in the UI frame. A missing sample settles finite control effects. The UI retains numeric presentation values and subject keys between frames. It drops effects whose owners disappear. Press, release, focus and activation use the existing hit test. A release checks the captured identity before dispatch. A tap without a down event still uses the displayed target.

A visible effect requests the earlier of the next 16 ms frame and its endpoint. The client takes the earliest outstanding request. The existing camera owns the displayed pose. An in-view trip from rest uses its own quintic time fraction on the destination anchor. The widening arc and discrete ease keep their existing paths. The Windows setting can settle motion at any frame.

## Consequences

No animation owns a command or simulation clock. No saved state or network data changes. A single confirmation may acknowledge local queuing. A later outcome still comes from the seat's reports. Software preview frames can test layout and timing with an injected clock. Touch latency and frame pacing require hardware.
