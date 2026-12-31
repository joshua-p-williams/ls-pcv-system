# XIAO controller socket add-on

This add-on places two dedicated 7-pin female socket strips inside the existing N16R8 socket footprint. It lets the shared bench peripherals be used by either controller, one installed at a time. The existing N16R8 W01 and L04 views remain the baseline and are preserved.

> The crosswalk below maps XIAO pins to the carrier's existing solder-side socket coordinates. GND is at row 20, column S. The documented orientation places USB-C toward row 22 and the labeled pins at their mapped socket contacts; carrier wires remain unchanged. The XIAO operated in this orientation during M03 bench verification.

![Solder-side XIAO socket add-on with colored carrier crosswalk routes](generated/xiao-controller-addon.svg)

[Open the SVG directly](generated/xiao-controller-addon.svg) to hover or focus individual wires for their IDs, endpoints, functions and colors; the [PNG preview](generated/xiao-controller-addon.png) is static.

## XIAO socket coordinates

The XIAO uses 7 contacts per side at 2.54 mm pitch. Seeed's published DIP footprint places the two contact rows 15.24 mm apart, exactly six holes on this 2.54 mm protoboard grid. The dedicated socket strips sit at columns S and Y, between the existing N16R8 header columns Q and A2, on rows 15–21. Coordinates in the table and SVG identify the carrier socket holes corresponding to each XIAO pin; they are not a second set of board-local pin coordinates. GND is at 20/S, 3V3 at 19/S, and 5V/VBUS at 21/S. The SVG highlights the XIAO's nominal 21 x 17.8 mm body projection and labels its header projection and component-facing side; the N16R8 outline is retained faintly for context. USB-C faces row 22. Carrier sockets and wire routes remain unchanged.

| Carrier solder-side row | Column Y socket contact (view-left) | Column S socket contact (view-right) |
| --- | --- | --- |
| 15 | D6 / GPIO43 | D7 / GPIO44 |
| 16 | D5 / GPIO6 | D8 / GPIO7 |
| 17 | D4 / GPIO5 | D9 / GPIO8 |
| 18 | D3 / GPIO4 | D10 / GPIO9 |
| 19 | D2 / GPIO3 | 3V3 / power |
| 20 | D1 / GPIO2 | GND / power |
| 21 | D0 / GPIO1 | 5V / USB VBUS |

The two new strips are independent removable sockets; they are not electrically inserted into the N16R8 module. Short soldered wires connect their pads to the matching N16R8 socket-contact pads. Install only one controller at a time. Keep the XIAO's USB-C accessible and allow room for its plug and cable before soldering.

## Controller and peripheral signal crosswalk

The N16R8 socket destinations below carry the existing W01 peripheral nets and are unchanged. Each coordinate identifies the carrier socket contact paired with the named XIAO pin. This is the active firmware allocation, not a candidate: M03 exercised the corresponding shared application on the XIAO. The mapping avoids D2/GPIO3, leaves D6/D7 available for UART, preserves native USB GPIOs, and consumes eight GPIOs for the same eight project signals.

| Circuit | XIAO pin / GPIO → carrier socket (row / column) | Wire color | N16R8 socket pin / GPIO (row / column) | Function supported |
| --- | --- | --- | --- | --- |
| DISP_DC | D0 / GPIO1 → (21 / Y) | Violet (VT) | J1.L4 / GPIO4 (04 / Q) | DISP_DC |
| DISP_RST | D1 / GPIO2 → (20 / Y) | White (WH) | J1.L5 / GPIO5 (05 / Q) | DISP_RST |
| BUTTON | D3 / GPIO4 → (18 / Y) | Gray (GY) | J1.L6 / GPIO6 (06 / Q) | BUTTON |
| I2C_SDA | D4 / GPIO5 → (17 / Y) | Green (GN) | J1.L12 / GPIO8 (12 / Q) | I2C_SDA |
| I2C_SCL | D5 / GPIO6 → (16 / Y) | Yellow (YE) | J1.L15 / GPIO9 (15 / Q) | I2C_SCL |
| DISP_CS | D9 / GPIO8 → (17 / S) | Blue (BU) | J1.L16 / GPIO10 (16 / Q) | DISP_CS |
| SPI_MOSI | D10 / GPIO9 → (18 / S) | Green (GN) | J1.L17 / GPIO11 (17 / Q) | SPI_MOSI |
| SPI_CLK | D8 / GPIO7 → (16 / S) | Yellow (YE) | J1.L18 / GPIO12 (18 / Q) | SPI_CLK |
| 3V3 | 3V3 → (19 / S) | Orange (OG) | J1.L1 (01 / Q) | Feeds the carrier 3.3 V peripheral rail |
| GND | GND → (20 / S) | Black (BK) | J1.L22 (22 / Q) | Common supply and signal return |
| USB_5V | 5V → (21 / S) | Red (RD) | J1.L21 (21 / Q) | Feeds the carrier nominal 5 V branch from XIAO USB VBUS |

**Wire colors follow W01.** Signal colors identify functions in this add-on; green/yellow are reused for separate SPI and I2C nets, so retain both endpoint labels when wiring. Cut each lead to fit with a little service slack and provide strain relief; a cut-length schedule is not needed.

## Power and safe controller selection

When the XIAO is installed, its USB-linked 5V pin feeds the carrier's nominal 5 V branch at J1.L21; its regulated 3V3 pin feeds the carrier 3.3 V branch at J1.L1; and GND joins at J1.L22. Use the XIAO's USB-C port as the single source for this configuration. Do not connect a second USB-powered controller or an external 5 V source while the XIAO is installed. The N16R8 remains unplugged. The display and translator loads on the XIAO 3V3 rail still need current-margin verification before extended use.

For assembly or repair, remove power and verify the module's silkscreen labels against the listed carrier socket coordinates. In particular, confirm GND at row 20 / S, 3V3 at row 19 / S, and 5V/VBUS at row 21 / S. Then check continuity from every labeled XIAO pin through its socket to the named N16R8 socket contact. Confirm the three power nets are not shorted, then power the XIAO-only controller setup and measure 3.3 V and 5 V relative to carrier ground before plugging in removable peripheral modules. M03 recorded operation and rail spot checks at these positions; it did not record a complete pin-by-pin continuity audit or regulator load-margin test.

## Evidence and limits

- The standard-board pin names and GPIO aliases follow [Seeed's XIAO ESP32-S3 pin map](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) and the repository's [P02 interface record](../../../pinouts/xiao-esp32s3.md).
- Header pitch and row separation follow Seeed's [published XIAO ESP32-S3 DIP footprint](https://raw.githubusercontent.com/Seeed-Studio/OPL_Kicad_Library/master/Seeed%20Studio%20XIAO%20Series%20Library/XIAO-ESP32-S3-DIP.kicad_mod); Seeed lists the standard module body as 21 x 17.8 mm in its [getting-started reference](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/).
- N16R8 socket pins, carrier grid coordinates, and W01 colors come from the existing [W01 connection schedule](../generated/connections.md) and [L04 solder-side map](coordinate-map.md).
- Carrier socket locations and N16R8 destinations follow the reported solder-side board map and existing L04/W01 sources. M03 confirms the documented orientation, firmware mapping, initial rail behavior, and live operation on the assembled bench. It does not close the broader pin-by-pin wiring audit or regulator load-margin question.

Regenerate this page and its SVG from [`xiao-controller-addon.yml`](xiao-controller-addon.yml) with [`generate-xiao-addon.py`](generate-xiao-addon.py). The full-row solder-side grid follows the carrier's printed orientation. Each indexed SVG route has a hover/focus tooltip with its ID, endpoints, function and wire color. Route bends make the connection map readable; they are not measured or as-built wire paths.
