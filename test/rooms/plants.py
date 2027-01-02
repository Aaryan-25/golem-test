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
    # three in the sound card (2 January 2027; sound-seniors.sh looks for them): a check left out, as one could forget it
    "voice": ("the sound card fetches a piece of sound without asking whether it lies in the room", [("if (n && !ram_out(at, tune_box + got * 2, n * 2)) fill(tune_box + got * 2, 0, n * 2);", "copy(tune_box + got * 2, (u8 *)room_at + at, n * 2);")]),
    "voice-list": ("the sound card reads its list without asking whether it lies in the room", [("|| !ram_out(at, line, 8)) fill(line, 0, 8);", ") fill(line, 0, 8); else copy(line, (u8 *)room_at + at, 8);")]),
    "voice-right": ("the sound card plays without the right", [("n & 3 || !may_real()) return 0;", "n & 3) return 0;"), ("!voice_on() || !may_real()) return;", "!voice_on()) return;")]),
    "voice-step": ("the sound card moves on all the time, so no driver gets the same answer twice on a slow PC", [("TUNE_STEP = 48, TUNE_ASKS = 8", "TUNE_STEP = 8, TUNE_ASKS = 0")]),
    # job 14, 2 January 2027: F7 believes where the room says that a line of its picture lies
    "shot": ("a picture taken with F7 believes where a line lies", [("u64 at = picture_place(y); if (!at) continue;", "u64 at = picture_mem(picture_from + y * picture_line);")]),
    "boxes": ("a big disk forgets that a box was given away", [("if (was && was <= big_chunks(drive_(d, D_SIZE))) put32(big_where(d, was - 1), 0);", "")]),
}
if len(sys.argv) < 3: print(" ".join(P)); sys.exit()
what, change = P[sys.argv[2]]; t = open(sys.argv[1]).read()
for old, new in change:
    if t.count(old) != 1: sys.exit("plants.py: the place for \"%s\" isn't there any more (%d times): %s" % (sys.argv[2], t.count(old), old))
    t = t.replace(old, new)
open(sys.argv[1], "w").write(t); print("PLANTED:", what)
