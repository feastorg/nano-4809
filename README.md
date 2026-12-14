# nano-4809

A Nano-format ATmega4809 development board, pin-compatible with the Arduino Nano Every.

**In design.** The schematic and board in [`hardware/`](hardware/) are still the nano-328p
circuit with the USB bridge started; the 4809 circuit is not drawn yet, so `just check` fails.
The remaining work is in the [open issues](https://github.com/feastorg/nano-4809/issues).

**Board:** KiCad project in [`hardware/`](hardware/) · details in [`grain.yaml`](grain.yaml)

## Development

`just check` runs ERC and DRC (with schematic parity) on the board and fails on any error.

## References

- [Designing Arduino Nano Hardware](https://docs.arduino.cc/learn/hardware/nano-pcb-guide/)
- Arduino Nano Every datasheet and schematic (ABX00028): [`docs/datasheets/`](docs/datasheets/)
- Candidate parts and related designs: [`docs/future-work.md`](docs/future-work.md)

## License

Hardware under CERN-OHL-S-2.0, software under GPL-3.0-or-later: see [LICENSING.md](LICENSING.md).
