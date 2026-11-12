"""Generate the additive XIAO controller socket map and SVG from its YAML source."""
from pathlib import Path
import html
import runpy
import sys
import yaml
import xml.etree.ElementTree as ET

HERE = Path(__file__).resolve().parent
DATA = yaml.safe_load((HERE / "xiao-controller-addon.yml").read_text(encoding="utf-8"))
OUT = HERE / "generated"
OUT.mkdir(exist_ok=True)
PINOUT = "https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/"
FOOTPRINT = "https://raw.githubusercontent.com/Seeed-Studio/OPL_Kicad_Library/master/Seeed%20Studio%20XIAO%20Series%20Library/XIAO-ESP32-S3-DIP.kicad_mod"
DOC = HERE / "xiao-controller-addon.md"
SVG = OUT / "xiao-controller-addon.svg"

column_s_pins = {
    15: ("D7", "GPIO44"), 16: ("D8", "GPIO7"), 17: ("D9", "GPIO8"),
    18: ("D10", "GPIO9"), 19: ("3V3", "power"), 20: ("GND", "power"),
    21: ("5V", "USB VBUS"),
}
column_y_pins = {
    15: ("D6", "GPIO43"), 16: ("D5", "GPIO6"), 17: ("D4", "GPIO5"),
    18: ("D3", "GPIO4"), 19: ("D2", "GPIO3"), 20: ("D1", "GPIO2"),
    21: ("D0", "GPIO1"),
}
wires = DATA["controllers"]["wires"]
power = DATA["controllers"]["power"]
wire_by_pin = {wire["xiao"]: wire for wire in wires}
power_by_pin = {wire["xiao"]: wire for wire in power}

def j1_coord(pin_id):
    n = int(pin_id.split("L")[1])
    return f"{n:02d} / Q"

assert DATA["carrier"]["socket_columns"] == {"view_left": "Y", "view_right": "S"}
assert DATA["carrier"]["socket_rows"] == list(range(15, 22))
assert len(wires) == 8 and len(power) == 3
assert len({wire["socket_coord"] for wire in wires + power}) == 11
assert len({wire["target"] for wire in wires + power}) == 11
assert "D2" not in wire_by_pin and {"D6", "D7"}.isdisjoint(wire_by_pin)
reserved_pins = {entry["pin"] for entry in DATA["controllers"].get("reserved_xiao_pins", [])}
assert reserved_pins.isdisjoint(wire_by_pin.keys()), "A reserved XIAO pin is assigned to a signal"
assert {wire["gpio"] for wire in wires} == {1, 2, 4, 5, 6, 7, 8, 9}
alias_gpio = {"D0": 1, "D1": 2, "D2": 3, "D3": 4, "D4": 5, "D5": 6,
              "D6": 43, "D7": 44, "D8": 7, "D9": 8, "D10": 9}
socket_coords = {pin: f"{row} / S" for row, (pin, _) in column_s_pins.items()}
socket_coords.update({pin: f"{row} / Y" for row, (pin, _) in column_y_pins.items()})
for wire in wires:
    assert alias_gpio[wire["xiao"]] == wire["gpio"], f"Wrong GPIO for XIAO {wire['xiao']}"
    assert socket_coords[wire["xiao"]] == wire["socket_coord"], f"Wrong carrier socket for XIAO {wire['xiao']}"
for wire in power:
    assert socket_coords[wire["xiao"]] == wire["socket_coord"], f"Wrong carrier socket for XIAO power pin {wire['xiao']}"
layout = runpy.run_path(str(HERE / "generate-plan.py"), init_globals={"CHECK_ONLY": True})
occupied = {coord for _, coord in layout["pins"].values() if coord != "Off-board"}
assert all(wire["socket_coord"] not in occupied for wire in wires + power), "XIAO socket pad overlaps an existing L04 terminal"
bench = yaml.safe_load((HERE.parent / "bench-harness.yml").read_text(encoding="utf-8"))
j1 = bench["connectors"]["J1"]
assert all(wire["target"].split(".")[1] in j1["pins"] for wire in wires + power)
expected_functions = {
    "J1.L4": "DISP_DC", "J1.L5": "DISP_RST", "J1.L6": "BUTTON",
    "J1.L12": "I2C_SDA", "J1.L15": "I2C_SCL", "J1.L16": "DISP_CS",
    "J1.L17": "SPI_MOSI", "J1.L18": "SPI_CLK",
}
expected_power = {
    "3V3": ("19 / S", "J1.L1"),
    "GND": ("20 / S", "J1.L22"),
    "USB_5V": ("21 / S", "J1.L21"),
}
for wire in power:
    assert (wire["socket_coord"], wire["target"]) == expected_power[wire["function"]], (
        f"Unexpected carrier power crosswalk for {wire['function']}"
    )
expected_color_aliases = {
    "DISP_DC": "DISP_DC", "DISP_RST": "DISP_RST", "BUTTON": "BUTTON",
    "I2C_SDA": "I2C_SDA_LV", "I2C_SCL": "I2C_SCL_LV",
    "DISP_CS": "DISP_CS", "SPI_MOSI": "SPI_MOSI", "SPI_CLK": "SPI_CLK",
    "3V3": "3V3", "GND": "GND", "USB_5V": "5V_USB",
}
w01_colors = {}
for cable in bench["cables"].values():
    if not isinstance(cable, dict):
        continue
    for label, code in zip(cable.get("wirelabels", []), cable.get("colors", [])):
        w01_colors[label] = code
for wire in wires + power:
    source_label = expected_color_aliases[wire["function"]]
    assert w01_colors.get(source_label) == wire["color_code"], (
        f"{wire['function']} color differs from W01 {source_label} conductor"
    )
for wire in wires + power:
    pin = wire["target"].split(".")[1]
    coord = layout["pins"][wire["target"]][1]
    assert coord == j1_coord(pin), f"{wire['target']} coordinate differs from L04's pad map"
for wire in wires:
    assert expected_functions[wire["target"]] == wire["function"], f"{wire['target']} does not match W01 function"
    idx = j1["pins"].index(wire["target"].split(".")[1])
    label = j1["pinlabels"][idx]
    assert f"GPIO{wire['target_gpio']}" in label and wire["function"] in label, f"{wire['target']} does not match W01 label"

lines = [
    "# XIAO controller socket add-on",
    "",
    "This add-on places two dedicated 7-pin female socket strips inside the existing N16R8 socket footprint. It lets the shared bench peripherals be used by either controller, one installed at a time. The existing N16R8 W01 and L04 views remain the baseline and are preserved.",
    "",
    "> The crosswalk below maps XIAO pins to the carrier's existing solder-side socket coordinates. GND is at row 20, column S. Reorient the XIAO headers so the labeled pins match these sockets; do not move the soldered carrier wires. Verify labeled pins against their mapped socket contacts before powering.",
    "",
    "![Proposed solder-side XIAO socket add-on with colored proposed wire routes](generated/xiao-controller-addon.svg)",
    "",
    "[Open the SVG directly](generated/xiao-controller-addon.svg) to hover or focus individual wires for their IDs, endpoints, functions and colors; the [PNG preview](generated/xiao-controller-addon.png) is static.",
    "",
    "## XIAO socket coordinates",
    "",
    "The XIAO uses 7 contacts per side at 2.54 mm pitch. Seeed's published DIP footprint places the two contact rows 15.24 mm apart, exactly six holes on this 2.54 mm protoboard grid. The dedicated socket strips sit at columns S and Y, between the existing N16R8 header columns Q and A2, on rows 15–21. Coordinates in the table and SVG identify carrier socket holes that each XIAO pin must mate with after header reorientation; they are not a second set of board-local pin coordinates. GND is at 20/S, 3V3 at 19/S, and 5V/VBUS at 21/S. The SVG highlights the XIAO's nominal 21 x 17.8 mm body projection and labels its header projection and component-facing side; the N16R8 outline is retained faintly for context. Keep USB-C toward row 22. Carrier sockets and wire routes remain unchanged.",
    "",
    "| Carrier solder-side row | Column Y socket contact (view-left) | Column S socket contact (view-right) |",
    "| --- | --- | --- |",
]
for row in range(15, 22):
    spin, sgpio = column_s_pins[row]
    ypin, ygpio = column_y_pins[row]
    lines.append(f"| {row:02d} | {ypin} / {ygpio} | {spin} / {sgpio} |")

lines += [
    "",
    "The two new strips are independent removable sockets; they are not electrically inserted into the N16R8 module. Short soldered wires connect their pads to the matching N16R8 socket-contact pads. Install only one controller at a time. Keep the XIAO's USB-C accessible and allow room for its plug and cable before soldering.",
    "",
    "## Controller and peripheral signal crosswalk",
    "",
    "The N16R8 socket destinations below carry the existing W01 peripheral nets and are unchanged. Each coordinate identifies the carrier socket contact to which the named XIAO pin must connect when the headers are reoriented. The GPIO choices remain a candidate allocation, not a firmware configuration. This mapping avoids D2/GPIO3, preserves D6/D7 for UART, leaves the native USB GPIOs alone, and consumes eight GPIOs for the same eight project signals.",
    "",
    "| Circuit | XIAO pin / GPIO → carrier socket (row / column) | Wire color | N16R8 socket pin / GPIO (row / column) | Function supported |",
    "| --- | --- | --- | --- | --- |",
]
for wire in wires:
    xpin = wire["xiao"]
    n16pin = wire["target"]
    lines.append(f"| {wire['function']} | {xpin} / GPIO{wire['gpio']} → ({wire['socket_coord']}) | {wire['color']} ({wire['color_code']}) | {n16pin} / GPIO{wire['target_gpio']} ({j1_coord(n16pin)}) | {wire['function']} |")
for wire in power:
    purpose = {
        "3V3": "Feeds the carrier 3.3 V peripheral rail",
        "GND": "Common supply and signal return",
        "USB_5V": "Feeds the carrier nominal 5 V branch from XIAO USB VBUS",
    }[wire["function"]]
    lines.append(f"| {wire['function']} | {wire['xiao']} → ({wire['socket_coord']}) | {wire['color']} ({wire['color_code']}) | {wire['target']} ({j1_coord(wire['target'])}) | {purpose} |")
lines += [
    "",
    "**Wire colors follow W01.** Signal colors identify functions in this add-on; green/yellow are reused for separate SPI and I2C nets, so retain both endpoint labels when wiring. Cut each lead to fit with a little service slack and provide strain relief; a cut-length schedule is not needed.",
    "",
    "## Power and safe controller selection",
    "",
    "When the XIAO is installed, its USB-linked 5V pin feeds the carrier's nominal 5 V branch at J1.L21; its regulated 3V3 pin feeds the carrier 3.3 V branch at J1.L1; and GND joins at J1.L22. Use the XIAO's USB-C port as the single source for this configuration. Do not connect a second USB-powered controller or an external 5 V source while the XIAO is installed. The N16R8 remains unplugged. The display and translator loads on the XIAO 3V3 rail still need current-margin verification before extended use.",
    "",
    "After reorienting the XIAO headers, remove power and verify the module's silkscreen labels against the listed carrier socket coordinates. In particular, confirm GND at row 20 / S, 3V3 at row 19 / S, and 5V/VBUS at row 21 / S. Then check continuity from every labeled XIAO pin through its socket to the named N16R8 socket contact. Confirm the three power nets are not shorted, then power the XIAO-only controller setup and measure 3.3 V and 5 V relative to carrier ground before plugging in removable peripheral modules. These checks verify adapter wiring and unloaded rails, not firmware compatibility or regulator load margin.",
    "",
    "## Evidence and limits",
    "",
    f"- The standard-board pin names and GPIO aliases follow [Seeed's XIAO ESP32-S3 pin map]({PINOUT}) and the repository's [P02 interface record](../../../pinouts/xiao-esp32s3.md).",
    f"- Header pitch and row separation follow Seeed's [published XIAO ESP32-S3 DIP footprint]({FOOTPRINT}); Seeed lists the standard module body as 21 x 17.8 mm in its [getting-started reference]({PINOUT}).",
    "- N16R8 socket pins, carrier grid coordinates, and W01 colors come from the existing [W01 connection schedule](../generated/connections.md) and [L04 solder-side map](coordinate-map.md).",
    "- Carrier socket locations and N16R8 destinations follow the reported solder-side board map and the existing L04/W01 sources. The XIAO header rework is planned; final pin-by-pin continuity, rail behavior, and firmware build remain unverified.",
    "",
    "Regenerate this page and its SVG from [`xiao-controller-addon.yml`](xiao-controller-addon.yml) with [`generate-xiao-addon.py`](generate-xiao-addon.py). The full-row solder-side grid follows the carrier's printed orientation. Each indexed SVG route has a hover/focus tooltip with its ID, endpoints, function and wire color. Routes show the carrier socket positions and the XIAO pins intended to match them after header rework; they do not establish that the rework is complete.",
]
def write_output(path, content):
    if "--check" in sys.argv:
        if not path.exists() or path.read_text(encoding="utf-8") != content:
            raise SystemExit(f"Stale generated file: {path.relative_to(HERE)}; rerun generate-xiao-addon.py")
    else:
        path.write_text(content, encoding="utf-8", newline="\n")

write_output(DOC, "\n".join(lines) + "\n")

# The grid shows proposed colored wire paths as a visual companion to the
# crosswalk. These are routing suggestions, not measured or as-built geometry.
svg = []
def add(text): svg.append(text)
def esc(text): return html.escape(str(text), quote=True)
palette = {"Violet":"#8643b9", "White":"#77808a", "Gray":"#68788d", "Green":"#12864d", "Yellow":"#d6a600", "Blue":"#287bd1", "Orange":"#e98117", "Black":"#263445", "Red":"#d4353e"}
add('<svg xmlns="http://www.w3.org/2000/svg" width="1900" height="1830" viewBox="0 0 1900 1830" role="img" aria-labelledby="title desc">')
add('<title id="title">XIAO ESP32-S3 socket crosswalk for the N16R8 bench carrier</title>')
add('<desc id="desc">Solder-side carrier grid detail with row and column labels on both edges. A labeled nominal XIAO ESP32-S3 body footprint is highlighted inside the faint N16R8 carrier footprint; colored routes map XIAO pins to carrier sockets and preserve the existing carrier-side endpoints.</desc>')
add('<style>text{font-family:Segoe UI,Arial,sans-serif}.small{font-size:14px}.body{font-size:17px}.head{font-size:25px;font-weight:700}.wire:hover,.wire:focus{filter:drop-shadow(0 0 3px #233)}.wire{cursor:help;outline:none}</style>')
add('<rect width="1900" height="1830" fill="#f4f6f9"/>')
add('<text x="50" y="56" font-size="17" fill="#477186" font-weight="700">PCV / BENCH BUILD</text>')
add('<text x="50" y="105" font-size="34" fill="#25364a" font-weight="700">XIAO controller socket add-on</text>')
add('<text x="50" y="140" font-size="18" fill="#5e6e7c">CARRIER CROSSWALK • GND at 20 / S • XIAO headers to be reoriented • USB-C faces row 22</text>')

# Full row span, cropped horizontally to the N16R8/XIAO socket area. The
# solder-side view follows the carrier labels: A is at the right, so Q is
# right of S, and S is right of Y.
grid_left, grid_y, step_x, step_y = 100, 340, 60, 60
col_order = list("ABCDEFGHIJKLMNOPQRSTUVWXYZ") + ["A2"]
def cx(col): return grid_left + (col_order.index("A2") - col_order.index(col)) * step_x
def cy(row): return grid_y + (row - 1) * step_y
grid_cols = ["Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "A2"]
add('<rect x="55" y="230" width="760" height="1450" rx="14" fill="#e9f2ed" stroke="#9bad9f"/>')
add('<text x="80" y="268" class="head" fill="#25364a">Carrier grid detail</text>')
add('<text x="80" y="290" class="small" fill="#5e6e7c">Rows 01–22 • proposed XIAO-to-J1.Q connections</text>')
# This faint projection follows the N16R8 carrier socket footprint.
# It is a placement reference, not a measured board-body outline.
carrier_footprint_left = cx("A2") - 30
carrier_footprint_top = cy(1) - 28
carrier_footprint_width = cx("Q") - cx("A2") + 60
carrier_footprint_height = cy(22) - cy(1) + 56
add(f'<rect x="{carrier_footprint_left}" y="{carrier_footprint_top}" width="{carrier_footprint_width}" height="{carrier_footprint_height}" rx="10" fill="#dce9f4" fill-opacity="0.12" stroke="#7996b4" stroke-opacity="0.65" stroke-dasharray="7 5"/>')
# The XIAO body is positioned from the published 21 x 17.8 mm outline.
# This is a nominal visual projection, not a measured fit or clearance check.
xiao_body_width = 21 / 2.54 * step_x
xiao_body_height = 17.8 / 2.54 * step_y
xiao_center_x = (cx("S") + cx("Y")) / 2
xiao_center_y = (cy(15) + cy(21)) / 2
xiao_body_left = xiao_center_x - xiao_body_width / 2
xiao_body_top = xiao_center_y - xiao_body_height / 2
add(f'<rect x="{xiao_body_left:.1f}" y="{xiao_body_top:.1f}" width="{xiao_body_width:.1f}" height="{xiao_body_height:.1f}" rx="10" fill="#dce9f4" fill-opacity="0.52" stroke="#7193b5" stroke-width="2.2" stroke-dasharray="7 5"/>')
for row in range(1, 23):
    add(f'<text x="45" y="{cy(row)+5}" class="small" text-anchor="end" fill="#526c5f" font-weight="600">{row:02d}</text>')
    add(f'<text x="800" y="{cy(row)+5}" class="small" text-anchor="end" fill="#526c5f" font-weight="600">{row:02d}</text>')
for col in grid_cols:
    add(f'<text x="{cx(col)}" y="{grid_y-12}" class="small" text-anchor="middle" fill="#526c5f" font-weight="700">{col}</text>')
    add(f'<text x="{cx(col)}" y="{cy(22)+34}" class="small" text-anchor="middle" fill="#526c5f" font-weight="700">{col}</text>')

# The original view crowded eleven paths into a narrow-looking 80 px gap.
# This version preserves equal X/Y scale and enlarges the grid so each path is
# easier to follow. Every conductor gets a distinct lane in the S-to-Q channel.
# Y-side signals enter that channel above their sockets. These are suggested
# paths, not board tracks or a measured physical-clearance plan.
items = wires + power
route_paths = []
lane_left, lane_right = cx("S") + 9, cx("Q") - 9
lane_x = {wire["id"]: lane_left + i * (lane_right-lane_left)/(len(items)-1)
          for i, wire in enumerate(items)}
for wire in items:
    source_row, source_col = [part.strip() for part in wire["socket_coord"].split("/")]
    source_row = int(source_row)
    target_row = int(wire["target"].split("L")[1])
    source_x, source_y = cx(source_col), cy(source_row)
    target_x, target_y = cx("Q"), cy(target_row)
    lane = lane_x[wire["id"]]
    if source_col == "S":
        points = [(source_x, source_y), (lane, source_y),
                  (lane, target_y), (target_x, target_y)]
    else:
        # The Y-side carries these five project signals. Give each a distinct
        # approach lane and safe row so routes remain individually traceable.
        y_side_route = {
            "DISP_DC": (0.5, 8), "DISP_RST": (0.9, 9), "BUTTON": (1.3, 10),
            "I2C_SDA": (1.7, 11), "I2C_SCL": (2.1, 14),
        }
        assert wire["function"] in y_side_route, f"Unexpected XIAO signal on column Y: {wire['function']}"
        offset, safe_row = y_side_route[wire["function"]]
        pre_lane = cx("Y") + step_x * offset
        safe_y = cy(safe_row)
        points = [(source_x, source_y), (pre_lane, source_y), (pre_lane, safe_y),
                  (lane, safe_y), (lane, target_y), (target_x, target_y)]
    d = "M " + " L ".join(f"{x:g} {y:g}" for x, y in points)
    route_paths.append((wire, d))

# Carrier holes are drawn first; routed wires are painted over them like the
# L04 overview. Only colored endpoint dots represent solder connections.
for row in range(1, 23):
    for col in grid_cols:
        add(f'<circle cx="{cx(col)}" cy="{cy(row)}" r="7" fill="#fff" stroke="#9aa7b2" stroke-width="1.6"/>')
# Existing N16R8 header columns provide the socket-area boundary; only Q endpoints are used.
for row in range(1, 23):
    add(f'<circle cx="{cx("Q")}" cy="{cy(row)}" r="10" fill="#dce9f4" stroke="#52718e" stroke-width="2.4"/>')
for row in range(15, 22):
    add(f'<circle cx="{cx("S")}" cy="{cy(row)}" r="10" fill="#f4e5bf" stroke="#b58a37" stroke-width="2.4"/>')
    add(f'<circle cx="{cx("Y")}" cy="{cy(row)}" r="10" fill="#f4e5bf" stroke="#b58a37" stroke-width="2.4"/>')

# Match the established L04 halo / gray edge / conductor-color treatment.
# Paths are above the holes for legibility, with insulated crossings called out.
for wire, d in route_paths:
    tooltip = (f'{wire["id"]}: {wire["xiao"]} mates at carrier socket ({wire["socket_coord"]}) → '
               f'{wire["target"]} ({j1_coord(wire["target"])}); '
               f'{wire["function"]}; {wire["color"]} wire; proposed route.')
    add(f'<g class="wire" id="{wire["id"]}" tabindex="0" role="graphics-symbol" data-start="{esc(wire["socket_coord"])}" data-end="{esc(wire["target"])}"><title>{esc(tooltip)}</title>')
    add(f'<path d="{d}" fill="none" stroke="#f8faf9" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/>')
    add(f'<path d="{d}" fill="none" stroke="#607080" stroke-width="4.5" stroke-linecap="round" stroke-linejoin="round"/>')
    add(f'<path d="{d}" fill="none" stroke="{palette[wire["color"]]}" stroke-width="2.8" stroke-linecap="round" stroke-linejoin="round"/>')
    add('</g>')

# Endpoint labels are drawn after conductors so they remain clear and readable.
for row in range(15, 22):
    spin, sgpio = column_s_pins[row]
    ypin, ygpio = column_y_pins[row]
    add(f'<text x="{cx("S")-15}" y="{cy(row)+5}" class="small" text-anchor="end" fill="#634d20" stroke="#e9f2ed" stroke-width="5" paint-order="stroke">{spin}</text>')
    add(f'<text x="{cx("Y")-15}" y="{cy(row)+5}" class="small" text-anchor="end" fill="#634d20" stroke="#e9f2ed" stroke-width="5" paint-order="stroke">{ypin}</text>')
for wire in items:
    source_row, source_col = [part.strip() for part in wire["socket_coord"].split("/")]
    target_row = int(wire["target"].split("L")[1])
    color = palette[wire["color"]]
    add(f'<circle cx="{cx(source_col)}" cy="{cy(int(source_row))}" r="5.5" fill="{color}" stroke="#fff" stroke-width="1.5"/>')
    add(f'<circle cx="{cx("Q")}" cy="{cy(target_row)}" r="5.5" fill="{color}" stroke="#fff" stroke-width="1.5"/>')
    add(f'<text x="{cx("Q")+15}" y="{cy(target_row)+5}" class="small" fill="#536c85" stroke="#e9f2ed" stroke-width="5" paint-order="stroke">{wire["target"]}</text>')

# Label the XIAO projection like the N16R8 projection in the L04 overview.
# Keep labels in the clear center between the two socket/header rows.
add(f'<rect x="{xiao_center_x-130:g}" y="{xiao_center_y-52:g}" width="260" height="104" rx="9" fill="#f4f6f9" fill-opacity="0.94" stroke="#7193b5" stroke-width="1.5"/>')
add(f'<text x="{xiao_center_x:g}" y="{xiao_center_y-20:g}" font-size="20" text-anchor="middle" fill="#54728e" font-weight="700">XIAO ESP32-S3</text>')
add(f'<text x="{xiao_center_x:g}" y="{xiao_center_y+5:g}" class="small" text-anchor="middle" fill="#6e8ba7">body and header projection</text>')
add(f'<text x="{xiao_center_x:g}" y="{xiao_center_y+29:g}" class="small" text-anchor="middle" fill="#6e8ba7">components face away from carrier</text>')

# The index mirrors L04's board overview: IDs, exact endpoints, function/color,
# and one title tooltip per wire group. Labels are painted above the traces.
add('<rect x="830" y="230" width="1020" height="1400" rx="14" fill="#fff" stroke="#c7d0d8"/>')
add('<text x="860" y="268" class="head" fill="#25364a">WIRE INDEX</text>')
add('<text x="860" y="292" class="small" fill="#5e6e7c">Hover or focus a colored route for its exact endpoints and function</text>')
add('<text x="920" y="320" class="small" fill="#65758a" font-weight="700">FROM → TO</text>')
add('<text x="1510" y="320" class="small" fill="#65758a" font-weight="700">FUNCTION / COLOR</text>')
for i, wire in enumerate(items):
    y = 365 + i * 68
    source = f"{wire['id']}  {wire['xiao']} → socket ({wire['socket_coord']})  →  {wire['target']} ({j1_coord(wire['target'])})"
    function = wire["function"]
    add(f'<line x1="865" y1="{y-6}" x2="895" y2="{y-6}" stroke="#f8faf9" stroke-width="7"/>')
    add(f'<line x1="865" y1="{y-6}" x2="895" y2="{y-6}" stroke="#607080" stroke-width="4.5"/>')
    add(f'<line x1="865" y1="{y-6}" x2="895" y2="{y-6}" stroke="{palette[wire["color"]]}" stroke-width="2.8"/>')
    add(f'<text x="920" y="{y}" font-size="17" fill="#25364a">{esc(source)}</text>')
    add(f'<text x="1510" y="{y}" font-size="16" fill="#5e6e7c">{esc(function)} • {esc(wire["color"])}</text>')
    add(f'<line x1="860" y1="{y+19}" x2="1820" y2="{y+19}" stroke="#e4e9ee" stroke-width="1"/>')
add('<text x="860" y="1195" class="body" fill="#5e6e7c">READ THIS VIEW</text>')
add('<text x="860" y="1230" class="body" fill="#516176">Only colored endpoint dots are solder joints. Bends and crossings are insulated routes.</text>')
add('<text x="860" y="1260" class="body" fill="#516176">Green and yellow are reused for separate W01 signals; follow the IDs and both endpoints.</text>')
add('<text x="860" y="1290" class="body" fill="#516176">Stroke colors are schematic paths, not wire lengths or clearance measurements.</text>')
add('<text x="860" y="1320" class="body" fill="#516176">Remove power and install only one controller at a time.</text>')
add('<rect x="865" y="1350" width="24" height="18" rx="2" fill="#dce9f4" fill-opacity="0.52" stroke="#7193b5" stroke-dasharray="5 3"/>')
add('<text x="900" y="1365" class="small" fill="#516176">XIAO body projection from nominal 21 x 17.8 mm outline.</text>')
add('<rect x="865" y="1380" width="24" height="18" rx="2" fill="#dce9f4" fill-opacity="0.12" stroke="#7996b4" stroke-opacity="0.65" stroke-dasharray="5 3"/>')
add('<text x="900" y="1395" class="small" fill="#516176">Faint outline: J1 / ESP32-S3 N16R8 header projection.</text>')
add('<text x="900" y="1420" class="small" fill="#516176">N16R8 module components sit on the far side of the carrier.</text>')
add('<rect x="55" y="1700" width="1795" height="110" rx="14" fill="#fff4dc" stroke="#d9bd75"/>')
add('<text x="80" y="1738" font-size="20" fill="#624f1e" font-weight="700">XIAO module preparation</text>')
add('<text x="80" y="1768" class="body" fill="#4f4b3b">The crosswalk maps the carrier as wired (GND at 20/S); reorient XIAO headers to match it.</text>')
add('<text x="80" y="1795" class="body" fill="#4f4b3b">Leave carrier wires in place; verify all labeled pin-to-carrier connections after header rework and before power.</text>')
add('</svg>')
write_output(SVG, "\n".join(svg) + "\n")
svg_root = ET.parse(SVG).getroot()
svg_ns = "{http://www.w3.org/2000/svg}"
wire_groups = {group.attrib.get("id"): group
               for group in svg_root.findall(f"{svg_ns}g")
               if group.attrib.get("class") == "wire"}
expected_wire_ids = {wire["id"] for wire in items}
assert set(wire_groups) == expected_wire_ids, "XIAO SVG wire groups differ from the source crosswalk"
for ident, group in wire_groups.items():
    assert group.find(f"{svg_ns}title") is not None, f"{ident} is missing its hover tooltip"
    assert len(group.findall(f"{svg_ns}path")) == 3, f"{ident} is missing a halo/edge/color stroke"
if "--check" in sys.argv:
    print("PASS: XIAO page/SVG current; all 11 wires have valid hover groups and layered strokes")
else:
    print(f"Generated {DOC.relative_to(HERE)} and {SVG.relative_to(HERE)}; validated {len(wire_groups)} interactive wire groups")
