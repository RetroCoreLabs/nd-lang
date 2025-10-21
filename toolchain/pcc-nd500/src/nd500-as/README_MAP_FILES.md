# Map File Generation

The ND-500 assembler supports generating map files that show the mapping between source code line numbers and memory addresses.

## Usage

```bash
nd500-as -am -o output.o input.s
```

This will generate two files:
- `output.o` - The assembled object file
- `output.map` - The map file

## Map File Format

Map files are plain text files with the following format:

```
; Map file for output.o
; Format: filename:line -> address (octal)
;
input.s:1 -> 000000
input.s:2 -> 000000
input.s:3 -> 000003
input.s:4 -> 000005
```

Each line shows:
- **filename:line** - Source file and line number
- **address** - Memory address in octal where that line's code/data is located

## Features

- Works across multiple segments (text, data, bss)
- Addresses are shown in octal (base-8)
- Includes all source lines, even comments and directives
- Segment switches are tracked correctly
- No performance impact when flag is not used

## Example

```bash
# Create a simple assembly file
cat > hello.s << 'ENDFILE'
.text
_start:
    ret
ENDFILE

# Assemble with map file generation
nd500-as -am -o hello.o hello.s

# View the map file
cat hello.map
```

Output:
```
; Map file for hello.o
; Format: filename:line -> address (octal)
;
hello.s:1 -> 000000
hello.s:2 -> 000000
hello.s:3 -> 000001
```

## Use Cases

- Debugging: Correlate runtime addresses with source code
- Performance analysis: Identify code layout and spacing
- Linker map generation: Input for creating complete program maps
- Documentation: Generate memory layout documentation

## Implementation Notes

- Map files are created during Pass 2 of assembly
- Source line information is preserved in intermediate files
- The `-am` flag sets the `mapflag` variable which triggers source line flushing
- Map entries are written as 'S' tokens are processed
