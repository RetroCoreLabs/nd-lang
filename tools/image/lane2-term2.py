#!/usr/bin/env python3
"""lane2-term2.py - a second terminal on a lane-2 machine, through nd100x's telnet server.

    lane2-term2.py PORT DIR

Connects to 127.0.0.1:PORT (the nd100x telnet server of the machine in DIR, [runtime] telnet),
writes every byte the terminal prints to DIR/term2.log, and types every byte written into the
fifo DIR/term2.fifo. Telnet option requests are all refused (WONT/DONT), so the line stays plain
bytes. Started and stopped by lane2-lib.sh (lane2_term2_start / lane2_term2_stop); its PID goes
to DIR/term2.pid. Ends when the connection closes.
"""
import os
import select
import socket
import sys
import time

IAC, DONT, DO, WONT, WILL, SB, SE = 255, 254, 253, 252, 251, 250, 240


def main():
    port, d = int(sys.argv[1]), sys.argv[2]
    fifo = os.path.join(d, "term2.fifo")
    log = open(os.path.join(d, "term2.log"), "ab", buffering=0)
    s = None
    for _ in range(100):
        try:
            s = socket.create_connection(("127.0.0.1", port), timeout=2)
            break
        except OSError:
            time.sleep(0.2)
    if s is None:
        sys.stderr.write("lane2-term2: no telnet server on port %d\n" % port)
        return 2
    s.setblocking(False)
    # O_RDWR: the fifo never reads end of file when a writer goes away
    fd = os.open(fifo, os.O_RDWR | os.O_NONBLOCK)
    state = 0  # 0 data, 1 after IAC, 2 after IAC+verb, 3 in SB, 4 in SB after IAC
    verb = 0
    while True:
        r, _, _ = select.select([s, fd], [], [], 1.0)
        if fd in r:
            data = os.read(fd, 4096)
            if data:
                s.sendall(data)
        if s in r:
            try:
                data = s.recv(4096)
            except BlockingIOError:
                continue
            if not data:
                return 0
            out = bytearray()
            for c in data:
                if state == 0:
                    if c == IAC:
                        state = 1
                    else:
                        out.append(c)
                elif state == 1:
                    if c in (DO, DONT, WILL, WONT):
                        verb, state = c, 2
                    elif c == SB:
                        state = 3
                    elif c == IAC:
                        out.append(c)
                        state = 0
                    else:
                        state = 0
                elif state == 2:
                    if verb == DO:
                        s.sendall(bytes([IAC, WONT, c]))
                    elif verb == WILL:
                        s.sendall(bytes([IAC, DONT, c]))
                    state = 0
                elif state == 3:
                    if c == IAC:
                        state = 4
                elif state == 4:
                    state = 0 if c == SE else 3
            if out:
                log.write(bytes(out))


if __name__ == "__main__":
    sys.exit(main())
