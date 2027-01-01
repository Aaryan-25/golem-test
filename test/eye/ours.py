# ours.py: what uses what, as Golem's own compiler sees it while it builds (R3 of notes/EYE-REPORT.md: "the compiler makes the map"). test/eye.py compares it with what Eye says.
# The compiler looks up every name anyway (find_name, needle/compiler/words.c). Here, and only here, it also writes down which one it found, and where. On the laptop nothing of this
# exists: Eye reads the code itself, in a second, and doesn't have to build first. So they can't disagree without somebody noticing before it's published.
import bisect, ctypes, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); import own
NOTE = """
u64 told_use[1200000]; u64 told_uses; u64 told_def[40000]; u64 told_defs;
void tell_use(u64 *n) { told_use[told_uses * 2] = (u64)word_at; told_use[told_uses * 2 + 1] = 0; if (n[2] != N_NEAR && n[2] != N_NEAR_ROW && n[2] != N_TYPE) told_use[told_uses * 2 + 1] = 1; told_uses++; }
void tell_def(u8 *t) { told_def[told_defs] = (u64)t; told_defs++; }
"""
def once(t, a, b): assert t.count(a) == 1, "the compiler looks different now, so this can't watch it any more: " + a; return t.replace(a, b)
def compiler():
    t = own.scripts("needle"); t = once(t, "// new_name: put a name on the list", NOTE + "// new_name: put a name on the list")
    t = once(t, "u64 *n = find_name(); if (!n) {", "u64 *n = find_name(); if (n) tell_use(n); if (!n) {")
    t = once(t, "    u64 *x = names + names_count * 6; names_count++;", "    if (what != N_NEAR && what != N_NEAR_ROW && what != N_TYPE) tell_def(t);\n    u64 *x = names + names_count * 6; names_count++;")
    t = once(t, "    u64 known = f != 0; if (!f)", "    tell_def(t); u64 known = f != 0; if (!f)")
    return own.clang(own.memory(t))
def uses(f, text):                                        # one program in one text -> {(who, what)}, only names outside of functions
    U = ctypes.c_uint64; g = f.g; b = ctypes.create_string_buffer(text.encode(), len(text.encode()) + 1); at = ctypes.addressof(b); raw = b.raw
    for n in ("told_uses", "told_defs"): U.in_dll(g, "g_" + n).value = 0
    f("give", 0); assert f("compile", b, len(raw) - 1), "Golem's own compiler refuses it: line %d" % U.in_dll(g, "g_mistake_line").value
    n, d = U.in_dll(g, "g_told_uses").value, U.in_dll(g, "g_told_defs").value; assert n < 600000 and d < 40000
    use = (U * (n * 2)).in_dll(g, "g_told_use"); defs = sorted({x - at for x in (U * d).in_dll(g, "g_told_def")}); word = lambda p: re.match(rb"\w+", raw[p:p + 80])[0].decode(); out = set()
    for i in range(n):
        if not use[i * 2 + 1]: continue
        p = use[i * 2] - at; who = word(defs[bisect.bisect_right(defs, p) - 1]); what = word(p)
        if who != what: out.add((who, what))
    return out
