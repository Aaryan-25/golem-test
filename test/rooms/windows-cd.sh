#!/bin/bash
# windows-cd.sh OUT: makes OUT/win10.iso (and win10.iso.2, .3: pieces of 2 GB, as a pendrive wants them), a CD with the real Windows 10 that installs itself without anybody pressing keys. Only for tests.
# It's Microsoft's own trial (Windows 10 Enterprise LTSC, 90 days), fetched fresh from Microsoft's own link each time. Nothing of it may be kept, uploaded or put into a repo; the rented computer forgets it when the test is over.
# UEFI=1: for a room with a UEFI (the disk gets other parts). Needs: p7zip-full, wimtools, genisoimage, curl, and 10 GB of space.
# What the installed Windows does by itself: at its first start it writes a line into C:\golem\log.txt and restarts. At the next one it writes another line, and into C:\golem\pc.txt what it thinks of its PC (which parts have no driver), and switches itself off after two minutes.
set -e
O=$(realpath -m "$1"); mkdir -p "$O"; cd "$O"; URL="https://go.microsoft.com/fwlink/p/?LinkID=2195404&clcid=0x409&culture=en-us&country=US"
[ -s first.iso ] || curl -sSL --retry 3 -o first.iso "$URL"; ls -l first.iso; rm -rf cd; 7z x -y -ocd first.iso >/dev/null; [ -n "$KEEP" ] || rm -f first.iso; chmod -R u+w cd
S=$(stat -c %s cd/sources/install.wim); wimlib-imagex info cd/sources/install.wim | grep -E "^(Name|Build|Edition)" | head -4
# (a file of 4 GB and more doesn't fit into the old list of a CD. Windows' setup knows pieces)
if [ "$S" -gt 4000000000 ]; then wimlib-imagex split cd/sources/install.wim cd/sources/install.swm 3000 >/dev/null; rm cd/sources/install.wim; fi
D='cd/sources/$OEM$/$1/golem'; mkdir -p "$D"
# first.cmd: once, when everything is installed.   golem.cmd: at each start; at the very first one it does nothing (the same start as first.cmd's)
printf '%s\r\n' '@echo off' 'cd /d C:\golem' 'wmic os get lastbootuptime | findstr 20 > boot1.txt' '>>log.txt echo FIRST START %DATE% %TIME%' 'ver >> log.txt' 'reg add HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Run /v golem /d "C:\golem\golem.cmd" /f' 'powercfg /x standby-timeout-ac 0' 'powercfg /x monitor-timeout-ac 0' 'shutdown /r /t 20' > "$D/first.cmd"
printf '%s\r\n' '@echo off' 'cd /d C:\golem' 'if not exist boot1.txt exit' 'wmic os get lastbootuptime | findstr 20 > boot2.txt' 'fc boot1.txt boot2.txt >nul && exit' '>>log.txt echo STARTED AGAIN %DATE% %TIME%' 'wmic path win32_pnpentity where "ConfigManagerErrorCode!=0" get Name,DeviceID,ConfigManagerErrorCode /format:list > pc.txt' 'wmic path win32_pnpentity get Name,DeviceID >> pc.txt' 'wmic computersystem get TotalPhysicalMemory,NumberOfLogicalProcessors /format:list >> pc.txt' 'ipconfig /all >> pc.txt' '>>log.txt echo ALL WRITTEN' 'shutdown /s /t 120' > "$D/golem.cmd"
python3 - "$UEFI" <<'P'
import sys
uefi = bool(sys.argv[1]); arch = 'processorArchitecture="amd64" publicKeyToken="31bf3856ad364e35" language="neutral" versionScope="nonSxS"'
def part(i, kind, size): return '<CreatePartition wcm:action="add"><Order>%d</Order><Type>%s</Type>%s</CreatePartition>' % (i, kind, "<Size>%d</Size>" % size if size else "<Extend>true</Extend>")
if uefi: made = part(1, "EFI", 100) + part(2, "MSR", 16) + part(3, "Primary", 0); mod = '<ModifyPartition wcm:action="add"><Order>1</Order><PartitionID>1</PartitionID><Format>FAT32</Format></ModifyPartition><ModifyPartition wcm:action="add"><Order>2</Order><PartitionID>3</PartitionID><Format>NTFS</Format><Letter>C</Letter></ModifyPartition>'; to = 3
else: made = part(1, "Primary", 0); mod = '<ModifyPartition wcm:action="add"><Order>1</Order><PartitionID>1</PartitionID><Format>NTFS</Format><Letter>C</Letter><Active>true</Active></ModifyPartition>'; to = 1
lang = "".join("<%s>en-US</%s>" % (w, w) for w in ("InputLocale", "SystemLocale", "UILanguage", "UserLocale"))
comp = lambda name, inside: '<component name="%s" %s>%s</component>' % (name, arch, inside)
t = '<?xml version="1.0" encoding="utf-8"?>\n<unattend xmlns="urn:schemas-microsoft-com:unattend" xmlns:wcm="http://schemas.microsoft.com/WMIConfig/2002/State">'
t += '<settings pass="windowsPE">' + comp("Microsoft-Windows-International-Core-WinPE", "<SetupUILanguage><UILanguage>en-US</UILanguage></SetupUILanguage>" + lang)
t += comp("Microsoft-Windows-Setup", '<DiskConfiguration><Disk wcm:action="add"><DiskID>0</DiskID><WillWipeDisk>true</WillWipeDisk><CreatePartitions>%s</CreatePartitions><ModifyPartitions>%s</ModifyPartitions></Disk></DiskConfiguration><ImageInstall><OSImage><InstallFrom><MetaData wcm:action="add"><Key>/IMAGE/INDEX</Key><Value>1</Value></MetaData></InstallFrom><InstallTo><DiskID>0</DiskID><PartitionID>%d</PartitionID></InstallTo></OSImage></ImageInstall><UserData><AcceptEula>true</AcceptEula><FullName>room</FullName><Organization>golem</Organization></UserData>' % (made, mod, to)) + "</settings>"
t += '<settings pass="specialize">' + comp("Microsoft-Windows-Shell-Setup", "<ComputerName>ROOM</ComputerName><TimeZone>UTC</TimeZone>") + "</settings>"
t += '<settings pass="oobeSystem">' + comp("Microsoft-Windows-International-Core", lang) + comp("Microsoft-Windows-Shell-Setup", '<AutoLogon><Enabled>true</Enabled><LogonCount>20</LogonCount><Username>room</Username><Password><Value>room</Value><PlainText>true</PlainText></Password></AutoLogon><UserAccounts><LocalAccounts><LocalAccount wcm:action="add"><Name>room</Name><Group>Administrators</Group><Password><Value>room</Value><PlainText>true</PlainText></Password></LocalAccount></LocalAccounts></UserAccounts><OOBE><HideEULAPage>true</HideEULAPage><HideOnlineAccountScreens>true</HideOnlineAccountScreens><HideWirelessSetupInOOBE>true</HideWirelessSetupInOOBE><ProtectYourPC>3</ProtectYourPC><NetworkLocation>Work</NetworkLocation></OOBE><FirstLogonCommands><SynchronousCommand wcm:action="add"><Order>1</Order><CommandLine>cmd /c C:\\golem\\first.cmd</CommandLine></SynchronousCommand></FirstLogonCommands>') + "</settings></unattend>"
import xml.dom.minidom; xml.dom.minidom.parseString(t); open("cd/autounattend.xml", "w").write(t)
P
# (with a UEFI nobody presses a key in time: Microsoft's own start piece that doesn't ask. After the first part Windows' own line stands first in the room's list, so the CD doesn't start again)
E=efisys.bin; [ -n "$UEFI" ] && E=efisys_noprompt.bin
genisoimage -quiet -V WIN10 -b boot/etfsboot.com -no-emul-boot -boot-load-size 8 -eltorito-alt-boot -e efi/microsoft/boot/$E -no-emul-boot -iso-level 3 -udf -J -joliet-long -D -N -relaxed-filenames -allow-limited-size -o whole.iso cd 2>&1 | tail -3
rm -rf cd; truncate -s %32768 whole.iso; rm -f win10.iso*; split -b 2G -d -a 1 whole.iso piece; [ -n "$WHOLE" ] || rm whole.iso; n=1; for p in piece*; do if [ $n = 1 ]; then mv $p win10.iso; else mv $p win10.iso.$n; fi; n=$((n+1)); done; ls -l
