# 2. The language: a very small C

Golem is written in C, but in a very small one: only what Golem's own compiler (`needle/compiler/`) understands, so that the laptop can build all of itself. The ordinary compiler (clang) has to accept the same text, because the published programs are made with it. So every line must please both.
Each "yes" and "no" here was tried with Golem's compiler on 25 December 2026 (`test/lang.py` does it again).

## The smallest whole program

```c
typedef unsigned long long u64;
typedef unsigned char u8;

// twice: a number, two times.
u64 twice(u64 a) { return a * 2; }

// efi_main: here every program begins.
u64 efi_main(u64 handle, u64 table)
{
    u64 a = twice(21);
    if (a == 42) return 0;
    return 1;
}
```

## What there is

| | How it looks |
|---|---|
| **two kinds of values** | `u64`: a whole number from 0 up, 64 bits. Also a place in memory. `u8`: one byte, 0 to 255, or a letter |
| **places** | `u8 *t` (letters), `u64 *q` (numbers). `t[3]`, `*t`, `&a`, `t + 1`. `(u64)t` makes a number of a place, `(u8 *)a` a place of a number |
| **a function without an answer** | `void name(...)` |
| **a function of the firmware** | `firmware_function go = (firmware_function)place;`, and then `go(...)` always gets ten things |
| **rows (arrays)** | `u8 t[200];` with a plain number, or one from an `enum`: `[ROWS * 2]`. One size only, no `[2][3]` |
| **rows with values** | only outside of functions: `u8 kinds[3] = { 1, 2, 3 };`. The size must stand there |
| **names for numbers** | `enum { ROWS = 40, WIDE = 100 };`. Each one gets its number written down |
| **numbers** | `42`, `0xff`, `'a'`, `'\n'`. Not `0b11`, not `010`, not `5u` |
| **texts** | `(u8 *)"golem\\log.txt"`. A 0 stands behind the last letter. `\n`, `\t`, `\r`, `\b`, `\0`, `\x41` |
| **sums** | `+ - * / %`, `<< >> & \| ^`, `== != < > <= >=`, `&& \|\| !`. A comparison gives 1 or 0 |
| **giving a value** | `a = 1;`, `a = b = 0;`, `a++;`, `a--;` |
| **steps** | `if`, `else`, `else if`, `while`, `for (u64 i = 0; i < n; i++)`, `break`, `continue`, `return` |
| **notes** | `// ...` only |

## What there isn't, and what we do instead

| Not there | Instead |
|---|---|
| numbers below 0 | 0 - 1 is the biggest number there is (all 64 bits on). `if (a >> 63)` asks whether something went below 0. Dividing such a one needs `part()` |
| `struct` | a piece of memory, and a name for each distance: `enum { S_AT = 104 }; get64(s + S_AT)`. Also `get16`, `get32`, `put16`, `put32`, `put64` |
| `?:` | `u64 x = 2; if (b) x = 1;` |
| `switch` | one `if` below the other, each with a `return` |
| `+=`, `-=` | `a = a + 1;` |
| `~a` | `a ^ 0xffffffffffffffff` |
| `do`, `goto` | `while (1) { ... if (done) break; }` |
| `int`, `char`, `float`, `u32`, `const`, `static`, `sizeof` | `u64` and `u8`. Halves are counted in small pieces: 65536 is 1 (`spider/maths.c`) |
| `#define`, macros | `enum`, or a small function |
| `t[i]++` | `t[i] = t[i] + 1;` |
| a row with values inside a function | outside of it, or one after the other |
| `f(void)` | `f()` |
| `/* ... */` | `// ...` |
| libraries (`printf`, `malloc`) | `golem/tools.c`: `take` and `give` for memory, `copy`, `fill`, `add`, `add_number`, `length`, `same`, `starts`; `golem/screen.c`: `show`, `show_line`, `show_number` |

## What it's strict about

- **A number that may not fit into a byte** needs `(u8)` in front: `t[0] = (u8)a;`. Nothing is cut off silently.
- **A function must get exactly as many things** as it has names for.
- **Everything is used only below the place where it's made.** If that can't be, its first line stands above, with a note: `void show_page(); // further down: golem/screen.c`.
- **A name can't be used twice** outside of functions. Inside a function a variable may have the name of a shared one, and then hides it.
- **Clang adds its own:** a variable that nobody uses is a mistake.

## What it's not strict about, so look out

- Going outside of a row (`t[200]` of 200) is noticed by nobody. It writes over what lies behind it.
- `a - b` with b bigger than a gives a huge number, and no warning.
- A fresh variable without a value holds anything.
- `u64 *q = p;` with another kind of place: Golem's compiler takes it, clang refuses it.

## Asking the firmware

`ask(table, distance, a, b, c, d, e, f)` calls the firmware (UEFI). 0 means: it went well. The distances are the ones of the UEFI handbook.
Orders that C can't say (the clock of the processor, a port) are written as bytes into memory that may be run, and called like a `firmware_function`.

## Shared by everybody

A list like `golem.c` puts all its scripts into one text. So every variable outside of a function can be seen by all scripts below it, and there's nothing private. That's why names begin with their script's own word: `wf_`, `keys_`, `menu_`.

## How it's written

4 spaces for each level, lines of at most 130 letters, a note above every piece: `// name: what it does, and why`. `python3 builder/tidy.py` breaks lines that are too wide. It never changes the program: all seven come out the same to the last byte.
Names are whole words that say what something is. A name ends with `_` only if the word is taken already.
