// lantern/sets/taken.c: the list of settings, taken apart: one row, one value, one page
// (It belongs to lantern/sets/file.c, which says what all of it is about.)

// ---- The list, taken apart
// (with eight rooms and all their rows it's about 300. One that doesn't fit isn't there, so there's room to spare)
enum { SETS_MOST = 400, PLACES_MOST = 64 };
u64 set_at[400]; u64 set_place[400]; u64 set_is[400];      // for each row: where its line is, its page, and how it is now
u64 sets_many;
u64 place_at[64]; u64 place_first[64];                     // for each page: where its line is, and its first row
u64 places_many;
// set_piece: piece k of row i (0 name, 1 key, 2 kind, 3 values, 4 as it came, 5 what it means, 6 where, 7 command).
void set_piece(u8 *to, u64 i, u64 k)
{
    u8 *p = (u8 *)set_at[i]; for (u64 n = 0; n <= k; n++) p = piece_of(to, p, 250);
}
// set_kind: its kind, one letter.   set_find: the row with this key; sets_many = none.
u64 set_kind(u64 i) { u8 t[260]; set_piece(t, i, 2); return t[0]; }
// set_find: which row has this key? sets_many = none.
u64 set_find(u8 *key_)
{
    u8 t[260]; u64 i = 0; while (i < sets_many) { set_piece(t, i, 1); if (same(t, key_)) return i; i++; }
    return i;
}
// opt_word: word number v of a row of words, into "to". 0 = it hasn't so many.
u64 opt_word(u8 *to, u8 *words, u64 v)
{
    u8 *p = words; for (u64 k = 0; k <= v; k++) { if (!*p) return 0; p = one_word(to, p, 20); }
    return 1;
}
// set_numbers: is this a setting with a number? Then its least, its most, its step and its unit.
u64 num_least, num_most, num_step; u8 num_unit[12];
u64 set_numbers(u64 i)
{
    u8 t[260]; u8 w[24]; set_piece(t, i, 3); if (t[0] != '#') return 0;
    u64 n[3];
    for (u64 k = 0; k < 3; k++) {
        n[k] = 0;
        if (opt_word(w, t, k + 1)) for (u64 j = 0; is_number(w[j]); j++) n[k] = n[k] * 10 + w[j] - '0';
    }
    num_least = n[0]; num_most = n[1]; num_step = n[2]; num_unit[0] = 0; if (opt_word(w, t, 4)) put_text(num_unit, w, 10);
    return 1;
}
// set_read: what this word means for row i: its number. SET_NOT = the setting can't be that.
enum { SET_NOT = 0x7fffffff };
u64 set_read(u64 i, u8 *w)
{
    if (set_numbers(i)) {
        u64 n = 0; if (!is_number(w[0])) return SET_NOT;
        for (u64 k = 0; is_number(w[k]) && k < 9; k++) n = n * 10 + w[k] - '0';
        if (n < num_least || n > num_most) return SET_NOT;
        return n;
    }
    u8 t[260]; u8 a[24]; set_piece(t, i, 3); for (u64 k = 0; opt_word(a, t, k); k++) if (same(a, w)) return k;
    return SET_NOT;
}
// set_came: how it came.   set_num: how the setting with this key is now.   set_say: value v as its word, for the file.
u64 set_came(u64 i) { u8 t[260]; set_piece(t, i, 4); u64 v = set_read(i, t); if (v == SET_NOT) return 0; return v; }
// set_num: how it is now, by its key.
u64 set_num(u8 *key_) { u64 i = set_find(key_); if (i == sets_many) return 0; return set_is[i]; }
// set_say: a value as it stands in the file.
void set_say(u8 *to, u64 i, u64 v)
{
    to[0] = 0; if (set_numbers(i)) { add_number(to, v, 0); return; }
    u8 t[260]; set_piece(t, i, 3); if (!opt_word(to, t, v)) to[0] = 0;
}
// set_show: the same for your eyes: a space instead of -, and the unit behind a number.
void set_show(u8 *to, u64 i, u64 v)
{
    set_say(to, i, v); if (set_numbers(i)) {
        if (!v && num_unit[0] == 'm') { copy(to, (u8 *)"never", 6); return; }
        if (num_unit[0]) { add(to, (u8 *)" "); add(to, num_unit); }
        return;
    }
    for (u64 k = 0; to[k]; k++) if (to[k] == '-') to[k] = ' ';
}
// set_wears: does this row have a value at all (or is it only something to do, or to read)?
u64 set_wears(u64 i) { u64 k = set_kind(i); return k != 'd' && k != 'i'; }

// sets_build: make the list, and note where every row and page begins. The rooms come last, so a new room moves nobody's place.
u64 sets_build()
{
    if (!sets) sets = take(SETS_ROOM);
    if (!sets) return 0;
    sets[0] = 0; sets_pc(); sets_look(); sets_alerts(); sets_box(); sets_needle(); sets_updates(); sets_rooms();
    sets_many = 0; places_many = 0;
    for (u8 *p = sets; *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"page");
        if (w && places_many < PLACES_MOST) {
            place_at[places_many] = (u64)w; place_first[places_many] = sets_many; places_many++;
        }
        w = word_here(p, (u8 *)"row"); if (!w || sets_many >= SETS_MOST) continue;
        set_at[sets_many] = (u64)w; set_place[sets_many] = places_many - 1; sets_many++;
    }
    return 1;
}
// A page: its tab, its name, and how many rows it has.
// place_tab: to which tab does page p belong?   place_name: its name.   place_rows: how many rows it has.
u64 place_tab(u64 p) { u8 *t = (u8 *)place_at[p]; return t[0] - '0'; }
// place_name: the big word for it, in capitals.
void place_name(u8 *to, u64 p)
{
    piece_of(to, (u8 *)place_at[p] + 2, 20);
    for (u64 i = 0; to[i]; i++) if (to[i] >= 'a' && to[i] <= 'z') to[i] = (u8)(to[i] - 32);
}
// place_rows: how many rows stand on it.
u64 place_rows(u64 p)
{
    u64 end = sets_many; if (p + 1 < places_many) end = place_first[p + 1];
    return end - place_first[p];
}
// tab_place: page number i of this tab, counted in the whole list. PLACES_MOST = there is none.
u64 tab_place(u64 tab, u64 i)
{
    for (u64 p = 0; p < places_many; p++) if (place_tab(p) == tab) { if (!i) return p; i--; }
    return PLACES_MOST;
}
// tab_pages: how many pages it has.
u64 tab_pages(u64 tab) { u64 n = 0; while (tab_place(tab, n) != PLACES_MOST) n++; return n; }
