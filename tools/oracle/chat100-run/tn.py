#!/usr/bin/env python3
"""tn.py PORT LOGFILE STEP...

One telnet session to my own nd100x, driven by steps, everything received written to LOGFILE.
  S:text    send text; the two characters backslash-r mean CR, backslash-e mean ESC
  W:secs    read for that many seconds
  U:secs:re read until the bytes received in this step match the regular expression, or secs
"""
import re
import socket
import sys
import time

IAC, DONT, DO, WONT, WILL, SB, SE = 255, 254, 253, 252, 251, 250, 240


def strip_telnet(sock, data):
    out = bytearray()
    i = 0
    while i < len(data):
        b = data[i]
        if b == IAC and i + 1 < len(data):
            c = data[i + 1]
            if c in (DO, DONT, WILL, WONT) and i + 2 < len(data):
                opt = data[i + 2]
                if c == DO:
                    # we will echo nothing and do nothing but suppress go-ahead
                    sock.sendall(bytes([IAC, WILL if opt == 3 else WONT, opt]))
                elif c == WILL:
                    sock.sendall(bytes([IAC, DO if opt in (1, 3) else DONT, opt]))
                i += 3
                continue
            if c == SB:
                j = data.find(bytes([IAC, SE]), i)
                i = len(data) if j < 0 else j + 2
                continue
            if c == IAC:
                out.append(255)
            i += 2
            continue
        out.append(b)
        i += 1
    return bytes(out)


def read_for(sock, log, secs, pattern=None):
    end = time.time() + secs
    got = bytearray()
    while time.time() < end:
        sock.settimeout(0.3)
        try:
            data = sock.recv(65536)
        except socket.timeout:
            data = b""
        except OSError:
            break
        if data:
            clean = strip_telnet(sock, data)
            got += clean
            log.write(clean)
            log.flush()
            if pattern is not None and re.search(pattern, bytes(got)):
                # let the screen stand still for a moment
                end = min(end, time.time() + 1.0)
                pattern = None
    return bytes(got)


def main():
    port = int(sys.argv[1])
    sock = socket.create_connection(("127.0.0.1", port), timeout=10)
    with open(sys.argv[2], "ab") as log:
        for step in sys.argv[3:]:
            kind, _, rest = step.partition(":")
            log.write(("\n[step %s]\n" % step.replace("\x1b", "ESC")).encode())
            if kind == "S":
                text = rest.replace("\\r", "\r").replace("\\e", "\x1b")
                sock.sendall(text.encode("latin-1"))
            elif kind == "W":
                read_for(sock, log, float(rest))
            elif kind == "U":
                secs, _, pat = rest.partition(":")
                read_for(sock, log, float(secs), pat.encode())
            elif kind == "A":
                # A:secs:re:text - read as U; if the expression was seen, send text
                secs, _, tail = rest.partition(":")
                pat, _, text = tail.partition(":")
                got = read_for(sock, log, float(secs), pat.encode())
                if re.search(pat.encode(), got):
                    sock.sendall(text.replace("\\r", "\r").encode("latin-1"))
                    log.write(b"\n[asked, answered]\n")
    sock.close()


if __name__ == "__main__":
    main()
