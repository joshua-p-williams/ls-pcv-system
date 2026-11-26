# L04: solder-side protoboard wiring layout

L04 translates [W01's electrical connections](../README.md) into a solder plan for the reported 27-column by 22-row carrier. It shows where module terminals meet the board, where to place the filter and button, and how to route colored wires between the solder pads. Start with the [illustrated solder plan](solder-plan.md) and [coordinate map](coordinate-map.md).

**Document state: Draft; connectivity and rendering reviewed.** The development protoboard was reported physically assembled on 2026-10-22. M03 records USB-powered XIAO live operation and initial rail measurements on the shared carrier. The complete as-built differences from L04, pin-by-pin crosswalk, and rail/load characterization have not been reconciled. L04's module coordinates are reported physical positions; its bus strips, R1/C1, button placement and routing remain the documented plan except where separately confirmed in M03. Vehicle use remains unverified.

## Views and orientation

All coordinates use the **printed solder-side labels**: A at the right, A2 (the repeated A after Z) at the left, row 01 at the display/antenna end and row 22 toward USB. The component-side printing differs. J1.L identifiers retain the front-view naming from P01, so the selected ESP32 header is column Q in this solder-side view.

![L04 complete solder-side wiring](generated/board-overview.png)

| View | Vector drawing | PNG preview |
| --- | --- | --- |
| Complete wiring, 33 wires | [SVG](generated/board-overview.svg) | [PNG](generated/board-overview.png) |
| Ground and power | [SVG](generated/board-ground-power.svg) | [PNG](generated/board-ground-power.png) |
| I2C and display signals | [SVG](generated/board-digital.svg) | [PNG](generated/board-digital.png) |
| Sensor, filter and button, with related supplies/returns | [SVG](generated/board-sensor-button.svg) | [PNG](generated/board-sensor-button.png) |
| XIAO controller socket add-on | [SVG](generated/xiao-controller-addon.svg) | [PNG](generated/xiao-controller-addon.png) |

Hover the colored wires in any of the five SVGs for their IDs, endpoints, coordinates and functions. The four baseline PNGs are 2850 x 2115 pixels; the XIAO add-on preview is generated from its SVG canvas. PNGs are static previews and do not retain hover behavior. The illustrated N16R8 solder plan embeds each sectional image beside its relevant instructions.

Endpoint dots and explicit bus strips identify solder joints. Other crossings and bends are insulated routing, not connections. R1/C1 symbols connect leads through components, not copper shorts. Body outlines are location guides rather than measured footprints. The rendered paths do not prescribe wire lengths or establish physical clearances.

The FTP sensor remains off-board. Its 5 V landing pad is 18/D; the earlier private proposal's 18/J position was superseded to clear the on-board button. Button legs occupy 18/I, 18/N, 20/I and 20/N. Wiring 18/I to GPIO6 and 20/N to ground is conditional on those contacts being open when released and closed when pressed. The two remaining legs have no added wires; their internal connectivity is not inferred by the software checks.

## Source responsibilities

- [W01 YAML](../bench-harness.yml) owns electrical connections and colors. The L04 buses/landing pads subdivide those nets without creating a competing circuit design.
- [generate-plan.py](generate-plan.py) owns L04 physical terminal coordinates, proposed placements and the wire schedule. It generates `solder-plan.md` and `coordinate-map.md` and checks their nets/colors against W01.
- [render-board.py](render-board.py) owns suggested route bends and styling, deriving wire endpoints from the plan. It generates the four N16R8 baseline SVGs.
- [xiao-controller-addon.yml](xiao-controller-addon.yml) owns the alternate controller's solder-side carrier socket coordinates, GPIO crosswalk and W01 wire colors; [generate-xiao-addon.py](generate-xiao-addon.py) generates its connection map and SVG. The two controller mappings are additive and kept distinct. The documented XIAO orientation maps its labeled pins to the existing sockets and wires, including GND at 20/S; M03 exercised the XIAO in this arrangement. The SVG follows the L04 overview convention with row/column labels on both edges, a labeled XIAO body/header projection, and a faint N16R8 footprint for context.
- [export-png.mjs](export-png.mjs) rasterizes the five local SVGs and records SHA-256 fingerprints in [png-generation.json](generated/png-generation.json).
- [check-layout.py](check-layout.py) checks current sources against committed documents/SVGs, the proposed XIAO pads against existing L04 terminal coordinates, route-to-pad separation and PNG provenance without modifying files. The repository validator runs the source freshness check automatically.

Change source data and regenerate; do not patch only a rendered diagram or generated table. A same-net routing refinement need not change W01, but an actual electrical change must begin there. Record physical findings separately before promoting proposed positions or working pinout assumptions to measured evidence.

## Interactive SVG routing technique

`generated/board-overview.svg` is the reference implementation for coordinate-based wiring views. It combines terminal coordinates from `generate-plan.py` with manually selected route bends in the `routes` map in `render-board.py`. Each bend is a visual waypoint in the carrier's row/column coordinate space; the first and last points remain the sourced terminals. The route is therefore reviewable and deterministic without suggesting that intermediate bends are solder joints or measured physical clearances.

The renderer draws the carrier grid and component-location guides first, then each conductor as a single SVG group with a stable wire ID and a `<title>` containing the endpoint labels/coordinates, color and function. The conductor uses a pale halo, a contrasting edge and a thinner W01 color core, so it remains visible over holes and across insulated crossings. Labels and endpoint dots are added last to remain legible. A hover style highlights the whole wire group, while the sidebar repeats the wire ID and endpoint schedule so the diagram remains usable in a static PNG or printout. The XIAO add-on follows the same conventions; its distinct parallel lanes separate the short adapter conductors visually while keeping equal horizontal and vertical grid scale.

SVG is the interactive source; the adjacent PNG is a generated static preview. Review both after a routing change. In particular, verify the printed orientation, endpoint coordinates, lane crossings, wire labels and sidebar schedule. SVG rendering and route-clearance checks do not establish how the soldered leads will fit under the physical carrier.

## Reproduce and check

Python uses the existing [W01 requirements](../requirements.txt), including PyYAML; no new Python dependency is needed. SVG generation does not require Graphviz, a browser or network access. With that environment active, run from the repository root:

```powershell
python hardware/wiring/bench/protoboard/render-board.py
python hardware/wiring/bench/protoboard/generate-xiao-addon.py
```

PNG export is optional tooling for maintainers who change the drawings. Use Node.js and Puppeteer 25.12.0 in an ignored local tools folder. One way to install it is:

```powershell
npm install --prefix _staging/work/l04/tools --no-save puppeteer@25.12.0
node hardware/wiring/bench/protoboard/export-png.mjs _staging/work/l04/tools
```

Puppeteer installation needs network access and downloads its browser. Export itself uses a headless local Chromium page with network requests blocked; nothing is uploaded and no simulation or firmware is run. An existing compatible tools installation can be passed instead. Do not commit its dependencies, browser cache or local environment.

After export, inspect all five PNGs and run:

```powershell
python hardware/wiring/bench/protoboard/check-layout.py
python tools/check-repository.py
```

Validation covers unique occupied coordinates and grid bounds, all non-USB W01 nets/colors, RC copper topology, SVG wire coverage, the XIAO crosswalk's target pins and proposed hole occupancy, freshness of generated documents/SVGs, image fingerprints and local links. Routes must clear unrelated occupied pad centers by at least 9 SVG units: a legibility check, not a physical clearance rating. These checks do not establish package fit, button contact pairing, rail behavior, firmware operation or calibration.

Rendering was exercised with Python 3.12, Node 24 and Puppeteer 25.12. Runtime versions and source/output hashes accompany the PNGs. Review visual changes alongside source changes; fingerprints alone cannot establish a good drawing.

## Alternate XIAO controller footprint

The existing L04 diagrams and solder plan remain the N16R8 baseline. The additive [XIAO controller socket add-on](xiao-controller-addon.md) documents two separate removable socket strips inside the N16R8 header footprint and their cross-connections to the existing J1 socket contacts. The carrier assembly is reported soldered and continuity-checked. The documented XIAO orientation maps its labels to the carrier as wired, without moving carrier wire endpoints; M03 records successful live operation in this configuration. Install only one controller at a time. If assembling or repairing the adapter, verify labeled pin positions, USB access, component clearance, continuity and unloaded rails before use.

The add-on's [YAML source](xiao-controller-addon.yml) generates its coordinate/crosswalk page and connection SVG with `python hardware/wiring/bench/protoboard/generate-xiao-addon.py`. Its non-mutating checks run as part of `tools/check-repository.py`. The footprint is a schematic placement projection, not measured body clearance; the M03 functional checks do not replace a broader pin-by-pin carrier audit.

## Relationship to other views

[L01](../../../../simulation/wokwi/README.md) remains the functional component-and-wire illustration. [L03](../../../../simulation/wokwi/breadboard/README.md) remains a temporary breadboard illustration with explicit virtual strip connections. L04 is the coordinate-based soldering reference for this carrier. Wokwi can support interactive illustrations and future firmware simulation; it is not required to reproduce L04. The [general protoboard plan](../protoboard-plan.md) retains construction, gauge and retention guidance.

## Import provenance

Imported 2026-10-13 from private batch `2026-10-12-board`: reviewed generated plans, original drawing scripts, reported solder-side terminal coordinates and button lead spacing. The two supplied component-side photographs informed module identification and placement context; they are not republished. No measurement, completed soldering or electrical test is inferred from them.

Public copies replace private output paths and working-document names with repository-relative paths, add non-mutating validation and regeneration records, and regenerate SVG/PNG outputs. Reviewed source text, links, drawing content and generated image metadata for personal/sensitive information; personal filesystem paths and photographic metadata are not included. Staging originals are preserved. These are generated engineering drawings, not altered photographic evidence.
