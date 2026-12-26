# VC1541

**A Commodore 1541 disk drive emulator for PC DOS and Linux.**

VC1541 emulates the serial IEC communication protocol used by Commodore 8-bit computers to access a 1541 disk drive.

It allows a Commodore 64 (or other compatible Commodore computer) to access files stored on a PC, using a suitable interface cable connected to the computer.

The project is based on the original VC1541 emulator developed by **Torsten Paul** in 1997-1998. This repository continues that work, with the aim of maintaining the original software, improving its portability and reliability, fixing bugs and introducing further enhancements.

## Project status

The original VC1541 project was hosted on SourceForge and is no longer actively maintained.

This repository is an independent continuation of the original project. Development is ongoing, and the code is being updated to make VC1541 easier to build, maintain and use on modern systems, while preserving compatibility with its original purpose.

Please note that the current implementation and its capabilities may differ from the original release.

## Features

VC1541 provides:

- Emulation of the Commodore 1541 serial IEC communication protocol.
- Access to files stored on the host computer from a connected Commodore computer.
- Support for disk images and host filesystem directories.
- Support for several Commodore disk, tape and archive formats.
- A retro-styled, text-based user interface for browsing and accessing files.
- Support for PC DOS and Linux.

VC1541 emulates the communication protocol, not the actual hardware of a 1541 drive. Consequently, hardware-dependent features such as fastloaders are not supported.

## Original parallel-port interface

The original VC1541 implementation uses a parallel-port (LPT) interface to communicate with Commodore computers through the IEC serial bus. This functionality is maintained and possibly improved.

This requires a X1541 or XE1541 interface cable connected to the PC's parallel port.

The original cable design and wiring information are preserved in [x1541.txt](x1541.txt).

## New serial interface

One of the main goals of this continuation is to overcome the limitations of the traditional parallel-port interface.

Parallel ports are increasingly difficult to find on modern computers, and their timing characteristics can make reliable IEC communication difficult to achieve.

To address these issues, I am developing a new **serial-to-IEC bridge**, together with a dedicated serial interface cable.

This new hardware will allow VC1541 to communicate with Commodore computers through a standard serial connection, avoiding the dependency on legacy parallel-port hardware and providing more reliable timing for IEC communication.

The hardware and its supporting software are under development.

**Hardware project:** [Repository link – coming soon]

## Requirements

VC1541 requires:

- A PC running a supported operating system (DOS or Linux).
- A compatible Commodore IEC interface (parallel-port or, when available, the new serial-to-IEC bridge).
- The necessary compiler and development libraries to build the program.

See [INSTALL.md](INSTALL.md) for detailed build and installation instructions.

## Building and installation

The project uses GNU Make and provides a unified Makefile for DOS and Linux builds.

For build prerequisites, configuration options and installation instructions, please refer to:

**[Installation and build instructions](INSTALL.md)**

## Documentation

Additional documentation is maintained alongside the source code.

- [Installation and build instructions](INSTALL.md)
- [Original VC1541 documentation](legacy/README.md)
- [Change history](CHANGELOG.md)
- [Test programs and other tools](tools/README.md)
- [XE1541 cable information](x1541.txt)

## Project history and acknowledgements

VC1541 was originally developed by **Torsten Paul** in 1997-1998.

This repository contains a continuation of the original project, with subsequent maintenance, bug fixes and enhancements.

**Original author:**
- Torsten Paul

**Original contributors and credits:**
- Wolfgang Moser
- Nicolas Welte
- Joe Forster/STA
- Peter Schepers
- Leopoldo Ghielmetti

**Current maintainer:**
- Alberto Busso

The original copyright notices and credits are preserved in the source code.

## License

VC1541 is distributed under the **GNU General Public License, version 3 or (at your option) any later version (GPL-3.0-or-later)**.

The original VC1541 source code was released under the GNU General Public License, version 2 or later. This continuation preserves the original licensing permissions while adopting GPL version 3 or later for the maintained project.

See [LICENSE](LICENSE) for the full license text.

---

*VC1541 – Keeping the Commodore 1541 alive.*
