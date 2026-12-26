# golem-init

The first program Golem runs. It replaced BusyBox's init (21 Dec 2026), the first outside layer swapped for ours.

## What it does

1. `/init` (the start-up script) sets up the saves, then hands over to `/sbin/golem-init`.
2. golem-init reads `/etc/inittab` (the same file and format BusyBox's init used) and:
   - runs the **sysinit** lines one by one, waiting for each (start, net-up, hardware table)
   - starts the **once** lines without waiting (the GitHub test)
   - keeps the **respawn** lines running, starting them again when they end (logs, scheduled jobs, lid,
     screen 1, the serial line). One that ends within 2 seconds waits 5 seconds before it's started again.
   - shows "press Enter" on the **askfirst** screens (2 and 3), then starts a shell there
   - runs the **ctrlaltdel** line when Ctrl+Alt+Del is pressed
3. It collects every finished program, so none are left behind as "zombies".
4. `reboot`, `poweroff` and `halt` (BusyBox's commands) work unchanged. They ring golem-init's
   doorbells (signals TERM, USR2, USR1). golem-init then runs the **shutdown** lines, asks every program to
   stop, forces the rest, saves to disk, and switches off.

## Safety nets

- If golem-init is missing, `/init` starts BusyBox's init instead, so the laptop still starts.
- If `/etc/inittab` can't be read, golem-init offers a shell on the console.

## Files

| File | What |
|---|---|
| `golem-init.c` | the whole program, one file. The comment at the top explains the idea; every part explains its logic, so it can be rewritten in another language by following the comments. |
| `Makefile` | `make`, `make install DESTDIR=…`, `make clean` |

Its recipe for the pendrive is `starter/pieces/golem-init/`.
