// mantle/web/nodoor.c: danger mode has this in place of mantle/web/log.c: no way out
//
// The pretend network cards are the same scripts as in Mantle, and they call the door by these names. But no room gets a card
// here (mantle/walls/may.c), and if a mistake gave it one all the same, its packets would come here, and nothing happens with
// them.
// There is nobody to give them to.
// door_hears: a packet of the room: it's thrown away.
void door_hears(u8 *frame, u64 size) { if (frame && size) return; }
// door_beat: danger mode has no internet at all. This script stands in place of door.c, and all it does is nothing.
void door_beat() { }
// door_all_end: there are no connections, so nobody hangs up; and no memory for them.
enum { DOOR_MEMORY = 0 };
u8 *door_memory;
void door_all_end(u8 *why) { if (why) return; }
// log_places: there is no list.
void log_places(u64 back) { if (back) return; }
// door_start_memory: none is needed.
u64 door_start_memory() { return 0; }
// door_starts: nothing.
void door_starts() { }
// door_stops: nothing.
void door_stops() { }
// log_loaded: nothing: no list is written.
void log_loaded() { }
// door_nap: nothing.
u64 door_nap() { return 0; }
// outer_ready: never online.
u64 outer_ready() { return 0; }
// carry_do: "Golem, do this for me" (a tone, a packet). There's no Golem.
u8 carry_note[64];
u64 carry_do(u64 what) { return what && 0; }
// asked_online, asked_sends, asked_next, log_writes: the questions about the internet at the hatch of the second wall
// (mantle/web/again.c): no.
u64 asked_online(u64 what) { return what && 0; }
u64 asked_sends(u64 n) { return n && 0; }
u64 asked_next() { return 0; }
void log_writes() { }
// Four small tools that the newer network card counts with; the same as in mantle/web/log.c.
// net_two: a number of two bytes with its big end first.   net_two_put: write one.
u64 net_two(u8 *p) { return (u64)p[0] << 8 | p[1]; }
// net_four: four bytes, big end first.
u64 net_four(u8 *p) { return net_two(p) << 16 | net_two(p + 2); }
// net_two_put: write two.
void net_two_put(u8 *p, u64 n) { p[0] = (u8)(n >> 8); p[1] = (u8)n; }
// net_four_put: write four.
void net_four_put(u8 *p, u64 n) { net_two_put(p, n >> 16); net_two_put(p + 2, n); }
// door_sum: add up a piece for the internet's checksum.
u64 door_sum(u8 *p, u64 n, u64 s)
{
    u64 i = 0;
    while (i + 1 < n) {
        s = s + net_two(p + i); i = i + 2;
    }
    if (i < n) s = s + ((u64)p[i] << 8);
    return s;
}
// door_sum_end: fold the sum and turn it round.
u64 door_sum_end(u64 s) { while (s >> 16) s = (s & 0xffff) + (s >> 16); return s ^ 0xffff; }
// watch_ends: danger mode has no Eye, so nobody looks at what a room changed.
void watch_ends() { }
// film_start, film_look, film_stop: and nobody looks at a film (mantle/view/film.c).
void film_start(u64 waited) { if (waited) return; }
void film_look() { }
void film_stop() { }
