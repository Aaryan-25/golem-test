// eye/code/room.c: the memory where everything it knows lies
//
// Eye closes for a moment whenever Golem looks on GitHub. Reading all the code again each time would be slow, so all of it lies
// in memory that stays, "the room", and the ears remember where it is. The room itself is small: a few numbers, and the lists.
// Each list has its own memory, and takes more when it gets full (golem/tools.c), so there's no number here that Golem's code
// could outgrow. If the PC has no memory left, something is missing in the map. Then code_missing isn't 0, and Eye says so
// everywhere.

enum { DEF_SIZE = 9, TIE_SIZE = 3, FILE_SIZE = 176, HASHES = 16384 };
// The lists in the room: scripts, letters of code, names, strings, what was heard (three belong together), files.
enum { IN_SCRIPTS = 0, IN_CODE = 1, IN_DEFS = 2, IN_TIES = 3, IN_HEARD = 4, IN_WHO = 5, IN_WITH = 6, IN_FILES = 7, IN_LISTS = 8 };
// The room: a mark that says how it's divided, 13 numbers, the lists (at ROOM_FIRST, golem/ears.c), and two tables to find a name
// or a file quickly. Whoever divides it in another way gives ROOM_MARK a new number, and an older room is thrown away.
enum { ROOM_MARK = 0x4559453038, ROOM_TABLES = 1024, ROOM_SIZE = 263168 };

u64 room;
// The code (eye/code/words.c)
u8 *scripts_; u64 script_count; u64 script_long;           // every script: its name, and a few numbers; how many bytes each takes
u8 *code; u64 code_used;                                   // the text of all of them, one behind the other
u64 *defs; u64 def_count;                                  // everything that has a name, nine numbers each
u64 *ties; u64 tie_count;                                  // every string: from, to, how often
u64 *hashes;                                               // to find a name quickly
// What was heard (eye/known/heard.c)
// how many, how many of them won't change any more, and which of the ears comes next
u8 *heard; u64 heard_count, heard_sure, heard_from;
u8 *heard_who; u8 *heard_with;                             // for each: which two on the ring
// The files (eye/known/owners.c)
u8 *files_; u64 file_count; u64 *file_hashes;
u64 code_number, files_number;                             // what the ears had counted when the code and the files were last read
// how many scripts, names or strings couldn't be read, or didn't fit into memory (then the map isn't whole)
u64 code_missing;
u64 seen_number;                                           // ... and when you last saw LIVE
u64 heard_read;                                            // 1 = the record on the pendrive was read

// room_list: the four numbers of list i.
u64 *room_list(u64 i) { u64 *l = (u64 *)(room + ROOM_FIRST); return l + i * LIST_LONG; }
// list_place: where list i lies now.
u64 list_place(u64 i) { u64 *l = room_list(i); return l[LIST_AT]; }
// room_places: where everything is now. After a list grew, it lies somewhere else.
void room_places()
{
    scripts_ = (u8 *)list_place(IN_SCRIPTS); code = (u8 *)list_place(IN_CODE); defs = (u64 *)list_place(IN_DEFS);
    ties = (u64 *)list_place(IN_TIES); heard = (u8 *)list_place(IN_HEARD); heard_who = (u8 *)list_place(IN_WHO);
    heard_with = (u8 *)list_place(IN_WITH); files_ = (u8 *)list_place(IN_FILES);
    hashes = (u64 *)(room + ROOM_TABLES); file_hashes = hashes + HASHES;
    u64 *l = room_list(IN_SCRIPTS); script_long = l[LIST_SIZE];
}
// grow: there has to be room for n things in list i. 0 = there is no memory left.
u64 grow(u64 i, u64 n)
{
    u64 *l = room_list(i); if (n <= l[LIST_ROOM]) return 1;
    u64 good = list_fit(l, n); room_places(); return good;
}
// room_start: find the room, or make a new one. 0 = not enough memory.
u64 room_start()
{
    if (!ears) return 0;
    room = get64(ears + EAR_ROOM);
    if (!room || get64(room) != ROOM_MARK) {
        ears_forget(); room = (u64)take(ROOM_SIZE); if (!room) return 0;
        put64(room, ROOM_MARK); put64(room + ROOM_GROWS, ROOM_GROWS_MARK); put64(room + ROOM_LISTS, IN_LISTS);
        list_start(room_list(IN_SCRIPTS), 8); list_start(room_list(IN_CODE), 1); list_start(room_list(IN_DEFS), DEF_SIZE * 8);
        list_start(room_list(IN_TIES), TIE_SIZE * 8); list_start(room_list(IN_HEARD), EAR_SIZE); list_start(room_list(IN_WHO), 1);
        list_start(room_list(IN_WITH), 1); list_start(room_list(IN_FILES), FILE_SIZE); put64(ears + EAR_ROOM, room);
    }
    room_places();
    script_count = get64(room + 8); code_used = get64(room + 16); def_count = get64(room + 24); tie_count = get64(room + 32);
    heard_count = get64(room + 40); heard_sure = get64(room + 48);
    heard_from = get64(room + 56); file_count = get64(room + 64); code_number = get64(room + 72); files_number = get64(room + 80);
    seen_number = get64(room + 88); code_missing = get64(room + 96);
    heard_read = get64(room + 104); return 1;
}
// room_keep: remember how full the lists are, so that Eye needn't read all code again the next time it opens.
void room_keep()
{
    put64(room + 8, script_count); put64(room + 16, code_used); put64(room + 24, def_count); put64(room + 32, tie_count);
    put64(room + 40, heard_count); put64(room + 48, heard_sure);
    put64(room + 56, heard_from); put64(room + 64, file_count); put64(room + 72, code_number); put64(room + 80, files_number);
    put64(room + 88, seen_number); put64(room + 96, code_missing);
    put64(room + 104, heard_read);
}

// ears_changed: since that count, was a file written, renamed or deleted? only_code: only scripts count.
u64 ears_changed(u64 since_, u64 only_code)
{
    u64 all = get64(ears + EAR_COUNT); u64 from = 0; if (all > EAR_MOST) from = all - EAR_MOST;
    for (u64 i = all; i > from;) {
        i--; u64 e = ear_at(i); if (get64(e + E_NUMBER) <= since_) return 0;
        if (ear_changes(e) > only_code) return 1;          // (0: any file counts, 1: only a script does)
    }
    return from > 0;                                       // too long ago to know: read again
}
