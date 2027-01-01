// lantern/pages/air.c: the page WI-FI: every network is a line. Enter on it, type the password, Enter: joined. The next time Golem does it by itself.
//
// Lantern has no radio of its own. Golem does the work (drivers/wifi/shelf.c, which also says what lies where on the shelf), and
// Lantern only shows it, and hands over what you type.
// How you get there: SYSTEM, SETTINGS, the first line. Or just type: wifi
// While a task presses the keys, the lines are called "network 1", "network 2": a photo goes to golem-reports, and the names
// around tell where this laptop is.
enum { DESK_AIR = 5512, PANEL_AIR = 5, SHELF_EACH = 48, SHELF_LIST = 256, SHELF_HOW = 8, SHELF_NAME = 16, SHELF_PASS = 56,
    SHELF_WHY = 128 };
enum { AIR_KEPT = 1, AIR_JOINED = 2, AIR_CANT = 4, AIR_AWAY = 8 };
// further down: lantern/start/close.c
u64 golem_call(u64 what); u64 lantern_says(u64 wants); void say_all();
void open_panel(u64 which, u64 p); void open_setting(u8 *key_); void open_home(u8 *does);
// air_shelf: the shelf that Golem and this page share. 0 = this Golem has none.
u8 *air_shelf() { return (u8 *)get64((u64)desk + DESK_AIR); }
// ONLY THE LOUDEST are lines here, and every network that is remembered. The Dell hears 29, and most are neighbours too
// weak to join. (Golem knows them all: wifi join, in Needle.)
// air_find: line i of the page: where does it lie on the shelf? 0 =
// there's no such line. (The loudest come first there.)
// (nets_shown: a setting; as it came, 8)
u8 *air_find(u64 i)
{
    u8 *s = air_shelf(); if (!s) return 0; u64 all = get64((u64)s); u64 others = 0;
    for (u64 k = 0; k < all; k++) {
        u8 *e = s + SHELF_LIST + k * SHELF_EACH; u64 kept_ = e[0] & AIR_KEPT;
        if (!kept_) {
            others++;
            if (others > nets_shown) continue;
        }
        if (!i) return e;
        i--;
    }
    return 0;
}
// air_many: how many networks the page WI-FI shows.
u64 air_many() { u64 n = 0; while (air_find(n)) n++; return n; }
// air_line: the network of this line. 0 = the line isn't a network.
u8 *air_line(u64 i) { return air_find(i); }
// 1 = you're typing the password; it; how many letters; 1 = show them
u64 air_types; u8 air_pass[70]; u64 air_letters; u64 air_open_;
u64 air_drops;                                             // 1 = "forget it?" was asked
// air_none: is there nothing on the shelf yet?
u64 air_none(u64 bits) { for (u64 i = 0; i < air_many(); i++) { u8 *e = air_line(i); if (e[0] & bits) return 0; } return 1; }
// air_wipe: forget the password that was typed. After every use, and when the page closes.
void air_wipe() { fill(air_pass, 0, 70); air_letters = 0; air_types = 0; air_open_ = 0; air_drops = 0; }

// air_row: line i of the page, for set_row (lantern/sets/change.c). First the networks, then LOOK AGAIN, then on or off.
// air_loud: how strong a network is, in a word. (The number is how much was lost on the way, so small is good.)
u8 *air_loud(u64 n)
{
    if (n < 60) return (u8 *)"strong";
    if (n < 72) return (u8 *)"good";
    if (n < 82) return (u8 *)"weak";
    return (u8 *)"very weak";
}
// air_row: a line of the page WI-FI: a network with its strength, or one of the things to do below them. A task sees "network 1"
// instead of the name, so no name gets onto a photo.
u64 air_row(u64 i)
{
    u64 n = air_many(); u8 t[200]; t[0] = 0; u8 name[60]; name[0] = 0;
    // A network. What it's called, how it stands, and what Enter would do.
    if (i < n) {
        u8 *e = air_line(i); u64 is = e[0];
        if (play) {
            add(name, (u8 *)"network "); add_number(name, i + 1, 0);
        } else {
            put_text(name, e + 2, 32);
            for (u64 k = 0; name[k]; k++) if (name[k] < 32 || name[k] > 126) name[k] = '?';
        }
        u8 *says = (u8 *)"Enter: type its password"; add(t, (u8 *)"needs its password");
        if (is & AIR_KEPT) { t[0] = 0; add(t, (u8 *)"remembered"); says = (u8 *)"Enter: join it     Delete: forget it"; }
        if (is & AIR_CANT) {
            t[0] = 0; add(t, (u8 *)"can't be joined");
            says = (u8 *)"Golem only joins networks with a WPA2 password: not open ones, and not a company's";
        }
        if (is & AIR_AWAY) {
            t[0] = 0; add(t, (u8 *)"remembered, not heard");
            says = (u8 *)"Enter: look for it, and join it     Delete: forget it";
        }
        if (is & AIR_JOINED) { t[0] = 0; add(t, (u8 *)"JOINED"); says = (u8 *)"this is the one you're in     Delete: forget it"; }
        if (!(is & (AIR_AWAY | AIR_JOINED))) { while (length(t) < 24) add(t, (u8 *)" "); add(t, air_loud(e[1])); }
        // It's just being asked whether to forget it.
        if (i == line_on && air_drops) says = (u8 *)"Forget this network and its password?   y: yes     n: no";
        // Its password is just being typed. The letters are stars, until Tab shows them.
        if (i == line_on && air_types) {
            t[0] = 0; add(t, (u8 *)"password: "); u64 l = length(t);
            for (u64 k = 0; k < air_letters; k++) {
                t[l + k] = '*';
                if (air_open_) t[l + k] = air_pass[k];
            }
            t[l + air_letters] = '_'; t[l + air_letters + 1] = 0;
            says = (u8 *)"Enter: join     Tab: show or hide the letters     Esc: stop";
        }
        row_put(name, t, says, (u8 *)"%air"); return 1;
    }
    // Below the networks: things to do.
    if (i == n) {
        row_put((u8 *)"Look again", (u8 *)"Enter: listen for networks", (u8 *)"about ten seconds. The strongest ones stand here",
            (u8 *)"%air");
        return 1;
    }
    if (i == n + 1 && !air_none(AIR_JOINED)) {
        row_put((u8 *)"Wi-Fi off", (u8 *)"Enter: leave the network", (u8 *)"until you join one again, or restart", (u8 *)"%air");
        return 1;
    }
    if (i == n + 1 && !air_none(AIR_KEPT)) {
        row_put((u8 *)"Wi-Fi on", (u8 *)"Enter: join a remembered one", (u8 *)"the loudest one that is here", (u8 *)"%air");
        return 1;
    }
    return 0;
}
// air_golem: let Golem do this order, and say meanwhile what goes on. What it writes as text isn't needed: the shelf has it. 1 =
// Lantern has to close now.
u64 air_golem(u8 *order_, u8 *meanwhile)
{
    copy(desk + DESK_LINE, order_, length(order_) + 1); trouble[0] = 0;
    say(rows - 2, (u8 *)"", ink_plain()); say(rows - 1, meanwhile, ink_plain());
    u64 r = golem_call(1); page_load(desk); read_text = 0; if (r & 2) wipe();
    if (r & 4) { lantern_says(7); return 1; }              // (7: WANTS_AGAIN)
    return 0;
}
// air_tell: one sentence at the bottom of the page.
void air_tell(u8 *t) { trouble[0] = 0; put_text(trouble, t, 190); }
// air_how: how it's going: Golem writes that number onto the shelf while it joins.
u64 air_how() { u8 *s = air_shelf(); if (!s) return 0; return get64((u64)s + SHELF_HOW); }
// air_listens: look for networks, and stand on the first line.
u64 air_listens()
{
    if (air_golem((u8 *)"wifi look", (u8 *)"Listening for networks. About ten seconds ...     any key: stop")) return 1;
    line_on = 0; if (air_how() != 1) air_tell(air_shelf() + SHELF_WHY); else if (!air_many()) air_tell((u8 *)"no networks heard");
    say_all(); return 0;
}
// open_air: the page. What is remembered stands there at once; if nothing is joined, it listens right away.
u64 open_air()
{
    look_keep(); air_wipe();
    if (!get64((u64)desk + DESK_CALL)) {
        air_tell((u8 *)"this needs a newer Golem: update"); say_all();
        return 0;
    }
    if (air_golem((u8 *)"wifi state", (u8 *)"one moment ...")) return 1;
    if (!air_shelf()) { air_tell((u8 *)"this needs a newer Golem: update"); say_all(); return 0; }
    open_panel(PANEL_AIR, 0); if (air_none(AIR_JOINED)) return air_listens();
    return 0;
}
// air_joins: the line you're on, with what you typed (or nothing: then the remembered password).
u64 air_joins()
{
    u8 *s = air_shelf(); u8 name[40]; copy(name, air_line(line_on) + 2, 34);
    fill(s + SHELF_NAME, 0, 40); copy(s + SHELF_NAME, name, 33); fill(s + SHELF_PASS, 0, 70);
    copy(s + SHELF_PASS, air_pass, air_letters); air_wipe(); say_all();
    if (air_golem((u8 *)"wifi go", (u8 *)"Joining. About fifteen seconds ...     any key: stop")) return 1;
    fill(s + SHELF_PASS, 0, 70); line_on = 0; for (u64 i = 0; i < air_many(); i++) if (same(air_line(i) + 2, name)) line_on = i;
    if (air_how() == 1) {
        if (s[SHELF_WHY]) air_tell(s + SHELF_WHY);
        else air_tell((u8 *)"Joined. From now on Golem joins it by itself.");
    }
    // a wrong password: you can type it again at once
    else { air_tell(s + SHELF_WHY); if (air_how() == 2 && line_on < air_many()) air_types = 1; }
    say_all(); return 0;
}
// air_key: a key on this page. 1 = Lantern has to close now.
u64 air_key(u64 k)
{
    u64 n = air_many(); u64 all = set_count(3); if (!air_shelf()) { open_setting((u8 *)"wifi"); return 0; }
    // You are typing a password.
    if (air_types) {
        if (k == ESC) air_wipe();
        else if (k == 13) {
            if (air_letters < 8) air_tell((u8 *)"a Wi-Fi password has at least 8 letters");
            else return air_joins();
        }
        else if (k == 8) { if (air_letters) { air_letters--; air_pass[air_letters] = 0; } }
        else if (k == 9) air_open_ = 1 - air_open_;
        else if (k >= 32 && k < 127 && air_letters < 63) { air_pass[air_letters] = (u8)k; air_letters++; }
        say_all(); return 0;
    }
    // You were asked whether to forget a network. Only y does it.
    if (air_drops) {
        air_drops = 0; if (lower(k) != 'y') { say_all(); return 0; }
        u8 *s = air_shelf(); fill(s + SHELF_NAME, 0, 40); copy(s + SHELF_NAME, air_line(line_on) + 2, 33);
        if (air_golem((u8 *)"wifi drop", (u8 *)"one moment ...")) return 1;
        line_on = 0; air_tell((u8 *)"Forgotten."); say_all(); return 0;
    }
    // Else: move in the list.
    // (left goes back, as in the menu. It never forgets a network: that has a key of its own, Delete)
    if (k == ESC || k == 8 || k == LEFT) { open_setting((u8 *)"wifi"); return 0; }
    if (k == UP) { if (line_on) line_on--; else line_on = all - 1; }
    if (k == DOWN) { line_on++; if (line_on >= all) line_on = 0; }
    u64 is = 0; if (line_on < n) { u8 *e = air_line(line_on); is = e[0]; }
    if (k == DELETE && line_on < n && is & AIR_KEPT) air_drops = 1;
    // Enter. What it does depends on the line: listen again, Wi-Fi on or off, or join this network.
    if (k == 13 || k == RIGHT) {
        if (line_on == n) return air_listens();
        if (line_on > n) {
            if (!air_none(AIR_JOINED)) {
                if (air_golem((u8 *)"wifi off", (u8 *)"one moment ..."))  return 1;
                if (air_golem((u8 *)"wifi state", (u8 *)"one moment ..."))  return 1;
                line_on = 0; air_tell((u8 *)"Wi-Fi is off.");
            }
            else {
                if (air_golem((u8 *)"wifi on", (u8 *)"Joining. About fifteen seconds ...")) return 1;
                if (air_golem((u8 *)"wifi state", (u8 *)"one moment ...")) return 1;
                line_on = 0;
                if (air_none(AIR_JOINED)) air_tell((u8 *)"none of the remembered networks let us in");
                else air_tell((u8 *)"Joined.");
            }
        }
        else if (is & AIR_JOINED) air_tell((u8 *)"You're in this one already.");
        else if (is & AIR_CANT) air_tell((u8 *)"Golem can't join this kind of network.");
        else if (is & AIR_KEPT) return air_joins();
        else { air_wipe(); air_types = 1; }
    }
    say_all(); return 0;
}
