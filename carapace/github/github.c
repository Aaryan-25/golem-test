// carapace/github/github.c: talking to GitHub
//
// With the phone plugged in, everything goes to and from your private repos on GitHub. Without it, the same three folders on
// the pendrive are used, and you carry the files. Either way they pass through these folders, so you can always look:
//   tasks\NAME.txt     a task Claude wrote: one Golem command on each line   (GitHub: golem-reports, folder golem6/tasks)
//   reports\NAME.txt   what happened                                          (GitHub: golem-reports, folder golem6)
//   update\golem.efi   a newer Golem                                          (GitHub: golem6, branch "ready")

// ---- Talking to GitHub -----------------------------------------------------------------------------------------------------
// github_name, golem_repo, reports_repo: where everything is on GitHub.
u8 *github_name() { return (u8 *)"api.github.com"; }
// golem_repo: where Golem's own code lies on GitHub: updates come from here.
u8 *golem_repo() { return (u8 *)"/repos/Aaryan-25/golem6/contents/"; }
// reports_repo: where reports and photos go, and where tasks come from. Another repo, so that a report can never touch the code.
u8 *reports_repo() { return (u8 *)"/repos/Aaryan-25/golem-reports/contents/golem6/"; }

// The token: from token.txt, or typed once and kept there. While you type it, only stars are shown.
u8 token[1000];
// token_letter: may this letter be in a token?
u64 token_letter(u64 c)
{
    return (c >= '0' && c <= '9') || (lower(c) >= 'a' && lower(c) <= 'z') || c == '_' || c == '-' || c == '.';
}
u64 token_wrong;                                           // GitHub refused the one in token.txt: ask for a new one
u64 token_open();                                          // further down: carapace/github/key.c
// need_token: get the token ready in "token". Read it from token.txt, and leave out everything that cannot belong to a token (an
// empty line, a space). If there is none, or GitHub refused it, ask you, and keep it in token.txt. 1 = there is one now.
// On a pendrive of Golem's own it's locked, and carapace/github/key.c asks for your password.
u64 need_token()
{
    if (root_pc) return token_open();
    // (A task may not read this file. But this isn't the task: it's Golem, who needs it to send the report. So for this one
    // moment the file may be opened; what comes out goes nowhere but into "token".)
    u64 r = (u64)record; u64 q = play; record = 0; play = 0; u8 *t = read_file((u8 *)"token.txt");
    record = (u8 *)r; play = q; u64 n = 0;
    if (token_wrong) {
        give(t); t = 0;
    }
    if (t) for (u64 i = 0; t[i] && n < 990; i++) if (token_letter(t[i])) { token[n] = t[i]; n++; }
    token[n] = 0; if (t) fill(t, 0, length(t)); give(t); if (n > 10) return 1;
    // nobody is there to type it, or nobody could see the question: Eye is open, and covers the whole screen
    if (quiet || record || play || page_silent) {
        show_line((u8 *)""); show((u8 *)"no GitHub token (type task, and it asks for it)");
        return 0;
    }
    show_line((u8 *)"GitHub wants your token. Type it here once, or save it as token.txt on the pendrive (Enter: not now).");
    show((u8 *)"token: "); n = 0;
    while (1) {
        u64 k = key_within(60000); if (!k) { n = 0; break; } if (k == 13 || k == 10) break;
        if (k == 8 && n > 0) { n--; show((u8 *)"\b \b"); }
        if (k < 127 && token_letter(k) && n < 990) { token[n] = (u8)k; n++; show((u8 *)"*"); }
    }
    token[n] = 0; show((u8 *)"\n"); if (n <= 10) { token[0] = 0; return 0; }
    token_wrong = 0; if (!write_file((u8 *)"token.txt", token, n)) show_line((u8 *)"(it couldn't be kept on the pendrive)");
    return 1;
}

u8 *answer; u64 answer_size;                               // what GitHub sent back
u64 status;                                                // its verdict: 200 good, 201 made, 404 not there (or not for you) ...
enum { ANSWER_ROOM = 4194304 };

// header: find a line like "Content-Length: 12" in the top part of an answer; gives the place after the colon, or 0.
u8 *header(u8 *p, u8 *end, u8 *name)
{
    u64 n = length(name);
    while (p < end) {
        u64 i = 0; while (i < n && p + i < end && lower(p[i]) == lower(name[i])) i++;
        if (i == n && p[n] == ':') { p = p + n + 1; while (*p == ' ') p++; return p; }
        while (p < end && *p != '\n') p++;
        p++;
    }
    return 0;
}

// token_forget: the token shouldn't be in memory now. The next time it's needed, need_token reads it again. (Only if it can: a
// token that was typed, and couldn't be kept on the pendrive, stays until the task is done, or its report couldn't be sent.)
void token_forget()
{
    if (root_pc) { fill(seal_text, 0, 17000); return; }    // (there it stays until a room opens: token_room)
    if ((record || play) && !exists((u8 *)"token.txt")) return;
    fill(token, 0, 1000); fill(seal_text, 0, 17000);
}
// token_prints: for "mantle attack token" (mantle/trials/seek.c): fingerprints of pieces of the token, so Mantle can look through
// the whole memory for it without ever knowing it. A piece is 8 letters, and each letter but the first few begins one. At 0 how
// many there are, at 8 a number that is mixed in, then 8 bytes for each. Whoever has these could work the token out again, with
// patience. So they lie only in memory, only while that command runs, and are wiped afterwards. 0 = there's no token. (The first
// 11 letters are the same in every GitHub token, and stand in Golem's own words too: they don't count.)
enum { PRINTS_SIZE = 8200 };
// token_print: the fingerprint of one piece of 8 letters, with the number that is mixed in.
u64 token_print(u64 v, u64 salt)
{
    v = (v ^ salt) * 0x9e3779b97f4a7c15; v = (v ^ v >> 29) * 0xbf58476d1ce4e5b9;
    return v ^ v >> 32;
}
// token_prints: fingerprints of every eight letters of your token. A room's letters are compared with these, so the token itself
// needn't lie where a room's door can read it.
u8 *token_prints()
{
    if (!token[0] && (root_pc || !exists((u8 *)"token.txt") || !need_token())) return 0;
    u8 *t = take(PRINTS_SIZE);
    if (!t) return 0;
    u64 salt = token_print((u64)t, 0x60136060136e6f77); u64 n = 0; u64 from = 4;
    if (starts(token, (u8 *)"github_pat_")) from = 8;
    for (u64 i = from; i + 8 <= length(token); i++) { put64((u64)t + 16 + n * 8, token_print(get64((u64)token + i), salt)); n++; }
    put64((u64)t, n); put64((u64)t + 8, salt); return t;
}

// github_heard: tell the ears what went over the line: api.github.com/golem6/fingerprint.txt (never the token).
void github_heard(u8 *way, u8 *repo, u8 *path, u64 send_size)
{
    u8 t[600]; t[0] = 0; add(t, github_name()); add(t, (u8 *)"/"); u64 k = 0; u64 i = 0;
    while (repo[i] && k < 3) { if (repo[i] == '/') k++; i++; }      // leave out /repos/Aaryan-25/
    u64 n = length(t); while (repo[i] && repo[i] != '/') { t[n] = repo[i]; n++; i++; }
    t[n] = '/'; n++; for (i = 0; path[i] && path[i] != '?' && n < 500; i++) { t[n] = path[i]; n++; }
    t[n] = 0; if (same(way, (u8 *)"GET")) ear((u8 *)"fetched", t, answer_size); else ear((u8 *)"sent", t, send_size);
}

// github_once: one question. way "GET" or "PUT". 1 = a whole answer came (status says what they think of it).
u64 github_once(u8 *way, u8 *repo, u8 *path, u8 *kind, u8 *send, u64 send_size)
{
    u8 q[2000]; status = 0; answer_size = 0; if (!answer) answer = take(ANSWER_ROOM + 8);
    if (!answer || length(repo) + length(path) > 500) { trouble = (u8 *)"not enough memory"; return 0; }
    if (!tls_open(github_name())) return 0;
    q[0] = 0; add(q, way); add(q, (u8 *)" "); add(q, repo); add(q, path); add(q, (u8 *)" HTTP/1.1\r\nHost: ");
    add(q, github_name());
    add(q, (u8 *)"\r\nUser-Agent: Golem\r\nConnection: close\r\nAccept: application/vnd.github"); add(q, kind);
    add(q, (u8 *)"\r\nAuthorization: Bearer "); add(q, token);
    if (send) { add(q, (u8 *)"\r\nContent-Type: application/json\r\nContent-Length: "); add_number(q, send_size, 0); }
    add(q, (u8 *)"\r\n\r\n");
    u64 went = tls_write(q, length(q)); fill(q, 0, 2000); if (went && send) went = tls_write(send, send_size);
    if (!went) { tls_close(); trouble = (u8 *)"the connection stopped"; return 0; }

    // The answer: a top part (lines), an empty line, then the content. How long the content is, the top part says.
    u64 n = 0; u64 top_size = 0; u64 want = 0; u64 known = 0; u64 chunks = 0; u64 done = 0;
    while (!done) {
        if (!tls_read()) {
            // The end. That's only fine if they said goodbye properly and never told us how long the content would be.
            tls_close(); if (same(trouble, (u8 *)"finished") && top_size && !known && !chunks) break;
            trouble = (u8 *)"the answer was cut off"; return 0;
        }
        if (n + piece_size > ANSWER_ROOM) { tls_close(); trouble = (u8 *)"the answer is too big"; return 0; }
        copy(answer + n, piece, piece_size); n = n + piece_size; answer[n] = 0;
        if (!top_size) {
            for (u64 i = 0; i + 3 < n; i++) if (same_bytes(answer + i, (u8 *)"\r\n\r\n", 4)) { top_size = i + 4; break; }
            if (!top_size) continue;
            if (!starts(answer, (u8 *)"HTTP/1.1 ")) { tls_close(); trouble = (u8 *)"it didn't follow the rules"; return 0; }
            status = (answer[9] - '0') * (u64)100 + (answer[10] - '0') * (u64)10 + answer[11] - '0';
            u8 *h = header(answer, answer + top_size, (u8 *)"Content-Length");
            if (h) { known = 1; while (*h >= '0' && *h <= '9' && want < 100000000) { want = want * 10 + *h - '0'; h++; } }
            h = header(answer, answer + top_size, (u8 *)"Transfer-Encoding");
            if (h && lower(*h) == 'c') { chunks = 1; known = 0; }
        }
        if (known && n >= top_size + want) done = 1;
        if (chunks) {                                      // "chunked": pieces with their size (in hex) in front; a 0 ends it
            u64 at_ = top_size; u64 to = top_size; u64 whole_ = 0;
            for (u64 round = 0; round < 2; round++) {      // first only look if it's all there, then take the sizes out
                at_ = top_size;
                while (at_ < n) {
                    u64 size = 0; u64 digits = 0;
                    while (at_ < n && digits < 8 && ((answer[at_] >= '0' && answer[at_] <= '9')
                        || (lower(answer[at_]) >= 'a' && lower(answer[at_]) <= 'f'))) {
                        size = size * 16 + hex_value(lower(answer[at_])); at_++; digits++;
                    }
                    if (!digits) break;
                    while (at_ < n && answer[at_] != '\n') at_++;
                    at_++; if (size == 0) { if (at_ <= n) whole_ = 1; break; }
                    if (at_ + size + 2 > n) break;
                    if (round == 1) { copy(answer + to, answer + at_, size); to = to + size; }
                    at_ = at_ + size + 2;
                }
                if (!whole_) break;
            }
            if (whole_) { want = to - top_size; done = 1; }
        }
    }
    tls_close(); if (!known && !chunks) want = n - top_size;
    copy(answer, answer + top_size, want); answer[want] = 0; answer_size = want; trouble = 0;
    github_heard(way, repo, path, send_size);
    return 1;
}

// github: the same, but it goes online first if needed, tries again once, and explains what's wrong. 1 = they said yes.
u64 github(u8 *way, u8 *repo, u8 *path, u8 *kind, u8 *send, u64 send_size)
{
    for (u64 tries = 0; tries < 2; tries++) {
        if (!online && !go_online(0)) return 0;
        if (!token[0] && !need_token()) return 0;
        if (github_once(way, repo, path, kind, send, send_size)) {
            // (422 on the second try: the first one had arrived already, only its answer was lost)
            if (status == 200 || status == 201 || (status == 422 && tries && send)) return 1;
            if (status == 401) {
                show((u8 *)"GitHub: this token isn't right (or has run out). It has "); show_number(length(token));
                show_line((u8 *)" letters.");
                if (starts(token, (u8 *)"github_pat_")
                    && length(token) != 93) show_line((u8 *)"A github_pat_ token has 93, so a letter is missing or too many.");
                if (!root_pc) show_line((u8 *)"Easiest: paste it into token.txt from Windows. Or type it again now.");
                token[0] = 0;
                token_wrong = 1;
                if (tries == 0 && need_token()) continue;
                return 0;
            }
            show((u8 *)"GitHub said "); show_number(status);
            if (status == 404 || status == 403) show((u8 *)": it isn't there, or your token may not open that repo");
            show((u8 *)"\n"); return 0;
        }
        if (way_out()) { online = 0; return 0; }           // you pressed a key
        online = 0;                                        // maybe the phone was plugged out and in: start over once
    }
    show((u8 *)"GitHub: "); show_line(trouble); return 0;
}

// base64: any bytes as plain letters, three bytes to four letters. GitHub wants files that way.
u64 base64(u8 *to, u8 *p, u64 n)
{
    u8 *letters = (u8 *)"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; u64 o = 0;
    for (u64 i = 0; i < n; i = i + 3) {
        u64 v = (u64)p[i] << 16; if (i + 1 < n) v = v | (u64)p[i + 1] << 8; if (i + 2 < n) v = v | p[i + 2];
        to[o] = letters[v >> 18]; to[o + 1] = letters[(v >> 12) & 63]; to[o + 2] = '='; to[o + 3] = '=';
        if (i + 1 < n) to[o + 2] = letters[(v >> 6) & 63];
        if (i + 2 < n) to[o + 3] = letters[v & 63];
        o = o + 4;
    }
    to[o] = 0; return o;
}

// send_file: put a file into golem-reports: in base64, inside a small note.
u64 send_file(u8 *name, u8 *p, u64 n)
{
    u8 *note = take(n * 4 / 3 + 200); u64 went = 0; if (!note) return 0;
    add(note, (u8 *)"{\"message\":\"golem6 report\",\"content\":\""); u64 m = length(note); m = m + base64(note + m, p, n);
    add(note + m - 4, (u8 *)"\"}");
    went = github((u8 *)"PUT", reports_repo(), name, (u8 *)"+json", note, length(note)); give(note); return went;
}
