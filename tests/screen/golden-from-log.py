#!/usr/bin/env python3
"""golden-from-log.py LOG OUT [IN] - cut the terminal bytes of one program run out of a sintranx
monitor-call log (sintranx --mon-log), for the screen library's gate (tests/screen/gate.sh).

OUT gets every byte the program sent to its terminal, in order: the text of each MON 504B
OutputString (the last 'read' of the call: either 'N bytes: ...' or one value) and the byte of
each MON 2B OutByte (its second 'read'). IN, when named, gets every byte the program was given by
MON 503B InputString: the one-byte 'write ADDR: NNNB' lines (the byte as the terminal delivered
it, parity bit included). Every such call is taken: in these probes they all go to the program's
own terminal (the real VTM names it by its terminal number, 44B in sintranx, not by device 1),
and the real VTM reads the table file with MON 144B DeviceFunction, not with these calls.
"""
import re
import sys


def blocks(text):
    return re.split(r'\n(?=#\d+ )', text)


def main():
    text = open(sys.argv[1], 'rb').read().decode('latin1')
    out = bytearray()
    inp = bytearray()
    for blk in blocks(text):
        head = blk.split('\n', 1)[0]
        if ' MON 504B ' in head:
            reads = re.findall(r'\n  read .*?(?=\n  [a-z]|\Z)', blk, re.S)
            last = reads[-1]
            m = re.search(r'bytes: (.*?)(?:"|$)', last, re.S)
            vals = re.findall(r'([0-7]+)B', m.group(1) if m else last.split(':', 1)[1].split('"')[0])
            out += bytes(int(v, 8) & 255 for v in vals)
        elif ' MON 2B ' in head:
            vals = re.findall(r'\n  read\s+\S+: ([0-7]+)B', blk)
            if len(vals) < 2:
                # a .snx program's log reads both arguments in one line: "a..b, 2 words: DEV BYTE"
                m = re.search(r'\n  read\s+\S+, 2 words: ([0-7]+)B ([0-7]+)B', blk)
                vals = [m.group(1), m.group(2)]
            out.append(int(vals[1], 8) & 255)
        elif ' MON 511B ' in head:
            # DeviceInputOutput: the real ND-500 VTM reads with it while a VTDBUF buffer is on, the
            # buffered bytes as its output part (BUGS.md P42): the first read is the device and the
            # output count, the bytes are the read at the call's third argument (one value, or
            # 'N bytes: ...'). Its input byte is cut as for MON 503B. Only the try that returned ok
            # is taken (a waiting try is made again).
            if '\n  return ok' in blk:
                reads = re.findall(r'\n  read .*?(?=\n  [a-z]|\Z)', blk, re.S)
                cnt = re.search(r'2 words: [0-7]+B ([0-7]+)B', reads[0])
                arg3 = re.search(r'\n  in\s+\d+ arguments at \S+ \S+ (\S+)', blk).group(1)
                at = [r for r in reads if r.split()[1].startswith(arg3)]
                if cnt and int(cnt.group(1), 8) > 0 and at:
                    data = at[0]
                    m = re.search(r'bytes: (.*?)(?:"|$)', data, re.S)
                    vals = re.findall(r'([0-7]+)B', m.group(1) if m else data.split(':', 1)[1].split('"')[0])
                    out += bytes(int(v, 8) & 255 for v in vals)
                for v in re.findall(r'\n  write\s+\S+: ([0-7]{1,3})B\s*(?:\n|$)', blk):
                    inp.append(int(v, 8) & 255)
        elif ' MON 503B ' in head:
            for v in re.findall(r'\n  write\s+\S+: ([0-7]{1,3})B\s*(?:\n|$)', blk):
                inp.append(int(v, 8) & 255)
    open(sys.argv[2], 'wb').write(out)
    if len(sys.argv) > 3:
        open(sys.argv[3], 'wb').write(inp)


if __name__ == '__main__':
    main()
