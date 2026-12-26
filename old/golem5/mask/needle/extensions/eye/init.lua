-- eye: Where is my eye, shown in Needle.
--   Ctrl+Alt+E   ask for a name (a program, a command, a file's path, a running number): its place on the map, and its
--                code opened in the folder tree
--   Ctrl+Alt+I   the same, for the file on the page (or the one chosen in the folder tree)
--   Ctrl+Alt+A   the whole map: everything the running system is made of. Click one to see it
--   Ctrl+Alt+R   the record of the program shown: what it asked for and gave. Click "contents:" to open what went by
--   Ctrl+Alt+G   edit: your own copy of its code, opened in the folder tree
--   Ctrl+Alt+B   build: rebuild just that program from your copy, and switch to it
-- It stands in for the map extension (which asks the older Mask, on Guix) and uses its keys; Golem 5 installs only this one.
-- The eye command does all the work (mask/where-is-my-eye/eye); this only runs it and shows what it says, in a panel on
-- the right. Programs run in the background: Needle never waits for them.

local ext = ...

-- ------------------------------------------------------------------ the view
-- lines: what the panel shows: { text =, go = } where go() runs when the line is clicked (nil: nothing to click).
-- name: the program shown now; "record", "edit" and "build" are about it.
local Eye = needle.View:extend()
Eye.name = "eye"
local view = Eye:new()
view.lines, view.state, view.scroll, view.where = {}, "Ctrl+Alt+E: type a name", 0, {}
local panel, name

-- wrapped(): one long line cut into pieces that fit the panel's width (at spaces where it can).
local function wrapped(font, text, width)
  local out, line = {}, ""
  for word, gap in text:gmatch("(%S*)(%s*)") do
    if line ~= "" and font:width(line .. word) > width then out[#out + 1] = line; line = "    " end
    line = line .. word .. gap
  end
  out[#out + 1] = line
  return out
end

-- draw(): the state on top, then the lines from the scroll place on. view.where remembers which line stands at which
-- height, so a click finds it. Lines that can be clicked are in the text colour, the others quieter.
function Eye:draw(x, y, w, h)
  local font, look = needle.look.font, needle.look
  nc.rect(x, y, w, h, look.background)
  local lh = font:height() + 4
  font:text(view.state, x + 8, y + 4, look.dim)
  local ly = y + lh + 8
  view.where = {}
  for i = view.scroll + 1, #view.lines do
    local l = view.lines[i]
    for _, piece in ipairs(wrapped(font, l.text, w - 16)) do
      if ly > y + h then return end
      font:text(piece, x + 8, ly, (l.go or l.bright) and look.text or look.dim)
      view.where[#view.where + 1] = { top = ly, bottom = ly + lh, line = l }
      ly = ly + lh
    end
  end
end
function Eye:wheel(dx, dy)
  view.scroll = math.max(0, math.min(math.max(0, #view.lines - 1), view.scroll - math.floor(dy * 3))); nc.redraw()
end
function Eye:mouse(kind, x, y)
  if kind ~= "down" then return end
  for _, p in ipairs(view.where) do
    if y >= p.top and y < p.bottom then if p.line.go then p.line.go() end return end
  end
end

local function show()
  if not panel then panel = needle.panels.add { title = "eye", view = view, on_close = function() panel = nil end } end
  needle.panels.show(panel)
  needle.views.focus(needle.main)
  nc.redraw()
end

-- ------------------------------------------------------------------ running eye (in the background)
-- run(words, options): starts "eye WORDS". Every line it prints goes to options.line(text) as it comes (or is just
-- shown); when it ends, options.done(ok, all_it_said). One at a time: a new question stops the old one, except a
-- build, which is never stopped by a question.
local job
local function run(args, o)
  local top = needle.views.top()
  if top and top.name == "dashboard" then needle.close_overlay(top) end
  if job and job.build then needle.say("Still building " .. job.build .. ": wait for it") return end
  if job then job.p:close() end
  local argv = {}
  for w in tostring(ext.get("eye") or "eye"):gmatch("%S+") do argv[#argv + 1] = w end
  for _, a in ipairs(args) do argv[#argv + 1] = a end
  local p, why = nc.run(argv)
  view.lines, view.scroll = {}, 0
  if not p then view.state = "couldn't start eye: " .. tostring(why); show() return end
  if o.say then p:write(o.say) end
  p:close_input()
  job = { p = p, rest = "", said = {}, o = o, build = o.build }
  view.state = o.state
  show()
end

local function take(j, words)
  j.rest = j.rest .. words
  while true do
    local line, after = j.rest:match("^([^\n]*)\n(.*)$")
    if not line then break end
    j.rest = after
    j.said[#j.said + 1] = line
    view.lines[#view.lines + 1] = j.o.line and j.o.line(line) or { text = line }
  end
  nc.redraw()
end
needle.every(0.1, function()
  local j = job
  if not j then return end
  -- Everything it printed up to now. When it has ended, once more until nothing is left, so no last line is lost.
  local alive, code = j.p:alive()
  for _ = 1, alive and 1 or 1000 do
    local a, b = j.p:read() or "", j.p:read_errors() or ""
    if a == "" and b == "" then break end
    take(j, a .. b)
  end
  if alive then return end
  if j.rest ~= "" then take(j, "\n") end
  j.p:close()
  job = nil
  if j.o.done then j.o.done(code == 0, table.concat(j.said, "\n")) end
  nc.redraw()
end)

-- ------------------------------------------------------------------ the commands
-- look(what): one program. eye's first line is "NAME VERSION"; its "code" line says where the code was opened: that
-- folder goes into the folder tree.
local function look(what)
  if not what or what == "" then return end
  run({ what }, { state = "looking at " .. (what:match("[^/]+$") or what) .. " …",
    line = function(l) return { text = l, bright = l:match("^%S") ~= nil } end,
    done = function(ok, said)
      if not ok then view.state = "eye couldn't show it" return end
      name = said:match("([^%s]+) [^\n]*\n  ") or name
      local code = said:match("\n  code%s+(/%S+)")
      if code and nc.info(code .. "/code") then needle.files.open_folder(code .. "/code") end
      view.state = (name or what) .. " · Ctrl+Alt+R its record · Ctrl+Alt+G edit"
    end })
end

local function chosen()                                  -- the file chosen in the folder tree, else the page's file
  if needle.files and needle.focus and needle.focus.name == "folder tree" then
    local row = needle.files.selected()
    if row then return row.path end
  end
  local doc = needle.current_doc()
  return doc and doc.path
end

local function map()
  run({ "map" }, { state = "the map of everything …",
    line = function(l)
      local kind, n, v = l:match("^(%a+)%s+(%S+)%s+(%S+)$")       -- "code     less      710"
      if not n then return { text = l } end
      return { text = kind .. "  " .. n .. " " .. v, go = function() look(n) end }
    end,
    done = function(ok) view.state = ok and "the map · click one to see it" or "eye couldn't show the map" end })
end

local function record()
  run(name and { "record", name } or { "record" }, { state = "the record" .. (name and " of " .. name or "") .. " …",
    line = function(l)
      local file = l:match("contents: (/.+)$")
      if file then return { text = l, go = function() needle.open(file) end } end
      return { text = l, bright = true }
    end,
    done = function(ok) view.state = ok and ("the record" .. (name and " of " .. name or "") .. " · click contents to open them") or "no record" end })
end

local function need_name(fn)
  return function() if name then fn() else needle.say("First choose a program: Ctrl+Alt+E") end end
end
local edit = need_name(function()
  run({ "edit", name }, { state = "making your copy of " .. name .. " …", done = function(ok, said)
    local folder = said:match("in (/%S+), then") or said:match("already there: (/%S+)")
    if ok and folder and needle.files.open_folder(folder) then
      view.state = "your copy of " .. name .. " is in the folder tree · Ctrl+Alt+B builds it"
    else view.state = "couldn't make a copy of " .. name end
  end })
end)
local build = need_name(function()
  needle.ask { label = "Rebuild " .. name .. " from your copy and switch to it? Type yes: ", done = function(a)
    if a ~= "yes" then return end
    -- (eye asks its own question for the kernel: this yes answers that one too)
    run({ "build", name }, { say = "yes\n", build = name, state = "building " .. name .. " …", done = function(ok)
      view.state = ok and (name .. " is rebuilt and in use") or (name .. " didn't build: the reason is at the end")
      if not ok then view.scroll = math.max(0, #view.lines - 20) end
      needle.say(view.state, 10)
    end })
  end }
end)

-- Free: nothing is being asked and nothing covers the page, except the start screen (dashboard): opening eye closes that.
local free = function()
  local top = needle.views.top()
  return not needle.line.asking and (not top or top.name == "dashboard")
end
needle.command("eye", "Where is my eye: type any program, command or file; see its place on the map and its code.", function()
  needle.ask { label = "Eye: ", text = "", done = look }
end, free)
needle.command("eye:this", "Where is my eye, for the file on the page.", function()
  local path = chosen()
  if path then look(path) else needle.say("This page has no file yet") end
end, free)
needle.command("eye:map", "The whole map: everything the running system is made of.", map, free)
needle.command("eye:record", "What the program shown asked for and gave.", record, free)
needle.command("eye:edit", "Your own copy of the code of the program shown.", edit, free)
needle.command("eye:build", "Rebuilds just the program shown from your copy, and switches to it.", build, free)
needle.key("ctrl+alt+e", "eye")
needle.key("ctrl+alt+i", "eye:this")
needle.key("ctrl+alt+a", "eye:map")
needle.key("ctrl+alt+r", "eye:record")
needle.key("ctrl+alt+g", "eye:edit")
needle.key("ctrl+alt+b", "eye:build")

ext.cleanup(function() if job and not job.build then job.p:close() end end)
