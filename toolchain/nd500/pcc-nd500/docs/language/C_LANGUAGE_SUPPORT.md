# C Language Support: K&R C vs ANSI C

## Overview

PCC-ND500 is a **pure K&R C (1978) compiler** that predates the ANSI C standard (1989). It was developed between 1985-1988, before ANSI C was finalized, and strictly adheres to the C language as described in Kernighan & Ritchie's first edition of "The C Programming Language" (1978).

This document lists which C language features the compiler accepts, with the source lines that show it.

## Complete Feature Comparison Table

| Feature | K&R C (1978) | ANSI C (1989) | PCC-ND500 Support | Evidence |
|---------|--------------|---------------|-------------------|----------|
| **Function Prototypes** | No | Yes | **NO** | `src/compiler/cc1/cgram.y:370-380` - Error message "arg list in declaration" when parameters appear in function declarations. Only old-style K&R declarations supported. |
| **const Qualifier** | No | Yes | **NO** | `src/compiler/cc1/scan.c:1004-1038` - No `const` keyword in reserved word table `lxrdope[]`. |
| **volatile Qualifier** | No | Yes | **NO** | `src/compiler/cc1/scan.c:1004-1038` - No `volatile` keyword in reserved word table. |
| **void Type** | No | Yes | **PARTIAL** | `src/compiler/common/manifest.h:200` - `#define TVOID FTN` (function returning UNDEF). `src/compiler/cc1/scan.c:1035` - `void` keyword exists. `src/compiler/cc1/cgram.y:591` - Check for `TVOID` in return statements. **BUT**: No generic `void*` pointer support. |
| **void *** | No (no void) | Yes | **LIMITED** | `void` keyword exists and functions can return void. However, generic `void*` pointers (ANSI C's universal pointer type) are not explicitly supported in templates. Pointers work as `PTR` type modifier. |
| **Old-Style Function Declarations** | Yes | Deprecated | **YES** (only style) | `src/compiler/cc1/cgram.y:171-175` - `arg_dcl_list` grammar rule. `src/compiler/cc1/cgram.y:396-400` - `name_list` rule for parameter names. `src/compiler/cc1/pftn.c:388-417` - `dclargs()` function processes old-style parameter declarations. `src/compiler/cc1/pftn.c:615-639` - `ftnarg()` marks parameters as `FARG` type. |
| **Function Definition Syntax** | `int f(a,b) int a,b; { }` | `int f(int a, int b) { }` | **K&R Only** | Old-style only: function name followed by parameter list, then separate parameter declarations before function body. |
| **signed Keyword** | No (implicit) | Yes | **NO** | `src/compiler/cc1/scan.c` - No `signed` keyword. `unsigned` exists without corresponding `signed`. |
| **inline Functions** | No | No (C99 feature) | **NO** | No `inline` keyword in `src/compiler/cc1/scan.c`. Not part of ANSI C89 spec anyway. |
| **Preprocessor inline via macros** | Yes (#define) | Yes (#define) | **YES** | `src/compiler/preprocessor/cpp.c` - Full preprocessor with `#define` macro support. Standard K&R C practice. |
| **Struct Assignment** | Yes | Yes | **YES** | `src/compiler/common/manifest.h:164-166` - STASG, STARG, STCALL operators defined. `src/compiler/cc2/table.c:107,366,372,378,385,927` - STASG templates for structure assignment code generation. |
| **Struct Passing/Returning** | Yes | Yes | **YES** | STARG (struct argument), STCALL (struct-returning call) operators support passing/returning structs by value. |
| **enum Type** | Yes | Yes | **YES** | `src/compiler/cc1/scan.c:1017` - `enum` keyword. `src/compiler/common/manifest.h:211` - ENUMTY type. `src/compiler/cc1/cgram.y:253-266` - enum grammar rules. `src/compiler/common/macdefs.h:98` - `ENUMSIZE(high,low)` is `INT`, so every enum is an int (used in `src/compiler/cc1/pftn.c:564-576`). |
| **Long Double** | No | Yes | **NO** | Only FLOAT and DOUBLE types in `src/compiler/common/manifest.h:207-208`. No long double. |
| **String Literal Concatenation** | No | Yes | **NO** | Not evident in scanner. |
| **Wide Characters (wchar_t)** | No | Yes | **NO** | No wide character support. |
| **Function Pointers** | Yes | Yes | **YES** | FTN type modifier combines with PTR: `INCREF(FTN)` creates function pointer. |
| **Trigraphs** | No | Yes | **NO** | Not in preprocessor. |

## Detailed Analysis

### 1. Function Prototypes (NOT SUPPORTED)

**Status**: **Actively Rejected**

The compiler explicitly rejects ANSI C function prototypes with an error message.

**Evidence**:
- `src/compiler/cc1/cgram.y:370`: `{if(paramno)uerror("arg list in declaration");}`
- `src/compiler/cc1/cgram.y:380`: `|  name_lp {if(paramno)uerror("arg list in declaration");} RP`

**What Works**:
```c
/* OK: K&R style - function declaration without parameters */
int add();

/* OK: K&R style - function definition */
int add(a, b)
int a, b;
{
    return a + b;
}
```

**What Doesn't Work**:
```c
/* NO: ANSI C style - ERROR: "arg list in declaration" */
int add(int a, int b);

/* NO: ANSI C style definition */
int add(int a, int b)
{
    return a + b;
}
```

### 2. const and volatile Qualifiers (NOT SUPPORTED)

**Status**: **Not Recognized**

These keywords were introduced in ANSI C and are not present in the compiler's keyword table.

**Evidence**:
- `src/compiler/cc1/scan.c:1004-1038` - Reserved word table `lxrdope[]` contains no `const` or `volatile` entries

**What Works**:
```c
/* OK: K&R style - no qualifiers */
int x = 10;
char *ptr = "string";
```

**What Doesn't Work**:
```c
/* NO: const not recognized */
const int MAX = 100;

/* NO: volatile not recognized */
volatile int flag;

/* NO: const pointers */
const char *s = "hello";
```

**Workaround**: Use preprocessor macros for constants:
```c
/* OK: Use #define for constants */
#define MAX 100
```

### 3. void Type (PARTIALLY SUPPORTED)

**Status**: **Limited Support**

The `void` keyword exists and can be used for functions that return no value, but generic `void*` pointers are not fully supported.

**Evidence**:
- `src/compiler/common/manifest.h:200`: `#define TVOID FTN` - void defined as function returning UNDEF
- `src/compiler/cc1/scan.c:1035`: `"void", AR_TY, UNDEF, /* 29, tymerge adds FTN */`
- `src/compiler/cc1/cgram.y:591`: Check for `temp->in.type == TVOID` in return statements
- `src/compiler/common/messages.c:135-137`: Error messages for void functions

**What Works**:
```c
/* OK: void functions */
void print_message()
{
    printf("Hello\n");
}

/* OK: void function return checking */
void foo()
{
    return;  /* OK */
}
```

**What Doesn't Work Fully**:
```c
/* LIMITED: void* may not work as generic pointer */
void *generic_ptr;  /* Keyword exists but template support unclear */

/* NO: Cannot return value from void function */
void bar()
{
    return 42;  /* ERROR: "void function %s cannot return value" */
}
```

### 4. Old-Style Function Declarations (SUPPORTED - Only Style)

**Status**: **Fully Supported** (This is the ONLY supported style)

K&R-style function declarations and definitions are the standard and only supported method.

**Evidence**:
- `src/compiler/cc1/cgram.y:171-175`: `function_body: arg_dcl_list compoundstmt` - Grammar rule for old-style functions
- `src/compiler/cc1/cgram.y:396-400`: `name_list` rule for parameter name lists
- `src/compiler/cc1/pftn.c:388-417`: `dclargs()` function processes parameter declarations
- `src/compiler/cc1/pftn.c:615-639`: `ftnarg()` marks parameters as `FARG` type

**Syntax**:
```c
/* OK: Function declaration - no parameter types */
int compute();
double calculate();

/* OK: Function definition - K&R style */
int compute(x, y, z)
int x, y;
double z;
{
    return x + y + (int)z;
}

/* OK: Function with no parameters */
int get_value()
{
    return 42;
}
```

**Workflow**:
1. Function name and parameter names listed: `int compute(x, y, z)`
2. Parameter types declared separately: `int x, y; double z;`
3. Function body: `{ ... }`

### 5. signed Keyword (NOT SUPPORTED)

**Status**: **Not Present**

The `signed` keyword was introduced in ANSI C. K&R C assumed signed by default.

**Evidence**:
- `src/compiler/cc1/scan.c:1004-1038` - No `signed` keyword in reserved word table
- `src/compiler/common/manifest.h:215`: `unsigned` exists without `signed` counterpart

**What Works**:
```c
/* OK: Types are signed by default */
int x;        /* signed int */
char c;       /* signed char (implementation-dependent) */
short s;      /* signed short */
long l;       /* signed long */

/* OK: unsigned keyword exists */
unsigned int u;
unsigned char uc;
```

**What Doesn't Work**:
```c
/* NO: signed keyword not recognized */
signed int x;
signed char c;
```

### 6. Struct Assignment (FULLY SUPPORTED)

**Status**: **Fully Supported**

Structure assignment, passing by value, and returning by value are all supported.

**Evidence**:
- `src/compiler/common/manifest.h:164`: `#define STASG 98` - Structure assignment operator
- `src/compiler/common/manifest.h:165`: `#define STARG 99` - Structure argument operator
- `src/compiler/common/manifest.h:166`: `#define STCALL 100` - Structure-returning call operator
- `src/compiler/cc2/table.c:107,366,372,378,385,927` - STASG templates for code generation

**What Works**:
```c
/* OK: Structure definition */
struct point {
    int x;
    int y;
};

/* OK: Structure assignment */
struct point p1, p2;
p1 = p2;

/* OK: Pass structure by value */
void print_point(p)
struct point p;
{
    printf("(%d, %d)\n", p.x, p.y);
}

/* OK: Return structure by value */
struct point make_point(x, y)
int x, y;
{
    struct point p;
    p.x = x;
    p.y = y;
    return p;
}

/* OK: Structure initialization */
struct point origin;
origin.x = 0;
origin.y = 0;
```

### 7. enum Type (FULLY SUPPORTED)

**Status**: **Fully Supported**

Enumeration types were part of K&R C and are fully supported.

**Evidence**:
- `src/compiler/cc1/scan.c:1017`: `"enum", AR_E, ENUM` - enum keyword
- `src/compiler/common/manifest.h:211`: `#define ENUMTY 10` - Enumeration type
- `src/compiler/cc1/cgram.y:253-266`: Grammar rules for enum declarations
- `src/compiler/common/macdefs.h:98`: `ENUMSIZE(high,low)` is `INT`, so every enum is an int; the value-range sizing in `src/compiler/cc1/pftn.c:569-573` is compiled out

**What Works**:
```c
/* OK: enum declaration */
enum color {
    RED,
    GREEN,
    BLUE
};

/* OK: enum with explicit values */
enum status {
    OK = 0,
    ERROR = -1,
    PENDING = 1
};

/* OK: enum variables */
enum color c;
c = RED;

/* OK: Anonymous enum (for constants) */
enum {
    BUFFER_SIZE = 1024,
    MAX_USERS = 100
};
```

### 8. Preprocessor Macros (FULLY SUPPORTED)

**Status**: **Fully Supported**

The preprocessor supports full K&R C macro functionality.

**Evidence**:
- `src/compiler/preprocessor/cpp.c` - Complete C preprocessor implementation
- `src/compiler/preprocessor/cpy.y` - Preprocessor grammar

**What Works**:
```c
/* OK: Object-like macros */
#define MAX 100
#define PI 3.14159

/* OK: Function-like macros */
#define SQUARE(x) ((x) * (x))
#define MAX(a,b) ((a) > (b) ? (a) : (b))

/* OK: Conditional compilation */
#ifdef DEBUG
#define TRACE 1
#else
#define TRACE 0
#endif

/* NO: variadic macros (C99). The preprocessor source
   (src/compiler/preprocessor/) has no __VA_ARGS__ handling. */

/* OK: Include files */
#include <stdio.h>
#include "local.h"

/* OK: Macro inline functions */
#define ABS(x) ((x) < 0 ? -(x) : (x))
```

### 9. Function Pointers (FULLY SUPPORTED)

**Status**: **Fully Supported**

Function pointers work as expected in K&R C.

**Evidence**:
- `src/compiler/common/manifest.h:229`: `#define FTN 040` - Function type modifier
- Type system combines PTR and FTN modifiers

**What Works**:
```c
/* OK: Function pointer declaration */
int (*func_ptr)();

/* OK: Function pointer assignment */
int add();
func_ptr = add;

/* OK: Function pointer call */
result = (*func_ptr)(1, 2);

/* OK: Function pointer as parameter */
void apply(f, x)
int (*f)();
int x;
{
    return (*f)(x);
}

/* OK: Array of function pointers */
int (*operations[10])();
```

## Summary of Support

### Fully Supported (K&R C Features)

1. **Old-style function declarations and definitions** (only supported style)
2. **Struct assignment, passing, and returning by value**
3. **enum types**
4. **Function pointers**
5. **Preprocessor macros** (#define, #include, #ifdef, etc.)
6. **Basic types**: char, short, int, long, float, double
7. **unsigned types**: unsigned char, unsigned short, unsigned int, unsigned long
8. **Pointers and arrays**
9. **typedef**
10. **Bitfields in structures**

### Partially Supported

1. **void type**: Functions can return void, but `void*` generic pointer support is limited

### Not Supported (ANSI C Features)

1. **Function prototypes** (actively rejected with error)
2. **const qualifier**
3. **volatile qualifier**
4. **signed keyword**
5. **inline keyword** (C99 anyway)
6. **Long double type**
7. **String literal concatenation**
8. **Wide characters (wchar_t)**
9. **Trigraphs**
10. **ANSI C function definition syntax**

## Code Examples

### Valid PCC-ND500 Code (K&R C Style)

```c
/* Example: Valid K&R C code for PCC-ND500 */

#include <stdio.h>

#define MAX_SIZE 100
#define MIN(a,b) ((a) < (b) ? (a) : (b))

/* Structure definition */
struct record {
    int id;
    char name[50];
    double value;
};

/* enum definition */
enum status {
    IDLE,
    RUNNING,
    STOPPED
};

/* Global variable */
struct record database[MAX_SIZE];
int record_count;

/* Function declaration - K&R style (no parameters) */
void init_database();
int add_record();
struct record *find_record();

/* Function definition - K&R style */
void init_database()
{
    int i;
    record_count = 0;
    for (i = 0; i < MAX_SIZE; i++) {
        database[i].id = -1;
    }
}

/* Function with parameters - K&R style */
int add_record(id, name, value)
int id;
char *name;
double value;
{
    struct record r;

    if (record_count >= MAX_SIZE)
        return -1;

    r.id = id;
    strcpy(r.name, name);
    r.value = value;

    database[record_count] = r;  /* struct assignment */
    record_count++;

    return 0;
}

/* Function returning pointer */
struct record *find_record(id)
int id;
{
    int i;
    for (i = 0; i < record_count; i++) {
        if (database[i].id == id)
            return &database[i];
    }
    return (struct record *)0;  /* NULL */
}

/* Function pointer usage */
int compare_records(r1, r2)
struct record *r1, *r2;
{
    return r1->id - r2->id;
}

void sort_database(cmp)
int (*cmp)();
{
    /* Sorting logic using function pointer */
}

/* Main function */
main()
{
    struct record *r;
    enum status s;

    init_database();
    add_record(1, "Alice", 100.0);
    add_record(2, "Bob", 200.0);

    r = find_record(1);
    if (r != (struct record *)0) {
        printf("Found: %s\n", r->name);
    }

    s = RUNNING;
    sort_database(compare_records);

    return 0;
}
```

### Invalid Code (ANSI C Features)

```c
/* Example: INVALID code - uses ANSI C features */

#include <stdio.h>

/* NO: ANSI C prototype - ERROR */
int add(int a, int b);

/* NO: const qualifier - ERROR */
const int MAX = 100;

/* NO: volatile qualifier - ERROR */
volatile int flag;

/* NO: signed keyword - ERROR */
signed char c;

/* NO: void* generic pointer - Limited support */
void *generic_pointer;

/* NO: ANSI C function definition - ERROR */
int add(int a, int b)
{
    return a + b;
}

/* NO: String concatenation - Not supported */
char *msg = "Hello, "
            "World!";

/* NO: long double - Not supported */
long double big_num;
```

## Migration Guide

### From ANSI C to K&R C (PCC-ND500)

If you have ANSI C code and need to compile it with PCC-ND500:

1. **Convert function prototypes to declarations**:
   ```c
   /* ANSI C */
   int func(int x, char *s);

   /* K&R C */
   int func();
   ```

2. **Convert function definitions**:
   ```c
   /* ANSI C */
   int func(int x, char *s) {
       return x + strlen(s);
   }

   /* K&R C */
   int func(x, s)
   int x;
   char *s;
   {
       return x + strlen(s);
   }
   ```

3. **Remove const and volatile**:
   ```c
   /* ANSI C */
   const int MAX = 100;
   volatile int flag;

   /* K&R C */
   #define MAX 100    /* Use #define for constants */
   int flag;          /* Remove volatile, add comments */
   ```

4. **Remove signed keyword**:
   ```c
   /* ANSI C */
   signed int x;

   /* K&R C */
   int x;  /* signed by default */
   ```

5. **Replace void* with specific pointer types**:
   ```c
   /* ANSI C */
   void *ptr;
   ptr = malloc(100);

   /* K&R C */
   char *ptr;  /* Use char* as generic pointer */
   ptr = (char *)malloc(100);
   ```

## Compiler Version Information

- **Development Period**: 1985-1988
- **Based On**: AT&T Portable C Compiler (PCC)
- **Developer**: ACE (Associated Computer Experts bv, Amsterdam)
- **Target**: Norsk Data ND-500
- **Language Standard**: K&R C (1978) - Predates ANSI C (1989)

## References

- **K&R C**: Kernighan, Brian W.; Ritchie, Dennis M. (1978). "The C Programming Language" (1st ed.)
- **ANSI C**: ANSI X3.159-1989 (1989). "Programming Language C"
- **Source Files**:
  - `src/compiler/cc1/cgram.y` - C grammar and parser
  - `src/compiler/cc1/scan.c` - Lexical scanner and keyword table
  - `src/compiler/common/manifest.h` - Type and operator definitions
  - `src/compiler/cc1/pftn.c` - Function and symbol table handling
  - `src/compiler/preprocessor/cpp.c` - Preprocessor

## Related Documentation

- [README.md](../../README.md) - Project overview and build instructions
- [Introduction.md](../../Introduction.md) - Compiler architecture
- [docs/architecture/ND500_REGISTERS.md](../architecture/ND500_REGISTERS.md) - Target registers

---

**Note**: This compiler is a historical artifact designed for K&R C. For modern C development, use GCC or Clang with appropriate C standard flags.
