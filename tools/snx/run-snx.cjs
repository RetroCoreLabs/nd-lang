// run-snx.cjs - a stand-in host for a .snx module (docs/snx-format.md), for the tests of
// nd-lang only. The real host is sintranx (its engine snxwasm), which serves every monitor
// call with ndmonlib. This one serves two calls and stops by name on any other:
//   0B  the end of the program;
//   2B  OutByte to device 1: the byte goes to standard output.
//
//   node tools/snx/run-snx.cjs PROGRAM.wasm
//
// The module is given ONLY the door snx.mon_call. A module that imports anything else
// (a WASI call, say) cannot be started, and the run fails saying so: that is the check
// that a .snx module imports nothing but the door.
//
// The door: mon_call(number, base, block) -> result. `base` is where PLANC address 0 lies
// in the module's memory; `block` is the PLANC address of the ND-500 CALL block: a 32-bit
// count, then that many 32-bit operand addresses, all big-endian (ND-500 byte order).
// Result 0 is K clear; above 0 is K set with that value as the error code. Below 0 the
// host stops the program by name itself (-1 call unknown, -2 outside memory, -3 not built;
// owner 2026-12-04); this stand-in does that by throwing, which ends the run.
"use strict";
const fs = require("fs");

const file = process.argv[2];
if (!file) {
    process.stderr.write("usage: node run-snx.cjs PROGRAM.wasm\n");
    process.exit(2);
}
const wasm = new WebAssembly.Module(fs.readFileSync(file));
let memory = null;
const out = [];

class End extends Error {}

function word(address) {
    return new DataView(memory.buffer).getUint32(address, false);
}

function monCall(number, base, block) {
    if (number === 0) {
        throw new End();
    }
    const count = word(base + block);
    const operand = [];
    for (let i = 0; i < count; i++) {
        operand.push(word(base + block + 4 + 4 * i));
    }
    if (number === 2) {
        // OutByte(device, byte), both 32-bit INTEGER operands; the byte is the low byte.
        // Device 1 (the program's own terminal) only: what another device does is
        // SINTRAN's business (ndmonlib in sintranx), not this stand-in's.
        const device = word(base + operand[0]);
        if (device !== 1) {
            throw new Error("monitor call 2B to device " + device + ": only device 1 is served by this stand-in");
        }
        out.push(word(base + operand[1]) & 0xff);
        return 0;
    }
    throw new Error("monitor call " + number.toString(8) + "B: not served by this stand-in");
}

let instance;
try {
    instance = new WebAssembly.Instance(wasm, { snx: { mon_call: monCall } });
} catch (e) {
    const wanted = WebAssembly.Module.imports(wasm)
        .map((i) => i.wasm + "." + i.name)
        .join(", ");
    process.stderr.write("run-snx: the wasm imports more than the door: " + wanted + "\n");
    process.exit(1);
}
memory = instance.exports.memory;
let status = 0;
try {
    instance.exports._start();
    process.stderr.write("run-snx: _start came back without monitor call 0\n");
    status = 1;
} catch (e) {
    if (!(e instanceof End)) {
        process.stdout.write(Buffer.from(out));
        process.stderr.write("run-snx: " + e.message + "\n");
        process.exit(1);
    }
}
process.stdout.write(Buffer.from(out));
process.exit(status);
