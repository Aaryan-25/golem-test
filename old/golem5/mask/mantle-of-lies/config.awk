# config.awk: reads or changes one thing about one room in configuration.nix, touching nothing else in the file.
#   awk -v room=web -v key=memory              -f config.awk configuration.nix     prints its value (nothing if not written)
#   awk -v room=web -v key=memory -v value=512 -f config.awk configuration.nix     prints the whole file, changed
# How: it walks through the text letter by letter, keeping count of the brackets it is inside and skipping comments and
# quoted text. It looks for   golem.rooms = {  ->  ROOM = {  ->  KEY = ... ;   each one bracket deeper than the last.
{ text = text $0 "\n" }

# skip(i): the next place after i that is real code, i.e. past a comment or a quoted text that starts at i
function skip(i,   c) {
    c = substr(text, i, 1)
    if (c == "#") { while (i <= n && substr(text, i, 1) != "\n") i++; return i }
    if (c == "\"") { i++; while (i <= n && substr(text, i, 1) != "\"") { if (substr(text, i, 1) == "\\") i++; i++ } return i + 1 }
    if (substr(text, i, 2) == "''") { i += 2; while (i <= n && substr(text, i, 2) != "''") i++; return i + 2 }
    return i
}
# find(name, from, end): where "name =" stands between from and end, not inside deeper brackets. 0 = nowhere.
# A name counts only at the start of a statement (after ; or {).
function find(name, from, end,   i, j, c, depth, fresh, rest) {
    depth = 0; fresh = 1
    for (i = from; i < end; ) {
        j = skip(i); if (j != i) { i = j; continue }
        c = substr(text, i, 1)
        if (depth == 0 && fresh && c !~ /[ \t\n]/) {
            rest = substr(text, i, length(name) + 40)
            if (substr(rest, 1, length(name)) == name && substr(rest, length(name) + 1) ~ /^[ \t\n]*=[^=]/) return i
            fresh = 0
        }
        if (c ~ /[{[(]/) depth++; else if (c ~ /[])}]/) depth--; else if (c == ";" && depth == 0) fresh = 1
        i++
    }
    return 0
}
# finish(i): where the statement that starts at i ends: its ; outside any bracket
function finish(i,   j, c, depth) {
    depth = 0
    while (i <= n) {
        j = skip(i); if (j != i) { i = j; continue }
        c = substr(text, i, 1)
        if (c ~ /[{[(]/) depth++; else if (c ~ /[])}]/) depth--; else if (c == ";" && depth == 0) return i
        i++
    }
    return 0
}
# open(i): the place just after the first { of the statement at i
function open(i,   j) { while (i <= n) { j = skip(i); if (j != i) { i = j; continue } if (substr(text, i, 1) == "{") return i + 1; i++ } return 0 }

END {
    n = length(text)
    # The file is "{ ... }: { everything }": step inside the last of those.
    for (i = 1; i <= n; i++) { j = skip(i); if (j != i) { i = j - 1; continue } if (substr(text, i, 1) == ":") break }
    top = open(i)
    r = find("golem.rooms", top, n); if (!r) { print "no golem.rooms in configuration.nix" > "/dev/stderr"; exit 1 }
    in_rooms = open(r); this = find(room, in_rooms, finish(r))
    if (!this) { print "no room " room " in configuration.nix" > "/dev/stderr"; exit 1 }
    in_room = open(this); k = find(key, in_room, finish(this))
    if (k) { e = finish(k); v = index(substr(text, k, e - k), "=") + k }
    if (value == "") {
        if (k) { got = substr(text, v, e - v); gsub(/^[ \t\n]+|[ \t\n]+$/, "", got); print got }
    } else if (k) printf "%s %s%s", substr(text, 1, v - 1), value, substr(text, e)
    else printf "%s %s = %s;%s", substr(text, 1, in_room - 1), key, value, substr(text, in_room)
}
