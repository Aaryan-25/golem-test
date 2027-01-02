#!/bin/bash
# what does a whole Ubuntu ask of its disk, and how often does the room stop for it? (only for counting, 2 January 2027)
here=$(cd "$(dirname "$0")" && pwd); D='up 900|count'
D="$D|keys sync; echo 3 > /proc/sys/vm/drop_caches; dd if=/dev/sda of=/dev/null bs=1M count=100~|wait 12|text|count"
D="$D|keys echo 3 > /proc/sys/vm/drop_caches; find /usr/bin /usr/lib /etc -type f -exec cat {} + > /dev/null; echo DONE1~|wait 60|text|count"
D="$D|keys dd if=/dev/zero of=/root/x bs=1M count=40 conv=fsync~|wait 12|text|count"
D="$D|keys echo 3 > /proc/sys/vm/drop_caches; w3m -version; ls -R /usr > /dev/null; echo DONE2~|wait 15|text|count"
WHO=1 DISK=heavy.img MEGA=256 HEAVY="$D" bash "$here/run.sh" 3000 /tmp/h/heavy.img
