-- eye: shows what the eye command says, opens code in the folder tree, the map, the record, edit and build.
-- A pretend eye (a shell script) answers like the real one, so this runs anywhere.
needle.extensions.turn_off("map")              -- the same keys: on Golem 5 eye stands in for map
local dir = nc.config_dir
for _, d in ipairs { "/src", "/src/less", "/src/less/code", "/src/edit", "/src/edit/less" } do nc.make_folder(dir .. d) end
local f = io.open(dir .. "/src/less/code/main.c", "w"); f:write("int main(void) { return 0; }\n"); f:close()
f = io.open(dir .. "/went-by", "w"); f:write("hello golem\n"); f:close()
f = io.open(dir .. "/eye", "w")
f:write("#!/bin/sh\nD=" .. dir .. [[

case "$1" in
  map)    printf 'code     less                                 710\nclosed   linux-firmware                       1\n2 code\n' ;;
  record) printf '    3x  last 2026-12-22 12:00:00  less            reads    /etc/x  [ok]\n        contents: %s/went-by\n' "$D" ;;
  edit)   echo "Change what you like in $D/src/edit/less, then: eye build less" ;;
  build)  read -r a; echo "building ($a)"; echo "eye: done. less now runs from your code." ;;
  less)   printf 'less 710\n  from       https://less\n  needs      ncurses\n  code       %s/src/less  (1 of NixOS'"'"'s patches laid on)\n' "$D" ;;
  *)      echo "eye: nothing called $1 here" >&2; exit 1 ;;
esac
]]); f:close()
nc.set_mode(dir .. "/eye", tonumber("755", 8))
needle.set("eye.eye", dir .. "/eye")

local P = needle.panels
local function view() return P.active and P.active.view end
local function says(w) for _, l in ipairs(view().lines) do if l.text:find(w, 1, true) then return l end end end
test.key("ctrl+alt+e"); test.type("less\n")
test.wait(10, function() return view() and view().state:find("record", 1, true) end)
test.check(P.active and P.active.title == "eye" and says("ncurses"), "Ctrl+Alt+E and a name shows its place on the map")
test.check(needle.files.root == nc.real_path(dir .. "/src/less/code"), "its code opens in the folder tree (" .. tostring(needle.files.root) .. ")")
test.draw()
test.key("ctrl+alt+a"); test.wait(10, function() return view().state:find("click one", 1, true) end)
local l = says("less 710"); test.check(l and l.go, "the map lists everything, and can be clicked")
test.draw(); local p = view().where[1]; view():mouse("down", 0, p.top + 1)
test.wait(10, function() return says("ncurses") end); test.check(says("ncurses"), "a click on the map shows that program")
test.wait(1)
test.key("ctrl+alt+r"); test.wait(10, function() return says("contents:") end)
says("contents:").go(); test.check(needle.current_doc().path == dir .. "/went-by", "contents in the record open on the page")
test.key("ctrl+alt+g"); test.wait(10, function() return needle.files.root == nc.real_path(dir .. "/src/edit/less") end)
test.check(needle.files.root == nc.real_path(dir .. "/src/edit/less"), "edit opens your copy")
test.wait(1)
test.key("ctrl+alt+b"); test.type("yes\n"); test.wait(10, function() return view().state:find("rebuilt", 1, true) end)
test.check(says("building (yes)") and view().state:find("rebuilt", 1, true), "build says how it went (" .. view().state .. ")")
test.key("ctrl+alt+e"); test.type("nosuch\n"); test.wait(10, function() return view().state:find("couldn", 1, true) end)
test.check(says("nothing called"), "a wrong name is explained")
