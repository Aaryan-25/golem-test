// undo: takes back what you changed
// touches: text, open, change, end
// key: undo = Ctrl+Z  Take back the last change
// setting: step = word [letter|word|line]  How much you typed is taken back at once
// setting: most = 1000 [10..5000]  How many steps it remembers
// info: It remembers everything since you opened the text, also what other extensions changed.
// info: When you close the text, it forgets.

// Each step: where, which letters were there before (it keeps a copy), and how many are there now. Taking it back is putting the
// old ones in the place of the new ones.
// four numbers for each: where, the old letters, how many old, how many new
u64 *steps; u64 count;
enum { MOST = 5000 };
// step: number i of the remembered steps.
u64 *step(u64 i) { return steps + i * 4; }

// forget_all: give all steps back.
void forget_all() { for (u64 i = 0; i < count; i++) give((u8 *)step(i)[1]); count = 0; }
// forget_first: the oldest step goes, to make room.
void forget_first()
{
    if (!count) return;
    give((u8 *)step(0)[1]); count--; copy((u8 *)steps, (u8 *)(steps + 4), count * 32);
}

// joins: does this one letter belong to the step before? Only if it comes right behind it, and no new word (or line) starts.
u64 joins(u64 place_, u64 old, u64 new_)
{
    if (!count || old || new_ != 1 || setting_is((u8 *)"step", (u8 *)"letter")) return 0;
    u64 *s = step(count - 1); if (s[2] || !s[3] || s[0] + s[3] != place_) return 0;
    u64 c = text[place_]; u64 before = text[place_ - 1]; if (before == '\n' || c == '\n') return 0;
    if (setting_is((u8 *)"step", (u8 *)"word") && before == ' ' && c != ' ') return 0;
    return 1;
}

// remember: keep what a change took away. Letters typed one after another become one step.
void remember()
{
    u64 old = change_old_size(); u64 new_ = change_new_size();
    if (joins(change_at(), old, new_)) { u64 *s = step(count - 1); s[3] = s[3] + 1; return; }
    u64 most = setting_number((u8 *)"most"); while (count >= most || count >= MOST) forget_first();
    u8 *kept = take(old + 1); if (!kept) { forget_all(); return; }       // no memory: better nothing than something wrong
    copy(kept, change_old(), old); u64 *s = step(count); s[0] = change_at(); s[1] = (u64)kept; s[2] = old; s[3] = new_; count++;
}

// touch: remembers each change, and its key takes the last one back.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { forget_all(); give((u8 *)steps); steps = 0; return; }      // 160 KB, and every text it kept
    if (!steps) { steps = (u64 *)take(MOST * 32); if (!steps) return; }
    if (when == WHEN_OPEN) forget_all();
    if (when == WHEN_CHANGE) remember();
    if (when == WHEN_ACTION && what == 1) {
        if (!count) { tell((u8 *)"nothing to take back"); return; }
        u64 *s = step(count - 1);
        if (!change_text(s[0], s[3], (u8 *)s[1], s[2])) { tell((u8 *)"that can't be taken back"); return; }
        at = s[0] + s[2]; give((u8 *)s[1]); count--;
        u8 t[60]; t[0] = 0; add(t, (u8 *)"taken back, "); add_number(t, count, 0); add(t, (u8 *)" more"); tell(t);
    }
}
