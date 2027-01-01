# 16. The compiler

The compiler (`needle/compiler/`) reads the text once, from top to bottom, and writes the processor's orders at once. Jumps forward are left open and filled in later. There's no optimizing. It checks more than C does: a number that doesn't fit a byte needs `(u8)`, and nothing is left out silently.
`test/compiler.py` proves it: Golem builds Golem, that one builds itself again, and both are the same to the last byte.

**The steps:** `words.c` cuts the text into words and knows what each name means. `orders.c` has the processor's orders as text (`order("4889c1")`). `sums.c` works out sums: a value is described by where it is (a number itself, near on the stack, far in shared memory, in `rax`), and only fetched when it must be. `lines.c` has `if`, `while`, `for`, `return`. `outer.c` has functions, shared variables and `enum`, fills the gaps, and writes the file with its three parts: orders, data, empty room. `build.c` is the command.

**Kept in mind for each function:** its variables lie on the stack, 8 bytes each, or as many as an array needs. A call gives up to 4 values in boxes and the rest on the stack, as the firmware wants it.
**If it says no,** `wrong` keeps the first mistake: line, word, reason. `find_line` turns the line of the long text into a script and a line in it.

**Every script has to say what it's for** in its first line, or `build` refuses (`all_say`, `needle/compiler/build.c`). The guide shows that line.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `needle/compiler/build.c, lines.c, orders.c, outer.c, sums.c, words.c` | Every program that is built on the laptop, extensions too. A wrong order isn't seen until it runs | `test/compiler.py`: Golem builds Golem, that one builds itself, both are the same; then thousands of random sums against clang |
| `needle/compiler/build.c` | `build`, and what happens to the program before | `test/quick.py`; `build needle`, `lantern`, `eye`, `spider`, `mantle` and `golem`, one after the other, after an update (a script that no update brings shows there) |
