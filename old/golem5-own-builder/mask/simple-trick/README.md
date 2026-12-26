# Simple Trick

Golem 5's "it just works" part: the kernel, the store and builder, Carapace, the start-up and the installer.

## How a program gets onto Golem 5

1. **A recipe** (`recipes/NAME/recipe`) says what it is, where its source code comes from, what it needs, and how to build it.
2. **trick build NAME** builds its needs first, then it, each into its own folder in the store:
   `/store/3fa91c0d22be71aa-toybox-0.8.12/`. The code at the front is the **fingerprint**: worked out from the recipe
   (and, for our own code, its files) plus every need's fingerprint. Same fingerprint = already built = nothing to do.
   Change one letter anywhere below = a new folder.
3. **system.list** names what Golem 5 is made of. **trick link** links every file of those folders (and everything they
   need) into place: `/bin/curl -> /store/…-curl-8.17.0/bin/curl`. Two programs can never own the same path.
4. Each program's **source code** is kept too: on the pendrive (`trick source NAME` unpacks it to `/src/NAME`), and on
   an installed Golem 5 all of them sit in `/src`, to read and edit.
5. Each folder has a **note** (what it is, its licence, where it came from, the download's fingerprint, its needs), and
   the source's licence files sit in `/share/licences/NAME/`. `trick map` lists them all, and any link that points nowhere.

This is Nix's design (Eelco Dolstra, 2003), written as our own code. The recipes are ours, with steps taken from
nixpkgs, Alpine and Golem 4 where they fit.

### A recipe's source line

| Written as | Means |
|---|---|
| `URL SHA256` | download it; refuse it unless its fingerprint is exactly SHA256 |
| `URL unpinned` | download it, no check yet; the build prints `PIN: NAME SUM` to copy in later |
| `URL1\|URL2 SHA256` | the same file from several places (mirrors), tried in turn |
| `git URL TAG` | that tag of a git repo (the exact commit is written in the note) |
| `latest FOLDER PREFIX` | the newest `PREFIX….tar.xz` in a download folder (unpinned) |
| `local PATH` | our own code, from this repo |
| `none` | nothing to download: the build steps make it |

## Hardware: Carapace's `drivers`

The kernel carries a **starter set** built in: disks (NVMe, SATA, USB, SD), keyboards and touchpads, a basic screen,
common Wi-Fi (the Dell's Intel 7265 among them), cable network and phone tethering. Everything else is a separate driver.

At start-up, `drivers` reads every chip's ID (`/sys/devices/…/modalias`), matches them against the kernel's list of which
driver fits which ID (`hwmatch`), and loads what's missing, needs first. The drivers and their firmware come **only** from
this repo's private `drivers` branch (the GitHub build puts them there), never from random sites. It needs your GitHub
token: put it in `golem\token` on the pendrive (from Windows). On an installed Golem 5 they're kept, so it works offline next time.

## Other commands

| | |
|---|---|
| `wifi scan`, `wifi join NAME` | Wi-Fi. Cable and phone tethering just work (dhcpcd). |
| `report WORDS`, `report FILE`, `cmd \| report` | sends a report to golem-reports (`golem5/`). |
| `golem-install` | puts Golem 5 beside Windows (read the top of `installer/golem-install` first). |
| `trick map` | the store, and any broken link. |

## Not yet (later Simple Trick steps)

Building on Golem itself (it has no compiler yet: builds happen on GitHub), graphics, sound by default, updates.
