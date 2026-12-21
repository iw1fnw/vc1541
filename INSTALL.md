# Installation and Build Instructions

This document describes how to build VC1541 for DOS and Linux.

The DOS version has been tested under DOSBox-X. The Linux version has been
tested on Kubuntu 24.04.

The instructions below describe the development environment and
dependencies used for those builds. Linux dependencies may vary
depending on the distribution and the packages already installed.

## Contents

- [Requirements](#requirements)
- [DOS installation](#dos-installation)
  - [1. Install DJGPP](#1-install-djgpp)
  - [2. Build Set-Soft Turbo Vision](#2-build-set-soft-turbo-vision)
  - [3. Build VC1541](#3-build-vc1541)
- [Linux installation](#linux-installation)
  - [1. Install dependencies](#1-install-dependencies)
  - [2. Build Magiblot Turbo Vision](#2-build-magiblot-turbo-vision)
  - [3. Build VC1541](#3-build-vc1541)
- [Build options](#build-options)
- [Notes](#notes)

------------------------------------------------------------------------

## Requirements

VC1541 requires a C++ development environment and the Turbo Vision
library.

Depending on the target platform, the required tools are:

| Component            | DOS                   | Linux                 |
|----------------------|-----------------------|-----------------------|
| C/C++ compiler       | DJGPP GCC/G++         | GCC/G++               |
| Build system         | GNU Make              | GNU Make              |
| Assembler/linker     | DJGPP Binutils        | Binutils              |
| Turbo Vision         | Set-Soft Turbo Vision | Magiblot Turbo Vision |
| Additional libraries | Platform-dependent    | ncurses, GPM          |

CMake is used to configure and build the Magiblot Turbo Vision library
on Linux.

------------------------------------------------------------------------

# DOS installation

The DOS version is built using DJGPP and the Set-Soft Turbo Vision
library.

The following instructions have been tested under DOSBox-X but they
should work in any DOS environment.

## 1. Install DJGPP

Download and install DJGPP. The following packages were used for the
development environment, but newer version may become availeble:

| Package                | Description                             |
|------------------------|-----------------------------------------|
| `v2/djdev205.zip`      | DJGPP Basic Development Kit             |
| `v2gnu/bnu2351b.zip`   | GNU assembler, linker and related tools |
| `v2gnu/fil41br3.zip`   | GNU file utilities                      |
| `v2gnu/gcc930b.zip`    | GCC compiler                            |
| `v2gnu/gpp930b.zip`    | G++ compiler                            |
| `v2gnu/mak44b.zip`     | GNU Make                                |
| `v2gnu/perl588b.zip`   | Perl 5.8.8                              |
| `v2gnu/shl2011br3.zip` | GNU shell utilities                     |
| `v2misc/csdpmi7b.zip`  | CWSDPMI DPMI server                     |
| `v2gnu/bsh4253b.zip`   | GNU Bash                                |
| `v2gnu/licv116b.zip`   | Additional DJGPP package                |
| `v2gnu/gtxt201b.zip`   | Additional DJGPP package                |

Extract the packages into:

``` text
C:\DJGPP
```

Configure the environment by adding the following lines to
`AUTOEXEC.BAT`:

``` bat
set DJGPP=C:\DJGPP\DJGPP.ENV
set PATH=C:\DJGPP\BIN;%PATH%
```

Restart DOSBox (or reboot DOS) to apply the environment changes.

For additional information, consult the `README.1ST` file included with
DJGPP.

## 2. Build Set-Soft Turbo Vision

VC1541 uses the Set-Soft version of Turbo Vision for DOS.

Source code is available here:

https://github.com/set-soft/tvision

Download the repository and extract it to a directory of your choice.

For example:

``` text
C:\tvision
```

Alternatively, if you are using DOSBox-X under Linux, you can clone the
repository directly into the DOSBox C: drive directory:

``` bash
git clone https://github.com/set-soft/tvision.git
```

### DOSBox configuration workaround

When building inside DOSBox, the Turbo Vision configuration script may
attempt to use `allegro-config`, which is not required for this build.

To avoid problems, create a file named `allegro-config` inside:

``` text
C:\DJGPP\BIN
```

with the following contents:

``` sh
#!/bin/sh
exit 1
```

This workaround prevents the configuration script from detecting
Allegro.

### Configure and build

From the DOS command prompt:

``` bat
C:
cd \tvision\tvision
configure --no-intl
make
```

Adjust the directory if you extracted the repository somewhere else.

After a successful build, the Turbo Vision library should be available
for VC1541.

## 3. Build VC1541

Get the VC1541 source code from:

https://github.com/iw1fnw/vc1541

Download and extract the repository, or clone it directly into the
DOSBox C: drive directory:

``` bash
git clone https://github.com/iw1fnw/vc1541.git
```

Change to the VC1541 source directory:

``` bat
cd \vc1541
```

Build the program:

``` bat
make LIBTVDIR=/tvision/tvision
```

The `LIBTVDIR` value must point to the Set-Soft Turbo Vision
source/build directory used in the previous step.

If you installed Turbo Vision in another location, adjust the path
accordingly.

------------------------------------------------------------------------

# Linux installation

The Linux version uses GCC/G++, GNU Make and the Magiblot version of
Turbo Vision.

These instructions have been tested on Kubuntu 24.04.

## 1. Install dependencies

On Ubuntu and Kubuntu, install the development packages:

``` bash
sudo apt update
sudo apt install build-essential cmake libncurses-dev libgpm-dev
```

This provides the compiler, linker, Make, CMake and the ncurses/GPM
development libraries used by the build.

Additional dependencies may be required depending on your Linux
distribution and the configuration of Turbo Vision.

## 2. Build Magiblot Turbo Vision

VC1541 uses the Magiblot version of Turbo Vision on Linux.

Source code is available here:

https://github.com/magiblot/tvision

Clone the repository:

``` bash
git clone https://github.com/magiblot/tvision.git
```

Enter the source directory:

``` bash
cd tvision
```

Configure the build:

``` bash
cmake . -B ./build -DCMAKE_BUILD_TYPE=Release
```

Build the library:

``` bash
cmake --build ./build
```

Alternatively, you can enter the build directory and use Make:

``` bash
cd build
make
```

For additional configuration options and installation instructions,
consult the Turbo Vision repository’s `README.md`.

## 3. Build VC1541

Clone the VC1541 repository:

``` bash
git clone https://github.com/iw1fnw/vc1541.git
```

Enter the source directory:

``` bash
cd vc1541
```

Build the program:

``` bash
make
```

The Makefile assumes that the Magiblot Turbo Vision build directory is
located under `/tvision`.

If Turbo Vision is installed or built elsewhere, specify its location
using the appropriate Makefile configuration variables.

Consult the Makefile for the available configuration options.

------------------------------------------------------------------------

# Build options

The VC1541 Makefile supports several options that can be specified on
the command line.

| Option             | Description                               |
|--------------------|-------------------------------------------|
| `MODE=release`     | Release build (default)                   |
| `MODE=debug`       | Debug build                               |
| `PLATFORM=dos`     | Build for DOS                             |
| `PLATFORM=linux`   | Build for Linux                           |
| `TVISION=setsoft`  | Use Set-Soft Turbo Vision                 |
| `TVISION=magiblot` | Use Magiblot Turbo Vision                 |
| `LIBTVDIR=path`    | Turbo Vision source/build directory       |
| `LIBTV=path`       | Turbo Vision library archive              |
| `VERBOSE=`         | Display full compiler and linker commands |
| `SANITIZE=address` | Enable AddressSanitizer (Linux only)      |

The platform is normally detected automatically. The default Turbo
Vision implementation is Set-Soft for DOS and Magiblot for Linux.

### Examples

Release build:

``` bash
make
```

Debug build:

``` bash
make MODE=debug
```

Verbose build:

``` bash
make VERBOSE=
```

Debug build with AddressSanitizer (Linux):

``` bash
make MODE=debug SANITIZE=address
```

Build using a specific Turbo Vision directory:

``` bash
make LIBTVDIR=/path/to/tvision
```

### Cleaning the build

Remove object files:

``` bash
make clean
```

Remove object files and executables:

``` bash
make cleanall
```

### Test program

Build and run the test program:

``` bash
make test
```

------------------------------------------------------------------------

# Notes

- The DOS build instructions have been tested under DOSBox.
- The Linux build instructions have been tested on Kubuntu 24.04.
- A clean Linux installation has not yet been tested. The dependency
  list may therefore need to be updated.
- Turbo Vision is maintained in a separate repository. Refer to its
  documentation for additional build and configuration details.
- Build options and defaults are defined in the VC1541 Makefile and may
  change as the project evolves.

If you encounter build problems, please report the operating system,
compiler version, Turbo Vision version and the complete error output.
