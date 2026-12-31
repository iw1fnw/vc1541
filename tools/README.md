# Tools

Test programs and other files that are useful during the development. They are
not needed to use VC1541, and the makefile doesn't build them.

| File | Runs on | Purpose |
|------|---------|---------|
| `bustest.prg` | C64 | Tests VC1541 on the parallel port from a real C64 |
| `bustest.bas` | - | Listing of `bustest.prg` |
| `savetest.prg` | C64 | Tests a LOAD immediately after a SAVE from a real C64 |
| `savetest.bas` | - | Listing of `savetest.prg` |
| `datest.prg` | C64 | Tests the direct access (reading of sectors) from a real C64 |
| `datest.bas` | - | Listing of `datest.prg` |
| `picsim.py` | Linux | Simulates the serial-to-IEC bridge and a C64, to test VC1541 on the serial port |
| `iecinfo.cc` | DOS | Records and shows the signals of the IEC bus |
| `allegro-config` | DOS | Needed to build Turbo Vision in DOSBox |

## bustest

A BASIC program that checks the error channel, SAVE, LOAD, the directory, and
transfers interrupted by the C64.

1. Copy `bustest.prg` to an empty directory and select it in VC1541.
2. On the C64:

   ``` text
   LOAD"BUSTEST*",8
   RUN
   ```

The program writes the files `TEST1` and `TEST2`. VC1541 doesn't overwrite
existing files, so delete them before each run. The last test asks to press
RUN/STOP during a LOAD, and then to type `CONT`.

It is made for the parallel port. It isn't suitable for a real 1541.

## savetest

A BASIC program that saves a file of 1 kbyte and compares it immediately, 5 times. A
short machine code routine calls SAVE and LOAD one after the other, so there is no
pause between them.

1. Copy `savetest.prg` to a directory and select it in VC1541.
2. On the C64:

   ``` text
   LOAD"SAVETEST*",8
   RUN
   ```

The program writes the files `ZZ1` to `ZZ5`. Delete them before each run. The last line
must be `OK: 5 OF 5`. The other results are:

| Result | Meaning |
|--------|---------|
| `LOAD ERROR 4` | File not found: the directory was not updated in time |
| `LOAD ERROR 5` | Device not present: ATN was not answered in time |

Repeat it in a directory with many files and inside a D64 image, as the time to read the
directory is different.

## datest

A BASIC program that reads a sector with the direct access commands (`OPEN` with
`"#"` and `U1`), and checks the errors after wrong commands. It doesn't write to
the disk.

1. Copy `datest.prg` to a directory and select it in VC1541.
2. On the C64:

   ``` text
   LOAD"DATEST*",8
   RUN
   ```

3. When the program asks, open a D64 image in VC1541, highlight a PRG file in it,
   and press a key on the C64.

It can be repeated with a PRG file in a normal directory, where VC1541 emulates
the directory track. The last line must be `OK: 6  FAILED: 0`.

It is made for the parallel port. On the serial interface, `GET#` skips
characters, so some of the tests fail.

## picsim.py

It takes the place of both the bridge and the C64. It needs Python 3, without
additional packages.

``` bash
python3 picsim.py --files DIR             # create the test files
python3 picsim.py                         # use a virtual serial port
python3 picsim.py --port /dev/ttyUSB0     # use a real one, e.g. for a DOS PC
```

Start VC1541 with `-com` and the port, and select the directory with the test
files. The command `test` of the simulator runs all the tests, `help` shows the
other commands. Delete `SIMSAV` and `SIMCUT` before each test.

The complete description is at the beginning of the file.

## iecinfo

Written by Torsten Paul, the original author. It listens to the bus through the
parallel port and an X1541 cable, without taking part in the communication, and
records each change of ATN, CLOCK and DATA with its time. Press ENTER to stop
the recording. The signals are then shown on the screen: F1 displays the keys.

| Option | Meaning |
|--------|---------|
| `-lpt x` | Use the parallel port LPTx |
| `-mhz x` | Set the processor speed instead of measuring it |
| `-print` | Text output only, no graphics |
| `-h` | Help |

It works only on DOS, on a Pentium or later, and needs the
[GRX](https://grx.gnu.de/) 2.x graphics library for DJGPP, which must be
installed first. It has been tested with GRX 2.4.9.

Build it from the DOS prompt, in the main directory of VC1541:

``` bash
make iecinfo
```

This creates `iecinfo.exe` in the main directory. The makefile looks for GRX in
`/grx249/include/` and `/grx249/lib/dj2/`. If it is installed elsewhere, give its
location:

``` bash
make iecinfo GRXINC=/path/include GRXLIB=/path/lib
```

Use a real PC, preferably in plain DOS: Windows can interrupt the program while
it records, and some changes of the signals would be lost.

## allegro-config

It tells the configuration script of Turbo Vision that Allegro isn't installed.
Copy it to `C:\DJGPP\BIN`, as described in [INSTALL.md](../INSTALL.md).
