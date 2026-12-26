#!/usr/bin/env python3
#
#  VC1541 - Commodore 1541 Emulator
#
#  Copyright (C) 2026 Alberto Busso
#
#  This file is part of VC1541, the Commodore Floppy 1541 Emulator.
#
#  VC1541 is free software: you can redistribute it and/or modify
#  it under the terms of the GNU General Public License, version 3
#  or (at your option) any later version.
#
#  See the LICENSE file for details.
#
"""Simulator of the serial IEC adapter (iec_bridge.asm) with a C64 attached.

It takes the place of the PIC and the C64, to test VC1541 without hardware.
It runs on Linux and needs only Python 3.

  Same PC, virtual serial port:
      picsim.py                             prints the port to use, then
      vc1541_2 -com /dev/pts/N              in another terminal

  Another PC, through a real port and a null-modem cable with RTS/CTS:
      picsim.py --port /dev/ttyUSB0

  DOSBox, with serial1=nullmodem server:localhost port:5000 transparent:1 rxdelay:0
      picsim.py --tcp 5000                  start it before DOSBox, then
      vc1541_2 -com 1                       in DOSBox

To run the automatic test, VC1541 must show a directory with the test files.
Create them before starting it:
      picsim.py --files DIR                 (names are fine for DOS too)
The test also saves SIMSAV and SIMCUT there: delete them before the next test,
VC1541 doesn't write a file that exists already. A "known" result is a point
still open in the to-do list, it isn't counted as a failure.

Not simulated: bus lines and timing, serial errors, the PIC code itself.
Two changes still to be made in iec_bridge.asm 0.1 are considered done: the
lost EOI (last byte 0xFE) and the new sequence started by ESC after ESC.
"""

import argparse
import errno
import fcntl
import os
import pty
import random
import select
import socket
import struct
import sys
import termios
import time
import tty

BAUD     = 38400        # as in iec_bridge.asm
FIFO_HI  = 48           # CTS is deasserted from this number of bytes
WAIT_PC  = 5.0          # s, no answer from VC1541

ESC = 0xFE
UNLISTEN, UNTALK = 0x3F, 0x5F
LISTEN, TALK = 0x20, 0x40
SECOND, CLOSE, OPEN = 0x60, 0xE0, 0xF0
EVT_BANNER, EVT_RESET, EVT_DEVSET = 0, 1, 3


class SimError(Exception):
    pass


# ----------------------------------------------------------------------
#  Ports
# ----------------------------------------------------------------------

class VirtualPort:
    """Pseudo terminal. There are no RTS/CTS lines: when the adapter is not
    ready the data is simply left in the kernel buffer."""

    def __init__(self):
        self.fd, self.slave = pty.openpty()     # slave kept open on purpose
        tty.setraw(self.slave)
        self.name = os.ttyname(self.slave)
        self.ready = True

    def set_ready(self, ready):
        self.ready = ready

    def peer_ready(self):
        return True

    def read(self, wait):
        if not self.ready:
            return b''
        if not select.select([self.fd], [], [], wait)[0]:
            return b''
        return os.read(self.fd, 16)

    def write(self, data):
        while data:
            data = data[os.write(self.fd, data):]


class TcpPort(VirtualPort):
    """TCP connection from DOSBox, without RTS/CTS lines as above."""

    def __init__(self, number):
        with socket.create_server(('localhost', number)) as server:
            print('waiting for DOSBox on port %d' % number)
            self.sock = server.accept()[0]
        self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.fd = self.sock.fileno()
        self.name = 'TCP port %d' % number
        self.ready = True

    def read(self, wait):
        if not self.ready:
            return b''
        if not select.select([self.fd], [], [], wait)[0]:
            return b''
        data = os.read(self.fd, 16)
        if not data:
            raise SimError('connection closed')
        return data


class RealPort:
    """Serial port. RTS is driven here like the CTS output of the adapter,
    CTS is checked before sending like its RTS input."""

    def __init__(self, name, baud, flow):
        speed = getattr(termios, 'B%d' % baud, None)
        if speed is None:
            raise SimError('unsupported speed: %d' % baud)
        self.name = name
        self.flow = flow
        self.fd = os.open(name, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        tty.setraw(self.fd)
        t = termios.tcgetattr(self.fd)
        t[2] &= ~(termios.CSTOPB | termios.PARENB | termios.CRTSCTS)
        t[2] |= termios.CREAD | termios.CLOCAL
        t[4] = t[5] = speed
        termios.tcsetattr(self.fd, termios.TCSANOW, t)
        termios.tcflush(self.fd, termios.TCIOFLUSH)
        fcntl.fcntl(self.fd, fcntl.F_SETFL,
                    fcntl.fcntl(self.fd, fcntl.F_GETFL) & ~os.O_NONBLOCK)
        self.ready = None
        if flow:
            self._lines(termios.TIOCMBIS, termios.TIOCM_DTR)
        self.set_ready(True)

    def _lines(self, request, bits):
        fcntl.ioctl(self.fd, request, struct.pack('I', bits))

    def set_ready(self, ready):
        if ready != self.ready and self.flow:
            self._lines(termios.TIOCMBIS if ready else termios.TIOCMBIC,
                        termios.TIOCM_RTS)
        self.ready = ready

    def peer_ready(self):
        if not self.flow:
            return True
        lines = fcntl.ioctl(self.fd, termios.TIOCMGET, struct.pack('I', 0))
        return bool(struct.unpack('I', lines)[0] & termios.TIOCM_CTS)

    def read(self, wait):
        if not select.select([self.fd], [], [], wait)[0]:
            return b''
        data = os.read(self.fd, 256)
        if not data:
            raise SimError('serial port lost')
        return data

    def write(self, data):
        while data:
            data = data[os.write(self.fd, data):]
        termios.tcdrain(self.fd)        # or CTS would be checked too early


# ----------------------------------------------------------------------
#  Adapter
# ----------------------------------------------------------------------

class Adapter:
    def __init__(self, port, trace=False):
        self.port = port
        self.trace = trace
        self.device = 8
        self.fifo = []                  # (byte, eoi)
        self.fifo_max = 0
        self.flush()

    def flush(self):
        """What the PIC does at each ATN."""
        self.fifo.clear()
        self.esc = self.armed = self.next_eoi = self.nodata = False
        self.port.set_ready(True)

    def _trace(self, direction, data):
        if self.trace and data:
            print('  %s %s' % (direction, data.hex(' ')))

    def send(self, data):
        end = time.time() + WAIT_PC
        while not self.port.peer_ready():
            if time.time() > end:
                raise SimError('VC1541 is not ready (its RTS is not asserted)')
            self.poll(0.01)
        self._trace('PIC>', data)
        self.port.write(data)

    def send_byte(self, b, atn=False, eoi=False):
        data = b''
        if atn:
            data += bytes([ESC, 0x02])
        if eoi:
            data += bytes([ESC, 0x01])
        data += bytes([b, 0x00] if b == ESC else [b])
        self.send(data)

    def send_event(self, event):
        self.send(bytes([ESC, (event << 4) | 0x05]))

    def restart(self, cut=False):
        """With cut, the PIC was sending a sequence: only its ESC was sent."""
        if cut:
            self.send(bytes([ESC]))
        self.device = 8
        self.flush()
        self.send_event(EVT_BANNER)

    def poll(self, wait=0.0):
        """Read what VC1541 has sent."""
        data = self.port.read(wait)
        self._trace('PC >', data)
        for b in data:
            self._parse(b)
        self.fifo_max = max(self.fifo_max, len(self.fifo))
        self.port.set_ready(len(self.fifo) < FIFO_HI)

    def pop(self):
        item = self.fifo.pop(0)
        self.port.set_ready(len(self.fifo) < FIFO_HI)
        return item

    def _push(self, b):
        self.fifo.append((b, self.next_eoi))
        self.next_eoi = False

    def _parse(self, b):
        if b == ESC:                    # also after ESC: the first was cut
            self.esc = True
            return
        if not self.esc:
            if self.armed:
                self._push(b)
            return
        self.esc = False
        code = b & 0x0F
        if code == 4:
            self.armed = True
        elif code == 3:
            self.device = (b >> 4) + 4
            print('  [device number set to %d]' % self.device)
            self.send_event(EVT_DEVSET)
        elif not self.armed:
            pass
        elif code == 2:
            self.nodata = True
        elif code == 1:
            self.next_eoi = True
        elif code == 0:
            self._push(ESC)


# ----------------------------------------------------------------------
#  C64
# ----------------------------------------------------------------------

class C64:
    def __init__(self, adapter, rate=0):
        self.pic = adapter
        self.rate = rate                # bytes/s on the IEC bus, 0 = no limit

    def _pace(self):
        if self.rate:
            time.sleep(1.0 / self.rate)

    def atn(self, *commands, cut=False):
        """With cut, a sequence of VC1541 was cut: only its ESC arrives, late."""
        self.pic.poll()
        self.pic.flush()
        self.pic.esc = cut
        for b in commands:
            self.pic.send_byte(b, atn=True)
            self._pace()

    def data(self, data, eoi=True):
        for i, b in enumerate(data):
            self.pic.send_byte(b, eoi=eoi and i == len(data) - 1)
            self._pace()

    def unlisten(self):
        self.atn(UNLISTEN)

    def open(self, name, channel):
        self.atn(LISTEN | self.pic.device, OPEN | channel)
        self.data(name)
        self.unlisten()

    def close(self, channel):
        self.atn(LISTEN | self.pic.device, CLOSE | channel)
        self.unlisten()

    def talk(self, channel, count=0, until=None, cut=False):
        """Read until EOI, count bytes or a given byte.
        Returns the data and how it ended: eoi, stop, nodata or timeout."""
        self.atn(TALK | self.pic.device, SECOND | channel, cut=cut)
        data = bytearray()
        result = None
        last = time.time()
        try:
            while result is None:
                self.pic.poll(0 if self.pic.fifo else 0.02)
                if self.pic.fifo:
                    b, eoi = self.pic.pop()
                    data.append(b)
                    last = time.time()
                    if eoi:
                        result = 'eoi'
                    elif len(data) == count or b == until:
                        result = 'stop'
                    self._pace()
                elif self.pic.nodata:
                    result = 'nodata'
                elif time.time() - last > WAIT_PC:
                    result = 'timeout'
        except KeyboardInterrupt:       # like the STOP key
            result = 'stop'
        self.atn(UNTALK)
        return bytes(data), result

    def load(self, name, count=0, cut=False):
        self.open(name, 0)
        data, result = self.talk(0, count, cut=cut)
        self.close(0)
        return data, result

    def save(self, name, data):
        self.open(name, 1)
        self.atn(LISTEN | self.pic.device, SECOND | 1)
        self.data(data)
        self.unlisten()
        self.close(1)

    def status(self):
        return self.talk(15, until=0x0D)

    def command(self, text):
        self.atn(LISTEN | self.pic.device, SECOND | 15)
        self.data(text)
        self.unlisten()


def show_directory(data):
    pos = 2                             # skip the load address
    while pos + 4 <= len(data) and data[pos:pos + 2] != b'\0\0':
        number = data[pos + 2] | data[pos + 3] << 8
        end = data.find(b'\0', pos + 4)
        if end < 0:
            break
        text = ''.join(chr(c) for c in data[pos + 4:end] if 32 <= c < 127)
        print('  %-5d%s' % (number, text))
        pos = end + 1


# ----------------------------------------------------------------------
#  Automatic test
# ----------------------------------------------------------------------

def test_files():
    rnd = random.Random(1541)
    big = [ESC if rnd.random() < 0.3 else int(rnd.random() * 256)
           for _ in range(20000)]
    return {
        'SIMONE': b'\x41',
        'SIMESC': b'\xfe',
        'SIMMIX': bytes([1, 8, 0xFE, 0, 0xFE, 1, 0xFE, 0xFE, 4, 0xFE]),
        'SIMBIG': bytes([1, 8] + big),
    }


def make_files(directory):
    for name, data in test_files().items():
        with open(os.path.join(directory, name), 'wb') as f:
            f.write(data)
    print('test files written to %s' % directory)


def run_test(c64):
    pic = c64.pic
    files = test_files()
    mix = (files['SIMMIX'], 'eoi')
    failed = []

    def check(what, ok, got=None):
        print('%-6s %s' % ('ok' if ok else 'FAILED', what))
        if not ok:
            failed.append(what)
            if got is not None:
                print('         got %d bytes, %s: %r'
                      % (len(got[0]), got[1], got[0][:32]))

    def check_mix(what):
        got = c64.load(b'SIMMIX')
        check(what, got == mix, got)

    def known(what, ok, got):
        print('%-6s %s' % ('ok' if ok else 'known', what))
        if not ok:
            print('         got %r' % got)

    def spin(seconds):
        end = time.time() + seconds
        while time.time() < end:
            pic.poll(0.02)

    got = c64.load(b'SIMMIX')
    if got[1] == 'nodata':
        print('SIMMIX not found: create the files with --files DIR, then start '
              'VC1541 in that directory')
        return False
    check('load SIMMIX', got == mix, got)
    if got[1] == 'timeout':
        print('no answer, test stopped')
        return False

    for name in ('SIMONE', 'SIMESC', 'SIMBIG'):
        got = c64.load(name.encode())
        check('load ' + name, got == (files[name], 'eoi'), got)
    got = c64.load(b'$')
    check('directory', got[1] == 'eoi' and b'BLOCKS FREE' in got[0], got)
    got = c64.load(b'NOSUCHFILE')
    check('file not found', got == (b'', 'nodata'), got)
    got = c64.status()
    check('error channel', got[0].startswith(b'62, FILE NOT FOUND'), got)
    got = c64.status()
    check('error channel, OK after reading the error',
          got[0].startswith(b'00, OK'), got)
    c64.load(b'NOSUCHFILE')
    got = c64.status()
    check('error channel, new error after a previous reading',
          got[0].startswith(b'62, FILE NOT FOUND'), got)

    # GET# in BASIC: one TALK for each character. The bytes in the FIFO are
    # lost at each ATN, until the PIC tells which ones the C64 has taken.
    c64.status()
    text = b''
    while len(text) < 40 and not text.endswith(b'\r'):
        got = c64.talk(15, 1)
        text += got[0]
        if got[1] != 'stop':
            break
    known('error channel with GET#', text == b'00, OK,00,00\r', text)

    good = 0
    for i in range(10):
        count = 1 + i * 397
        got = c64.load(b'SIMBIG', count)
        good += (got == (files['SIMBIG'][:count], 'stop')
                 and c64.load(b'SIMMIX') == mix)
    check('interrupted load, then a good one (%d/10)' % good, good == 10)

    got = c64.load(b'SIMMIX', cut=True)
    check('load after a cut sequence', got == mix, got)

    other = pic.device ^ 1
    c64.atn(LISTEN | other, SECOND | 15)
    c64.unlisten()
    c64.atn(TALK | other, SECOND)
    c64.atn(UNTALK)
    check_mix('commands for another device')
    c64.atn(LISTEN | pic.device)
    c64.unlisten()
    check_mix('LISTEN without secondary address')
    c64.atn(LISTEN | pic.device, SECOND | 2)
    c64.data(b'x' * 300)
    c64.unlisten()
    check_mix('data nobody reads')

    old = [name for name in ('SIMSAV', 'SIMCUT')
           if c64.load(name.encode())[1] != 'nodata']
    data = b'\x01\x08' + bytes(random.randrange(256) for _ in range(1000))
    got = (b'', 'nodata')
    if not old:
        c64.save(b'SIMSAV', data)
        got = first = c64.load(b'SIMSAV')
        if got[1] == 'nodata':
            # VC1541 reads the directory again only when the bus is idle
            spin(2)
            got = c64.load(b'SIMSAV')
    if old:
        print('-      save skipped: delete %s first' % ' and '.join(old))
    elif got[1] == 'nodata':
        print('-      save skipped: VC1541 can not write in this directory')
    else:
        check('save', got == (data, 'eoi'), got)
        known('load immediately after a save', first == got, first[1])
        # The file exists now: it must not change
        c64.save(b'SIMSAV', b'\x01\x08X')
        text = c64.status()[0]
        got = c64.load(b'SIMSAV')
        check('save on an existing file', got == (data, 'eoi'), got)
        check('error channel after it', text.startswith(b'63, FILE EXISTS'),
              text)
        # UNLISTEN without EOI: only the bytes sent must be in the file
        data = data[:6]
        c64.open(b'SIMCUT', 1)
        c64.atn(LISTEN | pic.device, SECOND | 1)
        c64.data(data, eoi=False)
        spin(0.3)                       # VC1541 is now waiting for a byte
        c64.unlisten()
        c64.close(1)
        spin(2)                         # as above, for the directory
        got = c64.load(b'SIMCUT')
        check('interrupted save', got == (data, 'eoi'), got)

    device = pic.device
    for what, cut in (('adapter restart', False),
                      ('adapter restart in a sequence', True)):
        c64.open(b'SIMBIG', 0)
        c64.atn(TALK | device, SECOND)
        spin(0.2)
        pic.restart(cut)
        pic.device = None               # VC1541 must send it again
        spin(1.0)
        check('device number after ' + what, pic.device == device)
        pic.device = device
        check_mix('load after ' + what)
    c64.open(b'SIMBIG', 0)
    c64.atn(TALK | device, SECOND)
    spin(0.2)
    pic.flush()
    pic.send_event(EVT_RESET)
    check_mix('load after bus reset')

    print('all tests passed' if not failed else '%d FAILED' % len(failed))
    return not failed


# ----------------------------------------------------------------------
#  Commands
# ----------------------------------------------------------------------

HELP = """\
  dir                  directory
  load NAME [FILE]     load a file, and save it here as FILE (Ctrl-C = STOP)
  save FILE [NAME]     save the local FILE as NAME
  status               read the error channel
  cmd TEXT             send TEXT to the command channel
  test                 automatic test
  reset                C64 reset
  restart              adapter restart
  trace                show the serial traffic (on/off)
  quit"""


def print_result(data, result, start):
    seconds = time.time() - start
    print('  %d bytes, %s, %.1f s (%d bytes/s)'
          % (len(data), result, seconds, len(data) / max(seconds, 0.001)))


def run_command(c64, line):
    """Returns False if the command failed."""
    words = line.split()
    cmd, args = words[0].lower(), words[1:]
    pic = c64.pic
    start = time.time()

    if cmd == 'dir':
        data, result = c64.load(b'$')
        show_directory(data)
        return result == 'eoi'
    if cmd == 'load' and args:
        data, result = c64.load(args[0].upper().encode())
        print_result(data, result, start)
        if len(args) > 1:
            with open(args[1], 'wb') as f:
                f.write(data)
        return result == 'eoi'
    if cmd == 'save' and args:
        with open(args[0], 'rb') as f:
            data = f.read()
        if not data:
            raise SimError('the file is empty')
        name = args[1] if len(args) > 1 else os.path.basename(args[0])
        c64.save(name.upper().encode()[:16], data)
        print_result(data, 'sent', start)
        return True
    if cmd == 'status':
        data, result = c64.status()
        print('  ' + data.decode('latin-1').rstrip('\r'))
        return result != 'timeout'
    if cmd == 'cmd' and args:
        c64.command(line.split(None, 1)[1].upper().encode())
        return True
    if cmd == 'test':
        return run_test(c64)
    if cmd == 'reset':
        pic.flush()
        pic.send_event(EVT_RESET)
        return True
    if cmd == 'restart':
        pic.restart()
        return True
    if cmd == 'trace':
        pic.trace = not pic.trace
        print('  trace ' + ('on' if pic.trace else 'off'))
        return True
    print(HELP)
    return cmd in ('help', '?')


def prompt(c64):
    """The adapter must keep answering while we wait for a command."""
    print('type help for the commands')
    stdin = sys.stdin.fileno()
    pending = b''
    while True:
        print('> ', end='', flush=True)
        while b'\n' not in pending:
            c64.pic.poll(0.05)
            if not c64.pic.port.ready:
                time.sleep(0.05)
            if select.select([stdin], [], [], 0)[0]:
                data = os.read(stdin, 1024)
                if not data:
                    return
                pending += data
        line, pending = pending.split(b'\n', 1)
        line = line.decode('utf-8', 'replace')
        if line.strip().lower() in ('quit', 'exit'):
            return
        if not line.strip():
            continue
        try:
            run_command(c64, line.strip())
        except (SimError, FileNotFoundError, IsADirectoryError,
                PermissionError) as e:
            print('* %s' % e)


def main():
    p = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--port', help='real serial port (default: virtual port)')
    p.add_argument('--tcp', type=int, metavar='N',
                   help='wait for DOSBox on this TCP port')
    p.add_argument('--baud', type=int, default=BAUD, help='default %d' % BAUD)
    p.add_argument('--noflow', action='store_true',
                   help='real port without RTS/CTS lines')
    p.add_argument('--rate', type=int, default=0, metavar='N',
                   help='IEC bus speed in bytes/s, about 400 for a C64 '
                        '(default: no limit)')
    p.add_argument('--files', metavar='DIR',
                   help='write the test files to DIR and exit')
    p.add_argument('--trace', action='store_true', help='show the serial traffic')
    args = p.parse_args()

    if args.files:
        make_files(args.files)
        return 0

    if args.port:
        port = RealPort(args.port, args.baud, not args.noflow)
        print('using %s, %d baud' % (port.name, args.baud))
    elif args.tcp:
        port = TcpPort(args.tcp)
        print('DOSBox connected, start VC1541 with: -com 1')
    else:
        port = VirtualPort()
        print('start VC1541 with: -com %s' % port.name)

    pic = Adapter(port, args.trace)
    if args.port and port.peer_ready():
        pic.restart()                   # VC1541 may be running already
    prompt(C64(pic, args.rate))
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        print()
        sys.exit(1)
    except (SimError, OSError, termios.error) as e:
        if isinstance(e, OSError) and e.errno == errno.EIO:
            e = 'serial port lost'
        sys.exit('* %s' % e)
