# ADR-025 — The command dashboard

Status: accepted, 6 December 2026. Implements the owner's approved D64 concepts and Archive/Interface.md 19.

## Decision

The immediate-mode kit owns layered navy surfaces, brighter steel-blue selection and small corners. Each gradient is one shape instance; panels and controls keep their existing physical hit areas. No new rendering dependency, external font, texture package, clipping model or platform-specific UI is introduced.

The existing shapes pipeline gains ocean, rocky and icy planet materials. Procedural surface detail is evaluated on a smooth sphere, illuminated from Arden. These are illustrative body icons with enhanced sizes, not new physical radii or new settlement resources. The software preview implements the same material families so a flat-disc preview cannot be mistaken for the native renderer.

At whole-system scale, linked region views magnify the actual local body arrangement and let a planet be selected. They are labeled as magnified. The main chart retains true positions. The free-zoom upper bound increases to 1e14 metres so the whole-system preset can hold the outer orbit at desktop and tablet aspects; distances and propagation do not change. The desktop Map button and 4 key can expand the chart.

An order's draft stores its transmitted-from, expected-delivery and expected-confirmation positions with its known moments. They use the existing drafting calculation and recipient belief. The map reads this immutable snapshot and the seat's own records, never the world's queue or hidden force state. A later change of seat position does not move an in-flight message's origin. Expected arrival is separate from acknowledged receipt.

Ship journeys use the last received force plan and the existing acceleration/braking integrator. Direction chevrons, reported/estimated markers and timestamps distinguish them from low-alpha signal envelopes. Visibility controls default on. The transit list remains available even when a route is too short to resolve or offscreen; selection exposes a magnified link without changing world coordinates.

The universe save format advances from 9 to 10 for the stored transmission geometry. As ADR-006 specifies, the MVP refuses other universe formats; it does not migrate or overwrite an older save. No runtime file is deleted by this change. A new run is needed for format-9 files.

## Consequences

The C++/HLSL shape-instance layout stays 48 bytes and shaders remain compiled into the executable. Geometry is clipped in double precision before narrowing. Desktop and ARM64 share the same implementation; layout and targets follow physical screen size.

The static concept artwork is art direction, not a source of simulation coordinates, signal progress or fabricated statistics. Native Windows x64/ARM64 builds and device/GPU validation remain required; Linux software previews are explicitly labelled.

## Amended by SA.9

SA.9 retired the screens this dashboard dressed (D117), on 8 December 2026: the Briefing, the regions, what's coming and the order composer. Its materials, colours and icons live on in the interface kit, and its map in the system screen's map (ADR-037, ADR-040).
