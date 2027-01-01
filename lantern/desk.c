// lantern/desk.c: where things lie on the desk
// The desk: the piece of memory that Golem and Lantern share. (golem/open/program.c has the other half; the numbers must be the same.)
enum { DESK_WANTS = 8, DESK_WAIT = 16, DESK_TYPED = 24, DESK_ROOM = 40, DESK_LINE = 64, DESK_NOTE = 5000, DESK_PLAY = 5200,
    DESK_WAITING_ = 48, DESK_BEHIND = 5528 };
enum { WANTS_RUN = 1, WANTS_LOOK = 2, WANTS_NEEDLE = 4, WANTS_YES = 5, WANTS_NO = 6, WANTS_AGAIN = 7 };
// the older lines; where Golem and Lantern begin, so they can call each other; and 1 = open with SETTINGS
enum { DESK_HISTORY = 512, DESK_CALL = 5480, DESK_LANTERN = 5488, DESK_ONLINE = 5544, DESK_PLACE = 5552 };
u8 *desk;
// room_waits: does a room stand still, waiting for you to come back to it? (Mantle leaves a note about it on the desk.)
u64 room_waits() { return get64((u64)desk + DESK_WAITING_) != 0; }
