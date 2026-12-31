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
| [13](#13-c64-file-names) | C64 file names | Improvement | DOS, Linux | Medium |
| [14](#14-data-channels-secondary-addresses-2-14) | Data channels (secondary addresses 2-14) | Missing feature, to be decided | DOS, Linux | To be selected |
| [16](#16-zip-listing-with-recent-unzip-versions) | ZIP listing with recent `unzip` versions | Bug | DOS, Linux | Small |
| [17](#17-interrupted-save) | Interrupted SAVE: delete the partial file | Improvement, to be decided | DOS | Medium |
| [18](#18-memory-leaks) | Memory leaks | Clean-up, one small bug | DOS, Linux | Small |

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

Linux build with `-Wall` and a recent GCC: about 85 warnings, almost all in the
original code. The DOS build uses another compiler version, so its list must be
collected separately.

**To fix first, as they can be real errors:**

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
- CLOSE: only mark the file as finished, and close it in `Protocol::doPending()`, which
  `execute()` calls when ATN is already answered and the C64 waits.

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

## 16. ZIP listing with recent unzip versions

**Where:** `FileSystemZIP::parse()` in `libvfs/fs_zip.cc`

**Problem:** the output of `unzip -l` is read at fixed columns, which depend on the
version of `unzip`. With UnZip 6.00 on Linux the name starts at column 30, not 27:

``` text
  Length      Date    Time    Name
---------  ---------- -----   ----
     3000  2026-12-30 18:55   GAME
```

- The names have three spaces in front (`"   GAME"`), so a LOAD gives
  `62, FILE NOT FOUND` and the subdirectories can't be opened.
- `buf[7] = '\0'` cuts the length: 3000 is read as 30, 1 block instead of 12.

**Proposal:** find the column in the line of dashes, as the last group is always above
the name:

``` cpp
case 0:
	if (buf[1] == '-') {
		if ((p = strrchr(buf, ' ')) == NULL) break;
		name_col = p + 1 - buf;
		state = 1;
	}
	break;
```

In `case 1`, use `name_col` instead of 27, skip the lines that are not longer than
`name_col`, and remove `buf[7] = '\0'`, as `atol()` stops at the first space.

It was tried on Linux with UnZip 6.00: listing, LOAD and subdirectories work.

**Test:** with different versions of `unzip` on DOS (`unzip386`) and Linux, compare the
listing with `unzip -l`. LOAD a file from the main directory and from a subdirectory,
also with a space in the name.

## 17. Interrupted SAVE

**Where:** `Protocol::receiveFile()`, `handleLISTEN()` and `doPending()` in
`io/protocol.cc`

**Now:** the part already received is kept, as on a real drive, and appears in the
directory like any other file. This works, so a change is only a matter of preference.

**Idea:** delete the partial file instead. It was never in the list in memory, so the
directory doesn't have to be read again in this case.

**When:** in `doPending()`, which runs before the next command while the C64 waits. A new
SAVE with the same name then doesn't find the old file.

**To consider:**

- Only a file created by this SAVE can be deleted, so only when `receiveFile()` returns
  `RECV_INTERRUPTED`. With `63, FILE EXISTS` the existing file must not be touched.
- In a D64 image there is no function to delete a file: the directory slot and the blocks
  must be released. The free blocks shown change too.
- The data already received is lost, while a real drive keeps it as an open file (`*PRG`).

**Test:** interrupt a SAVE, then check the directory, SAVE again with the same name and
LOAD it. Repeat inside a D64 image, and with the name of an existing file.

## 18. Memory leaks

Found with `SANITIZE=address`, which works only on Linux, and by reading the code. None of
them affects a transfer.

**At each update of the directory (DOS), so after each SAVE:**

- `Directory::clear()` in `dir.h`: the entries are removed from the list, but not deleted.
  Before deleting them, check that they aren't used any more: `FileSystem::_cur_dirent`
  points to one of them, and in a ZIP file `chdir_internal()` calls `update()` while
  `Device::_chdir()` still holds the entry.
- `FileSystem::diremu_init()` in `fs.cc`: sectors 0 and 1 are allocated again without
  freeing the old ones. **Small bug:** sectors 2-18 aren't cleared, so they can still
  contain old entries. Free all 19 sectors and set them to `NULL` first.

**Small ones:**

- `FileSystemZIP::update()` in `fs_zip.cc`: the last name (`last`) isn't freed.
- `FileSystemZIP::chdir_internal()`: `buf` isn't freed, neither when the entry isn't a
  directory, nor when it is removed from `_internal_path`.
- `Device::~Device()`: a ZIP file isn't deleted if the program ends inside one of its
  subdirectories.
- `util_exec_wait()` in `util.cc`: `argv[0]` isn't freed, as the loop starts from 1.

**Test:** build with `MODE=debug SANITIZE=address`, open a directory, a D64 image and a ZIP
file with subdirectories, then exit. There must be no report. The messages are easier to
read in a file: `ASAN_OPTIONS=log_path=/tmp/asan`.

## Suggested order

1. Point 18, small.
2. Point 7, first group.
3. Point 13, then point 3, which needs the same rules for the names.
4. Points 4 and 5, after the decision.
5. Point 7, second group.
6. Point 9: choose what is useful, most of it can wait until after the release.
7. Point 6, just before the release.

Point 14 after point 13, when it is decided what to implement.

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
