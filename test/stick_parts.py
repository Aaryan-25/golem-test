# stick_parts.py: the pieces of a pendrive of Golem's own that can be tried without a PC: which name belongs where, and the lock with a password. (test/stick.py tries all of it.)
import os, sys, ctypes, hashlib, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import own
f = own.clang(own.memory(own.scripts())); B = ctypes.create_string_buffer
PC, STICK, BOTH, IF, TRIAL = range(5)
for name, is_ in {
    "\\": BOTH, "": BOTH, "golem": BOTH, "Needle/": BOTH, "extensions": BOTH, "golem.c": STICK, "GOLEM.C": STICK, "danger.c": STICK, "notes.c": PC, "x.c": PC, "notes.txt": PC, "my box\\golem.c": PC,
    "EFI\\BOOT\\BOOTX64.EFI": STICK, "guides\\guides.txt": STICK, "update\\golem.efi": STICK, "carapace\\disk\\stick.c": STICK, "drivers\\iwlwifi-7265D-29.ucode": STICK,
    "golem\\newest.efi": STICK, "golem/before.efi.new": STICK, "golem\\start.c.was": STICK, "golem\\files.c": STICK, "golem\\filing\\copy.c": STICK, "golem\\filing": IF, "golem\\light": IF, "golem\\auto-off": IF,
    "golem\\log.txt": PC, "golem\\log.txt.new": PC, "golem\\settings.txt": PC, "golem\\old-disk-end.bin": PC, "golem\\mainframe": STICK, "golem\\tidied": STICK, "golem\\built": STICK, "golem\\halfway.new": STICK,
    "golem\\token-wifi.txt": STICK, "golem\\token-locked.bin": STICK, "token.txt": STICK, "golem\\trying": TRIAL, "mantle\\failed": TRIAL, "eye\\broken": TRIAL, "golem\\trying.new": TRIAL,
    "mantle\\rooms\\winxp.txt": PC, "mantle\\rooms": PC, "mantle\\disks\\a.img": PC, "mantle\\saves\\x.room.new": PC, "mantle\\linux.bin": PC, "mantle\\walls\\may.c": STICK, "mantle\\rooms\\evil.c": PC, "mantle\\rooms\\..\\start.c": STICK,
    "eye\\record.txt": PC, "eye\\pages\\files.c": STICK, "lantern\\lantern.txt": PC, "extensions\\settings.txt": PC, "extensions\\save.c": STICK, "extensions\\save.efi": STICK, "extensions\\given\\version": STICK, "extensions\\given": STICK, "extensions\\running": PC,
    "bin\\golem.c": PC, "mine\\x.c": PC, "tasks\\a.txt": PC, "reports\\a.txt": PC, "pendrive\\golem\\trying": PC, "box\\..\\golem.c": STICK, "golem.": BOTH,
}.items():
    got = f("route", B(name.encode())); assert got == is_, (name, got, is_)
print("every name goes where it belongs")
for g in ("golem\\log.txt", "extensions\\given\\save.c", "golem\\filing\\copy.c", "golem\\token-wifi.txt", "token.txt", "update\\golem.efi", "golem\\light", "notes.txt", "golem\\built", "EFI\\BOOT\\BOOTX64.EFI"):
    assert f("stick_goes", B(g.encode()), 0) == (g in ("extensions\\given\\save.c", "golem\\filing\\copy.c", "golem\\built")), g
word, salt = b"three plain words", bytes(range(32)); to = B(33); t = time.time(); f("lock_key", to, B(word), B(salt, 32), 150000); t = time.time() - t
assert to.raw[:32] == hashlib.pbkdf2_hmac("sha256", hashlib.sha256(word).digest(), salt, 150000); print("the key is the one that the public rules want; %.2f seconds here" % t)
S = lambda n: ctypes.addressof(ctypes.c_char.in_dll(f.g, "g_" + n))
# lock asks the firmware for random numbers; without one it has to say no
p = b"GOLEMLK1" + (5).to_bytes(8, "little") + salt; k = hashlib.pbkdf2_hmac("sha256", hashlib.sha256(word).digest(), salt, 5)
secret = b"github_pat_" + b"x" * 82; box = B(secret, 200); f("scramble", box, len(secret), B(k, 32), B(salt[:12], 12)); seal = B(16); f("seal", seal, B(k, 32), B(salt[:12], 12), B(b"GOLEMLK1"), box, len(secret))
file = p + seal.raw + box.raw[:len(secret)]; out = B(1100)
assert f("unlock", out, B(file, len(file)), len(file), B(word)) == len(secret) and out.value == secret; out = B(1100)
for bad, w in [(file, b"three plain wordz"), (file, b""), (file[:70] + b"!" + file[71:], word), (file[:50] + b"!" + file[51:], word), (file[:20] + b"!" + file[21:], word), (file[:64], word), (b"", word), (file[:-1], word)]:
    assert not f("unlock", out, B(bad, len(bad) + 1), len(bad), B(w)) and not out.value, (w, len(bad))
print("OK: only the right password opens it, and one changed byte is noticed")
