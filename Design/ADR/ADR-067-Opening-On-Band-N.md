# ADR-067 — Once a far colony is held, the game opens on the map at band N

Status: accepted, 11 December 2026. The third part of SB.8: D249, which reads D91 for stage B.

## Context

D91 has the game open on the home base while the empire is one bound group, and on the system map once the player holds a far colony. D249 says which part of the map: band N, Hollin's neighbourhood (`Game/System-Map.md` 2.19), with Marrow and its approaches legible and the home group folded. Since D236 nothing folds. The home group is drawn where it is, inside Hollin's target at that zoom, which is how this ADR reads "folded".

Until now `SystemScreen` opened the home base's planet screen on its first frame (`SystemZoom::Open`). The map, on its first visit, placed the camera on D203's view of the home group (`SystemView::OpeningPose`, M26).

## Decision

**One predicate: `SystemView::HoldsFarBase`.** It is true when one of the outposts that `SetHome` was given lies outside the home group. Both callers ask the map:
- `SystemScreen`, to choose between the planet screen and the map on its first frame;
- the map, to choose its opening pose.

Both ask it once per session: the screen on its first frame, and the map when it first works out its opening. A colony lost later in the session changes neither. The next launch opens as the empire then stands.

**The opening screen.** With a far base held on the first frame, `SystemScreen` does not open a planet screen. The map is shown and the last outpost is still the home base, so Recenter with nothing selected, the Outpost tab and the key 1 go to it as before (D219). Without one, it opens on the home base, as in A.

**Band N is worked out from the map's data, not from Hollin or Marrow.** It is centred on the home group's centre and is wide enough to hold a disc reaching the farthest outpost held outside the home group, with a quarter to spare (`FRAMING_MARGIN`). The disc's radius does not change as the view turns, so the framing holds at any turn. It is never narrower than D203's view of the home group, and never wider than the widest view (`ClampSystemScale`). It is anchored by the rule the camera follows by (M12): on the home group when narrow enough, otherwise on the star.

**Only the scale, anchor and offset change.** The turn and tilt stay D203's. `m_homeTurn` is taken from the opening, and Level in the home group depends on it.

**The opening is also where a glide out of a base lands when the player has not yet left the map anywhere** (M26, `PlaceOpening`). In B that is band N. This is deliberate: band N is the view of B's decisions (2.19 of `Game/System-Map.md`: "G and N carry every decision in A and B").

**The held zoom keys** span from the opening's scale to the widest (D221). In B they span from band N's scale. The steps of + and − are unchanged.

## What it forecloses

- Band N is framed on the held far outposts only. A far place the seat has merely surveyed, or a contact, does not widen it.
- With several far colonies, as stage B sets aside (D143), the opening widens to hold the farthest of them. That may be wider than "a neighbourhood". A later stage that holds several would need its own reading.
