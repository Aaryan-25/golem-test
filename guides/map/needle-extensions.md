# The map: `needle/extensions/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
10 scripts, 87 pieces.

## `needle/extensions/build.c`

building an extension

*It goes on in needle/extensions/run.c, needle/extensions/switch.c, needle/extensions/given.c.*

Extensions: building them, switching them on and off, and keeping them out of each other's way

Each one is a script in the folder "extensions", for example extensions\count.c. Switching it on means: Golem's compiler builds it into a small program, extensions\count.efi. Switching it off takes that program away; the script stays.

```
  - a command: type its name on the command screen (count golem.c), or choose it in the menu
  - one that stays (needle/extensions/live.c): it works by itself while a text is open
```

Change the script, and it's built again the next time it's needed. Updates never touch your extensions. The ones that Needle brings along (needle\own\) are copied into the folder, and only replaced by newer ones as long as you didn't change them.

If one freezes, a note (extensions\running) says which one it was, and Needle switches it off at the next start.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_date`, `copy`, `give` and 4 more); `golem/code/scripts.c` (`pack_one`, `script_mark`, `uses_line`, `uses_next`); `golem/files.c` (`exists`, `read_file`, `write_file`); `needle/extensions/heads.c` (`field`, `set_now`, `set_read`); `needle/extensions/keys.c` (`failed_file`, `put_value`, `value_of`); `golem/screen.c` (`show`, `show_line`); `needle/extensions/moments.c` (`ext_path`, `has_line`); `golem/code/programs.c` (`whole`); `needle/compiler/build.c` (`make_program`); and 2 other scripts
- **Used by:** `needle/extensions/live.c` (`ext_get`, `fail_put`, `note_settings`); `needle/extensions/run.c` (`ext_get`, `fail_put`, `note_settings`); `needle/menu/does.c` (`ext_get`, `fail_put`); `needle/extensions/switch.c` (`ext_build`); `needle/extensions/try.c` (`ext_build`); `needle/extensions/turns.c` (`note_settings`)
- **It keeps:** `ext_size`

| Piece | Line | What it does |
|---|---|---|
| `fail_put` | 19 | remember what went wrong with this one, for the Extensions page. (what 0 = it's fine again.) |
| `ext_top` | 33 | what stands before the script. |
| `ext_end` | 36 | the last lines that every extension gets when it's built: how Golem enters it. Which ones depends on whether it has "touch", a command, or both. |
| `ext_has` | 46 | is this script in the text for the compiler already? |
| `ext_script` | 57 | add one script to the text for the compiler, and before it those it uses. 0 = one of them can't be read. (deep: how many are waiting for it. If two name each other there would be no end.) |
| `ext_pack_all` | 68 | put an extension together with the scripts it uses, into one text for the compiler. needle/extend.c and what belongs to it is the same for all extensions, so it's read once and kept. 0 = something can't be read. The size is in packed_size. |
| `ext_pack` | 93 | all scripts of an extension in one text. (The ears needn't hear every script.) |
| `ext_build` | 96 | compile it. 1 = it's built. If there's a mistake in it, that is shown, and kept for the Extensions page. |
| `ext_old` | 120 | was the script (or something it's built with) changed after it was built? The program carries the scripts it was made from, so compare them. |
| `ext_get` | 130 | the program of one that is on, ready to start (its size in ext_size); built again first if it's old. 0 = it can't be had. |
| `note_settings` | 142 | all settings of extension i, as lines NAME = VALUE, for its note. |

## `needle/extensions/given.c`

the extensions that Needle brings along, and making a new one

*It belongs to needle/extensions/build.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `give` and 4 more); `golem/files.c` (`close`, `exists`, `make_folder`, `next_in` and 3 more); `needle/extensions/moments.c` (`ext_find`, `ext_name`, `ext_path`, `ext_says` and 2 more); `needle/menu/pick.c` (`ask_text`, `list_ask`, `say_note`); `golem/screen.c` (`show`, `show_line`); `needle/extensions/heads.c` (`field`, `set_put`); `needle/extensions/keys.c` (`ends`, `ext_called`); `needle/extensions/switch.c` (`ext_switch_on`)
- **Used by:** `needle/menu/does.c` (`copy_file`, `ext_new`, `ext_order`, `given_path` and 1 more); `needle/menu/groups.c` (`given_path`, `same_file`); `needle/commands.c` (`own_look`)
- **On the pendrive:** `extensions\given`, `extensions\given\`, `extensions\given\version`, `needle\own`, `needle\own\`
- **It keeps:** `two_paths`, `two_turn`

| Piece | Line | What it does |
|---|---|---|
| `path3` | 9 | a name out of three pieces. |
| `own_path` | 15 | where the scripts of the extensions lie that came with Needle. |
| `given_path` | 17 | where the script lies as it was given to you, so that a change of yours can be noticed. |
| `copy_file` | 19 | copy a file. 1 = done. |
| `same_file` | 24 | are two files the same, letter for letter? |
| `needs_met` | 31 | is everything it needs on? |
| `own_look` | 41 | once after each update: a new one is put in and switched on; a changed one replaces yours if you left it as it was. |
| `ext_new` | 79 | a new script. It starts as a small one that works, with notes on what you can use, for you to change. |
| `ext_order` | 115 | give this one its turn earlier (up) or later, and keep the order in settings.txt. |

## `needle/extensions/heads.c`

reading what an extension says about itself in its first lines

*It belongs to needle/extensions/keys.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `copy`, `give`, `is_number` and 3 more); `needle/extensions/keys.c` (`ext_called`, `key_number`, `line_into`, `needle_head` and 3 more); `golem/files.c` (`make_folder`, `read_file`); `needle/extend.c` (`number_in`); `needle/menu/pick.c` (`say_note`)
- **Used by:** `needle/menu/does.c` (`field`, `key_of`, `set_good`, `set_now` and 3 more); `needle/menu/about.c` (`field`, `key_of`, `set_now`, `set_read`); `needle/menu/groups.c` (`field`, `key_of`, `set_now`, `set_read`); `needle/extensions/build.c` (`field`, `set_now`, `set_read`); `needle/extensions/switch.c` (`field`, `key_of`, `set_put`); `needle/editor/draw.c` (`key_of`, `needle_set`); `needle/editor/edit.c` (`key_of`, `needle_set`); `needle/extensions/given.c` (`field`, `set_put`); `needle/extensions/moments.c` (`field`, `key_of`); and 3 other scripts
- **It keeps:** `set_name`, `set_first`, `set_choices`, `set_means`; `range_from`, `range_to`; `set_full`; `needle_value`; `key_line_there`

| Piece | Line | What it does |
|---|---|---|
| `field` | 6 | the next line of a head that starts with "// WORD: ", from p on. It gives the place behind that. 0 = there is none. |
| `set_read` | 19 | take a "setting:" or "key:" line apart: NAME = FIRST [CHOICES] MEANING |
| `set_range` | 37 | is it a number from .. to? Then range_from and range_to. |
| `set_good` | 43 | can the setting be this? (For a key: is it a key's name?) |
| `set_whole` | 54 | the whole name of the setting that was just read: extension.setting. |
| `set_now` | 59 | how a setting stands now: yours if it's allowed, else the one it came with. |
| `set_put` | 65 | write a setting of yours into the file. |
| `needle_set` | 74 | one of Needle's own settings, by name. |
| `key_of` | 88 | the key that thing number "which" of extension i has now. 0 = none. |

## `needle/extensions/keys.c`

the names of extensions, their settings on the pendrive, and keys by name

*It goes on in needle/extensions/heads.c, needle/extensions/moments.c.*

What each extension says about itself, and all settings

The first lines of an extension's script are its "head". Needle reads them, and never lets it do more than they say:

```
  // find: looks for words in the text              its name, and what it's for
  // touches: text, key before, save instead        the moments it wants to be called at: open key line bar save leave change tick close end look drawn
                                                    left right, and
                                                    text = it may change the text, mark = it may turn letters round, view = it
                                                    may change how the text is shown. "before" Needle does it, "after", or "instead"
  // needs: save, undo                              others that must be on too
  // key: find = Ctrl+F  Look for words             a key of its own: a name, the key, what it does (none = no key yet)
  // setting: width = 4 [2..7]  How wide it is      a setting: a name, what it is at first, what it can be, what it means
  // setting: look = plain [plain|turned]  ...
  // info: a line of its page in Info
```

So the menu, the settings, the info and the clash rules all come out of the script itself, and are gone when it's gone.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `give` and 5 more); `golem/files.c` (`exists`, `read_file`, `write_file`); `needle/extend.c` (`number_in`)
- **Used by:** `needle/extensions/heads.c` (`ext_called`, `key_number`, `line_into`, `needle_head` and 3 more); `needle/extensions/moments.c` (`ends`, `ext_called`, `key_text`, `line_into` and 3 more); `needle/menu/does.c` (`ext_called`, `failed_file`, `key_number`, `key_text` and 2 more); `needle/menu/about.c` (`ext_called`, `failed_file`, `key_text`, `line_into` and 1 more); `needle/menu/groups.c` (`ends`, `ext_called`, `failed_file`, `key_text` and 1 more); `needle/extensions/build.c` (`failed_file`, `put_value`, `value_of`); `needle/extensions/switch.c` (`ext_called`, `key_free`, `key_text`); `needle/extensions/given.c` (`ends`, `ext_called`); `needle/extensions/turns.c` (`ext_called`, `key_free`); and 9 other scripts
- **On the pendrive:** `extensions\failed.txt`, `extensions\settings.txt`
- **It keeps:** `ext_names`, `ext_heads` (their names (40 letters each) and heads. Number 0 is Needle itself); `ext_is_on`, `ext_count`; `ext_before`, `ext_instead`, `ext_after` (which moments: one bit for each (1 &lt;&lt; WHEN_...)); `ext_text`, `ext_marks`, `ext_views`; `ext_command` (1 = it's a command: it has "void extension(...)"); `ext_common`, `ext_common_size` (see ext_pack in needle/extensions/build.c); `settings_text` (extensions\settings.txt, in memory)

| Piece | Line | What it does |
|---|---|---|
| `ext_called` | 28 | the name of extension i. |
| `ends` | 31 | does this text end with that one? Big or small letters don't matter. |
| `needle_head` | 39 | Needle's own settings, written as an extension writes its own. |
| `settings_file` | 47 | the file with the settings of all extensions. |
| `failed_file` | 49 | the names of extensions that couldn't be built or that froze. |
| `value_of` | 52 | find the line that starts with this name, and give the place where its value starts. 0 = no such line. |
| `line_into` | 63 | copy from here to the end of the line, without the spaces at its end. |
| `put_value` | 69 | change that one line in the file, and leave all others as they are. value 0 = take the line away. |
| `key_free` | 91 | can this key belong to an extension? Ctrl with a letter, F1 to F12 (but F4 is always the menu), Insert. Not Ctrl+H, I, J, M: for the PC those are Backspace, Tab and Enter. |
| `key_text` | 96 | its name. |
| `key_number` | 105 | a key as it's written in a head (Ctrl+S, F5, Insert) as the number that the editor gets. 0 = that key is taken, or there's none like it. |

## `needle/extensions/live.c`

extensions that stay while a text is open: opening, closing, marks

*It goes on in needle/extensions/try.c, needle/extensions/turns.c.*

Extensions that stay

While a text is open, every extension that is on and has "touches" or keys is in memory. When one of its moments comes, Needle calls it, and looks afterwards at what it did. Their order is the one of the Extensions page, and for each moment: first all "before", then the one that does it "instead" (or Needle itself), then all "after".

HOW IT'S CALLED: the firmware loads its program, but doesn't start it. We jump to its first order ourselves, as often as we want, with a note. That's just a jump, so it costs no time, and the extension still remembers everything from the time before.

WHAT NEEDLE KEEPS AN EYE ON

```
  - it's only called at the moments it named, and only gets its own keys
  - it changed the text, but never said "text" behind touches? Then the text is put back
  - it doesn't come back? See live_watch
```

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_date`, `ask`, `copy` and 8 more); `golem/screen.c` (`color`, `cursor`, `pause`, `show`); `needle/extend.c` (`line_end`, `put_short`, `same_path`); `needle/extensions/build.c` (`ext_get`, `fail_put`, `note_settings`); `needle/extensions/turns.c` (`live_change`, `live_moment`, `live_save`); `golem/files.c` (`make_folder`, `write_file`); `needle/extensions/moments.c` (`heads_read`, `stays`); `golem/ears.c` (`ear_open`); `needle/extensions/keys.c` (`ext_called`)
- **Used by:** `needle/extensions/turns.c` (`any_marked`, `live_call_raw`, `live_compare`, `live_go_to` and 2 more); `needle/editor/edit.c` (`any_marked`, `live_begin`, `live_end`); `needle/menu/does.c` (`live_begin`, `live_compare`, `live_end`); `needle/commands.c` (`live_end`, `live_watch`); `needle/editor/draw.c` (`is_marked`, `live_call_raw`); `needle/extensions/try.c` (`live_go_to`); `needle/menu/place.c` (`live_go_to`)
- **On the pendrive:** `extensions\running`, `mine\`
- **It keeps:** `live_image`, `live_go`; `live_from`, `live_to` (which letters each of them marks); `dirty_from`, `dirty_to` (these letters have to be drawn again, because marks changed); `live_plain`, `live_narrow`, `live_wrap`; `live_hide`, `live_hides` (pieces of the text that aren't shown: two numbers for each); `live_going`, `live_reload`; `live_built` (1 = a new Needle or Lantern was built from inside a text); `live_keys`, `live_key_at`, `live_key_count` (keys that one of them wants to be pressed); `live_on` (1 = they are in memory); `live_settings`; `live_file` (the open file's name); `live_changed` (1 = the text isn't saved yet); `live_said` (the last thing one of them told: for the bottom line); `live_leaves`, `live_skips` (one of them wants to leave; one said skip()); and more

| Piece | Line | What it does |
|---|---|---|
| `live_watch` | 42 | the firmware calls this every 2 seconds, even when an extension hangs. Is the same call still busy, for the fifth time? Then it's frozen: note which one it is, save your text in the folder mine, and restart the PC. Not frozen, only slow: |
| `live_call_raw` | 72 | jump into it. Nothing else. |
| `live_load` | 80 | get it into memory. The firmware's note about it says where it lies; its own first lines (see needle/compiler/words.c, part 5) say where its first order is. |
| `live_begin` | 95 | all of them into memory. |
| `live_end` | 112 | the text closes: tell every extension that it's over, and let go of all of them. |
| `live_compare` | 130 | what is different from before? Skip what is the same at the start, and at the end; the piece between is it. 1 = something. |
| `live_mark` | 143 | did it change its marks? Then remember which letters have to be drawn again. |
| `is_marked` | 159 | has an extension marked this letter? |
| `any_marked` | 164 | did you mark something, to copy or type over it? Only marks of one that also listens to the keys before Needle does (select). Others mark too (brackets, replace), but only to show something. |
| `live_view` | 167 | does it want the text shown in another way? |
| `line_place` | 179 | where line number so and so of the open text begins. |
| `live_go_to` | 181 | an extension wants another text to be opened, or another line. |

## `needle/extensions/moments.c`

when an extension gets its turn, their order, and what clashes

*It belongs to needle/extensions/keys.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `copy`, `give`, `is_number` and 5 more); `needle/extensions/keys.c` (`ends`, `ext_called`, `key_text`, `line_into` and 3 more); `golem/files.c` (`close`, `exists`, `next_in`, `open` and 1 more); `needle/extensions/heads.c` (`field`, `key_of`)
- **Used by:** `needle/menu/does.c` (`clashes`, `ext_find`, `ext_path`, `ext_says` and 3 more); `needle/extensions/given.c` (`ext_find`, `ext_name`, `ext_path`, `ext_says` and 2 more); `needle/extensions/switch.c` (`ext_find`, `ext_path`, `instead_owner`, `key_owner` and 2 more); `needle/menu/groups.c` (`ext_find`, `ext_name`, `ext_path`, `ext_says` and 1 more); `needle/commands.c` (`ext_on`, `heads_end`, `heads_read`); `needle/extensions/run.c` (`ext_find`, `ext_name`, `ext_path`); `needle/menu/about.c` (`ext_find`, `ext_says`, `key_owner`); `needle/extensions/build.c` (`ext_path`, `has_line`); `needle/extensions/live.c` (`heads_read`, `stays`); and 3 other scripts
- **On the pendrive:** `extensions\`
- **It keeps:** `ext_paths`, `ext_turn`

| Piece | Line | What it does |
|---|---|---|
| `moment_word` | 8 | the word for moment k, as it stands behind "touches:". |
| `moment_number` | 15 | the moments in the order of the list, as the numbers that extensions know. |
| `moment_name` | 25 | a moment as a word. |
| `touches_read` | 31 | read the line "touches:" of an extension's head: at which moments does it want to be called, and before, after or instead of what Needle does? |
| `stays` | 56 | is it one that stays (it has touches or keys)? |
| `has_line` | 63 | does this text have a line that begins like that? |
| `ext_path` | 70 | extensions\NAME.c, or with .efi. (Two can be in use at once.) |
| `ext_name` | 77 | can an extension have this name? Only letters, digits and _ , and not a word that means something already. |
| `ext_on` | 86 | is this extension built and switched on? |
| `order_of` | 91 | the place of this extension in the order you chose. 1000 = it isn't on that list. |
| `comes_first` | 101 | which of two extensions is called first: the one with the smaller order, else by name. |
| `heads_end` | 107 | give all of it back (Needle does that before it closes) |
| `heads_read` | 113 | read the heads of all scripts in extensions\ : name, keys, settings, moments. Number 0 is Needle itself. |
| `ext_find` | 139 | its number. 0 = there's no such extension. |
| `ext_says` | 141 | what it's for: its first line, without the // and the name. |
| `next_word` | 150 | the next name in a list like "save, undo". It gives the place behind it, 0 = no more. |
| `key_owner` | 161 | which other extension that is on has this key already? (0 = Needle itself, 999 = nobody.) Not counting "but". |
| `instead_owner` | 175 | which other one that is on does this moment instead of Needle? (A panel beside the text may belong to several: the first one that wants to be there is shown. See panel_wide in needle/editor/lines.c.) |
| `clashes` | 181 | write down everything that isn't right with the ones that are on. The answer is how many. |

## `needle/extensions/run.c`

running an extension that is a command

*It belongs to needle/extensions/build.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`copy`, `get64`, `give`, `length` and 2 more); `golem/screen.c` (`clear`, `show`, `show_line`, `show_n`); `golem/files.c` (`delete`, `read_file`, `write_file`); `needle/extend.c` (`note_read`, `note_write`, `put_short`); `needle/extensions/build.c` (`ext_get`, `fail_put`, `note_settings`); `needle/extensions/moments.c` (`ext_find`, `ext_name`, `ext_path`); `golem/code/programs.c` (`start_program`); `golem/ears.c` (`ear_open`)
- **Used by:** `needle/commands.c` (`ext_check`, `ext_run`); `needle/extensions/try.c` (`ext_run`); `needle/menu/does.c` (`ext_run`)
- **On the pendrive:** `extensions\running`
- **It keeps:** `go_name`, `go_line`

| Piece | Line | What it does |
|---|---|---|
| `ext_run` | 8 | run one that is on. If it says please_go, that text's name is in go_name afterwards. "words" is what stands behind its name. 0 = it didn't run. |
| `ext_check` | 40 | when Needle opens. Is the note still there? Then that extension never came back: switch it off. |

## `needle/extensions/switch.c`

switching extensions on and off

*It belongs to needle/extensions/build.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `needle/extensions/moments.c` (`ext_find`, `ext_path`, `instead_owner`, `key_owner` and 2 more); `golem/tools.c` (`add`, `copy`, `length`, `same`); `golem/screen.c` (`key`, `page_begin`, `page_end`); `needle/extensions/heads.c` (`field`, `key_of`, `set_put`); `needle/extensions/keys.c` (`ext_called`, `key_free`, `key_text`); `needle/menu/pick.c` (`ask_yes`, `draw_bar`, `say_note`); `golem/code/guides.c` (`says_its_job`); `golem/files.c` (`delete`); `needle/extensions/build.c` (`ext_build`)
- **Used by:** `needle/menu/does.c` (`choose_key`, `ext_off`, `ext_switch_on`); `needle/extensions/given.c` (`ext_switch_on`)

| Piece | Line | What it does |
|---|---|---|
| `choose_key` | 6 | ask for a key for this key line of extension i, until it's one that nobody has. 1 = it's settled. |
| `ext_off` | 24 | switch it off. If others need it, ask first. |
| `ext_switch_on` | 45 | switch it on, but first make sure that it clashes with nothing: 1. does it need others? Offer to switch those on too 2. does it want to do something instead of Needle that another one does already? Then you choose 3. |

## `needle/extensions/try.c`

building and trying an extension while its script is open

*It belongs to needle/extensions/live.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/screen.c` (`clear`, `key`, `page_begin`, `show` and 1 more); `golem/tools.c` (`copy`, `give`, `length`, `lower` and 1 more); `needle/extensions/moments.c` (`ext_find`, `ext_name`); `needle/extensions/turns.c` (`live_once`, `live_save`); `needle/compiler/build.c` (`build`); `needle/extensions/build.c` (`ext_build`); `needle/extensions/keys.c` (`ends`); `needle/extensions/live.c` (`live_go_to`); `needle/extensions/run.c` (`ext_run`); and 1 other scripts
- **Used by:** `needle/extensions/turns.c` (`live_build`, `live_try`)
- **It keeps:** `live_tried` (what it said, as long as it's being handed over)

| Piece | Line | What it does |
|---|---|---|
| `live_build` | 6 | save, and build what was changed: this extension, if that's what is open, or else everything that was changed. If there's a mistake, it offers to go there. |
| `live_try` | 31 | one of them asked for a quiet run (please_try): build the open text, if it's an extension that is on, and run it. What it shows goes onto a page of ours, and from there to the one that asked. The text you have open can't be changed by it: |

## `needle/extensions/turns.c`

the turns: every moment that extensions are told about

*It belongs to needle/extensions/live.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `needle/extensions/live.c` (`any_marked`, `live_call_raw`, `live_compare`, `live_go_to` and 2 more); `golem/tools.c` (`add`, `copy`, `get64`, `give` and 1 more); `needle/menu/pick.c` (`ask_text`, `draw_bar`, `list_ask`); `needle/extend.c` (`note_write`, `put_short`); `needle/extensions/keys.c` (`ext_called`, `key_free`); `needle/extensions/try.c` (`live_build`, `live_try`); `golem/play.c` (`play_over`); `golem/screen.c` (`key`); `needle/editor/draw.c` (`draw_text`); and 2 other scripts
- **Used by:** `needle/editor/edit.c` (`live_after`, `live_before`, `live_call`, `live_key` and 1 more); `needle/editor/draw.c` (`live_before`, `live_call`, `live_change`, `live_moment`); `needle/extensions/live.c` (`live_change`, `live_moment`, `live_save`); `needle/extensions/try.c` (`live_once`, `live_save`); `needle/editor/lines.c` (`live_call`); `needle/menu/does.c` (`live_set`); `needle/menu/place.c` (`live_call`)
- **It keeps:** `live_words` (the words that go along with an answer); `live_want`, `live_question`, `live_is_after`; `peek_text`, `peek_size`, `peek_at`, `live_list`

| Piece | Line | What it does |
|---|---|---|
| `live_once` | 9 | call one of them, and see to everything it did. The answer: did it say skip()? What it wants to ask is left in live_want. |
| `live_call` | 82 | the same, and as long as it asks you something: ask, and call it again with the answer. The screen is drawn first, so you see what the question is about (or the other text, if it said peek). |
| `live_moment` | 108 | a moment without an answer: tell everyone who wants to know (but one). |
| `live_change` | 115 | the text was changed: here were old_size letters, and now there are new_size. |
| `live_before` | 128 | a moment that can be stopped, or done by one of them. 0 = Needle does its own thing now, 1 = one did it instead, 2 = one said skip(). |
| `live_after` | 141 | call every extension that wants to know that this has just happened. |
| `live_save` | 149 | save the text. Needle can't do that itself: one of the extensions does. |
| `live_key` | 157 | does this key belong to one of them? Then it's its turn, and the answer is 1. |
| `live_set` | 166 | a setting of this one was changed: tell it. |
