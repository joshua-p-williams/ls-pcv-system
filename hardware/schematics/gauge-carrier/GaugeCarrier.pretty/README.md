# Gauge carrier footprint drafts

This project-local KiCad library holds initial plated-through-hole patterns for
the modules represented by connector symbols in the carrier schematic. These
footprints support early PCB placement and net-to-pad review; they are not a
fabrication release. The purchased modules remain intact and mount to the
carrier through their header pins or socket strips.

## Footprints

| Footprint | Pad pattern and view | Evidence / limits |
| --- | --- | --- |
| `XIAO_ESP32-S3_Socket_2x07_2.54mm_15.24mm` | 2 x 7 socket holes, 2.54 mm pitch, 15.24 mm row spacing; pin 1 at the USB-C end of the left column, pins 1-7 down the left side and 8-14 down the right side | Seeed's published standard-board outline and DIP footprint; 1.0 mm drill / 1.7 mm pad are working socket-hole dimensions. Body is shown as a rectangular envelope. No connector overhang, antenna, socket height or keepout is included. |
| `BSS138_Level_Shifter_Module_2x06_P2.54_12.70` | Component-side view: 2 x 6, 2.54 mm spacing along each row and 12.70 mm row spacing; upper row pads 7-12 are HV1 to HV4, lower row pads 1-6 are LV1 to LV4, both read left-to-right | Vendor terminal image (solder-side order mirrored for component-side view) and dimension image. Module outline is deliberately omitted. 1.0 mm drill / 1.7 mm pad are working header-hole dimensions. |
| `ADS1115_Module_Header_1x10_P2.54_Assumed` | 1 x 10; in the documented module-back view, pad 10 is at the left and pad 1 is at the right | P03/vendor image defines physical order left-to-right as A3, A2, A1, A0, ALERT, ADDR, SDA, SCL, G, V. The schematic connector maps pad 1 to V/+5 V, 2 to G/GND, 3 to SCL, 4 to SDA, 5 to ADDR/GND, 6 to ALERT (unused), 7 to A0, and 8-10 to A1-A3 (unused). The footprint numbering therefore runs right-to-left across the pictured back view. The 2.54 mm pitch and 1.0 mm drill / 1.7 mm pad are working through-hole header assumptions. No board outline or mounting holes are defined. |
| `GC9A01_Display_Header_1x07_P2.54_Assumed` | 1 x 7; pin 1 at left through pin 7 at right in the documented screen-side view | P05/vendor image defines order RST, CS, DC, SDA, SCL, GND, VCC. The 2.54 mm pitch and 1.0 mm drill / 1.7 mm pad are working through-hole header assumptions. This carrier footprint intentionally represents only the header; display body outline, mounting holes and housing support are deferred to enclosure design. The purchased listing gives a 45.5 x 48 x 11.5 mm envelope and 32.4 mm active area for rough placement. The module operated in the assembled protoboard without reported fit problems. |

## Use and review

The local library table is `../fp-lib-table`; KiCad resolves the `GaugeCarrier`
library relative to the project folder. Footprint names are intentionally
descriptive about orientation and assumptions. Read the corresponding
component and pinout pages before placing a footprint, particularly when a
module is mounted on the board's back side. Use the named pad numbers to
connect schematic nets; rotate or flip the footprint to match the chosen
assembly face without renumbering its pads.

Generic header holes use 1.0 mm drill and 1.7 mm copper diameter as a starting
point for 2.54 mm plated-through-hole headers/sockets. These values are common
prototype dimensions, not measurements of the received headers. Check the
finished headers, soldering process, manufacturer capabilities, copper
clearance, and module leads before fabrication.

Do not add module-body outlines, mounting holes, or keepouts by scaling a
product image unless the result is explicitly identified as a visual estimate.
Where dimensions are missing, the current library preserves the electrical
pad map and leaves the mechanical boundary unresolved. The display and
unidentified stock pushbutton, resistor and capacitor still need mechanical
footprints before placement can be released. The sensor pigtail connection
also needs its selected termination geometry.
