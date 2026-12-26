# Shadow Lantern

A tiny NixOS that is only two things:

- **FATE**: a game menu (sand, a lamp for a cursor, a carved diamond, the moon, dust in the air) and a
  settings panel whose tabs, pages and rows all come from one text file, `fate.conf`.
- **The Needle**: a notepad whose mods can change anything in it. It ships with a mod that makes it a terminal.

Press the **Windows key** anywhere for the menu: **FATE · NEEDLE · SLUMBER**.

| Guide | What's in it |
|---|---|
| [docs/install.md](docs/install.md) | Shadow Lantern Handbook: get the pendrive, install, first start, keys, updates, rescue |
| [docs/fate.md](docs/fate.md) | FATE Handbook: using it, the look tab (MIMIC), keys |
| [docs/fate-conf.md](docs/fate-conf.md) | `fate.conf` reference: every row kind, every line, with examples |
| [docs/needle.md](docs/needle.md) | Needle Handbook: the notepad, the terminal, every mod it comes with |
| [docs/modding.md](docs/modding.md) | Modding guide and API reference: your first mod in 10 minutes, then everything |
| [docs/lua.md](docs/lua.md) | Lua in 30 minutes, for someone who's never written it |
| [docs/developer.md](docs/developer.md) | How this repo is put together and built |

Download: the newest **release** on this repo's GitHub page has `shadow-lantern.iso` (in two parts: join them
first, see [docs/install.md](docs/install.md)).

Every change is started in a virtual laptop on GitHub before it's released: it must reach the menu, open FATE
and the Needle, and pass `fate check`. Its screen pictures are on the `screens` branch.

## Where things are
| Path | What |
|---|---|
| `fate/fate.py` | FATE: the menu and the panel (Python, drawn by the graphics chip) |
| `fate/fateconf.py` | reads `fate.conf` |
| `fate/fate.conf` | the starter `fate.conf` every new account gets |
| `needle/default/` | the Needle's starter config (`init.lua`) and mods |
| `needle/vendor/terminal` | the terminal mod's engine (adamharrison/lite-xl-terminal, MIT) |
| `system/bin/` | the small commands FATE's rows use (`shadow-set`, `shadow-driver`, ...) |
| `system/install.sh` | the installer |
| `nix/` | the NixOS recipe: `shadow.nix` (everything), `disk.nix` (installed), `live.nix` (pendrive) |

Built on the old Golem (github.com/Aaryan-25/golem): its realm, its Control Panel and its installer.
