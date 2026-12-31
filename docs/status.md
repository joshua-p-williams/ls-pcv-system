# Project status

## Current status

This page summarizes the design, available hardware records and remaining work. The [historical context](LS_PCV_SYSTEM_CONTEXT.md) preserves earlier assumptions. Purchases are reported; physical performance remains unmeasured unless a linked record states otherwise. Use the [BOM](../hardware/bom/parts.md) for current procurement details.

- No catch can in the original September 6 planning state; a temporary vented can and bracket were installed September 13 in an earlier project. See the [imported installation record](installation/2026-09-13-catch-can.md). Manifold-vacuum PCV remains incomplete.
- [Pressure-tap block and separate hose-barb CAD](../cad/pressure-tap/README.md), STL exports, slicer projects and model views are documented. A PAHT-CF tap print is reported; annealing with the restrictor is planned. Native sensor pocket is 10.8 mm; rough-note/bushing fit and barb-joint sealing remain Q22.
- Native restrictor source, 2 mm mesh export, 3/4 mm slicer projects, and two model views imported; an initial PAHT-CF print is reported.
- 3 mm baseline selected. 2 and 4 mm digital variants are present; physical print status and as-built bores remain unconfirmed because supplied notes say both printed and planned/printed.
- The adopted CAD geometry uses symmetric 8 mm internal tapers and a 6.4 mm passage, superseding earlier targets. See the [adopted dimensions and validation](../cad/pcv-restrictor/README.md). Physical performance remains unverified.
- Three EVIL ENERGY check valves purchased for USD 18.04 total and reported on hand; [vendor reference images](../hardware/components/check-valve-relief-valve/README.md) imported. Modification and measured relief behavior remain unconfirmed.
- SSLHONG B09NVG35CX converter purchased for USD 13.99; [power specifications and mounting references](../hardware/components/gauge-power-supply/README.md) imported. Reported on hand; quantity remains unspecified, and output performance and protection design remain unverified.
- FTP sensor B0CNZ2Q1F2 purchased for a reported USD 7.89 and reported on hand; HiSport 13585316 pigtail B09NVW46W2 purchased for a reported USD 7.99 and reported on hand. [Purchase details and reference images](../hardware/components/fuel-tank-pressure-sensor/README.md) imported. Purchased quantities remain unspecified. The assembled sensor/pigtail operated in M02/M03; exact part markings, certified calibration and vehicle installation remain unverified.
- ESP32-S3 N16R8 development board purchased for USD 7.99; three XIAO ESP32-S3 boards for USD 21.59 total; three Hosyond GC9A01 TFTs for USD 14.39 total. See [gauge electronics](../hardware/components/gauge-electronics/README.md). M01's N16R8 synthetic display firmware and M02's live sensor-to-display firmware were built and exercised on Windows. M03 now brings the shared live application to the XIAO target while retaining N16R8. Both live targets, the N16R8 demo and ADC utility build; the Windows host suite passes 40/40 tests. The separate `n16r8_demo` preserves the synthetic M01 example. The ADS1115 voltage-only bench path was exercised with measured battery inputs and a grounded-input retest; see the [ADC bench records](../hardware/components/adc/README.md#sampling-peaks-and-calibration). The XIAO live pressure display was compared manually with the S8830 in `inH2O`; readings were reported within about 0.1 inH2O across the ranges checked. This practical comparison is not a calibration and has no retained paired dataset or uncertainty analysis. The four pages, pressure/vacuum direction, out-of-domain indication and trend gap, zero capture/cancel, reboot persistence, and independent per-device saved zeros were exercised on the bench. Rail spot checks measured 3.289 V/5.08 V XIAO-only and 3.287 V/5.07 V with modules at the documented points. These results do not establish regulator current margin, exact PCB revision, vehicle behavior or validated engine alarm thresholds. A physical I2C fault was not injected; host tests cover missing-sample behavior. See the [M03 task record](../firmware/docs/features/M03-xiao-firmware-parity/tasks.md).
- M04 adds the Pop the Lock easter egg to the XIAO live firmware. The Windows build matrix passed, and the native suite passes 57/57 after the overlap-scoring change. The XIAO bench upload succeeded and the firmware reported valid live pressure over USB. The operator confirmed scoring, direction reversals, speed progression, game-over feedback, and hold-to-exit, and reported smoother counterclockwise motion after a redraw correction. The operator reported that the updated game played well after the overlap-scoring change, confirmed continued pressure collection and retained Trend and Min/Max data during play, and exercised the Settings zero reset. M04 is closed for functional XIAO bench use. The task record notes the checks without detailed observations, including the Settings cancel path and quantified pressure evidence. See the [M04 task record](../firmware/docs/features/M04-pop-the-lock/tasks.md).
- Ten hiBCTR BSS138 I2C translators purchased for USD 6.88 total; [component, terminal reference and sanitized images](../hardware/components/i2c-level-shifter/README.md) imported. Reported on hand; the N16R8 bench ADC path operated through the installed translator, while bus-level margins and the module's behavior across configurations remain unverified.
- Three ADS1115 modules purchased for USD 5.98 total; [ADC reference and integration notes](../hardware/components/adc/README.md) imported. The purchase listing/BOM are the working basis for ADS1115 selection. One assembled N16R8 bench path returned fresh conversions at `0x48`; USB-powered ADC VDD measured 4.75 V. AAA and CR123A inputs tracked multimeter readings at about 1.60 V and 3.32 V, with repeated values varying by at most one count. A grounded-input retest confirmed the one-code zero-boundary behavior. See the dated [voltage](../hardware/components/adc/bench-voltage-observations-2026-11-02.md) and [grounded-input](../hardware/components/adc/bench-grounded-input-observation-2026-11-02.md) records. Native Linux verification remains pending. The [Codex spec-driven workflow](../firmware/docs/developing-with-codex/README.md), [milestone sequence](../firmware/docs/milestones/README.md), and [firmware coding standards](../firmware/docs/coding-standards.md) document the development process. The selected 470 ohm / 1 uF filter has not yet been independently characterized; the XIAO GPIO mapping has operated in M03, while the broader carrier wiring audit, sensor calibration, vehicle use, and final enclosure work remain future work.
- Five sanitized historical installation photographs and a dated installation record have been imported. Raw bench logs remain in private staging; public measurement records summarize observations and limits.

Additional [bench-board references](../hardware/components/esp32-s3-dev-board/bench-board-reference.md) and the Espressif module datasheet are imported. Q04/Q05 are Investigating: product imagery supports a YD-style candidate but does not verify the received board. Q30 selects native USB, IN-OUT closed, USB-OTG open and L21 output using the official family schematic. A board-only bring-up check now records the solder bridge and 4.78 V at the USB-fed 5Vin header; ADS1115 and XIAO loaded rail observations are recorded above; current/thermal margin remains Q12. Extra photos are not a design prerequisite.

## Solder-side assembly layout

[L04](../hardware/wiring/bench/protoboard/README.md) documents reported carrier/module coordinates and the planned bus strips, 470 ohm / 1 uF filter, on-board button and off-board sensor wiring. The additive [XIAO socket/crosswalk guide](../hardware/wiring/bench/protoboard/xiao-controller-addon.md) places two removable socket strips inside the N16R8 footprint and preserves the carrier wire endpoints. The carrier assembly is reported soldered and continuity-checked. The XIAO crosswalk maps its pin labels to the existing carrier sockets, including GND at 20/S; header orientation and fit were confirmed during M03 Phase 3. The broader pin-by-pin crosswalk audit and regulator load-margin checks remain open. The SVG follows the N16R8 overview's duplicated edge labels and highlights the XIAO body/header projection, with the N16R8 footprint faintly in the background. Install one controller at a time. Other as-built differences, button contact pairing, stock-part fit, and the broader crosswalk audit remain unrecorded. All intended non-USB electrical nets/colors are checked against W01. Generated SVG with PNG previews is preferred for coordinate-based assembly layouts; existing Wokwi views remain useful for interactive illustrations and future simulation.

## Next work

Prepare the [XIAO gauge carrier PCB](../hardware/schematics/gauge-carrier/README.md)
using the purchased modules and the tested firmware allocation. The display will
face forward, other modules will primarily occupy the rear, the XIAO will remain
socketed, and a soldered button must be accessible through the eventual printed
housing. KiCad is the selected design tool. An initial multi-sheet schematic now
captures the controller, display, power/translator and sensor-acquisition circuits;
its current saved revision passes ERC with no violations. Footprint assignment,
mechanical fit, board outline, placement and routing remain ahead. OpenSpec adoption
is deferred.

The housing will follow a compact electronics arrangement and attach to the
[MAPS A-pillar mount](https://github.com/joshua-p-williams/fbody-maps), rather than
fit a predetermined gauge container. Q32 records this direction; the exact
outline, supports, button access and mount interface remain placement/enclosure
work. The immediate inputs are board envelope/mount clearance (Q32) and
module/button footprint geometry (Q33). Initial XIAO/module header footprints
and standard-library footprints for the resistor, capacitor, switch and sensor
wire landing are now assigned in the schematic. Pad-to-net mappings were checked
from the saved schematic; this does not verify package fit or fabrication readiness.
Module outlines, display mounting coordinates, switch height and cable strain
relief remain open. The cable termination approach is selected under Q34;
connector family and strain relief can be detailed with the enclosure. Use
published module drawings and existing assembly records first. These decisions
affect placement and manufacturing, not the already-documented circuit.

The electrical baseline is shared 5 V for sensor/ADC, XIAO 3V3 for display and
translator LV, channel 1 SDA/channel 2 SCL, ADDR grounded at 0x48, single-shot A0
at the 128 SPS setting and +/-6.144 V gain, 100 kHz I2C and mode-0 20 MHz display
SPI. See [P02](../hardware/pinouts/xiao-esp32s3.md),
[P03](../hardware/pinouts/ads1115.md), [P05](../hardware/pinouts/gc9a01.md), and the
[firmware profiles](../firmware/src/board/active_config.hpp). These are implemented
settings; configured sample rate does not establish delivered acquisition cadence.

Carry forward the existing USB-C single-source arrangement. The external
converter can replace the computer as that source; its operation is still to be
exercised. Regulator current/thermal margin, external sensor-interface protection,
return routing and module decoupling/pull-ups need a focused design review before
PCB release (Q11-Q13/Q17/Q19/Q29). These remaining checks do not invalidate the
recorded live bench operation or require repeating component identity research.

[W01](../hardware/wiring/bench/README.md) remains the bench connectivity reference,
[L04](../hardware/wiring/bench/protoboard/README.md) its solder-side carrier guide,
and L01/L03 remain illustrations. Some generated drawings retain draft/candidate
annotations; consult M02/M03 for completed functional checks. Their coordinates
and generic body outlines are not PCB footprints. A later drawing-status pass
must update sources and regenerate outputs together.

Mechanical/vehicle work remains separate: pressure-tap installation and durable
sealing, annealing/post-process records, relief-valve behavior, restrictor trials,
PCV hose routing, and repeatable engine baselines. The initial pressure status
bands remain provisional. Follow [open questions](open-questions.md) and the
[test plan](testing/test-plan.md) for these workstreams.

## Open decisions

PCB/enclosure dimensions, module footprints, sensor-cable termination, regulator
margin and appropriate input protection; vehicle power installation and mounting;
PCV hose routing, relief setting and restrictor performance; optional logging and
engine-data integration. Native Linux verification remains pending. Live pressure,
GPIO allocation, ADC settings, page navigation and per-device zero persistence are
implemented and bench exercised, rather than open design choices.

Record answers near the relevant interface/component and update the
[open-question register](open-questions.md). Preserve the limits of reported bench
observations when applying them to a new carrier or vehicle installation.
