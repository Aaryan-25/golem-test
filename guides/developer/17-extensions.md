# 17. Extensions

A small program of its own. Needle builds it when it's switched on. Its first lines say everything about it:

```c
// stars: puts stars into the text
// touches: text
// key: put = Ctrl+T  Put stars here
// setting: many = 4 [1..9]  How many
// info: Any words for its page.
void touch(u64 when, u64 what)
{
    if (when == WHEN_ACTION && what == 1) change_text(at, 0, (u8 *)"****", setting_number((u8 *)"many"));
}
```

- These first lines are read one by one. **Never fold them**, `tidy.py` knows that.
- The moments and everything it may call stand at the top of `needle/extend.c`.
- One that comes along with Needle lies in `needle/own/` and in the list `needle.c`, and its group in `needle/menu/groups.c`. On the laptop it's copied to `extensions\`. If he changed his copy, an update leaves it alone.
- `// scripts:` names scripts of ours that it's built with. Those may have such a line too, and bring along what stands in it. `needle/extend.c`, which every extension gets, names the five from `golem/` in this way. The compiler and Eye both read this line (`uses_line`, `golem/code/scripts.c`). If one of the scripts moves to another file, copies on the laptop can't be built any more, unless it's moved with Eye (chapter 18).

**How one is called.** `live_begin` loads every extension that is on and stays. For each moment (`live_moment`, `turns.c`): first all "before", then the one that does it "instead", or Needle itself, then all "after". Afterwards `live_call` compares: did it touch something it hadn't named? Then that is put back, and he's told.
**One that hangs:** a timer of the firmware's looks every 2 seconds whether the call has come back (`live_watch`). After the fifth time the text goes into `mine\`, the PC restarts, and it's off.
**Clashes** (`moments.c`): two with the same key, two that do the same thing "instead". It asks, and never decides by itself.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `needle/extend.c` | Every extension, his own too. New things go to the end; numbers of moments never change | Build all: menu, EXTENSIONS, MINE, Check all |
| `needle/extensions/keys.c, heads.c, moments.c` | Reading the first lines. If one isn't understood, the extension does less than it says | `test/menu.py` |
| `needle/extensions/build.c, run.c, switch.c, given.c` | Switching on and off, updates of the ones that come along, never writing over his (E4) | Change one by hand, then update: is his still there? |
| `needle/extensions/live.c, turns.c, try.c` | An extension that freezes the PC and takes his text along (E5) | `test/menu.py`: "one that hangs" |
| `needle/own/again.c, autosave.c, beside.c, bigspider.c, brackets.c, builder.c, colours.c, compare.c, count.c, crt.c, find.c, fold.c, functions.c, goto.c, indent.c, line.c, lines.c, live.c, numbers.c, pairs.c, redo.c, reopen.c, replace.c, save.c, search.c, select.c, start.c, sums.c, texts.c, tidy.c, todo.c, tree.c, undo.c, versions.c, view.c, words.c, wrap.c, writing.c` | That one extension. Its keys and settings stand in the user's guide, chapter 8 | A text, its key, undo |
