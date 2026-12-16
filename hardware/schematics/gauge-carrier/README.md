# XIAO gauge carrier PCB

The first custom PCB will replace the hand-wired carrier with copper connections
between the existing gauge modules. A carrier PCB connects complete modules; it
does not replace their onboard circuits with individual ICs. This preserves the
electrical arrangement exercised by the live firmware while allowing a compact,
mechanically supported gauge assembly.

This project now contains an initial multi-sheet KiCad schematic for the
controller, display/controls, power/translator and sensor-acquisition circuits.
The current saved schematic passes ERC with no violations. A project-local
footprint library contains initial pad patterns for the XIAO sockets and the
display, ADC and translator module headers. These and standard KiCad footprints
for R1, C1, S1 and J4 are assigned to the schematic. Their pad numbers were
checked against the saved schematic nets; this checks electrical pad mapping,
not physical fit or fabrication readiness. Module body clearances, switch
height and cable strain relief still need review before final placement and
routing. The display will use its seven-pin header for this PCB; its mounting
holes and enclosure support are deferred to housing design. OpenSpec adoption
is deferred.

## Selected scope

- Use the standard XIAO ESP32-S3 as the only controller on this PCB. Keep it
  removable in soldered sockets, with access for USB-C and removal.
- Reuse the purchased ADS1115 and BSS138 translator modules, soldered through
  their headers to the carrier. Do not substitute bare-chip footprints for them.
- Solder the purchased 1.28-inch GC9A01 display module to the front of the carrier;
  place the other electronics primarily on the rear. Final spacing depends on
  both modules' underside components and accessible solder joints.
- Include the 470 ohm / 1 uF RC input filter and a soldered momentary button.
  The button must remain operable through the printed enclosure. Its location,
  actuator and relationship to the bezel are not yet selected.
- Retain the current firmware GPIO allocation and electrical interfaces. The
  N16R8 and existing protoboard remain useful comparison fixtures.
- Keep the FTP sensor off-board. Solder its three conductors to the PCB, then
  use a socketed pigtail to an off-board connector chosen for serviceability.
  Connector family and cable-exit strain relief remain enclosure decisions.
- Use the XIAO USB-C port for one power source at a time: a computer for
  programming/debugging, or the external converter's USB-C output for standalone
  operation. Disconnect and restart to switch sources. No second power inlet or
  simultaneous-source circuit is selected.
- Keep the vehicle converter external. Vehicle input wiring, fusing and any
  input protection remain installation work under Q11/Q19; they are not claims
  of completed vehicle validation.

## Electrical baseline and evidence

Use [P02](../../pinouts/xiao-esp32s3.md) for XIAO aliases and GPIOs, and the
[active firmware profile](../../../firmware/src/board/xiao/board_config.hpp)
for implementation. [W01](../../wiring/bench/README.md) owns bench connectivity;
its J1 numbers refer to the N16R8 carrier interface, not to XIAO package pins.
The [XIAO crosswalk](../../wiring/bench/protoboard/xiao-controller-addon.md)
provides the translation. The new schematic will connect XIAO signals directly
to the same peripheral functions rather than reproduce the adapter's extra wire
hops or carrier coordinates.

The sensor and ADC share nominal 5 V. The display and translator LV use XIAO
3V3; translator HV uses 5 V, with common ground. SDA uses translator channel 1
and SCL channel 2. ADS1115 ADDR connects to ground for 0x48, A0 receives the
filtered sensor signal, and ALERT is unused. The implementation uses 100 kHz
I2C and single-shot conversions at the 128 SPS setting, with +/-6.144 V gain.
The setting is not a claim of 128 delivered samples per second. GC9A01 uses
mode-0 SPI at 20 MHz; its SDA/SCL labels mean MOSI/clock, not I2C.

[M02](../../../firmware/docs/features/M02-sensor-to-display/tasks.md) records
voltage-input checks and the N16R8 live path.
[M03](../../../firmware/docs/features/M03-xiao-firmware-parity/tasks.md) records
XIAO operation, display/button behavior, saved zero and regression checks.
Reported manometer comparisons support the prototype's practical use; they are
not certified calibration. Bench rail readings establish operation at the
tested load, not regulator current/thermal margin inside an enclosure.

## Housing and A-pillar integration

The [rear-side placement concept](placement-concept-back.svg) suggests a compact
functional grouping for the first KiCad placement pass, including rear modules
within the display's projected area when their bodies and through-hole joints
allow it. It is deliberately not to scale: the module header footprints do not
show full body envelopes, and the display header's exact location and rear-side
clearances are unresolved. Use it to group parts, then revise placement after
those physical constraints are established.

The housing will be designed around a compact arrangement of the display and
modules, then fitted to the A-pillar mount developed in
[fbody-maps (MAPS)](https://github.com/joshua-p-williams/fbody-maps).
No fixed commercial gauge diameter or existing container constrains the PCB.
The display faces the driver; the carrier and rear modules establish the
electronics envelope from which the custom housing can be developed.

The inspected MAPS [accessory-interface document](https://github.com/joshua-p-williams/fbody-maps/blob/master/docs/standards/MAPS-STD-001-interface.md)
is a draft: a rail/dovetail with retention screw is a candidate, and its dimensions
are unresolved. Its serviceability intent is useful now: the gauge should be
removable without removing the pillar saddle, with positive mechanical retention.
The [pivot notes](https://github.com/joshua-p-williams/fbody-maps/blob/master/docs/design/PIVOT_JOINT_NOTES.md)
describe possible tilt adjustment, not a selected gauge mounting requirement.
Native A-pillar and adapter CAD exists in that project; its mating geometry has
not been dimensionally reviewed for this carrier. Do not infer finalized geometry
from the draft text or copy dimensions from the unrelated Holley display housing.

For initial placement, group the ADC, translator and RC filter together near the
sensor cable entry; keep XIAO USB-C access at an accessible edge and leave room
to remove the socketed controller. This is placement intent, not a verified fit.
The display module includes a header tab and mounting holes, so a round screen
does not require a perfectly circular carrier. Reserve practical board supports,
button actuation space and clearance for header tails and solder joints before
minimizing the outline. Prefer housing features to carry the A-pillar attachment
loads rather than loading the display header or module solder joints.

Finalize the housing-to-MAPS mating geometry, cable bend/exit clearance and
driver-visible orientation during enclosure design. Any resulting PCB mounting
holes or keepouts must be reconciled before fabrication release. The MAPS project
remains the source for the vehicle mount; this repository owns the gauge housing
and electronics.

## Decisions and dimensions needed

| Item | Existing basis | What must be settled | Needed before |
| --- | --- | --- | --- |
| Enclosure and board envelope (Q32) | Custom housing around compact electronics; MAPS A-pillar mount; front display/rear modules | Board outline/supports and button access during placement; final MAPS mating geometry and housing clearances before release | Placement/release |
| XIAO footprint (Q33) | Seeed series datasheet: 21.0 x 17.8 mm outline and 2.54 mm pitch. Use the public DIP footprint's uniform 15.24 mm socket-row spacing, which matches the working L04 socket arrangement | Confirm socket body/height, module outline, orientation, USB plug and removal clearance | Footprint/placement approval |
| Translator footprint (Q33) | Vendor drawing: 2.54 mm pitch, 12.7 mm row separation | Body envelope, header orientation, lead/drill sizes and underside clearance | Footprint approval |
| Display footprint | Purchased listing: 45.5 x 48 x 11.5 mm module envelope and 32.4 mm active area; P05 terminal order; display operated in the protoboard setup without reported fit problems | Use the existing seven-pin header pattern for this PCB. Display mounting holes/support and exact panel alignment are deferred to enclosure design; retain the listed envelope as a placement guide | Enclosure design |
| ADC footprint (Q33) | P03 ten-terminal order; working breakout | Header/body/mounting-hole geometry, orientation and underside clearance | Footprint approval |
| Button and passives (Q33) | S1: reported 6 x 6 mm body and 7.62 x 5.08 mm lead grid; R1: 5.7 mm body length; C1: round 1 uF disc with 5.08 mm lead spacing | Check actual component fit, resistor body width/lead accommodation, capacitor thickness/rating, switch height/travel and enclosure actuator alignment | Placement/release |
| Sensor cable | Three functions: supply, signal, return; P04 cavity map; J4 direct-solder footprint accommodates up to 1 mm conductor diameter by design allowance | Confirm pigtail wire fit, cable exit direction and enclosure strain relief | Enclosure/cable detail |
| Power and input review (Q12/Q17/Q19) | Working USB supply topology and RC signal path | Practical load budget, return routing, existing module decoupling/pull-ups and justified external-interface protection | Schematic/board release |

First use the existing manufacturer/vendor drawings and recorded assembly
information. Request measurements only for a dimension that remains necessary
to define a footprint or resolve a clearance. Nominal 2.54 mm protoboard fit
does not establish the body, hole diameter or mounting-hole geometry. Display
mounting-hole coordinates are not required for the current carrier footprint;
the enclosure design will determine whether they are useful for support. Seeed's
current series datasheet gives 15.44 mm spacing at two XIAO end pin pairs while
its published DIP footprint uses 15.24 mm uniformly. The 15.24 mm socket spacing
has been physically exercised with the selected XIAO on L04; retain the source
variation in the component record and verify fit during PCB assembly.

## Development sequence

1. Reconcile the tested electrical baseline and agree the mechanical envelope.
2. Document module footprints with numbered pads, pin functions, dimensions,
   source evidence and explicit component-side/bottom-side views. Review the
   mirrored placement of front and rear modules.
3. Review the existing KiCad schematic against the firmware/interface maps,
   update it as footprint or interface decisions require, and rerun native
   electrical-rule checking (ERC).
4. Agree the outline, mounting, module placement, button/USB access and assembly
   order. Use actual mechanical dimensions and review both board faces before
   routing; a 3D rendering alone does not prove fit.
5. Route, apply fabrication rules, inspect copper/returns and run native
   design-rule checking (DRC). Review manufacturing outputs before ordering.
6. Assemble and repeat the applicable power, input, display, sensor and zero
   checks against the working protoboard reference.

The existing [open-question register](../../../docs/open-questions.md) tracks
answers. Native KiCad schematic/project files live beside this guide. The
initial project-local [GaugeCarrier footprint library](GaugeCarrier.pretty/README.md)
contains module header patterns for early net-to-pad review; mechanical outlines
and mounting features remain incomplete where published geometry is unavailable.
Enclosure FreeCAD sources belong under `cad/gauge/` when that design starts.
Existing W01/L04 sources remain the bench references; changes to their
connectivity require the established generation and review workflow.
