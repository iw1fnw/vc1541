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
| [9](#9-points-left-open-by-the-original-author) | Points left open by the original author | Various | DOS, Linux | To be selected |
| [10](#10-read-error-in-the-debug-window) | Read error in the debug window | Bug | DOS, Linux | Small |
| [11](#11-late-answer-to-atn-on-the-parallel-port) | Late answer to ATN on the parallel port | Bug, rare | DOS | Small |
| [12](#12-file-not-found-immediately-after-a-save) | File not found immediately after a SAVE | Bug, rare | DOS | Small |
| [13](#13-c64-file-names) | C64 file names | Improvement | DOS, Linux | Medium |
| [14](#14-data-channels-secondary-addresses-2-14) | Data channels (secondary addresses 2-14) | Missing feature, to be decided | DOS, Linux | To be selected |
| [15](#15-command-lost-while-a-file-is-closed) | Command lost while a file is closed | Bug, not critical | DOS | Small |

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
- Names: the rules are in point 13, to be done before or together with this one.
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

## 9. Points left open by the original author

Comments (`FIXME` and similar) and limits declared in `legacy/readme` and
`legacy/changes`.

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
- Reading of disk sectors "limited and untested". `U1` is now tested, see point 14 for
  the other commands.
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

## 13. C64 file names

**Where:** `include/libvfs/dir.h`, `libvfs/fs_dos.cc`, `libvfs/fs_unix.cc`,
`Device::open()` in `libvfs/device.cc`, `Protocol::sendDirLine()` and `sendDir()`
in `io/protocol.cc`

**Problem:** the C64 sees the PC file names, not names in the C64 style. The
extension is shown and uses 4 of the 16 characters, so only 12 are left for the
name. On DOS without long file names the limit is 8 characters in any case.

`DirectoryEntry` has only one name, used for the listing, for the search and to
open the file on the PC, so it can't simply be changed.

**Approach (agreed, implementation still to be defined):** keep `name()` as the PC
name and add a second one, e.g. `c64name()`, equal to `name()` by default. Only
the DOS and Linux directories need the conversion at first, as D64 and T64 images
already contain C64 names. The listing, the emulated directory sectors
(`diremu_add_entry()`) and the search use `c64name()`.

| Topic | Now | New |
|-------|-----|-----|
| Length | Only the listing is cut to 16 characters, the search uses the full name | 16 characters everywhere, after the extension is removed |
| Extension | Always shown, all files are PRG | `.prg`, `.seq` and `.usr` removed and used for the type. Others kept, e.g. `.d64`, `.t64`, `.zip`, as they can be opened as directories |
| SAVE | Name used as received | `.prg` added |
| Case | DOS: converted to uppercase. Linux: unchanged, so a lowercase name typed on the C64 isn't found | Ignored, unshifted letters on the C64 |
| Special characters | No conversion, a `/` in a SAVE is used as a path | Those not allowed on the PC are replaced. `_` and `\` are `<-` and the pound sign on the C64 |
| Name syntax | `0:NAME` and `NAME,P,R` not recognised | Drive number and `,P,R` removed before the search |

**Details:**

- Equal names: `GAME` and `GAME.PRG`, or long names with the same first 16
  characters, become the same on the C64. The first one is used.
- SAVE must look for an existing file by its C64 name, not only by its PC name.
- After a SAVE, `_update` contains the C64 name, while the GUI list compares it
  with the PC name.
- GUI: show the PC name, so the user recognises the files.
- DOS without long file names: a C64 name longer than 8 characters or with a dot
  (e.g. `GAME.V2`) doesn't fit in 8.3 when it is saved.

**Later, if useful:** the `.P00` format stores the C64 name inside the file, so
nothing is lost with special characters or on DOS with 8.3 names.

**Test:** on DOS and Linux, LOAD and SAVE with names of 16 characters, lowercase PC
names, two equal C64 names, a `/` in the name, `0:NAME` and wildcards.

## 14. Data channels (secondary addresses 2-14)

**To be decided which functions are necessary.** LOAD, SAVE and the command channel
don't need them.

**Where:** `handleOPEN()`, `handleLISTEN()`, `handleTALK()` and `handleCLOSE()` in
`io/protocol.cc`, the channel functions in `libvfs/device.cc`

**Now:** a BASIC program can use these addresses for its own files and buffers, but
only the reading of a sector with `U1` is supported:

- Writing: `handleLISTEN()` ignores the data, and no error is set.
- Reading: `handleTALK()` opens the file again each time, so every `GET#` or
  `INPUT#` starts from the first byte. The same happens with the directory
  (`OPEN 1,8,0,"$"`), and with files opened on address 0. LOAD works because it
  reads everything with one TALK.
- Only the name of the last OPEN is kept, so two files can't be used together.

**Possible functions:**

| Function | Example | Needs |
|----------|---------|-------|
| Read a file in steps | `OPEN 2,8,2,"DATA,S,R"`, `GET#2`, `INPUT#2` | File and position kept for each channel |
| Read the directory in steps | `OPEN 1,8,0,"$"`, `GET#1` | As above, with the listing as a `File` |
| Write a file | `OPEN 2,8,2,"DATA,S,W"`, `PRINT#2` | As above, and SAVE on Linux (point 3) |
| Append to a file | `OPEN 2,8,2,"DATA,S,A"` | As above, and a new open mode |
| Write a sector | `PRINT#2` on a `#` channel, `U2`, `B-P` | New commands in `handle_command()` |
| Other commands, relative files | `B-R`, `B-W`, `B-A`, `B-F`, REL files | To be evaluated, rarely used |

**Common base:** each channel keeps its own state (file, position, mode) from OPEN to
CLOSE. The state `CHANNEL_OPEN` in `device.h` exists already, but isn't used.

**Approach for reading (files and directory):** the C64 sends TALK and UNTALK for each
`GET#` or `INPUT#` statement, and decides how many bytes to take each time. The PC must
continue from where it stopped, on address 0 too:

- OPEN: store the name for that address, and forget what was open there before.
- First TALK: open the file, or create the listing if the name starts with `$`. Not at
  OPEN, as UNLISTEN follows immediately and its ATN could be missed.
- Every TALK: `sendFile()` sends from the current position until the end or ATN. If ATN
  arrives, the byte not taken by the C64 must be sent again at the next TALK: go back
  with `seek()`, or keep the byte.
- CLOSE: only mark the file as finished and close it later, for the reason in point 15.

`sendDir()` creates the bytes while it sends them, so it has no position to continue
from. The listing is written to a `File` in memory instead (a new class, e.g.
`FileMem`), and sent by `sendFile()` as any other file. A temporary file on the disk
would be slower, and could remain there if the program is interrupted.

Steps, to be tested separately:

1. Directory as a `File` in memory: no difference for the C64.
2. File and position kept for each address: `GET#` works on the parallel port.
3. Serial interface: the change to the PIC firmware, see below.

**To consider:**

- The `,S,W` part of the name must be recognised: see point 13.
- Until writing is supported, an error could be set instead of ignoring the data.
- On the serial interface, reading in steps has the same problem as `GET#` in the
  [PIC firmware](#pic-firmware-asm) list.
- With `"$"`, a real 1541 sends the listing only on address 0. On 2-14 it sends the raw
  directory data.
- Test 6 of `tools/bustest.bas` expects each TALK to restart the file, so it must be
  changed.

**Test:** read the directory and a file with `GET#`, compare them with LOAD, and check
that ST is 64 only on the last byte. Repeat with more variables in one `GET#`, and with
two files open. LOAD must work as before.

## 15. Command lost while a file is closed

**Where:** `Protocol::execute()` in `io/protocol.cc`, only on the parallel port (on
the serial interface the PIC answers ATN)

**Problem:** after a file has been sent, `execute()` closes it (`_deferred_delete`) as
soon as no ATN is waiting. For a file inside a D64 image, a temporary file is also
deleted from the disk. If the next command arrives in this moment, ATN isn't answered
in time (about 1 ms). If the command is a TALK, the C64 waits forever.

Found with a real C64: a program that reads one byte with `GET#`, prints a line and
then reads the error channel hangs. With a pause before the last command it works. A
LOAD isn't affected, as the next command follows immediately.

The proposal of point 11 doesn't solve this, as here ATN isn't detected at all until
the file is closed.

**Proposal:** close the file only when the next one is opened, as `handleTALK()`
already does while the C64 waits, or after 1-2 seconds without commands. It must be
closed also when the program ends, or the temporary file remains on the disk.

The lines for `_update` (point 12) have the same risk, as the directory is read again.
It is better to do the two points together.

**Test:** remove line 625 (the pause) from `tools/datest.bas`: test 6 must not hang,
with a file inside a D64 image.

## Suggested order

1. Points 10 and 12: small. The first is necessary to use the memory checker, the
   second affects the C64 user. Point 15 changes the same lines as point 12.
2. Point 7, first group.
3. Point 13, then point 3, which needs the same rules for the names.
4. Points 4 and 5, after the decision.
5. Point 7, second group.
6. Point 9: choose what is useful, most of it can wait until after the release.
7. Point 6, just before the release.

Point 11 only if the error appears again. Point 14 after point 13, when it is decided
what to implement.

## PIC firmware (ASM)

To be done when the hardware is available. Names are labels in the firmware.

**To be decided:**

- **Bytes not read by the C64:** at ATN, the bytes still in the FIFO are lost, so
  `GET#` on the error channel or with direct access skips characters. LOAD isn't
  affected. Proposal: the PC starts these streams with `0xFE 0x14` (ARM with value
  1), and the PIC then sends `0xFE 0x03` each time the C64 has taken a byte.
  `IECBus_Serial::put()` waits for it. The PC code must be changed too.
  Alternative: the PIC counts the bytes taken by the C64 since ARM, and sends the count
  once, at ATN, before the next command byte. The PC corrects its position at the next
  TALK. There is no wait for each byte, which would also slow down LOAD if the files
  are read in steps (point 14), as the PC can't distinguish it from `GET#`.

**Robustness:**

- **False EOI with other drives on the bus** (`RxS_W1`): after releasing DATA, wait
  until `DATA_IN` is high, with the ATN check, before starting the EOI time-out. A
  slower drive can still hold DATA low. The LPT code already does this.
- **False acknowledge** (`TxF_W1`): `DATA_IN` is read about 1 us after DATA is
  released. If the last bit was 0, the line may still be rising. Add a `DLY_5US`
  delay before the loop.
- **"Set device number" cut by ATN** (`FlushFifo`): if ATN arrives between the two
  bytes of the command, `bcf ESC_P` makes the PIC lose it. The line is probably not
  necessary, as `0xFE` always starts a new sequence.
- **ATN released without a command** (`RxS_W1`, `RxS_W2`), e.g. a glitch when the C64
  is switched on: the PIC stays there until the next ATN, so bus RESET and device
  number changes wait too.

**Minor:**

- `TxB_Loop`: review the structure, for a possible optimisation.
- `StAfterByte`, `AftB_Rel`: review how ATN and CLK are checked after the byte has
  been sent to the PC.
- `StTxReady`: the `skpz` after `movwf TXBYTE` works only because `FifoPop` ends
  with a `movf` that sets Z. Add a comment, or test the value.
- `Turn_W0`: the two lines of the `ATN_EVT` check in comments can be removed.
- Check the timing constants (`DLY_*`, `EOI_LOOPS`, `FRAME_LOOPS`) with the
  hardware and a real C64.
