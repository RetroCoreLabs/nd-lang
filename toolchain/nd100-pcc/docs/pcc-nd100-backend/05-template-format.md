# How to Read Template Assembly Strings

---
[< Template Reference](04-templates.md) | [Index](index.md) | [Zzzcode Reference >](06-zzzcodes.md)
---

Template strings in `table.c` contain a mix of literal assembly text and
special codes that PCC's `expand()` function (in `mip/match.c`) interprets at
code generation time.

## Key Insight

ND-100 assembly mnemonics are **always lowercase** (`lda`, `sta`, `copy`, `skp`).
Special codes are **uppercase** single letters. This means there is zero
ambiguity in template strings.

## Special Code Reference

| Code | Function | Description |
|------|----------|-------------|
| `AL` | `adrput(left)` | Emit address of left operand (e.g., `,b -2` or `i [.word _foo]`) |
| `AR` | `adrput(right)` | Emit address of right operand |
| `A1` | `adrput(resc[0])` | Emit address of escape register 1 |
| `A2` | `adrput(resc[1])` | Emit address of escape register 2 |
| `A3` | `adrput(resc[2])` | Emit address of escape register 3 |
| `CL` | `conput(left)` | Emit constant value of left operand |
| `CR` | `conput(right)` | Emit constant value of right operand |
| `UL` | `upput(left)` | Emit upper word address of left operand |
| `UR` | `upput(right)` | Emit upper word address of right operand |
| `ZX` | `zzzcode(p,'X')` | Call zzzcode with letter X (see [Zzzcode Reference](06-zzzcodes.md)) |
| `F` | (FOREFF) | Delete this line if computing for effects only |
| `\n` | newline | End of assembly line |
| `\t` | tab | Field separator in assembly |

## The getlr() Selectors

The letter after `A`, `C`, or `U` selects which operand:

| Selector | Meaning |
|----------|---------|
| `L` | Left child of current node |
| `R` | Right child of current node |
| `1` | Escape register 1 (RESC1) |
| `2` | Escape register 2 (RESC2) |
| `3` | Escape register 3 (RESC3) |
| `D` | Current node itself |

## Worked Example

Template string: `"Zf\tldZA UL\t\t# (u)long mem -> int\n"`

| Part | Type | Output |
|------|------|--------|
| `Zf` | zzzcode | Fix OREG base: copy A/T to X |
| `\t` | literal | Tab character |
| `ld` | literal | "ld" |
| `ZA` | zzzcode | Register name suffix (a/t/x) |
| ` ` | literal | Space |
| `UL` | upput | Upper word address of left operand |
| `\t\t` | literal | Two tabs |
| `# ...` | literal | Assembly comment |
| `\n` | literal | Newline |

If left operand is at B-2 (a long), this might produce:
```
	lda ,b -2		# (u)long mem -> int
```

---
[< Template Reference](04-templates.md) | [Index](index.md) | [Zzzcode Reference >](06-zzzcodes.md)
