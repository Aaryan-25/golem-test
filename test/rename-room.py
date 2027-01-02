# rename-room.py IMAGE: another name for a room, from Lantern's menu and by typing, on a pretend PC. After each step it's looked at on the disk what really happened.
# (That a renamed room really goes on from its last moment, and from an older F5 save, needs an Intel: test/rooms/rename-real.py.)
import importlib.util, os, sys; here = os.path.dirname(os.path.abspath(__file__)); s = importlib.util.spec_from_file_location("sp", here + "/saves-page.py"); S = importlib.util.module_from_spec(s); s.loader.exec_module(S)
DOWN, UP, ESC = S.DOWN, S.UP, S.ESC; R, V = "mantle/rooms", "mantle/saves"
def typed(p, line, t=6):
    S.press(p, *line, t=.3); return S.press(p, "\r", t=t)
img = S.fresh(sys.argv[1], S.W + "/r.img"); LAST = b"GOLEMLAST-1" + bytes(4085)
S.put(img, R + "/winxp.txt", S.ROOM); S.put(img, R + "/old room.txt", b"disk linux\r\nwas first\r\n")
for n, d in {"winxp.last": LAST, "winxp.pages1": b"one" * 999, "winxp.pages2": b"two" * 999, "winxp.2026-12-30_2105-11.room": S.save(), "winxp.before-the-update.room": S.save(), "other.2026-12-30_2105-11.room": S.save()}.items(): S.put(img, V + "/" + n, d)
S.img = img; p = S.start(img)
# by the menu: MANTLE OF LIES, SAVES, the second room (winxp), RENAME (behind GO ON, THROW AWAY, PERMISSIONS)
S.press(p, DOWN, "\r", t=2); S.press(p, DOWN, "\r", t=2); S.press(p, DOWN, "\r", t=2); S.press(p, UP, t=1); t = S.press(p, UP, t=1.5)
S.check("type the new name behind it" in t, "the room's menu has the word RENAME, right above DELETE", t)
t = S.press(p, "\r", t=2); S.check("mantle room name winxp" in t, "Enter: the text box, with its name in it", t)
t = typed(p, "Papa XP"); S.check("is called Papa XP now" in t and "F5 saves too" in t, "the new name, with a space in it", t)
S.check(sorted(S.names(img, R)) == ["Papa XP.txt", "old room.txt"], "its settings have the new name", str(S.names(img, R)))
n = S.names(img, V); S.check("Papa XP.last" in n and "Papa XP.pages1" in n and "Papa XP.pages2" in n and "winxp.last" not in n, "its last moment came along", str(n))
S.check("Papa-XP.2026-12-30_2105-11.room" in n and "winxp.before-the-update.room" in n and "other.2026-12-30_2105-11.room" in n, "its F5 save too; one that he named himself, and another room's, stay", str(n))
S.check(S.get(img, V + "/Papa XP.pages2") == b"two" * 999 and S.get(img, R + "/Papa XP.txt") == S.ROOM + b"was winxp\r\n", "nothing in the files changed, but the line \"was winxp\"")
S.press(p, "\r", ESC, t=2)
# by typing: what it refuses
def cmd(line): S.press(p, ESC, t=1); S.press(p, ESC, t=1); return typed(p, line)
for line, says, what in [("mantle room name Papa XP old room", "already", "a name that another room has"), ("mantle room name Papa XP ../x", "has only letters", "a name that leads into another folder"),
        ("mantle room name nobody x", "no such room", "a room that isn't there"), ("mantle room name Papa XP " + "x" * 41, "too long", "41 letters"), ("mantle room name old room", "And the new name", "no new name")]:
    t = cmd(line); S.check(says in t and sorted(S.names(img, R)) == ["Papa XP.txt", "old room.txt"], "refused: " + what, t)
t = cmd("mantle room name papa xp PAPA XP"); S.check("its name already" in t and "Papa XP.txt" in S.names(img, R), "refused: only big letters instead of small ones", t)
t = cmd("mantle room name papa xp winxp"); S.check("winxp.txt" in S.names(img, R) and "winxp.last" in S.names(img, V) and S.get(img, R + "/winxp.txt") == S.ROOM + b"was winxp\r\nwas Papa XP\r\n", "and back to the first name", t)
p.off(); print("RENAME 1")
