# nano-4809 task runner

set dotenv-load := false

# kicad-cli to run. For a Flatpak KiCad:
#   KICAD_CLI="flatpak run --command=kicad-cli org.kicad.KiCad" just check
kicad_cli := env("KICAD_CLI", "kicad-cli")

# The KiCad project in hardware/
board := "nano_every"

# Show available recipes
default:
    @just --list

# ERC and DRC on the board; fails on any error-level violation
check: erc drc

# ERC; report in build/erc.rpt
erc:
    mkdir -p build
    {{kicad_cli}} sch erc --severity-error --exit-code-violations -o build/erc.rpt hardware/{{board}}.kicad_sch

# DRC with schematic parity; report in build/drc.rpt
drc:
    mkdir -p build
    {{kicad_cli}} pcb drc --schematic-parity --severity-error --exit-code-violations -o build/drc.rpt hardware/{{board}}.kicad_pcb

# Remove reports
clean:
    rm -rf build
