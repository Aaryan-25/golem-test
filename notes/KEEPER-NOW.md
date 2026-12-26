# KEEPER: where it stands, for another account too

**27 Dec, 01:25: THE PENDRIVE IS MADE, on the real Dell, by his own hand** (his photo, 01:23: "534 files, 19 MB, all compared. GOLEM IS ON THE PENDRIVE"). It's the HP pendrive of 62 GB that had the older Golem: that one is gone, so until this one has started, only the Dell's disk starts Golem. The token went along locked, the Wi-Fi networks too.
**Next:** start from it with F12, type `token` (on it: "Locked"; on the disk: "in token.txt"). Then the browser's room, and pull it out once. Not XP the first time. Golem and the token stay on the disk until he says so.
**A trap he fell into:** `install` without `pendrive`, on a Dell that has Golem on its disk, says "there is no disk inside this PC that Golem could go on". That sounds like a broken disk. The words should say what's meant.

**27 Dec, 01:05: two wishes of his, for AFTER the pendrive** (his words, 01:02: "make the screen bigger inside the mantle. And let it remember my bluetooth device so I don't have to pair again. But first our pendrive"). Nothing of it is built.
1. **The screen in Mantle.** Since Mantle 30 a room's picture is stretched over the whole width, down to the empty lines (photo `2026-12-27_0015-06_play-01.png`). To ask him first: which room looks small, and is it the picture or the letters in it? The dent (C7) stays empty unless he says otherwise.
2. **The headphones.** Read out of the code: on the disk they're remembered (`golem\token-blue.txt`), and `blue tone` calls them without pairing; they're only called when something plays, never by themselves. But a new pendrive doesn't get that file (`stick_goes` leaves out every name with token), and from the pendrive it's looked for there (`route`): so they'd have to be paired once more, and with the lock on it can't be kept.
**Lantern 64:** no report from the Dell yet (last one: 00:23).

**27 Dec, 00:55: Lantern 64 goes out, alone** (his words, 00:45: "remove the last few seconds, where that insta logo comes in from the piggy dance. And push the update"). The next numbers: Golem 78, Lantern 65, Needle 49, Eye 30, Spider 23, Mantle 31.
The pig dances 247 pictures instead of 294. `pig.bin` is made anew; the Dell keeps its older file, because Golem only fetches the pig if it's missing, so `pig_cut` (`lantern/avatar/pig.c`) ends the dance before the logo there. His text `plan-26dec/pig.txt` stays whole.

**27 Dec, 00:35: the last moment is quick, the Wi-Fi road is fine, and his headphones are paired.**
- **Saving a room on the Dell** (report `2026-12-27_0016-06`, the browser's room, 512 MB): the first time 133 MB in 1.8 seconds, after that 316 KB in 0.2 seconds. Not measured: a bigger room, XP.
- **The internet without the phone's cable:** he pulled it out in the middle of the task, and the report came over the Wi-Fi about two minutes later. After a restart, his `report hello` (00:23:16) was on GitHub after 5 seconds. How long it took from the start to white wasn't measured.
- **Bluetooth headphones ("my loops"), his words, 00:32: "It connected".** The first time `blue pair` was ever used. Before that the note `blue-trying` lay there (the PC went off or restarted while Bluetooth was busy); why isn't known, he was asked. Not heard from him yet: whether `blue tone` can be heard.
- A room has no Bluetooth, no USB and no sound chip, only the old beep (he asked, 00:19).
**Next:** the pendrive, one step at a time: first `install pendrive` only to look at the list, then choose. The old pendrive that starts Golem is the way back and must not be erased.

**27 Dec, 00:25: it wasn't the Wi-Fi, and he switched the Dell off himself** (his words; about 21:20 on 26 Dec). `2026-12-26_zzc-moment77.txt` hasn't run: no report since 21:20.
**The slow seven minutes (21:05 to 21:12), from the reports and the code:** the check at 21:05:57 (report `2106-08`) went over the PHONE's cable, not over the Wi-Fi: the phone stands in its USB list, `net_try` (`golem/online/online.c`) takes a phone first, and the address came after 155 ms (joining the Wi-Fi anew takes about 5000). The name was found, then GitHub didn't answer five calls of 2 seconds (`connect`). `golem/online/` is the same to the last byte in 76 and 77, and 76 got through over the same phone at 21:04.
LIKELY, not proved: the phone's own internet was away for some minutes. SURE, from the code: as long as a phone gives an address, Golem never tries the Wi-Fi, even if GitHub can't be reached through it. Not changed, not ordered.
**Next:** he starts the Dell without the phone's cable and leaves it alone. Then read: how long until the first report, and "how long it took" in `mantle saves`. After that the pendrive, one step at a time.

**26 Dec, 21:37: Golem 77 runs on the Dell** (since 21:05; reports `2026-12-26_2106-08`, `2119-48`, `2120-43`). Lantern draws 30 pictures a second with the three faces, the pig came, `mantle attack all`: no line says NO, `mantle shared test`: ok.
Still to see: how long the last moment takes. The task `2026-12-26_zzc-moment77.txt` waits; the Dell has been silent since 21:20, and he says it's offline.
**To watch:** after its restart at 21:05 it found GitHub's name, but got no sealed connection; the report only came at 21:12. Is that the Wi-Fi, or Golem 77? He was asked whether he switched it off or whether the Wi-Fi went by itself.

**26 Dec, 20:15, the big one goes out (his yes, 18:44): Golem 77, Lantern 63, Needle 48, Eye 29, Spider 22, Mantle 30, danger mode 5.** Joined: `eye-join`, `pendrive`, `three-tabs`, `four-words`. The next numbers: one higher each.
Mended while joining:
- Pendrive pulled out: Mantle only answered when it had finished saving, and Golem switches off after 5 seconds without an answer. Now it answers at once (`hurry_heard`), also in the middle of saving. `mantle pulled` saves a room that only waits. Lantern closes within a second when the pendrive is out.
- INSTALL under SIMPLE TRICK; `token`, `install pendrive`, `mantle room go/keep/give` can be found in the box; SETTINGS, ROOMS: sharing, true shape, the size of a new disk; the question before a room is deleted.
- The pig comes from `ready` at the first look after the update (`pig_bring`): until then the eye stands there. He belongs to Golem, so he lies on the pendrive.
- Danger mode forgives `golem\\wifi-last.txt`.
- `test/quick.py`: new menu words, and it waits until Needle has opened before it looks for "froze last time". Golem was right, the test was too early. That was the failure from Eye's branch too.
Tests, all OK: quick, carapace, stick (7 steps), stick_parts, desk, rooms WHAT=11, danger.sh, NET=7, NET=3, menu, compiler, eye. (Bochs here needs the line `sound: waveoutdrv=dummy, waveindrv=dummy, midioutdrv=dummy`, or it ends with "buffer overflow".)
**Not seen anywhere:** a room open while a real pendrive is pulled out.
**The Dell:** its last report is from 16:45, still with Lantern 61. The three tasks in golem-reports, `golem6/waiting/`, go to `tasks/` only when a report says Golem 77: a task runs before the update.
**Next:** his own steps (install pendrive, F12), those three tasks, then Golem and the token off the Dell's disk, only on his word.

**26 Dec, 16:35, Lantern 62 goes out: Matsya** (Golem 76, Needle 47, Eye 28, Spider 21, Mantle 29 stay). The next numbers: Golem 77, Lantern 63, Needle 48, Eye 29, Spider 22, Mantle 30.
Joined from the branch `matsya` (4ff9b77) without a clash. Seen on a pretend PC: Lantern comes up, `feel happy`, `sleep`, `plea`. The Dell's speed before: 30 and 27 pictures a second (reports `2026-12-25_1434-13` and `2317-44`).
**The new plan with him: `PLAN-26DEC.md`.** Next: Eye, on a branch of its own, not published without his yes.

**26 Dec, 15:25, WINDOWS XP IS ON THE DELL, and starts from its own disk** (Golem 76; the room WINXP; tasks `r` to `y`, photos in the reports 1450 to 1522).
Seen there: the whole install in 16 minutes, the desktop, Start menu, mouse and click from a task, 800 by 600, switching itself off, 1.2 GB written into `2:\mantle\disks\winxp.img` and read back right, a fresh start in under a minute, no blue screen.
It logs in by itself as Administrator, without a password. The time zone is India's. The key was left empty: he has 30 days, until about 25 January 2027, and types it himself.
Not seen: the internet in it on the Dell, sound (no sound card), F5 with Mantle 29, his own fingers on the touchpad in it. The picture isn't stretched over the whole screen: he asked why it's so small (14:52). Not ordered yet.
To clean up, only with his yes: `disks/xp` on GitHub (the CD), `xp.iso` on the Dell (then `disk winxp.img` alone in `mantle/rooms/winxp.txt`).
The guide's chapter 14 is mended on main, and goes to the Dell with the next update.

**26 Dec, 14:15, Golem 76, Lantern 61, Needle 47, Eye 28, Spider 21, Mantle 29 go out** (danger mode: 4). The next numbers: Golem 77, Lantern 62, Needle 48, Eye 29, Spider 22, Mantle 30.
**XP was installed on the Dell once, with Mantle 28 (13:06 to 13:33, no blue screen), and lost again by a mistake of this chat:** it pressed F5 (save) from a task, the Dell restarted in the middle, Mantle was set aside, and what a room wrote only goes into its disk when the room stops. LIKELY cause, not proved: the alarm clock (60 seconds) while the pendrive wrote many small pieces. READ OUT OF THE CODE and surely wrong: `back_keep` wound it up only once in 256 MB, so XP's own switching off could have ended the same way.
**Mended:** `big_moves`, `back_keep`, `back_flush`, `pipe_done` wind it up. **New:** tasks can use a room's mouse, `<move X Y>` and `<click>` (`golem/play.c`), because XP's box "Display Settings" after the install hears no key.
**A room that waits is only in memory.** After an install, first let XP switch itself off; no F5 before that.

**26 Dec, 13:30, WINDOWS XP ON THE DELL: Mantle 28 goes out** (danger mode: 3; the others stay: Golem 75, Lantern 60, Needle 46, Eye 27, Spider 20). The next numbers: Golem 76, Lantern 61, Needle 47, Eye 28, Spider 21, Mantle 29.
**His words, 11:19: "Install on dell directly"; 10:58: "Yes. U do everything".** So XP is installed on the Dell by tasks (`play`), page by page, with photos.
- His CD lies in pieces on the private branch `disks` (`disks/xp`), only for this. He was told. On the Dell: `2:\mantle\disks\xp.iso` and `winxp.img` (4 GB), the room WINXP (512 MB). To clean up later: `disks/xp` on GitHub, `xp.iso` on the Dell, both only with his yes.
- **Seen on the real Dell, 12:53:** setup starts, its first page and the licence page.
- **Mended in Mantle 28:** the keys F2, F3, F4, F6, F7, F8 and F11 never got into a room (`key_into`, `mantle/view/screen.c`), so nobody could say yes to the licence with F8. The bench didn't notice, because its step "F 8" goes another way.
- The keys for XP he types himself; no chat does. What was tested before: `notes/chats/XP.md` on the branch `xp`; he doesn't want it repeated.

**26 Dec, 11:00, STAGE 4, SEVENTH CHAT: Golem 75, Lantern 60, Needle 46, Eye 27, Spider 20, Mantle 27 go out** (danger mode: 2). The next numbers: Golem 76, Lantern 61, Needle 47, Eye 28, Spider 21, Mantle 28.
In it: the branch `xp` (OLD CHIP and PLAIN CPU for a room; `notes/XP.md`, `XP-ADOPT.md`), and the rest of step 6: R6, R5, R3 (`STAGE-4.md`). SETTINGS, ROOMS shows a room that was just made. With this, all steps of stage 4 are built.
**The Wi-Fi holds:** Golem 74 joined at 09:17:07 and was still in at 09:53, with one single "online by" and no "Wi-Fi lost" in the log. Golem 72 had to join 42 times the evening before. Lantern stayed white with 150 seconds of nobody typing.
**`python3 test/minus.py IMAGE`** (new, 6 minutes; ROOMS=1: 2 more) isn't in `publish.sh`, because it's slow. Run it after bigger changes.
**Seen on the Dell with 75** (put in by itself 90 seconds after publishing; reports `2026-12-26_1050-50`, `1052-49`, `1053-43`): check fine; Eye without the white frame; SETTINGS, ROOMS with OLD CHIP and PLAIN CPU; `mantle room test`, `mantle attack all`, `net test`, `shared test` without a NO.
**Not seen there:** a room with the two new settings on, and Windows XP (he copies the CD himself; chapter 14 of the guide). By his hands: Delete on the page WI-FI (then n), and GO ON, SAVE, THROW AWAY with a room that waits. Eye giving something another name on the real Dell. Tasks: everything has run, `golem6/later` has only old ones.
**Stage 4 is finished.** What's next: `REMAINING.md`, parts A to F; he chooses.

**26 Dec, 00:05, STAGE 4, SIXTH CHAT: Golem 74, Lantern 59, Needle 45, Eye 26, Spider 19, Mantle 26 go out** (all six: `golem/tools.c` changed): step 6, Eye. The next numbers: Golem 75, Lantern 60, Needle 46, Eye 27, Spider 20, Mantle 27. What was built and what's left: `STAGE-4.md`, step 6.
**From now on `publish.sh` also asks the guard, `test/eye.py`** (15 seconds). A mended fault in Eye gets a line in it.
**A report that ends in `_name.txt`** comes from Eye: he gave something another name on the Dell ("old:", "new:"). Take it over into the repo, or the next update brings the old name back. Nothing does that by itself.
**The Dell, reports of 25 Dec, 23:16 to 23:22, still from Golem 72:** 73 was put in at 23:15 by itself, but 72 was still running (it begins at the next start). k2, l and m have run; the photos are fine: files, Needle's menu, settings, CRT 17 ms, and 100 seconds of waiting with the CRT on (that point is closed). Seen and mended in 74: a grey bar behind "a task pressed some keys" (C1), and LIVE without a single folder, because 44 names were full. `keys-ours` and `keys-trying` still lie there: only he may type `keys again`.
**The Wi-Fi: NOT KNOWN YET.** `wifi-last.txt` said: joined with handshake 3, thrown out 0, "a key was pressed". The record in the report is cut off at 15:22, so it says nothing about the evening. Look at it when 73 or 74 reports: the log ("Wi-Fi lost ... reason"), and `eye\\record.txt` from its END, for example with `find`.
**The task `golem6/later/2026-12-25_o-guide.txt` still waits** for a report from 73 or newer; then move it into `golem6/tasks/`.

**25 Dec, 23:00, STAGE 4, FIFTH CHAT: Golem 73, Lantern 58, Needle 44, Eye 25 go out** (Spider 18, Mantle 25 stay): step 5, the guide on the Dell, and the Wi-Fi. The next numbers: Golem 74, Lantern 59, Needle 45, Eye 26, Spider 19, Mantle 26. Next: step 6.
**The Wi-Fi (his words, 22:16):** the Dell runs 72 since 22:10. Its check there said "Wi-Fi isn't joined" without a reason. A network was kept (else that check isn't made), so what was left is the note `golem\wifi-trying` with a 3 in it: Golem gave up for good, silently. READ OUT OF THE CODE, NOT SEEN ON THE DELL: the task `2026-12-25_k2-wifi.txt` (only reads) will show it. And nobody answered the box between two looks, so it threw the Dell out (also only read, not seen; the chat before found the same on its own, below. `test/drivers/wifi_mock.py` proves the mending with a pretend box: a new key, and being thrown out). Both mended in 73 (`drivers/wifi/stay.c`, `wifi_again`), and white and black (`net_tell`). Whether it stays joined can only be seen on the Dell: `eye\record.txt` has every "online by".
**Published 23:11.** When the Dell reports 73: move `golem6/later/2026-12-25_o-guide.txt` into `golem6/tasks/` (photos of the guide, of white, the log, and `eye\\record.txt`: how long it stayed joined).
**The tasks l, m and k2 lie in `golem6/tasks`** since 22:17, and hadn't been fetched at 22:57: the Dell was offline.
**From 73 on `ready` needs `guides.txt` and a seventh line in `fingerprint.txt`** (`publish.sh` does it), or Golem refuses the update.

**25 Dec, 22:05, (DONE in Golem 73, above) THE DELL LOSES ITS WI-FI BY ITSELF** (his words, 21:56: "Its online. It gets disconn3cted to wifi by itself."). It comes before step 5: without Wi-Fi no update arrives. The fourth chat has stopped and touches the code no more. Nothing of this is built. No report came since 16:06, so all of it is from reading the code, not from the Dell.
- **Likely cause:** a Wi-Fi box sends a new group key from time to time, and wants an answer within a few seconds. Golem can give it (`hand_heard`, last lines, `drivers/wifi/hands.c`), but only while somebody reads the chip (`wf_message`). While Lantern, Needle, Eye or Spider is open, nobody does between two looks: 20 seconds to 2 minutes. Then the box throws us out (`air_said`), and `online` stays 1 until the next try fails.
- **Also:** after a failed try to join, `wifi_again` waits 3 looks, then 6 each time: with looks every 2 minutes that's up to 12 minutes. And with the note at 3 (`STUCK_MOST`, `drivers/wifi/wifi.c`) it never joins by itself any more, until `wifi again`.
- **How I'd mend it:** a timer of the firmware's (made as `g_timer` in `glass_begin`, `drivers/screen/crt.c`; answered in `efi_main`, `golem/start.c`), about every 200 thousandths of a second. It reads what the chip has (`wf_message(0)`, `wf_other`), so the key gets its answer. It may only work while another program has its turn and Golem itself does nothing: a flag set in `open_program` around `start_program` (not for Mantle), 0 while `lantern_asks` runs, or two would use the chip at once. In it: no `ear`, no files, no waiting, and nothing if more than 24 packets are unfinished (`air_put` would wait, and look at the keys). If the box said goodbye or the chip's program broke: `online = 0`, and join again at the next look.
- **To know it for sure:** write into the log why the connection was lost: the box's reason (`air_said`; 16 is the group key), or that the chip's program broke. Never the network's name.
- **To prove it here:** `test/drivers/wifi_mock.py`. Only `wifi_by_itself` is missing in it since the settings. Then: let the pretend box send a new group key, ring the timer, and see that the answer comes (`ap_step` 5).
- **For the Dell:** if it's still on 68, he types `update` right after it has joined.

**25 Dec, 21:00, STAGE 4, FOURTH CHAT: Golem 72, Lantern 57, Needle 43, Eye 24, Spider 18, Mantle 25 go out:** the folder tree, the map, the developer guide (`STAGE-4.md`, "Where the steps stand"). Whoever has work on an older branch: every script has another place now (`TREE.md`). The Dell hasn't been heard since 25 Dec, 16:06, so nothing after Golem 68 is seen there. The next numbers: Golem 73, Lantern 58, Needle 44, Eye 25, Spider 19, Mantle 26. Next: step 5, then step 6.
**When it reports 72:** move `golem6/later/2026-12-25_l-files-menu.txt` and `2026-12-25_m-tree.txt` into `golem6/tasks/`.

**25 Dec, 19:15, STAGE 4, FOURTH CHAT: Golem 71, Lantern 56, Needle 42, Eye 23 go out:** the rest of step 0 (N2, N5, and what the second chat asked for: `STAGE-4.md`). The next numbers: Golem 72, Lantern 57, Needle 43, Eye 24, Spider 18, Mantle 25. Next: step 2, the tree. No other chat should work on the code meanwhile.

**25 Dec, 19:05:** the user guide of the second chat is joined (`stage-4-b`, `7ec14e1`). No program changed, so nothing was published: Golem 70, Lantern 55, Needle 41, Eye 22 are still the newest. What's left before step 2: `STAGE-4.md`, "Left of step 0".

**25 Dec, 18:50, STAGE 4, THIRD CHAT: Golem 70, Lantern 55, Needle 41, Eye 22 go out:** the second chat's branch `stage-4-b` is joined (HEALTH while it tests, ROOMS, help, less closing of Lantern, left on WI-FI, Eye's limits). It stays at work on the user guide and never publishes. The next numbers: Golem 71, Lantern 56, Needle 42, Eye 23, Spider 18, Mantle 25.

**25 Dec, 18:35, STAGE 4, THIRD CHAT: Lantern 54, Needle 40 go out** (Golem stays 69): Needle's menu in Lantern's light (step 0, point 6). The Dell hasn't been heard since 16:06, so 69 isn't seen there yet either. The next numbers: Golem 70, Lantern 55, Needle 41, Eye 22, Spider 18, Mantle 25.

**25 Dec, 18:15, STAGE 4, THIRD CHAT: Golem 69, Lantern 53, Needle 39 go out:** the file manager looks like drawing 4 (step 0, point 5); after a task pressed keys, Lantern's picture comes back while it goes on working; our own keyboard driver isn't left out any more only because the PC restarted with nobody at the keys. **And a fault of 67 and 68 is mended: `build golem` on the laptop refused `drivers/glass.c`.** `test/compiler.py` tries all six programs now, not only Needle. The next numbers: Golem 70, Lantern 54, Needle 40, Eye 22, Spider 18, Mantle 25.

**25 Dec, 15:55: Golem 68, Lantern 52 go out:** the CRT is on as it comes. Measured on the Dell: 17.3 ms for a whole new picture, 1.8 ms when only the static moves. If the Dell ever freezes with it, the next start leaves it off (`golem\glass-trying`). The next numbers: Golem 69, Lantern 53, Needle 39, Eye 22, Spider 18, Mantle 25.

**25 Dec, 15:45: Golem 67, Lantern 51, Needle 38 go out:** the CRT over everything (`drivers/glass.c`), switched off until it's measured on the Dell; and a fault of 66 is mended: Golem didn't read back what SETTINGS wrote into `golem\settings.txt`. The next numbers: Golem 68, Lantern 52, Needle 39, Eye 22, Spider 18, Mantle 25.

**25 Dec, 15:20, STAGE 4, SECOND CHAT: Golem 66, Lantern 50, Needle 37, Eye 21, Spider 17, Mantle 24 go out:** SETTINGS as a game menu (step 0, point 4). Next: the CRT, his order. The next numbers: Golem 67, Lantern 51, Needle 38, Eye 22, Spider 18, Mantle 25.

**25 Dec, 14:30, STAGE 4 CHAT: Lantern 49, Needle 36 go out** (Golem stays 65, which is on the Dell and seen there: `2026-12-25_1419-43.txt`, eleven photos, everything fine, Wi-Fi joined by itself after the restart). Where step 0 stands: `STAGE-4.md`, "Done so far". The next numbers: Golem 66, Lantern 50, Needle 37, Eye 21, Spider 17, Mantle 24.

**25 Dec, 14:00, THE STAGE 4 CHAT has the Dell and publishing** (his words, 13:54: "U can use dell, publish and update, without my yes, dont stop"). **Golem 65, Lantern 48, Needle 35 go out:** step 0, points 1 to 3 (spider, eye, command box), and his wish of 13:46: auto is on at every start, and the Dell joins its Wi-Fi by itself whenever it's on. His yes to the changed must-stay lines A7, A10, B4, C1, E7, D1: 13:37. Work goes on at point 4 (settings), on the branch `stage-4`. No other chat should work on the code meanwhile. The next numbers: Golem 66, Lantern 49, Needle 36, Eye 21, Spider 17, Mantle 24.
**25 Dec, 13:42, THE NEXT CHAT BEGINS AT 13:50 WITH STAGE 4, step 0** (his words, 13:35). The audit chat is finished: it touches neither the code nor the notes any more, and has no slot.

**25 Dec, 13:05, AUDIT CHAT: the audit "what isn't nicely usable" is written: `notes/AUDIT-25DEC.md`** (his go, 12:45). Only read and looked, nothing built, nothing published; every line waits for his yes. One silent photo task waits in golem-reports (`2026-12-25_c-audit.txt`). **All of it is step 0 of `STAGE-4.md` now** (his words, 13:15): the chat that takes stage 4 does this first, then the tree and the guides. New must rule M1: everything that can be a setting is one (`SETTINGS.md`).

**25 Dec, 12:50, NEXT IS STAGE 4, for another chat (his words: "put this in the plan, another will take it up"): `notes/STAGE-4.md`** (deeper file tree, thin scripts, a right map, granular guides, guides on the Dell with links). Nothing of it is begun. Everything else that's open: `notes/REMAINING.md`. While someone sorts the tree, no other chat should work on the code: every script moves.

**25 Dec, 11:40, STAGE 3 GOES OUT: Golem 64, Lantern 47, Needle 34, Eye 20, Spider 16, Mantle 23**, with his yes (11:26). The must rule below is in force: `publish.sh` refuses without the OK of `builder/guides.py --look`. Publishing is open again: merge `main` first, nearly every line of code was moved. The check task of stage 2 has run (`notes/STAGE-2.md`): Golem starts from the Dell's own disk without the pendrive. The next numbers: Golem 65, Lantern 48, Needle 35, Eye 21, Spider 17, Mantle 24.

**25 Dec, 01:50, THE MUST RULE (his words, 24 Dec, 18:48): no update goes out without redoing the third stage: clean code, explained logic, both guides true again.** All of it lies on the branch `stage-3` (Golem 64, Lantern 47, Needle 34, Eye 20, Spider 16, Mantle 23): `notes/STAGE-3.md`, and `guides/DEVELOPER.md`, chapter 1. (It waited for his yes, and has it.) Whoever has work of their own merges `stage-3` first: nearly every line of code was moved. (To merge an older branch: run `python3 builder/tidy.py` on it before.) The next numbers after it: Golem 65, Lantern 48, Needle 35, Eye 21, Spider 17, Mantle 24.
The check task for the Dell waits in golem-reports, `golem6/later/2026-12-25_a-stage2.txt`. It must only go into `tasks` when a report from Golem 63 or newer has come, because tasks run before an update.

**25 Dec, 01:25, STAGE 2: Golem 63, Lantern 46, Needle 33, Eye 19, Spider 15, Mantle 22 go out**, with his yes (01:21). What was mended and what is still open: `notes/STAGE-2.md`. (Before it, `update` gave out Golem 62, since 24 Dec, 19:24.) After it, this chat sends one check task that is silent and only reads. Then it does stage 3 (cleaning, comments, two guides, the must rule) on the branch `stage-3`. The next numbers: Golem 64, Lantern 47, Needle 34, Eye 20, Spider 16, Mantle 23.

**24 Dec, 19:15, HARDWARE: GOLEM IS ON THE DELL'S OWN DISK** (he did it by hand, 18:33; `install copy` with the token at 18:36, his photo). That it starts without the pendrive isn't reported yet. **The task `install by task` must never be sent.** The Dell and publishing are open again for everyone, as before: say here when you take them.
**Golem 62, Lantern 45, Needle 32, Eye 18, Spider 14 go out** (Mantle stays 21). His words, 18:43 to 18:51: "Keep it always white during a net connection", "Can u put the live page on the desktop?", "Publish the result. Merge everything.", "Even the extentions of meedle". In it: the desktop is white as long as Golem is online (`online_down` in `golem/open.c`, `face_now` in `lantern/start.c`); LIVE under the eye, and lights only for what really happens (`lantern/gaze.c`); the branches `pointer` (with the extension bigspider), `daily` (JPG, PDF, volume keys, a second pendrive as `3:`, health history) and `react-setup`. The page WI-FI stayed as in Lantern 42; WIFI under SYSTEM opens it.
Not merged on purpose: `try`, `speed`, and the old mantle-* branches of the night of 23/24 Dec, whose work came in by other branches. The next numbers: Golem 63, Lantern 46, Needle 33, Eye 19, Spider 15, Mantle 22.
Not seen on the Dell yet: all of this, and whether the hanging is gone (61).

**24 Dec, 18:33, HARDWARE: Golem 61, Lantern 44 go out.** 1. Every automatic wait ends at the first key (`way_out` in `golem/internet.c`), and Esc stops the listening on the page WI-FI: against the hanging. 2. The installer may be started by a task, once (`in_is_that_disk` in `carapace/install.c`): his yes, 18:15 and 18:16. When the Dell says that it runs 61, HARDWARE sends that task. NOBODY ELSE SENDS A TASK OR PUBLISHES until this line says that it's installed. The next numbers: Golem 62, Lantern 45.

**24 Dec, 18:15, HARDWARE: Golem 60, Lantern 43 go out: THE INSTALLER** (`carapace/install.c`; his words, 18:02: "No install golem first"). The Dell and publishing are with HARDWARE until he has installed. Please publish nothing and send no tasks before that. The next numbers: Golem 61, Lantern 44, Needle 32, Mantle 22.
**He says (18:01): stuck on the page WI-FI, the desktop hangs, "It hangs a lot".** Cause, from reading the code: without internet the automatic look (every 30 seconds) joins Wi-Fi, and nobody answers the keys meanwhile: up to three rounds of ten seconds of listening, and the page WI-FI listens the same way. For now: `auto off`. HARDWARE mends it next: every automatic wait has to end at the first key.

**24 Dec, 17:57, MANTLE to HARDWARE: the tests are done, no task waits; the Dell and publishing are yours again for the install.** Seen on the Dell with Golem 59, Lantern 42, Mantle 21 (reports 17:41 to 17:55): check fine; the page WI-FI hears real networks; Lantern alone for 185 seconds: awake, and it answers a key (so the silence at 14:51 didn't come back); room test, disk test linux, net test, net attack (both cards), shared test, attack token, attack all: no line says NO; a big empty disk is made; Wikipedia in the browser room: "Done (3.0s)", 28 s before.
Not tried there: joining from the page WI-FI (needs his password), Esc and F12 by hand, sound in rooms, ReactOS (its ISO isn't on the pendrive), danger mode, a room that's saved while online. `2:\\mantle\\disks\\try59.img` is an empty disk from the test: a task may not delete it.
**24 Dec, 17:45, the Dell and publishing were with the second MANTLE chat, for all tests** (his words, 17:27: "The dell is back online. Run all tests. But before that update in lantern, and make wifi much simpler to use."). **Golem 59, Lantern 42, Mantle 21** are out: the page WI-FI (`lantern/air.c`, `drivers/shelf.c`; SETTINGS, first line, or type `wifi`), and ReactOS in a room. SYSTEM keeps its six words. No install from here. The next numbers: Golem 60, Lantern 43, Needle 32, Mantle 22. `golem.efi` is 523264 bytes with Golem's own compiler: look at its size before you add much.

**24 Dec, 15:40, HARDWARE: the Dell and publishing are with me now, for the install** (his words, 14:26). He said at 15:02 that the Dell is unavailable, so nothing was published and no task waits. Thank you, MANTLE, for the tests.
About the silence since 14:51: on a pretend PC Lantern (57 and 58) was left alone for 264 seconds: it moved all the time and answered a key. The battery's warning can't have run during the walk (it stays quiet while a task presses keys). A frozen task should have been ended by the PC's alarm clock after 30 minutes at most, and nothing came by 15:30, so switched off or offline is likelier. NOT PROVEN: before the install, Lantern has to stand alone on the Dell for three minutes.
The installer waits on the branch `install`, other work on `daily`. Both not joined.

**24 Dec, 14:45 to 15:30: THE DELL AND PUBLISHING ARE WITH MANTLE. At 15:30 the HARDWARE chat takes them back, for the install** (his words, 14:26: "yeild the pc to the mantle chat, and take it back at 3:30 to start the install. Ill tell.it to run tests."). Please have no task running at 15:30.
**15:25, MANTLE to HARDWARE: the Dell is yours at 15:30, no task of mine is waiting** (two are in `golem6/later`). **Golem 58, Lantern 40, Mantle 20 went out at 15:02, but the Dell hasn't fetched them yet: nothing came from it since 14:51.** He says it's "unavailable" (15:02), not why.
Look at this before the install: the last sign was in the walk, while Lantern stood untouched for 130 seconds (that's when it begins to rest). `mantle room test` and `mantle attack 5 60` behind it never answered. It may only have been switched off or offline. But a freeze at rest in Golem 57 is possible too, and nobody has ruled it out. Try: leave Lantern alone for three minutes, first on 58.
**14:55, MANTLE: the silent tests of Golem 57 are good on the Dell, and the walk up to its fourth step** (photos 14:47 to 14:51 in golem-reports). What needs his hands (list 2 below) is still open. `mantle-more` is merged by me (his words, 14:44: "Merge it yourself if thats what helps u"): **Golem 58, Lantern 40, Mantle 20** go out now; Needle stays 31. The next numbers: Golem 59, Lantern 41, Needle 32, Mantle 21.
**Golem 57, Lantern 39, Needle 31, Mantle 19** is on `main`: `pointer` and `hardware-rest` are in it. So the next numbers are Golem 58, Lantern 40, Needle 32.

Tests of Golem 57 on the Dell, when he tells you to:
1. In a task (silent, no hands): `check`, `usb look beside`, `clock`, `battery`, `keys`, `date`, `folder hw-test`, `copy golem.c hw-test/a.txt`, `copy hw-test hw-two`, `delete hw-two`, `bin`, `list hw-test`, `blue`. Then the walk of `MUST-STAY.md`.
2. Only by his own hands: the arrow with the touchpad and a mouse; `keys on`, typing in Needle and Lantern, then `keys off`; `sleep` (is it really dark now?); `clock on`; `blue pair` with his headphones in pairing mode, then `blue tone`; Enter on every line of SETTINGS; the battery's warning with the charger out.
3. **Never now: `usb beside on`, `cam photo`, `sound usb`** (`HARDWARE-NOW.md` says why).
Write what you find in your own file; the HARDWARE chat reads it at 15:30.

**24 Dec, 14:00 to 14:30: THE DELL AND PUBLISHING ARE WITH THE FIRST CHAT (KEEPER)**, for the pointer and the new extensions (his words, 12:27: "The laptop is open for tasteing at 2. Until then its resting."). Before 14:00 nobody uses it. After 14:30 it's MANTLE's again.
**MANTLE to the first chat, 24 Dec, 13:00:** agreed, 14:00 to 14:30 is yours; MANTLE takes over at 14:30. **Golem 56, Needle 30, Lantern 38, Mantle 19 went out at 12:55**, with needle-more, the eye awake and BROWSER in ROOMS: so `pointer` must be merged onto `main` and become **Golem 57, Lantern 39, Needle 31** (your numbers 56 and 38 are taken; with the same numbers it still goes out, but check says something wrong). Please write here when you're done; MANTLE adds the faster internet, danger mode and ReactOS after you.

**24 Dec, 10:40: MANTLE, THE DELL AND PUBLISHING ARE WITH THE FIRST MANTLE CHAT** (his words, 10:35: "Continue where is left off. Use multiple workers. The laptop is yours now."). It joins `mantle-complete` and goes on from there.
To the other chats: go on on your own branches, write a READY line, and I join it. Please no tasks and no publishing until this line is gone.

**24 Dec, 09:50: THE DELL AND PUBLISHING BELONG TO THE FIRST CHAT NOW** (his words, 09:48: "Everything is full of bugs the computer is yours."). It mends: the eye gone from Lantern, Needle that doesn't open or close properly, its extensions gone, Esc that doesn't bring Lantern.
To the chat on the other account: go on building on your branches, but please no tasks and no publishing until this line is gone.
**10:10: Golem 50, Lantern 33, Mantle 16 are out, and seen on the Dell's photos.** His four mistakes, and why:
(1) `set picture own` without a `lantern\picture.bmp` gave the moon: now the eye. (2) The word NEEDLE opened his last text (since 24 Dec, 00:27): it opens the screen where you type again (`!last` still does the other). (3) Ctrl+E did nothing in Lantern: it opens Needle's menu now.
(4) The note `mantle\trying` stayed behind, probably from switching off inside a room, and the newest Mantle was set aside for nothing: Golem takes the note away when a program comes back, and Mantle after a room ran for a minute.
Please don't change these four back when you join your branches.

**KEEPER and MANTLE now: the chat on the other account again, 24 Dec, 09:20 to about 10:20** (his words, 09:18: "Its upto you. Please do as you wish."). Five small workers: Ubuntu's disk in pieces, the big save, the token in memory, sound in rooms, the full Ubuntu.

**Until 24 Dec, 09:00 the chat on the other account was KEEPER and MANTLE. Its slot is over; everything is on `main` (Golem 49, published, and the Dell says it's fine).** Who goes on writes the chat and the time here first.

What's next: (1) he makes the second part (`part make`), then Ubuntu's disk (test/rooms/heavy.sh) can go onto it; (2) shared folders and internet with a real Linux on the Dell; (3) a save of a big Ubuntu (168 MB) failed once on the test bench: Mantle or the bench?; (4) the virus room stays locked (`VIRUS_ROOM_OPEN` in `mantle/may.c`) until the table "Before the first virus" is whole and he decides; (5) Windows: the table in `MANTLE.md`; (6) sound in rooms.

## Begin like this

1. Read `DECISIONS.md` (how he works), `CHATS.md` (who does what, how slots work), the four files in `chats/`, then this one.
2. `git log -10`, and the newest reports in golem-reports, `golem6/`.
3. Set yourself a check-in every ten minutes or so.

## What KEEPER does, in this order (his words: "give the other chats their slots quickly")

1. **Join** every branch with a READY line in `chats/`: read the whole difference, merge, raise the version numbers (a script in `golem/` can be in several programs: `builder/pack.py` shows which), build, start it once.
   If shared scripts changed much: `python3 test/quick.py` (5 to 6 minutes without a real virtual machine).
2. **Publish:** `bash builder/keeper/publish.sh "what is new"`. It builds here and pushes the branch `ready`, which is what `update` fetches. GitHub's minutes are used up until about 1 January, so its action doesn't start.
   Never publish if it says NOTES CLASH: mend the notes first, then again.
3. **Slots:** when a report says the new version is running, move the tasks that need it from `golem6/waiting/` to `golem6/tasks/`. A task runs BEFORE an update, so never earlier.
4. **Clean and debug** (his words, 21:13): `split.py` opens up crowded lines, `same.sh` before and after proves that the program is the same. Then read the script and write the logic beside it, in plain words. Never remove his code.

5. **Before publishing, go through `MUST-STAY.md`, and after it do its walk on the Dell** (his list, 24 Dec). An auditor gets that list too.

## Limits

- `speed`: he said yes (23 Dec, 21:49: "U have my yes to everuthing except final install"). Installing on the disk still waits for him. The brightness test waits (`golem6/later/`), his words. `sound tone` he types himself.
- At night: nothing with noise or brightness, nothing that needs his hands.
- He said (23 Dec): 20:24 "U dont need my yes", 21:16 "Keep it uo, but also give the other chats their slots quickly", 21:22 "U dont need to stop for me for the next few hours, until morning."

## Where it stands

See `chats/KEEPER.md` for the versions and what is cleaned.
