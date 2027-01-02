// carapace/github/key.c: the token on a pendrive of Golem's own: locked with your password
//
// (The script isn't called token: a file whose name begins like that is never shown or copied.)
// On such a pendrive (golem/keeps/home.c) the token lies only locked: golem\token-locked.bin (golem/seal/password.c). His
// answers, 26 Dec 2026:
//   - The password is asked for only when you want something from GitHub: update, task, report, auto on. Nothing goes there by itself, unless you typed auto on.
//   - It's asked for once. Then the token stays in memory until the next restart.
//   - When a room opens, the token is wiped, and GitHub stays closed until Golem starts anew. Whoever broke out of a room could be watching the keys, so the password isn't asked for again.
//   - The Wi-Fi password isn't locked: the PC joins by itself, as always.
// Everywhere else (Golem on a PC's disk) the token lies in token.txt as before.

enum { WORD_LEAST = 8, WORD_ROOM = 128 };                  // the shortest password, and the room for one
u64 token_shut;                                            // 1 = a room was opened since the start: GitHub is closed
u64 token_auto;                                            // 1 = you typed auto on: it may look by itself while the token is open
// token_file: where it lies, locked.
u8 *token_file() { return (u8 *)"golem\\token-locked.bin"; }
// token_nobody: can't anybody answer now? (It looks by itself, or a task runs, or Eye covers the screen.)
u64 token_nobody() { return quiet || record || play || page_silent; }
// token_word: ask for a line that nobody may see: a star for each letter. 1 = you typed something and Enter.
u64 token_word(u8 *question, u8 *to, u64 room)
{
    if (page_text) page_drop();
    u64 n = 0; show(question);
    while (1) {
        u64 k = key_within(120000); if (!k || k == ESC) { n = 0; break; }
        if (k == 13 || k == 10) break;
        if (k == 8 && n > 0) { n--; show((u8 *)"\b \b"); }
        if (k >= 32 && k < 127 && n + 1 < room) { to[n] = (u8)k; n++; show((u8 *)"*"); }
    }
    fill(to + n, 0, room - n); show((u8 *)"\n"); return n != 0;
}
// token_choose: choose a new password: twice the same. 1 = it's in "to".
u64 token_choose(u8 *to)
{
    u8 again[128];
    show_line((u8 *)"Choose a password for the token. Three or four words are better than one hard word. Nobody can bring it back: if you forget it, you make a new token on GitHub.");
    while (1) {
        if (!token_word((u8 *)"new password (Esc: not now): ", to, WORD_ROOM)) return 0;
        if (length(to) < WORD_LEAST) { show_line((u8 *)"That is too short: 8 letters at least."); continue; }
        if (!token_word((u8 *)"the same once more: ", again, WORD_ROOM)) { fill(to, 0, WORD_ROOM); return 0; }
        u64 is = same(to, again); fill(again, 0, WORD_ROOM); if (is) return 1;
        show_line((u8 *)"Those two weren't the same.");
    }
}
// token_locked: lock this token with a new password that you choose, into "to". The answer: how long it is. 0 = not now.
u64 token_locked(u8 *to, u8 *t)
{
    u8 word[128]; if (!token_choose(word)) return 0;
    show_line((u8 *)"locking ..."); u64 n = lock(to, t, length(t), word); fill(word, 0, WORD_ROOM);
    if (!n) show_line((u8 *)"This PC has no good random numbers, so it can't be locked here.");
    return n;
}
// token_keep: the same, and write it onto the pendrive. 1 = it's there.
u64 token_keep(u8 *t)
{
    u8 b[1064]; if (stick_locked()) { stick_says((u8 *)"token"); return 0; }
    u64 n = token_locked(b, t); if (!n) return 0;
    if (!write_file(token_file(), b, n)) { show_line((u8 *)"token: it couldn't be written onto the pendrive"); return 0; }
    show_line((u8 *)"The token is on the pendrive, locked."); return 1;
}
// token_clean: leave out what can't belong to a token (an empty line, a space). The answer: how long it is then.
u64 token_clean(u8 *t)
{
    u64 n = 0; for (u64 i = 0; t[i]; i++) if (token_letter(t[i])) { t[n] = t[i]; n++; }
    t[n] = 0; return n;
}
// token_closed: was a room open since the start? Then say so: GitHub stays closed, and nothing secret is typed any more.
u64 token_closed()
{
    if (!token_shut) return 0;
    show_line((u8 *)"GitHub stays closed, because a room was open. After a restart it asks for your password again.");
    return 1;
}
// token_new: a new one, typed by you. It counts from now on, and is locked onto the pendrive.
// (Not after a room: whoever broke out of it could be watching the keys.)
u64 token_new()
{
    if (token_closed()) return 0;
    if (!token_word((u8 *)"Your GitHub token (Esc: not now): ", token, 1000)) { token[0] = 0; return 0; }
    if (token_clean(token) <= 10) { token[0] = 0; show_line((u8 *)"That is no token."); return 0; }
    token_wrong = 0; token_keep(token); return 1;
}
// token_open: get the token ready: ask for the password. 1 = it's in "token".
u64 token_open()
{
    if (token_closed()) return 0;
    if (token_nobody()) { show((u8 *)"the token is locked. Type task or update, and it asks for your password"); return 0; }
    if (token_wrong) return token_new();
    // A token.txt that you put there from another PC: lock it, and take the open one away.
    u8 *t = read_file((u8 *)"token.txt");
    if (t) {
        u64 n = file_size; copy(token, t, 990 * (n > 990) + n * (n <= 990)); token[990] = 0; if (n < 990) token[n] = 0;
        fill(t, 0, n); give(t); if (token_clean(token) > 10) {
            show_line((u8 *)"There's an open token.txt on the pendrive. It gets locked now.");
            if (token_keep(token)) delete((u8 *)"token.txt");
            return 1;
        }
        token[0] = 0;
    }
    u8 *b = read_file(token_file()); u64 n = file_size;
    if (!b) { show_line((u8 *)"There is no GitHub token on this pendrive yet."); return token_new(); }
    if (!lock_whole(b, n)) {
        give(b);
        show_line((u8 *)"The locked token on this pendrive is damaged: no password opens it any more. Type your token once more, and it's locked anew.");
        return token_new();
    }
    u64 good = 0; u8 word[128]; u64 tries = 0;
    while (tries < 5 && !good) {
        if (!token_word((u8 *)"Password for GitHub (Esc: not now): ", word, WORD_ROOM)) break;
        tries++; good = unlock(token, b, n, word); fill(word, 0, WORD_ROOM);
        if (!good) show_line((u8 *)"That wasn't it.");
    }
    give(b); if (!good) token[0] = 0;
    // (five times no: it needn't be you. One changed letter in the file looks just the same)
    if (tries == 5 && !good) show_line((u8 *)"If you're sure of the password, the file is damaged. Then type: token new");
    return good != 0;
}
// token_room: a room is about to open. Nothing of the token stays in memory, nor anything it could be made from again (line_wipe,
// golem/seal/talk.c: the last question to GitHub, and its keys), and nothing more goes to GitHub until a restart.
void token_room()
{
    if (!root_pc) return;
    fill(token, 0, 1000); line_wipe(); token_shut = 1; token_auto = 0;
    // (GitHub's answers go too: in its lists of files stand addresses with a little key of their own, good for some minutes)
    if (answer) fill(answer, 0, ANSWER_ROOM);
    fill(piece, 0, 16900);
}
// token_command: the command token.
void token_command(u8 *w)
{
    if (record || play || quiet) { show_line((u8 *)"token: not from inside a task"); return; }
    if (!root_pc) {
        show_line((u8 *)"token: this Golem has it in token.txt. It's only locked on a pendrive made with: install pendrive");
        return;
    }
    if (same(w, (u8 *)"new")) { token_new(); return; }
    if (same(w, (u8 *)"password")) { if (token[0] || token_open()) token_keep(token); return; }
    if (same(w, (u8 *)"close")) {
        fill(token, 0, 1000); line_wipe(); token_auto = 0;
        show_line((u8 *)"Closed. The next time it asks for your password.");
        return;
    }
    if (*w) { show_line((u8 *)"token: alone, or: token password, token new, token close"); return; }
    if (token_shut) show_line((u8 *)"Closed until a restart, because a room was open.");
    else if (token[0]) show_line((u8 *)"Open, until a restart or until a room opens. To close it now: token close");
    else if (exists(token_file())) show_line((u8 *)"Locked. update, task and report ask for your password.");
    else show_line((u8 *)"There's none on this pendrive yet. To type it in: token new");
}
