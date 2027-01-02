// mantle/begin.c: small things that both starts need: Mantle's own (mantle/start.c) and danger mode's (mantle/making/danger.c)

// The desk: the piece of memory that Golem and Mantle share. (golem/open/program.c has the other half; the numbers must be the
// same.) (5520: where Golem can be called, to carry packets and play tones)
enum { DESK_WANTS = 8, DESK_WAITING = 48, DESK_SAID = 56, DESK_LINE = 64, DESK_PLAY = 5200, DESK_CARRY = 5520,
    DESK_PRINTS = 5536 };
// this number at DESK_SAID: Golem wants our words there. An older Golem doesn't, and looks in mantle\found.txt
enum { SAY_HERE = 0x5341594 };

// number_in: the next number in these words, from "at" on. 0 = there is none.
u64 number_in(u8 *words, u64 *at)
{
    u64 i = *at; u64 n = 0;
    while (words[i] && !is_number(words[i])) i++;
    while (is_number(words[i])) {
        n = n * 10 + words[i] - '0'; i++;
    }
    *at = i;
    return n;
}

// note_trying: write the note that says "a room is being tried".
// Which command it was stands in it, and Golem says so if it finds the note later.
void note_trying()
{
    u8 t[100]; t[0] = 0; add(t, (u8 *)"trying mantle "); add(t, trying_what); add(t, (u8 *)"\n");
    write_file((u8 *)"mantle\\trying", t, length(t));
}

// quiet_look: can this PC make rooms? Say something only if it can't.   quiet_look_: never say anything.
u64 quiet_look_() { quiet = 1; u64 can = look(); quiet = 0; return can; }
// quiet_look: can this PC make rooms? The reasons are only shown if it can't.
u64 quiet_look() { quiet = 1; u64 can = look(); quiet = 0; if (!can) look(); return can; }

// all_back: the paper for what a room says, the orders, and the list of saves: back to the firmware.
void all_back()
{
    pages_give((u64)said, SAID_ROOM + 8); said = 0;
    if (orders) ask(boot, 72, orders, 0, 0, 0, 0, 0);
    orders = 0; give(saves_list); saves_list = 0;
}

// on_screen: does the room's screen say this?   type_in: press these keys in the room.
u64 on_screen(u8 *t)
{
    u8 *s = screen_letters(); u64 n = length(t);
    for (u64 i = 0; i + n <= 2000; i++) {
        u64 k = 0;
        while (k < n && s[(i + k) * 2] == t[k]) k++;
        if (k == n) return 1;
    }
    return 0;
}
// type_in: type a text into the room, as fast as a person would.
void type_in(u8 *t) { while (*t) { key_into(*t); room_run(40); t++; } }
