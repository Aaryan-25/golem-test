# shadow-install: puts Shadow Lantern on this laptop's disk, from the pendrive, with no internet.
# INSTALL in the menu opens it. It erases the disk you choose (after you type ERASE); never the pendrive.
say() { printf '\n  %s\n' "$*"; }
ask() { printf '\n  %s ' "$1"; read -r REPLY; }
clear
printf '\n\n  SHADOW LANTERN · INSTALL\n  ------------------------\n'
[ "$(id -u)" -eq 0 ] || { say "Run it as admin: sudo shadow-install"; exit 1; }
[ -e /etc/shadow-lantern/live ] || { say "This works only when Shadow Lantern runs from the pendrive."; exit 1; }
[ -d /sys/firmware/efi ] || say "Note: this laptop started in old BIOS mode. Shadow Lantern needs UEFI; switch it on in the BIOS."

live=$(findmnt -no SOURCE /iso 2>/dev/null || true)
here=$(lsblk -no PKNAME "$live" 2>/dev/null | head -n1 || true)
mapfile -t disks < <(lsblk -dn -o NAME,TYPE,RM,TRAN | awk -v h="$here" '$2=="disk" && $1!=h && $1!~/^(zram|loop|sr)/ && $4!="usb" {print $1}')
if [ "${#disks[@]}" -eq 0 ]; then say "No disk found to install on (USB drives and the pendrive are never offered)."; ask "Press Enter to close."; exit 1; fi
say "Disks Shadow Lantern can go on:"
i=1
for d in "${disks[@]}"; do
  printf '    %s)  /dev/%-9s %8s  %s\n' "$i" "$d" "$(lsblk -dn -o SIZE "/dev/$d")" "$(lsblk -dn -o MODEL "/dev/$d" | xargs)"
  i=$((i + 1))
done
ask "Which disk? Type its number (Enter alone stops):"
n=$REPLY
case "$n" in ""|*[!0-9]*) say "Stopped. Nothing was changed."; sleep 2; exit 0 ;; esac
{ [ "$n" -ge 1 ] && [ "$n" -le "${#disks[@]}" ]; } || { say "No disk $n. Nothing was changed."; sleep 3; exit 1; }
disk="/dev/${disks[$((n - 1))]}"

ask "Laptop's name [shadow-lantern]:"; host=${REPLY:-shadow-lantern}
echo "$host" | grep -Eq '^[A-Za-z0-9-]{1,63}$' || { say "Letters, numbers and - only; using shadow-lantern."; host=shadow-lantern; }
ask "Time zone [Asia/Kolkata]:"; tz=${REPLY:-Asia/Kolkata}
[ -e "/etc/zoneinfo/$tz" ] || { say "Unknown time zone; using Asia/Kolkata (change it later in FATE)."; tz=Asia/Kolkata; }

say "On $disk now:"
lsblk -o NAME,SIZE,FSTYPE,LABEL "$disk" | sed 's/^/    /'
say "EVERYTHING on $disk will be erased (Windows, files, everything)."
ask "To go ahead, type ERASE (anything else stops):"
[ "$REPLY" = ERASE ] || { say "Stopped. Nothing was changed."; sleep 2; exit 0; }

set -e
say "1/4  Making two parts: SHADOW-BOOT (start) and shadow-lantern (everything else) ..."
umount -R /mnt 2>/dev/null || true
wipefs -af "$disk" >/dev/null
parted -s "$disk" mklabel gpt mkpart SHADOW-BOOT fat32 1MiB 1025MiB set 1 esp on mkpart shadow-lantern ext4 1025MiB 100%
udevadm settle
p=""; case "$disk" in *[0-9]) p=p ;; esac
mkfs.fat -F 32 -n SHADOW-BOOT "${disk}${p}1" >/dev/null
mkfs.ext4 -q -F -L shadow-lantern "${disk}${p}2"
udevadm settle
say "2/4  Getting the parts ready ..."
mount /dev/disk/by-label/shadow-lantern /mnt
mkdir -p /mnt/boot
mount -o umask=0077 /dev/disk/by-label/SHADOW-BOOT /mnt/boot
say "3/4  Copying Shadow Lantern onto the disk (from the pendrive; no internet needed) ..."
nixos-install --system @diskSystem@ --root /mnt --no-root-passwd --no-channel-copy
say "4/4  Your choices ..."
mkdir -p /mnt/var/lib/shadow
echo "$host" > /mnt/var/lib/shadow/hostname
echo "$tz" > /mnt/var/lib/shadow/timezone
ln -sf "/etc/zoneinfo/$tz" /mnt/etc/localtime
sync
umount -R /mnt
set +e
say "DONE. Shadow Lantern is on $disk."
say "The password (for the lock screen) is: arise   ·   change it with: passwd"
ask "Press Enter to restart, then take out the pendrive."
systemctl reboot
