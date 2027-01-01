# KiCad project

Open `Voltforge_PCB_A.kicad_pro` in KiCad (9/10) to edit the schematic
(`Voltforge_PCB_A.kicad_sch`, single schematic, all boards) and the PCB
(`Voltforge_PCB_A.kicad_pcb`, work in progress).

The ESP32-S3-DevKitC-1 symbol/footprint library lives in the
`ESP32-S3-DEVKITC-1-N16R8V/` folder next to the project; `sym-lib-table`
and `fp-lib-table` in this folder register it as nickname `ESP32` with
project-relative paths, so the project opens without absolute paths.

Status (2026-12-30): schematic ERC clean (0 errors). PCB placement done
for the VCU boards; Board A PCB still to be routed/finished.
