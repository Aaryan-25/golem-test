// lantern/pages/info.c: the most important keys, in a few lines: what stands beside the word INFO before you open it
// INFO itself opens the guide (needle/guide/), where everything is explained. To change these lines: change them here, and type build.

// info_line: line i. 0 = there are no more.
u8 *info_line(u64 i)
{
    if (i == 0) return (u8 *)"up, down      choose";
    if (i == 1) return (u8 *)"Enter         open it, do it";
    if (i == 2) return (u8 *)"Esc           back";
    if (i == 3) return (u8 *)"any letter    the text box: type any command";
    if (i == 4) return (u8 *)"Ctrl+E        Needle's menu";
    if (i == 5) return (u8 *)"guide         everything explained; the same as INFO";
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
