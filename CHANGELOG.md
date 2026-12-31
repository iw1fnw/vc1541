# Changelog

All notable changes to VC1541 are documented here.

## Unreleased

Development version, not yet released. It adds the support for the new
serial-to-IEC bridge and has the known issues listed below.

### Added
- Serial interface for the new serial-to-IEC bridge, as an alternative to the parallel port, on DOS (COM1 to COM4) and Linux.
- Option `-com` to select the serial port, e.g. `-com 1` on DOS and `-com /dev/ttyUSB0` on Linux.
- Documentation: `README.md`, `INSTALL.md`, this changelog and the to-do list (`TODO.md`).
- Test programs in the `tools` directory: `bustest`, a BASIC program that tests the parallel port from a real C64, `savetest`, which tests a LOAD immediately after a SAVE, `datest`, which tests the direct access, and `picsim.py`, a simulator of the serial bridge and of a C64.

### Changed
- The IEC protocol is now separate from the hardware: `Protocol` uses the abstract class `IECBus`, implemented for the parallel port (`IECBus_LPT`) and for the serial port (`IECBus_Serial`).
- On Linux the emulation now runs when `-com` is given. Without it only the user interface runs, as before.
- `-guionly` is now effective on Linux too, and no longer accesses the parallel port on DOS.
- `-help` now works like `-h`.
- The source code compiles with current compilers: DJGPP GCC 9.3.0 on DOS and GCC 13.3.0 on Linux.
- New unified makefile for DOS and Linux, with platform detection, release and debug builds, and a choice of the Turbo Vision library (Set-Soft or Magiblot).
- License updated from GPL version 2 or later to GPL version 3 or later. The original copyright notices are preserved.
- The original documentation was moved to the `legacy` directory.
- `iecinfo.cc`, the original program that records and shows the IEC bus signals, was moved to the `tools` directory. It is built separately with `make iecinfo`, on DOS only, and needs the GRX library.

### Fixed
- ATN is now detected during the transfer of a byte on the parallel port, both when sending and when receiving. Before, a command byte could be stored as data, or the transfer stopped only after a timeout.
- ATN is now answered immediately on the parallel port, also when it interrupts a transfer, and the C64 waits while files are closed and the directory is read again. Before, a command could be lost in these moments, and the C64 could hang.
- An interrupted SAVE no longer adds a wrong byte to the file, and the file is always closed. The part already received is kept.
- A file can now be loaded immediately after its SAVE. Before, without a pause between the two commands, the answer could be `62, FILE NOT FOUND`.
- SAVE with the name of an existing file now sets the error `63, FILE EXISTS`. As before, the file is not overwritten.
- The error channel now reports every new error. Before, after the first reading it always answered `00, OK`.
- Direct access: a sector can now be read with `OPEN 2,8,2,"#"` and the command `U1`. Before, the `OPEN` wrote outside the program memory, and the channel was never released.
- Wrong `U1` commands now set the errors 30, 66 or 70, instead of reading outside the program memory.
- Commands and file names that are too long no longer write outside the program memory. A command that is too long sets the error `32, SYNTAX ERROR`.
- File names are now limited to 16 characters when the directory is sent to the C64. Before, names of 15 or more characters wrote outside the program memory. To load a file with a longer name, use `*`.
- `-notsc` no longer hangs during the calibration of the delay loop when compiled with DJGPP GCC 9.3.0.
- `make test` compiles again: the test program for the file access was not updated for a change in the original version.
- `iecinfo` no longer reads past the end of the recorded data in graphic mode. Before, it could crash after a short recording.

### Known issues
- The serial interface was tested only with a software simulator of the bridge and of a C64 (`tools/picsim.py`), on Linux and on a real DOS PC. It was not yet tested with the real hardware.
- Files can't be written with `PRINT#`, and `GET#` and `INPUT#` always read a file from its beginning. The only direct access command is `U1`.
- An existing file can't be replaced: `SAVE "@:NAME",8` is not supported.
- On the serial interface, `GET#` on the error channel or with direct access skips characters. `INPUT#` on the error channel works.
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
