// golem/open/page.c: what a command shows, on a page of Lantern
// (It belongs to golem/open/program.c, which says what all of it is about.)

// WHAT COMMANDS SHOW, IN LANTERN. A command that Lantern wants writes onto a page (golem/screen.c). Then Lantern opens again, and
// shows that page. The page is kept here as long as you read it: Lantern closes now and then, to let Golem look on GitHub.
u8 *kept_page; u64 kept_size, kept_new;
u64 kept_token;  // 1 = your token is on the kept page: no photo as long as Lantern can show it
// page_title: the big word above it: the first word of the command.
void page_title(u8 *line)
{
    u8 *t = desk + DESK_TITLE; u64 n = 0;
    while (line[n] && line[n] != ' ' && n < 20) {
        t[n] = line[n]; n++;
    }
    t[n] = 0;
}
// page_forget: throw the kept one away.   page_keep: the page is finished: keep it for Lantern, if there's something on it.
void page_forget() { give(kept_page); kept_page = 0; kept_size = 0; kept_new = 0; kept_token = 0; }
// page_new: a command begins, and gets a page of its own. But until that one is shown, the old one is still on the screen: if
// your token was on it, a photo that this command takes would show it (token_under).
void page_new() { token_under = kept_token; page_forget(); token_shown = 0; }
// page_keep: keep the page that is being shown, so that Lantern can show it again after it was closed and opened.
void page_keep()
{
    page_forget();
    if (page_text && page_length) {
        kept_page = page_text; kept_size = page_length; kept_new = 1; kept_token = token_shown;
        page_text = 0; page_on = 0;
    }
    page_end();
}
// online_down: tell Lantern whether there is internet: the desktop is white as long as there is, and black only when there's
// none. A key that stopped a look, or one answer that GitHub didn't give, changes nothing: what counts is whether the network is
// still there.
void online_down() { net_place = (u64)desk + DESK_ONLINE; net_tell(net_there && (air_on || phone_there())); }
// page_down: put a page down on the desk for Lantern.
void page_down(u8 *p, u64 n, u64 fresh, u64 asks)
{
    put64((u64)desk + DESK_PAGE, (u64)p); put64((u64)desk + DESK_PAGE_SIZE, n);
    put64((u64)desk + DESK_PAGE_NEW, fresh); put64((u64)desk + DESK_ASKS, asks);
    put64((u64)desk + DESK_KNOWS, 0);
}

// page_yes: ask for a yes. With a page: Lantern opens for a moment, shows it, and asks. The command goes on afterwards, where it
// was.
u64 page_yes()
{
    if (!page_text) return yes();
    u8 *p = page_text; u64 n = page_length; page_text = 0; page_down(p, n, 1, 1); u64 good = 0;
    if (page_stop) good = call_other(page_stop, ASK_YES);  // Lantern is open: it only has to ask
    else { put64((u64)desk + DESK_WAIT, 0); good = open_program(LANTERN) == WANTS_YES; }
    page_down(0, 0, 0, 0); page_text = p; page_length = n;
    if (good) show_line((u8 *)" yes"); else show_line((u8 *)" no");
    return good;
}
