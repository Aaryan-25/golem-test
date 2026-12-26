#!/usr/bin/env bash
# Shilp installer: puts the whole system onto a USB pendrive. Works OFFLINE:
# the finished system is already inside this installer.
# It ONLY offers USB disks, never the laptop's internal SSD. The installer copies
# itself into memory at start, so the pendrive it came from can be the target too;
# if it is still running from a pendrive, that pendrive is not offered.
#
# Usage:  sudo shilp-install
set -euo pipefail

SYSTEM=@system@     # the prebuilt Shilp system (filled in when the installer is built)
RECIPE=@recipe@     # your recipe (this repo), copied onto the new system
USER_NAME=@user@

[ "$(id -u)" = 0 ] || { echo "Run with sudo:  sudo shilp-install"; exit 1; }

echo "== Shilp pendrive installer (offline) =="

# 1. Pick the target pendrive: USB disks only, minus one we are still running from
boot_dev=$(findmnt -no SOURCE /iso 2>/dev/null || true)
boot_disk=""
if [ -n "$boot_dev" ] && [ "$boot_dev" != tmpfs ]; then
  boot_disk=$(lsblk -no PKNAME "$boot_dev" 2>/dev/null | head -n1 || true)
else
  echo "The installer is running from memory: its own pendrive can be the target."
fi
mapfile -t disks < <(lsblk -dno NAME,TRAN,SIZE,MODEL | awk -v s="$boot_disk" '$2=="usb" && $1!=s')
if [ ${#disks[@]} -eq 0 ]; then
  echo "No other USB disk found. Plug in the TARGET pendrive and run this again."; exit 1
fi
echo; echo "USB disks you can install to:"
for i in "${!disks[@]}"; do echo "  [$((i+1))] ${disks[$i]}"; done
read -r -p "Number of the TARGET pendrive: " n
if ! [[ "$n" =~ ^[0-9]+$ ]] || [ "$n" -lt 1 ] || [ "$n" -gt ${#disks[@]} ]; then
  echo "Cancelled. Nothing was changed."; exit 1
fi
dev=/dev/$(awk '{print $1}' <<<"${disks[$((n-1))]}")

echo; echo "EVERYTHING on this pendrive will be ERASED:  $dev  (${disks[$((n-1))]})"
read -r -p "Type ERASE to continue: " c
[ "$c" = ERASE ] || { echo "Cancelled. Nothing was changed."; exit 1; }

# 2. Partition: 512 MB boot + the rest for the system
echo "== Preparing the pendrive =="
umount -R /mnt 2>/dev/null || true
for p in "$dev"?*; do umount "$p" 2>/dev/null || true; done
wipefs -af "$dev" >/dev/null
sgdisk -Z "$dev" >/dev/null
sgdisk -n1:0:+512M -t1:EF00 -c1:shilp-boot \
       -n2:0:0     -t2:8300 -c2:shilp-root "$dev" >/dev/null
partprobe "$dev"; udevadm settle
boot=/dev/disk/by-partlabel/shilp-boot
root=/dev/disk/by-partlabel/shilp-root
for _ in 1 2 3 4 5; do [ -e "$root" ] && break; sleep 1; done
mkfs.vfat -F 32 -n SHILPBOOT "$boot" >/dev/null
mkfs.ext4 -q -F -L shilp "$root"
mount "$root" /mnt
mkdir -p /mnt/boot
mount -o umask=0077 "$boot" /mnt/boot

# 3. Copy the prebuilt system (no internet needed)
echo "== Installing Shilp (copying, about 10-20 minutes) =="
nixos-install --system "$SYSTEM" --root /mnt --no-root-passwd --no-channel-copy \
  --option substituters ""

# 4. Your password
echo; echo "== Choose your password =="
until nixos-enter --root /mnt -c "passwd $USER_NAME"; do echo "Try again."; done

# 5. Your recipe, so you can change and rebuild the system later
dest=/mnt/home/$USER_NAME/shilp
cp -r "$RECIPE" "$dest"
chmod -R u+w "$dest"
nixos-enter --root /mnt -c "chown -R $USER_NAME:users /home/$USER_NAME/shilp && \
  cd /home/$USER_NAME/shilp && su $USER_NAME -c 'git init -q && git add -A && \
  git -c user.name=shilpkaar -c user.email=shilpkaar@shilp commit -qm installed'"

umount -R /mnt
echo; echo "Done. Shut down, remove the installer pendrive, and start from the new one (F12)."
