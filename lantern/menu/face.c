// lantern/menu/face.c: which face stands beside the menu: the eye, the pig or Matsya
//
// Each of the three words on the first screen has a face of its own (his plan, 26 Dec 2026). It stands in the menu itself: the
// fourth piece of a word's line, behind the explanation: "word MANTLE OF LIES | >ROOMS | ... | pig". Whatever you open from that
// word keeps its face. A word that names none takes the one of the word that led to its menu; and if nobody up to the first
// screen names one, it's Matsya.
// SETTINGS, LOOK, EYE, "Picture" can choose one face for all words instead.

u64 up_menu, up_word;                                      // the word that leads to a menu: its menu, and its place there
// menu_up: find the word that leads to menu m (its line says >NAME). 0 = there is none.
u64 menu_up(u64 m)
{
    for (up_menu = 0; menu_row(up_menu, 0); up_menu++) {
        if (up_menu == m) continue;
        for (up_word = 0; menu_row(up_menu, up_word); up_word++)
            if (row_does[0] == '>' && menu_find(row_does + 1) == m) return 1;
    }
    up_menu = 0; up_word = 0; return 0;
}
// face_word: the face that the word i of menu m names, in the menu or further up. The words are the ones of the setting
// "Picture".
u64 face_word(u64 m, u64 i)
{
    // (at most as many steps up as there can be menus in each other: a menu of yours may lead round in a circle)
    for (u64 steps = 0; steps < 8; steps++) {
        if (menu_row(m, i) && row_face[0]) {
            if (same(row_face, (u8 *)"none")) return FACE_NONE;
            if (same(row_face, (u8 *)"moon")) return FACE_MOON;
            if (same(row_face, (u8 *)"own")) return FACE_OWN;
            if (same(row_face, (u8 *)"circle")) return FACE_EYE;
            if (same(row_face, (u8 *)"pig")) return FACE_PIG;
            return FACE_MATSYA;
        }
        if (!m || !menu_up(m)) return FACE_MATSYA;
        m = up_menu; i = up_word;
    }
    return FACE_MATSYA;
}
// face_here: the face for the word you're on now. The pig needs its file: if that isn't on the disk, the eye stands in for it.
u64 face_here()
{
    u64 f = look_choice; if (f == FACE_EACH) f = face_word(menu_now, on);
    pig_missing = f == FACE_PIG && !pig_start(); if (pig_missing) f = FACE_EYE;
    return f;
}
// face_ring: does the ring (who talks to whom) stand around this face? It belongs to the eye; the other two have a setting.
u64 face_ring()
{
    return look_picture == FACE_EYE || (look_picture == FACE_PIG && look_pig_ring)
        || (look_picture == FACE_MATSYA && look_him_ring);
}
