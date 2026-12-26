# 25. What is doubled, unused or unfinished

- **On purpose twice:** circles, angles and lines are in `eye/draw.c` and in `lantern/look/ground.c` and `lantern/eye/ring.c`. The extension `bigspider` on laptops names `eye/draw.c`, so these pieces can't move. `mantle/web/nodoor.c` stands in for `door.c` in danger mode.
- **Used by nobody now:** `tiny_part` (`lantern/look/marks.c`), `power_button` (`mantle/chips/power.c`), `disk_sector` (`mantle/drives/disk.c`).
- **Only for one day, 24 and 25 December 2026:** `in_today`, `in_is_that_disk` and the words `by task` in `carapace/disk/install.c`. They let a task install Golem on that one disk.
- **Unfinished:** deep sleep (S3), a bin and copying folders in the file manager, progressive JPGs, `help` on narrow screens. `golem\done.txt`, `tasks\` and `reports\` grow for ever, slowly.
