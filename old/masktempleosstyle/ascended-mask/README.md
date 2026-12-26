# Ascended Mask

Our own programs that take the place of outside pieces, one layer at a time, while Golem keeps working.
Sorted like Mask (`where-is-my-eye/`, `mantle-of-lies/`, `simple-trick/`).

| Folder | What | Replaced |
|---|---|---|
| `simple-trick/golem-init/` | the first program: starts everything in `/etc/inittab`, restarts, switches off | BusyBox's init |

The order of layers, as decided: start-up (done) → boot menu → network → shell and commands →
screen and desktop → C base (musl, last).
