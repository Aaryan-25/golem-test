# plants.py FILE NAME: plants one fault into the packed Mantle (never into the scripts): a check is taken out, as somebody could forget it. night.sh lets the dice look for it: if they don't find it, the dice are blind, and "nothing found" is worth nothing. Without a NAME: the list.
import sys
P = {
    # a real fault of December 2026, put back (notes/seniors/2-disks.md, D1)
    "list": ("D1: a line of the disk chip's list across two pieces of the room's memory", [("u8 line[8]; if (!ram_out(at, line, 8)) { fine = 0; break; }", "if (at + 8 > room_size) { fine = 0; break; } u8 *line = (u8 *)ram(at);")]),
    # and four new ones, of the kind that is easily made. (Mantle asks nearly everything twice. With only one of the two checks gone, nothing bad happens, and nobody can find anything: so both go)
    "disk": ("one sector too many counts as on the disk", [("at <= size && n <= size - at; }", "at <= size && n <= size - at + 512; }"), ("first < all && n <= all - first;", "first < all && n <= all - first + 1;")]),
    "memory": ("the room's memory counts as one page longer than it is", [("return p <= room_size && n <= room_size - p; }", "return p <= room_size && n <= room_size - p + 4096; }"), ("    if (p >= room_size) return 0;\n    for (u64 i = 1; i < ram_many", "    for (u64 i = 1; i < ram_many"), ("    return room_size - p;\n}", "    return room_size - p + 4096;\n}"), ("if (p >= room_size || !ram_many) return rubbish;", "if (!ram_many) return rubbish;")]),
    "bank": ("the picture's window may be moved past its memory", [("bank = card_big(V_BANK) % picture_banks(); }", "bank = card_big(V_BANK); }"), ("else if (!bl && dx < picture_banks()) {", "else if (!bl) {"), ("if (n == 5 && v < picture_banks()) card_big_put", "if (n == 5) card_big_put")]),
    # a real fault until 2 January 2027: F5 in a room with a big picture stopped the whole PC
    "asleep": ("the picture asks the notebook while the room maker is off", [("if (!engine_on || picture_is != K_BIG", "if (picture_is != K_BIG")]),
    # a real fault until 2 January 2027: the real Windows 10 never got out of the clock's first call. And its mend, done badly
    "beats": ("the clock has the next beat ready at each look", [("    u64 quiet = clk(K_QUIET);\n", "    u64 quiet = 0;\n")]),
    "lost": ("a beat that came too early is thrown away", [("clk_put(K_NEXT, clk(K_NEXT) - clock_one()); else keep = 64;", "{ } else keep = 64;")]),
    "boxes": ("a big disk forgets that a box was given away", [("if (was && was <= big_chunks(drive_(d, D_SIZE))) put32(big_where(d, was - 1), 0);", "")]),
}
if len(sys.argv) < 3: print(" ".join(P)); sys.exit()
what, change = P[sys.argv[2]]; t = open(sys.argv[1]).read()
for old, new in change:
    if t.count(old) != 1: sys.exit("plants.py: the place for \"%s\" isn't there any more (%d times): %s" % (sys.argv[2], t.count(old), old))
    t = t.replace(old, new)
open(sys.argv[1], "w").write(t); print("PLANTED:", what)
