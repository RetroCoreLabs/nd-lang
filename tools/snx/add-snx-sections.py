#!/usr/bin/env python3
"""add-snx-sections.py - put the sintranx custom sections into a .snx module.

    python3 tools/snx/add-snx-sections.py MODULE.wasm PROGRAM LANGUAGE COMPILER

Writes, right after the 8-byte WebAssembly header (owner 2026-12-04: every sintranx part is a
custom section snx.<name> placed right after the file header):

    snx.version  format_version:u32                 the value 1
    snx.name     program:name language:name compiler:name

The layouts are the ones in "Section layouts" of src/docs/snx-format.md in the snxwasm
repository: a u32 is unsigned LEB128, a name is a u32 byte length and then UTF-8 bytes, and a
section's payload ends exactly after its last field. A custom section is id 0, then the u32
size of the rest, then the section name as a name, then the payload.

The module is changed in place. A module that already holds a section of one of these names
is refused, so a build never writes two of them.
"""
import sys

FORMAT_VERSION = 1
MAGIC = b"\0asm\x01\0\0\0"


def leb(value):
    """Unsigned LEB128 of value."""
    out = bytearray()
    while True:
        byte = value & 0x7F
        value >>= 7
        if value:
            out.append(byte | 0x80)
        else:
            out.append(byte)
            return bytes(out)


def name(text):
    raw = text.encode("utf-8")
    return leb(len(raw)) + raw


def custom(section_name, payload):
    body = name(section_name) + payload
    return b"\0" + leb(len(body)) + body


def read_leb(data, at):
    value = 0
    shift = 0
    while True:
        byte = data[at]
        at += 1
        value |= (byte & 0x7F) << shift
        shift += 7
        if not byte & 0x80:
            return value, at


def custom_names(data):
    """The names of the custom sections already in the module."""
    names = []
    at = len(MAGIC)
    while at < len(data):
        section_id = data[at]
        size, body = read_leb(data, at + 1)
        if section_id == 0:
            length, text = read_leb(data, body)
            names.append(data[text:text + length].decode("utf-8", "replace"))
        at = body + size
    return names


def main():
    if len(sys.argv) != 5:
        sys.stderr.write("usage: add-snx-sections.py MODULE.wasm PROGRAM LANGUAGE COMPILER\n")
        return 2
    path, program, language, compiler = sys.argv[1:]
    with open(path, "rb") as f:
        data = f.read()
    if data[:len(MAGIC)] != MAGIC:
        sys.stderr.write("add-snx-sections: %s is not a WebAssembly module (version 1)\n" % path)
        return 1
    present = custom_names(data)
    for wanted in ("snx.version", "snx.name"):
        if wanted in present:
            sys.stderr.write("add-snx-sections: %s already has a section %s\n" % (path, wanted))
            return 1
    sections = custom("snx.version", leb(FORMAT_VERSION)) + custom(
        "snx.name", name(program) + name(language) + name(compiler))
    with open(path, "wb") as f:
        f.write(data[:len(MAGIC)] + sections + data[len(MAGIC):])
    return 0


if __name__ == "__main__":
    sys.exit(main())
