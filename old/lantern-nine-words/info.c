// lantern/info.c: the info: about Golem itself, in Lantern. (About the editor and extensions: Needle's own info.)
// To change a page: change its lines here, and type build.
enum { INFO_PAGES = 3 };
u8 *info_name(u64 p) { if (p == 0) return (u8 *)"KEYS"; if (p == 1) return (u8 *)"SHADOWS"; return (u8 *)"GOLEM"; }
// info_line: line i of page p. 0 = there are no more.
u8 *info_line(u64 p, u64 i)
{
    if (p == 0) {
        if (i == 0) return (u8 *)"up, down         choose";
        if (i == 1) return (u8 *)"Enter            open it, do it";
        if (i == 2) return (u8 *)"Esc              back; and in the menu: show the keys";
        if (i == 3) return (u8 *)"any letter       the text box: a command line";
        if (i == 4) return (u8 *)"";
        if (i == 5) return (u8 *)"In the box: up and down choose, Tab fills in. In an empty one, up: older lines.";
        if (i == 6) return (u8 *)"It knows every command, also Needle's and those of your extensions.";
        if (i == 7) return (u8 *)"";
        if (i == 8) return (u8 *)"Your own words: lantern\\lantern.txt, or SETTINGS.";
    }
    if (p == 1) {
        if (i == 0) return (u8 *)"The diamond is the lantern, and the only light there is.";
        if (i == 1) return (u8 *)"Every word throws a shadow. The one you're on stands in the light.";
        if (i == 2) return (u8 *)"In the circle stands everyone who talks. A light flies when one talks to another.";
        if (i == 3) return (u8 *)"";
        if (i == 4) return (u8 *)"The spider comes when something is new, or goes wrong, and writes it down.";
        if (i == 5) return (u8 *)"For small things only one of its legs comes, and taps on the text box.";
        if (i == 6) return (u8 *)"Black and white change places for a moment when Golem gets online.";
    }
    if (p == 2) {
        if (i == 0) return (u8 *)"Golem 6 is a small system of its own. Under it is only the laptop's firmware.";
        if (i == 1) return (u8 *)"All of it lies on the pendrive as raw code. Change a script, and type build.";
        if (i == 2) return (u8 *)"";
        if (i == 3) return (u8 *)"Golem      makes the laptop work: screen, keys, files, internet, encryption";
        if (i == 4) return (u8 *)"Carapace   tasks, updates, reports and photos, through GitHub";
        if (i == 5) return (u8 *)"Needle     the commands, the editor, and the compiler that builds Golem";
        if (i == 6) return (u8 *)"Lantern    this: the menu";
        if (i == 7) return (u8 *)"Eye, Spider, Mantle    who talks to whom, the alerts, the room";
        if (i == 8) return (u8 *)"If a new one doesn't start, the one before comes back by itself.";
    }
    return 0;
}
