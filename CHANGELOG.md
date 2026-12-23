# Changelog

All notable changes to VC1541 are documented here.

## Unreleased

Development version, not yet released. It adds the support for the new
serial-to-IEC bridge and has the known issues listed below.

### Added
- Serial interface for the new serial-to-IEC bridge, as an alternative to the parallel port, on DOS (COM1 to COM4) and Linux.
- Option `-com` to select the serial port, e.g. `-com 1` on DOS and `-com /dev/ttyUSB0` on Linux.
- Documentation: `README.md`, `INSTALL.md`, this changelog and the to-do list (`TODO.md`).

### Changed
- The IEC protocol is now separate from the hardware: `Protocol` uses the abstract class `IECBus`, implemented for the parallel port (`IECBus_LPT`) and for the serial port (`IECBus_Serial`). The parallel port works as before.
- On Linux the emulation now runs when `-com` is given. Without it only the user interface runs, as before.
- `-guionly` is now effective on Linux too, and no longer accesses the parallel port on DOS.
- `-help` now works like `-h`.
- The source code compiles with current compilers: DJGPP GCC 9.3.0 on DOS and GCC 13.3.0 on Linux.
- New unified makefile for DOS and Linux, with platform detection, release and debug builds, and a choice of the Turbo Vision library (Set-Soft or Magiblot).
- License updated from GPL version 2 or later to GPL version 3 or later. The original copyright notices are preserved.
- The original documentation was moved to the `legacy` directory.

### Known issues
- The serial interface was tested only with a software simulator of the bridge and of a C64 (not included here), on Linux and on a real DOS PC. It was not yet tested with the real hardware.
- `OPEN 2,8,2,"#"` (direct access) and commands longer than 1024 bytes write outside the program memory buffers and can crash it. Both come from the original version.
- After the error channel has been read once, it always answers `00, OK`.
- An interrupted SAVE can leave a wrong or incomplete file.
- SAVE is not supported on Linux.
- The parallel port is not working on Linux.

See [TODO.md](TODO.md) for the details and the other open points.

## [0.04pl6] - 1998

The original VC1541 source code, developed by Torsten Paul and imported from the original SourceForge project without modifications.

- Original author: Torsten Paul
- Original release: 0.04pl6
- Original development period: 1997–1998
- Source code: 0.04pl6 tag
- Original binary distribution: Available in the GitHub Releases archive.
