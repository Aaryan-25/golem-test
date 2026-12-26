// lantern/pages/info.c: the info: about Golem itself, in Lantern. (About the editor and extensions: Needle's own info.)
// To change a page: change its lines here, and type build.
enum { INFO_PAGES = 1 };
// info_name: the big word of page p.
u8 *info_name(u64 p) { if (p == 0) return (u8 *)"INFO"; return (u8 *)""; }
// info_line: line i of page p. 0 = there are no more.
u8 *info_line(u64 p, u64 i)
{
    if (p) return 0;
    if (i == 0) return (u8 *)"up, down      choose";
    if (i == 1) return (u8 *)"Enter         open it, do it";
    if (i == 2) return (u8 *)"Esc           back";
    if (i == 3) return (u8 *)"any letter    the text box: type any command";
    if (i == 4) return (u8 *)"Ctrl+E        Needle's menu";
    if (i == 5) return (u8 *)"help          (type it) every command there is";
    if (i == 6) return (u8 *)"";
    if (i == 7) return (u8 *)"Golem         makes the laptop work, and starts everything else";
    if (i == 8) return (u8 *)"Lantern       this menu";
    if (i == 9) return (u8 *)"Needle        where you type, write, and build";
    if (i == 10) return (u8 *)"Eye           who talks to whom";
    if (i == 11) return (u8 *)"Mantle        rooms: whole pretend PCs behind walls";
    if (i == 12) return (u8 *)"Spider        brings the news";
    if (i == 13) return (u8 *)"";
    if (i == 14) return (u8 *)"If a new one doesn't start, the one before comes back by itself.";
    return 0;
}
