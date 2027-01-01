# 19. Spider

A program of its own, and at the same time the spider in Lantern's alerts and in the extension `bigspider`. All of them use the same scripts, so a change here is seen in four programs.

**Everything about it is in one row of numbers,** `it`, so it can be put aside when the program closes for a moment. Numbers are counted in 65536ths (`ONE`), because the language has only whole ones.
**It walks by itself.** The body goes where it wants to be; a foot stays until it stands wrong, then steps to where it will be needed. Two teams of four legs take turns. Knees are worked out afterwards from foot and hip.
**It's drawn as a shape, and the shape is filled with letters** (`picture.c`): `shape_*` walks along the edge and notes the leftmost and rightmost place of each row, `letters_draw` chooses a letter for each cell by how much of it is covered.
The idea is from crimson-ascii-spider. Its licence stays in `spider.c` (MUST-STAY D3).

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `spider/maths.c, body.c, marks.c, shape.c, picture.c` | Four programs. `bigspider` names all of them, so none may move | `spider`, `alert hello`, `bigspider` |
| `spider/hunt.c` | How wild it is | `spider`, and run away |
| `spider/start.c` | Its own keys, and closing | Esc, and leave it alone for a minute |
