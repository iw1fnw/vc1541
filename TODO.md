# To-do list

Open points on the PC side, to be closed before the first official release.
The points on the PIC firmware are in a [separate list](#pic-firmware-asm) at the end.

Nothing here is decided yet: the solutions are proposals to be considered.
References are to function names, as line numbers change.

| # | Point | Type | Platform | Effort |
|---|-------|------|----------|--------|
| [1](#1-interrupted-save) | Interrupted SAVE | Bug | DOS, Linux | Small |
| [2](#2-error-channel-always-ok) | Error channel always `00, OK` | Bug | DOS, Linux | Small |
| [3](#3-save-on-linux) | SAVE on Linux | Missing feature | Linux | Medium |
| [4](#4-lptcom-selection) | LPT/COM selection | Improvement, to be decided | DOS | Medium |
| [5](#5-dprint-debug-messages) | `DPRINT` debug messages | Clean-up, to be decided | DOS, Linux | Medium |
| [6](#6-copyright-and-credits) | Copyright and credits | Release | - | Small |
| [7](#7-compile-time-warnings) | Compile-time warnings | Clean-up | DOS, Linux | Medium |
| [8](#8-memory-errors-in-the-protocol) | Memory errors in the protocol | Bug | DOS, Linux | Small |
| [9](#9-points-left-open-by-the-original-author) | Points left open by the original author | Various | DOS, Linux | To be selected |
| [10](#10-read-error-in-the-debug-window) | Read error in the debug window | Bug | DOS, Linux | Small |

## 1. Interrupted SAVE

**Where:** `Protocol::receiveFile()` in `io/protocol.cc`

**Problem:** there are two defects when a SAVE doesn't end normally.

- The byte is written before `timeout()` is checked. If `getIEC()` fails, a
  byte that was never received is added to the file.
- If ATN is asserted, the function returns without `delete f`. The file is
  never closed, so its last part may not reach the disk, and memory is lost.

**Proposal:** check `timeout()` before `putc()`, and leave the loop with `break`
instead of `return` when ATN is asserted:

``` cpp
eoi = getIEC(&b);
if (_bus->timeout()) break;
f->putc(b);
```

**To decide:** whether an incomplete file is kept (as now) or deleted.

**Test:** interrupt a SAVE and compare the file with the bytes sent.

## 2. Error channel always OK

**Where:** `Protocol::handleTALK()`, secondary address 15, in `io/protocol.cc`

**Problem:** after the message has been sent, the static flag `set_error` is set,
and the *next* read replaces the message with `00, OK`. A new error that occurs
in between is replaced too. After the first read, the C64 never sees an error
again.

**Proposal:** remove `set_error` and reset the message immediately after it has
been read completely, where the flag is set now:

``` cpp
if (putIEC(0x0d, 0, 1)) return; /* no eoi here! */
dev->error("00, OK,00,00");
```

`Device::error()` also moves the pointer back to the start, so `error_next()` is
no longer needed there.

**Test:** read the channel, load a file that doesn't exist, read the channel
again: it must answer `62, FILE NOT FOUND`.

## 3. SAVE on Linux

**Where:** `libvfs/fs_unix.cc`, `include/libvfs/fs_unix.h`

**Problem:** `FileSystemUNIX` doesn't implement `open()` and `open_write()`, while
`FileSystemDOS` does. The versions of the base class `FileSystem` are used:

- `open_write()` returns `NULL`: SAVE to a directory gives `write not supported!`.
- `open()` opens the file read-only. A D64 image is opened this way too, so SAVE
  inside an image gives `error while writing BAM!`.

**Proposal:** add the two functions as in `fs_dos.cc`: `open()` tries read/write
first, then read-only; `open_write()` creates the file.

**To decide:**

- Existing files: `File_WR` overwrites them without any message, on DOS too. A
  real 1541 answers `63, FILE EXISTS`, unless the name starts with `@:`.
- Names: Linux is case sensitive, and the C64 name can contain characters such
  as `/`, which must not be used as a path.
- Opening files read/write by default: necessary for D64 images, but a load
  would then also open normal files in this mode.

**Test:** SAVE and LOAD a file, in a directory and inside a D64, then compare
the files. Use a copy of the image.

## 4. LPT/COM selection

**Approach to be decided before any change.** It is only a convenience, as `-com`
and `-lpt` already do the job.

**Now:** on DOS the LPT cable is detected automatically, and a "Select Cable..."
window opens if more than one is found. A COM port is used only with `-com`. On
Linux, only `-com` is available.

**The limit:** an LPT cable can be recognised, a COM port can't: we only know that
a UART is there, not that the adapter is connected.

**Options:**

| Option | Advantage | Drawback |
|--------|-----------|----------|
| A. Command line only, as now | No change | The user must know the option |
| B. Same window, with the COM ports added | Simple, reuses existing code | On a PC with an LPT cable and COM ports it opens at every start |
| C. As B, but only if no LPT cable is found or with a specific option | Never opens when not needed | With an LPT cable present, `-com` is still necessary |
| D. Find the adapter by asking it | Fully automatic | Sends data to every COM port, including those with other devices |
| E. Menu item, with the choice saved to a file | Most comfortable, works on Linux too | The program has no configuration file, and the bus must be changed while running |

For D no change to the firmware is necessary: the PIC already confirms the "set
device number" command with an event.

## 5. DPRINT debug messages

**Where:** `misc/debug.cc`; used in `io/protocol.cc` (most of them),
`io/bus_lpt.cc` and `io/bus_ser.cc`

**Now:** `DPRINT()` writes one character directly to the video memory. It works
only on DOS, is always active, also in the release build, and overwrites the
first line of the screen. On Linux it does nothing. `IDLE()` and `MODE()` belong
to the same mechanism.

**The constraint:** on the parallel port the PC makes the IEC timing, so a message
during a transfer must take very little time. `*debug` is too slow there. On the
serial port there is no such limit.

**Ideas:**

| Idea | Advantage | Drawback |
|------|-----------|----------|
| A. Remove them | Simplest | Nothing left to debug the parallel port |
| B. Keep them only with `MODE=debug` | Small change, nothing in the release | Still DOS only |
| C. Write to a memory buffer, shown when the bus is idle | Works on Linux too, very fast, can include the time | More code |
| D. Levels, with a `-debug N` option for `*debug` too | One system for all the messages | All the messages must be reviewed |

B is enough for the release. C and D can be combined later.

**Note:** the timing on the parallel port was tested with the messages active.
After removing them, the LPT transfers must be tested again with a real C64.

**Also to review:** the `*debug` messages with the name of the function (e.g.
`Protocol::receiveFile()`), useful for us but not for the user, and the
`printf()` calls in `fs_t64.cc` and `fs_d64.cc`, which write over the GUI.

## 6. Copyright and credits

- `include/vc1541/version.h`: still has the 1997,1998 copyright, the old e-mail
  address and version 0.4pl6. The About window and the start-up text use it.
- `include/gui/version.h`: has a different version (0.4pl1) and no copyright
  notice. Check whether it is still necessary.
- `main.cc`, `showWarranty()`: refers to the file `COPYING`, now `LICENSE`.
- `main.cc`, `showCredits()`: align with the list in `README.md`.
- `App::about()` in `gui/gui.cc`: add the new copyright and the project address.
- `iecinfo.cc`: has no copyright notice and isn't built by the makefile. Decide
  whether to keep it, or move it to `legacy`.
- `CHANGELOG.md`: complete the "Unreleased" section.
- `README.md` and `INSTALL.md`: describe `-com` and the serial interface.
- Choose the number of the new version.

The original notices of Torsten Paul and Wolfgang Moser must remain.

## 7. Compile-time warnings

Linux build with `-Wall` and a recent GCC: about 95 warnings, almost all in the
original code. The DOS build uses another compiler version, so its list must be
collected separately.

**To fix first, as they can be real errors:**

- `-Wmismatched-new-delete` (9): `delete` used for memory allocated with `new[]`,
  in `fs_unix.cc`, `fs_lnx.cc`, `fs_zipc.cc` and `util.cc`. It must be `delete[]`.
  The compiler doesn't find them all: `dir.h` (names, types and title) and
  `device.cc` (e.g. `Device::error()`) have the same defect, without a warning.
  Check every `delete` of a string.
- `-Wdelete-non-virtual-dtor` (1): the class `IO` needs a virtual destructor.
- `-Wint-to-pointer-cast` (1): `gui.cc`, relevant on 64-bit systems.
- `-Wdangling-else` (1): `gui.cc`, check that the `else` belongs to the right `if`.
- `tmpnam()` (14 warnings, plus one from the linker): not safe on Linux, `mkstemp()` is
  the replacement. Check what DJGPP offers.

**Clean-up only:**

- `-Wwrite-strings` (42): `char *` to be changed to `const char *`. The changes
  spread to the function parameters, so it is better to do them together.
- `-Wunused-variable`, `-Wunused-but-set-variable`, `-Wunused-function` (20).
  `check_tsc()` in `main.cc` is used only on DOS and needs an `#ifdef`.
- `-Wreorder` (3), `-Wsign-compare` (1).

Hiding the warnings with compiler options isn't recommended, as it would hide the
first group too. One commit for each type makes the review easier.

## 8. Memory errors in the protocol

Both are in the original version 0.4pl6 and were confirmed with a memory
checker: the program writes outside its buffers. The C64 can cause them with
normal BASIC commands.

**Direct access:** `OPEN 2,8,2,"#"`

`handleATN()` calls `handleOPEN(_dev, c, iobuf)` with the complete byte `c` (e.g.
`0xF2`) instead of `sec_addr` (2). `Device::open_direct_access()` then writes to
`_channel_ptr[0xF2]`, but the array has 16 elements. The channel isn't
registered either, so direct access can never work.

**Proposal:** pass `sec_addr`, as is already done for `handleCLOSE()`. Tried in a
copy: `U1:2 0 18 0` then returns the sector. Other defects then become visible:

- `handleCLOSE()` is empty, so a channel is never released: after 16 `OPEN` no
  more are available.
- `Device::handle_command()`: the numbers read by `sscanf()` aren't checked, and
  a `return` is missing after `no channel 2`.
- `GET#` needs the solution for the unread bytes on the serial interface (see the
  [PIC firmware](#pic-firmware-asm) list).

**Buffer overflow:** the author marked it with `FIXME: buffer overflow not tested!`

`handleLISTEN()` stores the command in 1024 bytes and `handleOPEN()` the name in
4096, without checking the length. A `PRINT#15` with more than 1024 bytes and no
EOI in between crashes the program.

**Proposal:** ignore the bytes that don't fit, but continue to read until EOI.
The buffers can then be much smaller (the 1541 accepts about 40 characters).

## 9. Points left open by the original author

Comments (`FIXME` and similar) and limits declared in `legacy/readme` and
`legacy/changes`. The buffer overflow is in point 8.

**Can cause wrong behaviour:**

| Where | Author's note | Meaning |
|-------|---------------|---------|
| `FileDOS::FileDOS()`, `file.cc` | `check_gzip(); /* FIXME: */` | Done in all modes, not only for reading. A compressed image opened read/write is a temporary copy, so a SAVE into it would be lost. To be verified |
| `FileSystemARJ::open()`, `fs_arj.cc` | `fixme: implement arj decompression for linux` | On Linux the archive is listed, but its files can't be loaded |
| `Device::_chdir()`, `device.cc` | `FIXME: globbing goes here!` | No wildcards in directory names |
| `fs_zipc.cc` | `fixme: should check for 0x0400 ?` | The load address of ZipCode files isn't checked |
| `fs_d64.h` | `those are not yet supported` | D64 images with more than 35 tracks |

**Timing on the parallel port,** they work and should be changed only if necessary:

| Where | Author's note | Meaning |
|-------|---------------|---------|
| `IECBus_LPT::startTalker()`, `bus_lpt.cc` | `microSleep(200); /* FIXME */` (twice) | Fixed delays the author wanted to review |
| `Protocol::handleLISTEN()`, `protocol.cc` | `need a little pause here !?!` | Doubt about the command channel |
| `lpt.cc` | `FIXME: delay` | No delay in the pulse that resets the port |

**Code quality only:**

- `fs_zip.cc`: file types are compared as strings, symbolic types would be better.
- Old code in comments or `#if 0`: `handleLISTEN()`, `handleFASTLOAD()`,
  `cable.cc`, `fs_lnx.cc`, `thread.cc`, `iecinfo.cc`.

**Limits declared in the documentation:**

- Only one device at a time.
- No fastloader support. `handleFASTLOAD()` is an unfinished experiment: it works
  only on the parallel port and always sends the file `XXX.BAS`.
- Reading of disk sectors "limited and untested" (see point 8).
- SAVE only to DOS directories and D64 images, "may not work as expected".
- On DOS, directory names must be uppercase.

## 10. Read error in the debug window

**Where:** `TDebugScroller::addStr()` in `gui/guidebug.cc`

**Problem:** `s[b]` is checked before `b < n`, so one byte after the end of the
text is read. The text isn't always terminated by a zero: for a single
character, `TDebugWindow::overflow()` passes a buffer of one byte.

It is normally harmless, but a build with `SANITIZE=address` stops at the first
message, so the memory checker can't be used for the rest of the program.

**Proposal:** check the length first, in both places:

``` cpp
while ((b < n) && (s[b] != '\n') && (s[b] != '\0')) b++;
...
if ((b >= n) || (s[b] == '\0')) break;
```

**Test:** build with `MODE=debug SANITIZE=address` and start the program: there
must be no error from `addStr()`. The checker then stops at the first wrong
`delete` of point 7: until they are corrected, start the program with
`ASAN_OPTIONS=alloc_dealloc_mismatch=0`.

## Suggested order

1. Points 1, 2, 8 and 10: small. The first three affect the C64 user, the last
   one is necessary to use the memory checker.
2. Point 7, first group.
3. Point 3.
4. Points 4 and 5, after the decision.
5. Point 7, second group.
6. Point 9: choose what is useful, most of it can wait until after the release.
7. Point 6, just before the release.

## PIC firmware (ASM)

To be done when the hardware is available. Names are labels in the firmware.

**Necessary:**

- **ESC after ESC** (`URP_Ctrl`): a second `0xFE` must start a new sequence, as
  the first one was cut. If the byte is `0xFE`, return and keep `ESC_P` set.
  **The PC code already relies on this:** it no longer sends a 0 before ARM and
  "set device number". Without this change an ARM can be lost and the C64 hangs.
  Add the rule to the protocol description too.
- **Lost EOI when the last byte is `0xFE`** (`URP_Ctrl`, code 0): `NEXTEOI` isn't
  checked, so the C64 never sees the end of the file. If it is set, clear it and
  push `0xFE`, `0x00`, `0xFE` instead of `0xFE`, `0xFE`.
- **Lower `FIFO_HI` from 48 to 40:** a PC can still send up to 17 bytes after CTS
  is released (16 in the UART FIFO and one in transmission), and 48 + 17 is more
  than the 64 available.

**Simplification:**

- **Remove TALK without a secondary address** (`AftB_Rel`): remove the `TALK_F`
  test and its `goto StTurnaround`. The `TURN_DLV` test at the end of
  `StTurnaround` is then not necessary, only the `goto RxF_Deliver`. The flag must
  remain, as it is used after the byte has been delivered.

**To be decided:**

- **Bytes not read by the C64:** at ATN, the bytes still in the FIFO are lost, so
  `GET#` on the error channel or with direct access skips characters. LOAD isn't
  affected. Proposal: the PC starts these streams with `0xFE 0x14` (ARM with value
  1), and the PIC then sends `0xFE 0x03` each time the C64 has taken a byte.
  `IECBus_Serial::put()` waits for it. The PC code must be changed too.

**Minor:**

- `StTxReady`: the `skpz` after `movwf TXBYTE` works only because `FifoPop` ends
  with a `movf` that sets Z. Add a comment, or test the value.
- `RxF_Talk_Untalk`: `bcf TALK_F` is redundant, as the ISR already clears it.
- `Turn_W0`: the two lines of the `ATN_EVT` check in comments can be removed.
- Check the timing constants (`DLY_*`, `EOI_LOOPS`, `FRAME_LOOPS`) with the
  hardware and a real C64.
