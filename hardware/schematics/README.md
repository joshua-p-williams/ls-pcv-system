# Schematics and physical layouts

Follow the [standard](../../docs/diagramming-and-wiring-standard.md). Use [Wokwi](../../simulation/wokwi/README.md) for instructional electronics component-and-wire views and temporary solderless breadboard illustrations. L01's complete intended bench connection view lives there; it does not reproduce a permanent protoboard's solder-hole map or actual module footprints.

Create `drawio/` with the first selected installation/spatial illustration that other tools do not express well; use editable `.drawio.svg` with embedded diagram data. Detailed permanent perfboard mapping may use DIY Layout Creator if needed; it is not a current dependency.

[L03](../../simulation/wokwi/breadboard/README.md) provides the selected carrier-placement/jumper illustration using a native Wokwi breadboard. Its [PNG](../../simulation/wokwi/breadboard/diagram-preview.png) shows local routing and rail/strip nodes; generic module footprints still need translation to the real solderable carrier.

A physical-layout illustration is not an electrical schematic or dimensional CAD authority. Circuit schematics belong in a named circuit subdirectory with native KiCad files and reviewed exports. [L04](../wiring/bench/protoboard/README.md) documents the protoboard solder layout. The [XIAO gauge carrier](gauge-carrier/README.md) now contains an initial multi-sheet KiCad schematic; footprint assignment and PCB layout remain future work. See the [inventory](../DIAGRAMS.md) for existing diagrams.
