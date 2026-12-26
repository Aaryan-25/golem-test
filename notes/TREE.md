# Stage 4, step 2 (25 Dec 2026): where every script went

Before, nearly all scripts lay flat, and 21 had more than 500 lines. Now each has one job. Code only moved: the machine code of all six programs stayed the same to the last byte.
On purpose not moved: `golem/tools.c`, `play.c`, `screen.c`, `ears.c`, `files.c`, `needle/extend.c`, `eye/letters.c`, `eye/draw.c` and everything in `spider/`: extensions name them, also his own on the Dell.
Folders in `mantle/` never have the names `disks`, `saves`, `rooms`, `net`, `shared`, `reports`: there lie his things on the Dell.
`test/tree.py` reads this table, so tests can still ask for an old name.

| Before | Now |
|---|---|
| `golem/pointer.c` | `drivers/pointer/arrow.c`, `drivers/pointer/mouse.c`, `drivers/pointer/moves.c` |
| `golem/wishes.c` | `golem/keeps/wishes.c` |
| `golem/diary.c` | `golem/keeps/diary.c` |
| `golem/scripts.c` | `golem/code/scripts.c` |
| `golem/programs.c` | `golem/code/programs.c` |
| `golem/internet.c` | `golem/online/way.c`, `golem/online/usb.c`, `golem/online/packets.c`, `golem/online/names.c`, `golem/online/tcp.c`, `golem/online/online.c` |
| `golem/encryption.c` | `golem/seal/prints.c`, `golem/seal/dice.c`, `golem/seal/halves.c`, `golem/seal/scramble.c`, `golem/seal/numbers.c`, `golem/seal/signature.c`, `golem/seal/certificate.c`, `golem/seal/chain.c`, `golem/seal/line.c`, `golem/seal/talk.c` |
| `golem/filing.c` | `golem/filing/paths.c`, `golem/filing/copy.c`, `golem/filing/bin.c`, `golem/filing/find.c` |
| `golem/pdf.c` | `golem/filing/pdf.c` |
| `golem/commands.c` | `golem/commands/help.c`, `golem/commands/look.c`, `golem/commands/run.c` |
| `golem/open.c` | `golem/open/program.c`, `golem/open/page.c`, `golem/open/lantern.c`, `golem/open/others.c`, `golem/open/mantle.c`, `golem/open/round.c` |
| `carapace/check.c` | `carapace/health/check.c` |
| `carapace/photo.c` | `carapace/github/photo.c` |
| `carapace/github.c` | `carapace/github/github.c` |
| `carapace/report.c` | `carapace/github/report.c` |
| `carapace/task.c` | `carapace/github/task.c` |
| `carapace/update.c` | `carapace/updates/update.c` |
| `carapace/auto.c` | `carapace/updates/auto.c` |
| `carapace/get.c` | `carapace/github/get.c` |
| `carapace/health.c` | `carapace/health/found.c`, `carapace/health/parts.c`, `carapace/health/whole.c`, `carapace/health/hands.c`, `carapace/health/drivers.c`, `carapace/health/health.c` |
| `carapace/part.c` | `carapace/disk/sectors.c`, `carapace/disk/parts.c`, `carapace/disk/look.c`, `carapace/disk/fat.c`, `carapace/disk/part.c` |
| `carapace/install.c` | `carapace/disk/inside.c`, `carapace/disk/files.c`, `carapace/disk/firmware.c`, `carapace/disk/install.c`, `carapace/disk/backup.c` |
| `drivers/chip.c` | `drivers/board/chip.c` |
| `drivers/tables.c` | `drivers/board/tables.c` |
| `drivers/disk.c` | `drivers/board/disk.c` |
| `drivers/measure.c` | `drivers/board/measure.c` |
| `drivers/tongue.c` | `drivers/tongue/things.c`, `drivers/tongue/names.c`, `drivers/tongue/hardware.c`, `drivers/tongue/values.c`, `drivers/tongue/run.c`, `drivers/tongue/words.c`, `drivers/tongue/orders.c`, `drivers/tongue/tongue.c` |
| `drivers/battery.c` | `drivers/power/battery.c` |
| `drivers/clock.c` | `drivers/power/clock.c` |
| `drivers/sleep.c` | `drivers/power/nap.c`, `drivers/power/sleep.c` |
| `drivers/light.c` | `drivers/screen/light.c` |
| `drivers/picture.c` | `drivers/screen/picture.c` |
| `drivers/glass.c` | `drivers/screen/glass.c`, `drivers/screen/crt.c` |
| `drivers/finger.c` | `drivers/touch/finger.c` |
| `drivers/touch.c` | `drivers/touch/pad.c`, `drivers/touch/touch.c` |
| `drivers/blue.c` | `drivers/blue/talk.c`, `drivers/blue/chip.c`, `drivers/blue/blue.c` |
| `drivers/headset.c` | `drivers/blue/pipes.c`, `drivers/blue/agree.c`, `drivers/blue/pair.c`, `drivers/blue/squeeze.c`, `drivers/blue/headset.c` |
| `drivers/usb.c` | `drivers/usb/look.c`, `drivers/usb/rows.c`, `drivers/usb/own.c` |
| `drivers/cam.c` | `drivers/usb/cam.c` |
| `drivers/beside.c` | `drivers/usb/beside.c`, `drivers/usb/pipe.c`, `drivers/usb/faces.c` |
| `drivers/stream.c` | `drivers/usb/loud.c`, `drivers/usb/photo.c` |
| `drivers/wifi.c` | `drivers/wifi/chip.c`, `drivers/wifi/program.c`, `drivers/wifi/talk.c`, `drivers/wifi/wifi.c` |
| `drivers/networks.c` | `drivers/wifi/networks.c` |
| `drivers/wpa.c` | `drivers/wifi/wpa.c` |
| `drivers/join.c` | `drivers/wifi/air.c`, `drivers/wifi/hands.c`, `drivers/wifi/join.c`, `drivers/wifi/kept.c`, `drivers/wifi/pick.c` |
| `drivers/shelf.c` | `drivers/wifi/shelf.c` |
| `drivers/sound.c` | `drivers/sound/chip.c`, `drivers/sound/codec.c`, `drivers/sound/play.c`, `drivers/sound/sound.c` |
| `drivers/keys.c` | `drivers/keys/bytes.c`, `drivers/keys/doors.c`, `drivers/keys/try.c`, `drivers/keys/keys.c` |
| `lantern/pixels.c` | `lantern/look/pixels.c` |
| `lantern/sums.c` | `lantern/look/sums.c` |
| `lantern/sand.c` | `lantern/look/sand.c`, `lantern/look/drift.c`, `lantern/look/fly.c` |
| `lantern/shadow.c` | `lantern/look/light.c`, `lantern/look/shadow.c` |
| `lantern/letters.c` | `lantern/look/letters.c` |
| `lantern/glyph.c` | `lantern/look/glyph.c` |
| `lantern/picture.c` | `lantern/look/picture.c` |
| `lantern/marks.c` | `lantern/look/marks.c` |
| `lantern/ground.c` | `lantern/look/ground.c` |
| `lantern/menu.c` | `lantern/menu/menu.c`, `lantern/menu/place.c` |
| `lantern/rooms.c` | `lantern/menu/rooms.c` |
| `lantern/peek.c` | `lantern/menu/peek.c` |
| `lantern/sets.c` | `lantern/sets/list.c`, `lantern/sets/more.c` |
| `lantern/settings.c` | `lantern/sets/file.c`, `lantern/sets/taken.c`, `lantern/sets/use.c`, `lantern/sets/change.c` |
| `lantern/board.c` | `lantern/sets/board.c` |
| `lantern/words.c` | `lantern/pages/words.c` |
| `lantern/info.c` | `lantern/pages/info.c` |
| `lantern/page.c` | `lantern/pages/page.c` |
| `lantern/air.c` | `lantern/pages/air.c` |
| `lantern/search.c` | `lantern/box/pool.c`, `lantern/box/find.c`, `lantern/box/box.c` |
| `lantern/how.c` | `lantern/box/how.c` |
| `lantern/answer.c` | `lantern/box/answer.c` |
| `lantern/eye.c` | `lantern/eye/strings.c`, `lantern/eye/look.c` |
| `lantern/gaze.c` | `lantern/eye/dial.c`, `lantern/eye/ring.c`, `lantern/eye/gaze.c` |
| `lantern/spider.c` | `lantern/pages/spider.c` |
| `lantern/start.c` | `lantern/start/words.c`, `lantern/start/clock.c`, `lantern/start/pages.c`, `lantern/start/news.c`, `lantern/start/draw.c`, `lantern/start/close.c`, `lantern/start/act.c`, `lantern/start/type.c`, `lantern/start/point.c`, `lantern/start/start.c` |
| `needle/pick.c` | `needle/menu/pick.c` |
| `needle/heads.c` | `needle/extensions/keys.c`, `needle/extensions/heads.c`, `needle/extensions/moments.c` |
| `needle/compiler.c` | `needle/compiler/words.c`, `needle/compiler/orders.c`, `needle/compiler/sums.c`, `needle/compiler/lines.c`, `needle/compiler/outer.c`, `needle/compiler/build.c` |
| `needle/extensions.c` | `needle/extensions/build.c`, `needle/extensions/run.c`, `needle/extensions/switch.c`, `needle/extensions/given.c` |
| `needle/live.c` | `needle/extensions/live.c`, `needle/extensions/try.c`, `needle/extensions/turns.c` |
| `needle/editor.c` | `needle/editor/lines.c`, `needle/editor/draw.c`, `needle/editor/edit.c` |
| `needle/hangs.c` | `needle/files/hangs.c` |
| `needle/pins.c` | `needle/files/pins.c` |
| `needle/files.c` | `needle/files/open.c` |
| `needle/shelf.c` | `needle/files/shelf.c` |
| `needle/paint.c` | `needle/files/paint.c` |
| `needle/panes.c` | `needle/files/panes.c`, `needle/files/look.c` |
| `needle/orders.c` | `needle/files/orders.c` |
| `needle/info.c` | `needle/menu/info.c` |
| `needle/lamp.c` | `needle/menu/lamp.c` |
| `needle/board.c` | `needle/menu/board.c` |
| `needle/groups.c` | `needle/menu/groups.c`, `needle/menu/about.c` |
| `needle/place.c` | `needle/menu/does.c`, `needle/menu/draw.c`, `needle/menu/place.c` |
| `eye/heads.c` | `eye/look/heads.c` |
| `eye/gaze.c` | `eye/look/gaze.c` |
| `eye/point.c` | `eye/look/point.c` |
| `eye/room.c` | `eye/code/room.c` |
| `eye/code.c` | `eye/code/words.c`, `eye/code/scripts.c`, `eye/code/names.c`, `eye/code/strings.c`, `eye/code/ask.c` |
| `eye/heard.c` | `eye/known/heard.c` |
| `eye/owners.c` | `eye/known/owners.c` |
| `eye/live.c` | `eye/pages/top.c`, `eye/pages/ring.c`, `eye/pages/live.c` |
| `eye/rename.c` | `eye/rename/find.c`, `eye/rename/do.c`, `eye/rename/page.c` |
| `eye/strings.c` | `eye/pages/strings.c` |
| `eye/files.c` | `eye/pages/files.c` |
| `eye/health.c` | `eye/pages/health.c` |
| `mantle/memory.c` | `mantle/walls/memory.c` |
| `mantle/rights.c` | `mantle/walls/rights.c` |
| `mantle/may.c` | `mantle/walls/may.c` |
| `mantle/attack.c` | `mantle/walls/tricks.c`, `mantle/walls/wishes.c`, `mantle/walls/attack.c` |
| `mantle/proof.c` | `mantle/walls/broken.c`, `mantle/walls/proof.c` |
| `mantle/orders.c` | `mantle/chips/orders.c` |
| `mantle/look.c` | `mantle/chips/look.c` |
| `mantle/chips.c` | `mantle/chips/chips.c`, `mantle/chips/numbers.c` |
| `mantle/parts.c` | `mantle/chips/parts.c` |
| `mantle/clock.c` | `mantle/chips/clock.c`, `mantle/chips/calendar.c` |
| `mantle/decode.c` | `mantle/chips/decode.c`, `mantle/chips/steps.c` |
| `mantle/extra.c` | `mantle/chips/extra.c` |
| `mantle/speaker.c` | `mantle/chips/speaker.c` |
| `mantle/pci.c` | `mantle/chips/pci.c` |
| `mantle/mouse.c` | `mantle/chips/mouse.c` |
| `mantle/apic.c` | `mantle/chips/apic.c`, `mantle/chips/power.c` |
| `mantle/plugs.c` | `mantle/chips/plugs.c` |
| `mantle/disk.c` | `mantle/drives/disk.c` |
| `mantle/big.c` | `mantle/drives/big.c`, `mantle/drives/sweep.c` |
| `mantle/back.c` | `mantle/drives/back.c` |
| `mantle/shared.c` | `mantle/drives/shared.c` |
| `mantle/ide.c` | `mantle/drives/ide.c`, `mantle/drives/carry.c`, `mantle/drives/orders.c`, `mantle/drives/cd.c` |
| `mantle/notebook.c` | `mantle/keeping/notebook.c` |
| `mantle/fresh.c` | `mantle/keeping/fresh.c` |
| `mantle/keep.c` | `mantle/keeping/note.c`, `mantle/keeping/pipe.c`, `mantle/keeping/saves.c`, `mantle/keeping/load.c` |
| `mantle/picture.c` | `mantle/view/card.c`, `mantle/view/modes.c`, `mantle/view/paint.c`, `mantle/view/show.c` |
| `mantle/letters.c` | `mantle/view/letters.c` |
| `mantle/screen.c` | `mantle/view/screen.c` |
| `mantle/typing.c` | `mantle/view/typing.c` |
| `mantle/net.c` | `mantle/web/net.c` |
| `mantle/door.c` | `mantle/web/log.c`, `mantle/web/outer.c`, `mantle/web/lines.c`, `mantle/web/names.c`, `mantle/web/loose.c`, `mantle/web/door.c` |
| `mantle/nodoor.c` | `mantle/web/nodoor.c` |
| `mantle/e1000.c` | `mantle/web/e1000.c`, `mantle/web/e1000in.c` |
| `mantle/nettest.c` | `mantle/trials/net.c`, `mantle/trials/nasty.c` |
| `mantle/linktest.c` | `mantle/trials/link.c` |
| `mantle/tries.c` | `mantle/trials/parts.c`, `mantle/trials/tries.c` |
| `mantle/seek.c` | `mantle/trials/seek.c` |
| `mantle/measure.c` | `mantle/trials/measure.c` |
| `mantle/room.c` | `mantle/making/room.c`, `mantle/making/run.c` |
| `mantle/first.c` | `mantle/making/first.c` |
| `mantle/lie.c` | `mantle/making/lie.c` |
| `mantle/linux.c` | `mantle/making/linux.c` |
| `mantle/uefi.c` | `mantle/making/uefi.c`, `mantle/making/golem.c` |
| `mantle/bios.c` | `mantle/bios/tools.c`, `mantle/bios/screen.c`, `mantle/bios/disks.c`, `mantle/bios/pc.c`, `mantle/bios/keys.c`, `mantle/bios/bios.c` |
| `mantle/danger.c` | `mantle/making/danger.c` |
