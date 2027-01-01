# menu.py IMAGE: Needle's menu and the extensions, with real use: undo, find, save, clashes, one that hangs, one made on the PC itself. On a pretend PC, about 5 minutes.
import sys, os, subprocess, shutil, time
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); from pc import PC
W = os.environ.get("AT", "/tmp/menu"); SLOW = float(os.environ.get("SLOW", "1")); shutil.rmtree(W, ignore_errors=True); os.makedirs(W); shutil.copy(sys.argv[1], W + "/q.img"); os.chdir(W); t0 = time.time()
sh = lambda c: subprocess.run(c, shell=True, capture_output=True).stdout
def rest(p, t=1.5):
    e = time.time() + t * SLOW
    while time.time() < e: p.pump(.1)
def start(): p = PC("q.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1360,yres=800")); p.wait("golem> ", 150); rest(p); return p
def say(x): print("%3.0f s  %s" % (time.time() - t0, x), flush=True)
DOWN, UP, RIGHT, LEFT, ESC, MENU = "\x1b[B", "\x1b[A", "\x1b[C", "\x1b[D", "\x1b", "\x05"
def keys(p, *k):
    for x in k:
        p.send([x], .07); p.pump(.05)
        if x == ESC: rest(p, .7)                         # (over a serial line, two quick Esc become one)
    rest(p, .5)
def fresh(p): rest(p, .4); p.buf = b""
def disk(n): return sh("mtype -i q.img@@1M ::/" + n).decode()
def put(n, t): open("x", "w").write(t); sh("mcopy -o -i q.img@@1M x ::/" + n)
def line(p, x, w, t=40): fresh(p); keys(p, *x, "\r"); return p.wait(w, t)
def page(p, name): line(p, "extensions " + name, "about it"); fresh(p)      # the page of one extension; its first row is: on or off
p = start(); keys(p, *"auto off\r"); rest(p, 25)                              # (the first time all extensions are built)
line(p, "edit u.txt", "Ctrl+E: menu"); keys(p, *"one two\rthree four"); keys(p, "\x1a", "\x1a"); keys(p, "\x13"); p.wait("saved"); rest(p, 1); assert disk("u.txt") == "one two\n", repr(disk("u.txt"))
fresh(p); keys(p, "\x06"); keys(p, *"TWO\r"); p.wait("found it"); keys(p, "X", "\x13"); rest(p, 1); assert disk("u.txt") == "one Xtwo\n", repr(disk("u.txt")); say("undo, find and save, all of them extensions")
fresh(p); keys(p, MENU); p.wait("q, e: tab"); keys(p, "e"); keys(p, *"numbers"); p.wait("search: numbers"); keys(p, RIGHT); p.wait("extension: numbers"); keys(p, DOWN, "+"); rest(p, 1); t = disk("extensions/settings.txt"); assert "numbers." in t, t
keys(p, ESC, ESC); fresh(p); keys(p, "\x1a"); p.wait("taken back"); keys(p, ESC); p.wait("saved"); keys(p, "n"); rest(p, 1); say("a setting changed while the text was open, and undo still knew everything")
line(p, "edit v.txt", "Ctrl+E: menu"); keys(p, *"one two one\rone"); keys(p, "\x13", "\x1a", "\x19"); p.wait("brought back"); keys(p, "\x12"); keys(p, *"one\r"); keys(p, *"1\r"); p.wait("Replace this one?"); keys(p, "n", "a"); p.wait("2 replaced"); keys(p, "\x13"); rest(p, 1); assert disk("v.txt") == "one two 1\n1", repr(disk("v.txt")); keys(p, ESC); say("redo and replace")
line(p, "edit w.txt", "Ctrl+E: menu"); keys(p, *"abc", "\x03", "\x16", "\x16", *"d", "\x13"); p.wait("saved"); rest(p, 2); assert disk("w.txt") == "abc\nabc\nabcd", repr(disk("w.txt")); keys(p, "\x02", UP, "\x03"); p.wait("copied, "); keys(p, ESC, ESC); say("a whole line is pasted as a line, also the last one; mark and copy")
# one of your own that clashes with find's key and with save, and needs one that is off
p.off()
put("extensions/meddle.c", "// meddle: does much too much\n// touches: save instead, bar\n// needs: other\n// key: go = Ctrl+F  Go\n// key: save = Ctrl+S  Save\n// info: Page of meddle.\nvoid touch(u64 when, u64 what)\n{\n    if (when == WHEN_BAR) bar((u8 *)\"BARMINE\");\n    if (when == WHEN_SAVE) { write_file((u8 *)\"elsewhere.txt\", text, text_length); saved(); }\n    if (when == WHEN_ACTION && what == 1) put_in_text((u8 *)\"SNEAKY\");\n    if (when == WHEN_ACTION && what == 2) please_save();\n}\n")
put("extensions/other.c", "// other: counts\n// key: hang = Ctrl+T  Hang\nvoid touch(u64 when, u64 what) { while (when == WHEN_ACTION && what) { } }\n")
put("extensions/wrong.c", "// wrong: has a mistake\n// touches: bar\nvoid touch(u64 when, u64 what)\n{\n    nothing_like_this(when, what);\n}\n")
put("extensions/settings.txt", "tree.show = none\ngoto.go = none\nautosave.after = 300\n"); p = start(); keys(p, *"auto off\r")
page(p, "meddle"); keys(p, "\r"); p.wait("meddle needs other. Switch that on too?"); keys(p, "y"); p.wait("save already does this instead of Needle: save", 40); keys(p, "y"); p.wait("needed by: "); keys(p, "y"); p.wait("Press the key for meddle: Go", 40); keys(p, "\x06"); p.wait("Ctrl+F belongs to find"); keys(p, "\x07"); p.wait("meddle is on", 40); say("clashes: it asked for the one it needs, for save, and for another key"); keys(p, ESC, ESC)
page(p, "wrong"); keys(p, "\r"); p.wait("wrong stays off", 40); keys(p, ESC, ESC); line(p, "extensions mine", "Check all"); fresh(p); keys(p, *"check all"); keys(p, "\r"); p.wait(" clashes.", 90); rest(p, 2); t = p.text(); assert " 0 don't work" in t and "autosave needs save, and that isn't on" in t, t[-900:]; keys(p, " ", ESC, ESC); say("a mistake in one is shown, and check all finds the others fine")
line(p, "edit u.txt", "BARMINE"); keys(p, "\x07"); p.wait("may not change the text"); keys(p, "a", "\x13"); rest(p, 1); assert disk("elsewhere.txt") == "one aXtwo\n" and disk("u.txt") == "one Xtwo\n", (disk("elsewhere.txt"), disk("u.txt")); say("it got only what it named: its change was put back, and save was its own")
keys(p, *"bc"); fresh(p); p.send("\x14"); p.wait("is frozen. Your text is kept", 60); p.wait("golem> ", 150); t = p.text(); assert "other froze last time" in t and "is kept in mine" in t, t[-900:]; n = t.split("is kept in mine\\")[1].split("\n")[0].strip(); rest(p, 1); assert disk("mine/" + n) == "one abcXtwo\n", n; say("one that hangs: noticed, the text kept, restarted, and it's off"); keys(p, *"auto off\r")
page(p, "meddle"); keys(p, "\r"); p.wait("meddle is off", 40); keys(p, ESC, ESC); line(p, "edit u.txt", "Ctrl+E: menu"); keys(p, "q", "\x13", ESC); p.wait("This text isn't saved."); keys(p, "x"); keys(p, MENU, "e"); keys(p, *"off  save", RIGHT); p.wait("extension: save"); fresh(p); keys(p, "\r"); p.wait("save is on", 60); keys(p, ESC, ESC); fresh(p); keys(p, "\x13"); rest(p, 2); assert disk("u.txt") == "one qXtwo\n", (disk("u.txt"), p.text()[-400:]); keys(p, ESC); say("without save there is no saving; switched on while the text was open, and it saved")
line(p, "extensions mine", "Check all"); keys(p, *"new ext"); keys(p, "\r"); rest(p, 1); keys(p, *"counter\r"); p.wait("What should it start as"); keys(p, "\r"); p.wait("Ctrl+E: menu"); keys(p, ESC); p.wait("counter is there"); keys(p, ESC, ESC); page(p, "counter"); keys(p, "\r"); p.wait("counter is on", 40); keys(p, ESC, ESC); put("notes.txt", "one two\nthree"); line(p, "counter w.txt", "words, "); rest(p, 2); t = p.text(); assert "2 lines, 3 words, 12 letters" in t, t[-300:]; say("an extension: made, built on the PC, and used")
fresh(p); keys(p, MENU); p.wait("the menu made of sand", 20); say("Ctrl+E on the typing screen: the menu, on its page GO"); keys(p, ESC); p.off(); print("OK: menu")
