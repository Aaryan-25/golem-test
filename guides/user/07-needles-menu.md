# 7. Needle's menu

Ctrl+E opens it everywhere: on the screen where you type, in a text, in the file manager, and in Lantern. It looks and works like SETTINGS.

## The four tabs

| Tab | What stands there |
|---|---|
| DO | what you can do now. While a text is open: everything the extensions can do with it, with its key. Else: go to Lantern, files, a new text, building, Eye, Health; and all extensions that are commands |
| EXTENSIONS | all of them, in groups: WRITE, FIND, MOVE, LOOK, CODE, SAVE. MINE has your own ones, "New extension" and "Check all". NEEDLE has Needle's own settings |
| KEYS | every key, in the same groups |
| GUIDE | the chapters of this guide (chapter 20). On the other pages of the tab: what each extension says about itself |

In the middle stand the rows of a page. At the right you read what the chosen one is, its settings, its key, what it needs, and who is in its way.

## The keys

| Key | What it does |
|---|---|
| q, e | the tab before, the next one |
| Tab or Page down, Page up | the next page at the left, the one before |
| up, down | another row |
| Enter | do it, or switch it on or off |
| right | on an extension: its own page |
| left, right | on a setting: change it |
| Delete | as it came |
| any other letter | search on all pages of this tab. Esc shows all again |
| Esc | back |

With the pointer: the right button does the row under it, or opens a tab or a page. The left button tells about it, and Esc there brings the menu back.

## Straight to a page

| You type | It opens |
|---|---|
| `menu` | the menu |
| `extensions` | the tab EXTENSIONS |
| `extensions look` | the group LOOK |
| `extensions numbers` | the page of that one |
| `menu keys`, `menu guide` | those tabs |

## Switch an extension on or off

1. Ctrl+E, e: you're on EXTENSIONS.
2. Type its name, such as `wrap`.
3. Enter.

Switching it on builds it: that takes a second. If it needs another one, it asks whether to switch that on too. If its key is taken, it asks for another one. If two want to do the same thing, you choose one.

**It stays off:** there's a mistake in its script. Right on it, "about it" says what failed.

## Change a setting

**Example, wider line numbers:**
1. Ctrl+E, e, type `numbers`, right. That's its own page.
2. Down to "width". Right, right: `[6]`. A `*` in front says that it isn't as it came.
3. Esc.

It counts at once, also in the text that is open.

## Give something a key

**All keys are taken.** The extensions that came along use every F key and every Ctrl letter that works. (Ctrl+E is this menu; Ctrl with H, I, J and M can't be used, because the keyboard sends the same for Backspace, Tab and Enter.) So for a new key, first take one away from something you don't need.

**Example, F12 for the boxes of todo, instead of the bare page:**
1. Ctrl+E, go to KEYS, type `only the text`. Enter, then press Delete: that one has no key any more.
2. Esc, so that all keys stand there again. Type `box`.
3. Enter on "Put a box in front of this line". Press F12.

**"Ctrl+F belongs to find":** that key is taken. Press another one, or Esc, and take it away from find first.
**Back to how it was:** stand on the row, Delete.

What has no key still works: open a text, Ctrl+E, and choose it under DO.

## The page of one extension

| Row | What it does |
|---|---|
| on or off | |
| its settings and keys | see above |
| run it | only if it's a command |
| about it | all it says about itself, and what failed |
| change its script | opens it. After saving it's built again by itself |
| as it came | only if you changed it. Yours goes into the folder `mine` |
| earlier, later | whose turn comes first, when two do something at the same moment |
| into the bin | switches it off, and puts its script into the bin. On MINE stands "gone" then, and Enter brings it back |

## Needle's own settings

The page NEEDLE under EXTENSIONS, or type `extensions needle`.

| Setting | It can be | As it came | What it means |
|---|---|---|---|
| tab | 1 to 8 | 4 | how many spaces the Tab key gives |
| bar | on, off | on | the lowest line, with the name of the text and the keys |
| opens | menu, extensions, settings, info | menu | what Ctrl+E shows first on the screen where you type |
| guide | menu, last | menu | where `guide` opens: at its first page, or where you read last |

The word `settings` opens Lantern's SETTINGS (chapter 3), wherever you type it. Its tab NEEDLE leads here too.

## Do they all work?

EXTENSIONS, the page MINE, "Check all". It builds every one, and says how many work, which don't, and which are in each other's way. That takes a few seconds.
