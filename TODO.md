# To-do list

Open points on the PC side, to be closed before the first official release.
The points on the PIC firmware are in a [separate list](#pic-firmware-asm) at the end.

Nothing here is decided yet: the solutions are proposals to be considered.
References are to function names, as line numbers change. Closed points are
removed and their numbers are not used again.

| # | Point | Type | Platform | Effort |
|---|-------|------|----------|--------|
| [3](#3-save-on-linux) | SAVE on Linux | Missing feature | Linux | Medium |
| [4](#4-lptcom-selection) | LPT/COM selection | Improvement, to be decided | DOS | Medium |
| [5](#5-dprint-debug-messages) | `DPRINT` debug messages | Clean-up, to be decided | DOS, Linux | Medium |
| [6](#6-copyright-and-credits) | Copyright and credits | Release | - | Small |
| [7](#7-compile-time-warnings) | Compile-time warnings | Clean-up | DOS, Linux | Medium |
| [8](#8-memory-errors-in-the-protocol) | Memory errors in the protocol | Bug | DOS, Linux | Small |
| [9](#9-points-left-open-by-the-original-author) | Points left open by the original author | Various | DOS, Linux | To be selected |
| [10](#10-read-error-in-the-debug-window) | Read error in the debug window | Bug | DOS, Linux | Small |
| [11](#11-late-answer-to-atn-on-the-parallel-port) | Late answer to ATN on the parallel port | Bug, rare | DOS | Small |
| [12](#12-file-not-found-immediately-after-a-save) | File not found immediately after a SAVE | Bug, rare | DOS | Small |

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

- Replacing a file: an existing file is never overwritten, and the error channel
  answers `63, FILE EXISTS`. A real 1541 replaces it if the name starts with
  `@:`, which isn't supported, on DOS either.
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
- `CHANGELOG.md`: complete the "Unreleased" section.
- `README.md` and `INSTALL.md`: describe `-com` and the serial interface.
- `tools/iecinfo.cc`: has no copyright notice.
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
  `cable.cc`, `fs_lnx.cc`, `thread.cc`, `tools/iecinfo.cc`.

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

## 11. Late answer to ATN on the parallel port

**Where:** `Protocol::execute()`, `IECBus_LPT::endTalker()` and the functions
`wait()`, `waitEOI()` and `microSleep()` of `IO_DOS` and `IO_DOS_TSC`

**Problem:** when the C64 interrupts a transfer with ATN, the bus is released
before ATN is answered. If the program needs more than about 1 ms to get back to
`execute()`, e.g. to close a file on a slow disk, the C64 doesn't find the device
(ST = 128) or starts to send too early (ST = 3).

Seen once with a real C64 (ST = 3 when a SAVE was interrupted) and not again in
the following runs. In a simulation it happens each time the file needs more than
1 ms to be closed.

**Proposal:** pull DATA low as soon as ATN is detected, and don't release the bus
until the command has been handled.

**Test:** interrupt a SAVE with UNLISTEN several times, also with `-notsc`, and
check ST. The file must not exist already, or ST = 128 is normal.

## 12. File not found immediately after a SAVE

**Where:** `Protocol::execute()` and `Protocol::handleTALK()` in `io/protocol.cc`

**Problem:** the directory is kept in memory. After a SAVE it is read again by
`execute()`, but only when no ATN is waiting. If the next command is already
there, a LOAD of the file just saved gives `62, FILE NOT FOUND`.

It is unlikely with a real C64, as there is normally a pause after a SAVE. It was
found with a simulation of the serial interface that sends the commands without
pauses. It comes from the original version.

**Proposal:** move the lines that delete `_deferred_delete` and handle `_update`
from `execute()` to a new function, e.g. `updateDir()`, and call it also in
`handleTALK()` before a file or the directory is opened. The C64 waits there with
no time limit, as the PC holds CLOCK low.

**Test:** SAVE a file and LOAD it without any pause, e.g. with the simulator.

## Suggested order

1. Points 8, 10 and 12: small. The first and the last affect the C64 user, the
   second is necessary to use the memory checker.
2. Point 7, first group.
3. Point 3.
4. Points 4 and 5, after the decision.
5. Point 7, second group.
6. Point 9: choose what is useful, most of it can wait until after the release.
7. Point 6, just before the release.

Point 11 only if the error appears again.

## PIC firmware (ASM)

To be done when the hardware is available. Names are labels in the firmware.

**Necessary:**

- **CLK held low after ATN** (`AbortATN`): if ATN arrives while a bit is being
  sent, the ISR releases CLK, but `TxB_Loop` takes it low again before it checks
  `ATN_EVT`. `RxS_W1` then waits forever for a line held by the PIC itself. Add
  `bcf CLK_OUT` in `AbortATN`.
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
