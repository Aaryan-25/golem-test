// redo: brings back what undo took away
// needs: undo
// touches: text, open, change, end
// key: redo = Ctrl+Y  Bring back what was just taken back
// info: As soon as you change anything else, there's nothing to bring back any more.

// It listens to every change. One made by undo is remembered the other way round: which letters undo took away, and where.
// four numbers for each: where, the letters, how many, how many stand there now
u64 *steps; u64 count;
enum { MOST = 5000 };
// step: one remembered step.
u64 *step(u64 i) { return steps + i * 4; }
// forget_all: no step is left to do again.
void forget_all() { for (u64 i = 0; i < count; i++) give((u8 *)step(i)[1]); count = 0; }

// touch: whatever undo takes back is remembered here. As soon as you change something yourself, it's forgotten.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { forget_all(); give((u8 *)steps); steps = 0; return; }
    if (!steps) { steps = (u64 *)take(MOST * 32); if (!steps) return; }
    if (when == WHEN_OPEN) forget_all();
    if (when == WHEN_CHANGE) {
        if (!same(change_by(), (u8 *)"undo")) { forget_all(); return; }
        if (count == MOST) forget_all();
        u8 *kept = take(change_old_size() + 1); if (!kept) { forget_all(); return; }
        copy(kept, change_old(), change_old_size()); u64 *s = step(count); s[0] = change_at(); s[1] = (u64)kept;
        s[2] = change_old_size(); s[3] = change_new_size(); count++;
    }
    if (when == WHEN_ACTION && what == 1) {
        if (!count) { tell((u8 *)"nothing to bring back"); return; }
        u64 *s = step(count - 1);
        if (!change_text(s[0], s[3], (u8 *)s[1], s[2])) { tell((u8 *)"that can't be brought back"); return; }
        at = s[0] + s[2]; give((u8 *)s[1]); count--;
        u8 t[60]; t[0] = 0; add(t, (u8 *)"brought back, "); add_number(t, count, 0); add(t, (u8 *)" more"); tell(t);
    }
}
