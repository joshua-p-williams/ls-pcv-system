# Firmware milestones

This folder records the agreed order of firmware milestones. The milestone list is the roadmap;
the review artifacts for each milestone live in `../features/<ID>-<short-slug>/` and follow the
five-document workflow in [Developing with Codex](../developing-with-codex/README.md).

## Agreed initial sequence

The first two milestones establish a usable development workflow and then exercise a simple,
visible hardware interaction. The sequence is intentionally incomplete: add later milestones
after these foundations provide practical feedback about the project and hardware.

### M00 — Development foundation

Establish a maintainable firmware project layout and a reproducible VS Code/PlatformIO workflow,
using pragmatic conventions only where the scaffold needs them. Demonstrate the workflow by
building and uploading a minimal program to the N16R8 development board and observing USB serial
diagnostics. Document setup, build, upload, and verification steps for instructional use. Keep the
structure ready for board-specific configurations, including the XIAO target, without inventing
unresolved pin assignments or expanding this into a broad standards project.

**Why first:** Every later feature depends on a reliable way to build, flash, observe, and explain
the firmware. Proving that loop early exposes toolchain or USB issues before they are entangled
with sensor and display behavior.

The [M00 brainstorm](../features/M00-development-foundation/brainstorm.md) preserves the initial
discussion that informed the specification. The [M00 feature](../features/M00-development-foundation/feature.md)
defines its outcome and scope, and [M00 research](../features/M00-development-foundation/research.md)
records the evidence and selected toolchain. The [M00 architecture](../features/M00-development-foundation/architecture.md)
describes the project structure and runtime design, and the [M00 plan](../features/M00-development-foundation/plan.md)
orders implementation and verification work. The [M00 tasks](../features/M00-development-foundation/tasks.md)
provide the phase checklist for implementation after the documents are approved.

### M01 — Interactive display and button

On the N16R8 bench setup, demonstrate the gauge interface using a physical GC9A01 and multifunction
button. The implemented version displays signed synthetic pressure, status colors, a one-second
30-sample trend, and current-run extrema; temporary gestures change demo values and cycle the pages.
It does not include sensor acquisition, ADC behavior, calibration, or engine-related logic.

**Why second:** This small vertical slice gives immediate feedback while establishing practical
patterns for a hardware input, a visual output, board configuration, and diagnostics. It lets
those interfaces be exercised before analog measurement and pressure behavior add complexity.

The [M01 brainstorm](../features/M01-interactive-display-button/brainstorm.md) preserves the
display, synthetic-data, temporary page-navigation, and research discussion. The
[M01 feature definition](../features/M01-interactive-display-button/feature.md) defines scope and
acceptance criteria, and [M01 tasks](../features/M01-interactive-display-button/tasks.md) record
implementation and physical verification. Integrated N16R8 checks are complete; Phase 6 closeout
is in progress, with native Linux host tests/build/upload still pending.

### M02 — Sensor-to-display measurement path

Incrementally validate the ADS1115 voltage path, characterize the FTP sensor against pressure
references, and display acquired pressure readings. Begin with measured battery voltages, then use
the planned water-column U-tube and the purchased digital manometer for controlled sensor tests.
The approved scope, acceptance criteria, and phased tasks are in the
[M02 feature documents](../features/M02-sensor-to-display/feature.md) and
[task list](../features/M02-sensor-to-display/tasks.md). M02 is complete: the N16R8 live target was
built and exercised, voltage acquisition was checked against measured battery inputs, the live
pressure path was compared with the S8830 manometer, and the four-page interface and per-device
zero workflow were verified. The reported pressure comparison was within approximately 0.1–0.3
inH2O during a manual sweep; this is a practical prototype comparison, not a certified calibration.
Host tests pass 38/38. See the [M02 task record](../features/M02-sensor-to-display/tasks.md) for
commands, evidence, and test limits.

**Why it followed M01:** M01 established the display and button with synthetic data. Replacing the
synthetic source with a measured signal was the next useful vertical slice, and staged electrical
and pressure checks isolated acquisition, conversion, and display issues before vehicle testing.

### M03 — XIAO firmware parity

Bring the current live gauge experience to the XIAO ESP32-S3 while retaining the N16R8 as a
supported comparison target. Select the board at compile time with separate PlatformIO environments
and shared application behavior. Completion includes physical bench verification of the display,
button, live pressure path, zero workflow, and per-device persistence. The
[M03 brainstorm](../features/M03-xiao-firmware-parity/brainstorm.md) records the agreed direction.
The [feature definition](../features/M03-xiao-firmware-parity/feature.md),
[research](../features/M03-xiao-firmware-parity/research.md), and
[architecture](../features/M03-xiao-firmware-parity/architecture.md) are approved. The
[plan](../features/M03-xiao-firmware-parity/plan.md) and [tasks](../features/M03-xiao-firmware-parity/tasks.md) are approved. M03 is complete for its defined scope: the shared live application runs through explicit N16R8/XIAO profiles; both targets and the retained N16R8 demo/ADC environments build; and the Windows native suite passes 40/40 tests. Bench checks exercised the XIAO display, button, live pressure path, four pages, settings zero workflow and XIAO-local persistence, with N16R8 regression checks recorded in the task file. Pressure comparison, rail readings and unverified limits are stated with their evidence constraints there. Native Linux verification, XIAO regulator margin, exact PCB revision, vehicle operation and the broader wiring audit remain outside this milestone.

**Why next:** M02 established the live sensor-to-display path on the N16R8. The XIAO is the selected
finished-gauge controller, so bringing the same behavior to it is the next step toward using the
project's intended hardware without duplicating application logic.

### M04 — Pop the Lock

Add a standalone LVGL timing game to the XIAO live gauge. The operator confirmed gameplay,
hold-to-exit, continued pressure collection with retained Trend and Min/Max data, and Settings zero.
Windows verification passed 57/57 native tests and all four firmware builds. M04 is closed for
functional XIAO bench use. The [M04 task record](../features/M04-pop-the-lock/tasks.md) documents
the observations and the limits of the verification.

## How to use this sequence

This list is an ordering aid, not implementation authorization. Each milestone follows the five
documents in [Developing with Codex](../developing-with-codex/README.md), with review between
documents. Implementation requires approval of the completed documents and explicit selection of
an approved task phase.
