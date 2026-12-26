# Tools

Test programs and other files that are useful during the development. They are
not needed to use VC1541, and the makefile doesn't build them.

| File | Runs on | Purpose |
|------|---------|---------|
| `bustest.prg` | C64 | Tests VC1541 on the parallel port from a real C64 |
| `bustest.bas` | - | Listing of `bustest.prg` |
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

It works only on DOS, on a Pentium or later, and needs the GRX 2.x graphics
library for DJGPP, which must be installed first.

Build it under DOS, in the DJGPP `bash` shell, as the command is too long for the
DOS prompt. Type `bash` in the main directory of VC1541, then:

``` bash
gpp -DMSDOS -Iinclude -Os -s -fno-rtti -fno-exceptions -o iecinfo.exe \
    tools/iecinfo.cc misc/cmdline.cc misc/debug.cc misc/pcx.cc misc/util.cc \
    io/lptdetct.cc -lgrx20
```

If GRX isn't installed in the DJGPP directories, add its location with
`-I/path/include` and `-L/path/lib`. Type `exit` to go back to the DOS prompt.

The shell is needed only for the build: `iecinfo.exe` runs from the normal DOS
prompt. Use a real PC, preferably in plain DOS: Windows can interrupt the
program while it records, and some changes of the signals would be lost.

**Note:** the build with DJGPP and GRX was not tested yet.

## allegro-config

It tells the configuration script of Turbo Vision that Allegro isn't installed.
Copy it to `C:\DJGPP\BIN`, as described in [INSTALL.md](../INSTALL.md).
