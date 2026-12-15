# Seeed Studio XIAO ESP32-S3

## Why a second controller board?

The XIAO is the selected compact controller for the finished gauge. It performs the same computation as the [N16R8 bench board](../esp32-s3-dev-board/README.md): acquire ADC readings, apply calibration, capture peaks, handle the button and render the display. Its smaller board suits enclosure planning, while a matching XIAO bench build can exercise the final hardware configuration.

Using the same ESP32-S3 family allows shared application logic. It does not make the two boards interchangeable wire for wire: header positions, available GPIOs and power paths differ. [P02](../../pinouts/xiao-esp32s3.md) defines this board's interface. [W01](../../wiring/bench/README.md) documents shared bench connectivity; the [L04 XIAO socket adapter and crosswalk](../../wiring/bench/protoboard/xiao-controller-addon.md) maps XIAO signals to the carrier-side functions.

### Pin aliases and a limited pin budget

Labels such as **D4** are board aliases; a **GPIO** number identifies the processor signal used by firmware. A physical header position is a third kind of identifier. Use P02 to relate them instead of assuming identical numbers.

The gauge uses two I2C lines, five display lines and one button input: eight GPIOs with the current dedicated-signal approach. Keeping reserved/debug functions available constrains optional additions such as an ADC-ready signal or separate dimming output. A translator changes voltage domains without adding another I2C data/clock pair at the processor. The XIAO GPIO allocation is documented in the [L04 socket crosswalk](../../wiring/bench/protoboard/xiao-controller-addon.md) and implemented in the shared firmware profile. The live display, button, sensor path, and zero workflow were exercised during the 2026-11-24 to 2026-11-26 bench work; M03 records the evidence. Exact PCB revision, regulator current margin, and the broader pin-by-pin wiring audit remain open.

## Selected hardware and evidence

Purchased item: standard **Seeed Studio XIAO ESP32-S3**, [Amazon B0DJ6NQFKX](https://www.amazon.com/dp/B0DJ6NQFKX). **Three boards were purchased for USD 21.59 total**. Listed configuration is 8 MB flash / 8 MB PSRAM. Planned roles are the installed gauge, a matching bench controller and a spare/future gauge; these are not completed deployments. One board has been used for the bench bring-up below; the received PCB revision was not identified. See the [BOM](../../bom/parts.md).

![Vendor XIAO three-pack image](../../../media/reference/gauge-electronics/xiao-esp32s3-pack.jpg)

The [original electronics import record](../gauge-electronics/README.md#import-record---2026-10-06) describes the image's provenance. It does not identify the received board revision. Sense expansion hardware and the Plus variant are outside this selection. P02 links applicable manufacturer references.

### Mechanical fit for a carrier PCB

Seeed's [XIAO ESP32-S3 Series datasheet](https://files.seeedstudio.com/wiki/XIAO/Seeed_Studio_XIAO_ESP32-S3_Series_Datasheet-26.11.3.pdf) gives a nominal **21.0 x 17.8 mm** standard-board outline and **2.54 mm** standard edge-pad pitch. Its mechanical table specifies header-hole row spacing as **15.24 mm at the inner five pin pairs and 15.44 mm at the two end pairs** for the Standard/Sense V1.5 design. The publicly published [XIAO ESP32-S3 DIP KiCad footprint](https://raw.githubusercontent.com/Seeed-Studio/OPL_Kicad_Library/master/Seeed%20Studio%20XIAO%20Series%20Library/XIAO-ESP32-S3-DIP.kicad_mod) instead places its through-hole rows at a uniform **15.24 mm** separation.

The gauge carrier will use the uniform **15.24 mm** socket-row spacing from the published DIP footprint. The existing L04 bench board uses that spacing, and the XIAO was installed and operated in those sockets during M03. This is the best fit basis for the chosen socketed construction; it does not identify the XIAO revision or establish that the published 15.44 mm end-row detail applies to every board. The caliper readings reported during this review were to 0.1 mm and could not distinguish the two published values.

For the custom carrier, match the footprint to the actual standard XIAO revision and its socket/header arrangement. Check the matching manufacturer drawing or footprint against the received board before finalizing the seven pin-pair geometry. The existing L04 protoboard crosswalk records a working bench arrangement; it is not a substitute for this carrier-footprint check. See the [carrier footprint question](../../schematics/gauge-carrier/README.md#decisions-and-dimensions-needed).

## Power and interfaces

The sensor and ADS1115 share 5 V; the controller's I2C signals remain 3.3 V through the bidirectional translator. The SPI display is a separate interface, and its module VCC is selected at 3.3 V; XIAO rail capacity remains a separate check. The FTP signal goes to the external ADC, not directly to a XIAO analog input.

USB power, the 5V/VBUS header and the onboard 3.3 V regulator have different responsibilities. A converter's advertised 3 A capacity does not establish the current available from the XIAO regulator. P02 records the conflicting published 600/700 mA references and USB-linked VBUS arrangement. M03 selected USB as the bench source and measured the assembled rails, but did not establish regulator current margin or alternate-source behavior.

Battery support is listed, but battery operation is not selected for this gauge. Do not treat battery pads as a 5 V input or assume the board prevents backfeeding a connected USB host.

## Firmware and learning path

The [firmware requirements](../../../firmware/README.md#board-configurations) call for explicit board configurations and shared measurement/UI logic. Flash stores the program and persisted content; RAM/PSRAM holds temporary working state. Calibration and user settings need an explicit persistent-storage implementation.

Start with the [gauge integration guide](../gauge-electronics/README.md), then P02 for exact interfaces and [A02](../../architecture/power-system.md) for supply responsibilities. W01 and its L04 adapter provide the bench wiring and phased bring-up path. The shared `xiao` firmware target has compiled, uploaded, and passed the M03 bench checks described below and in its task record.

## Initial bench bring-up

On 2026-11-24, the shared `xiao` firmware target uploaded successfully over USB and reported the
expected XIAO profile and configured GPIOs. The GC9A01 display rendered the gauge interface, the
button changed pages, and opening or closing the serial monitor did not reset or slow the display.
The ADS1115 initially reported an I2C error on both controller configurations. Repairing an ADC
ground connection restored XIAO operation. The reported translator readings were 3.3 V at
LV/LV1/LV2 and 4.71 V at HV/HV1/HV2 relative to GND. With native USB as the only source, the
XIAO-only 3V3/5V rails measured 3.289 V/5.08 V; with the ADC, translator and display installed,
they measured 3.287 V/5.07 V. Meter points were 19/S (3V3), 21/S (5V/VBUS), and 20/S (GND). These
are spot checks and do not establish regulator current margin, calibrated pressure accuracy, or
complete pin-by-pin wiring audit. Manual comparison against the S8830 manometer in `inH2O` found
display readings within about 0.1 inH2O across the ranges checked; paired readings and uncertainty
were not recorded, so this is practical comparison evidence rather than calibration. Positive and
negative pressure response, all four pages, the Settings zero workflow, reboot persistence, and a
Trend gap for out-of-domain samples were also observed. These results establish the tested prototype
behavior, not validated engine alarm limits or complete vehicle readiness. See the
[M03 task record](../../../firmware/docs/features/M03-xiao-firmware-parity/tasks.md).
