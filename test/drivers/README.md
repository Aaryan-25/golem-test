# HARDWARE's test tools

Made quickly, for the chat that builds the drivers. They expect to work in `/tmp/x` and `/tmp/t`:

    mkdir -p /tmp/x /tmp/t; cp -r dell ecs.py dell.py touch.py /tmp/x/; cp tongue.asl /tmp/x/t.asl; (cd /tmp/x; iasl -p t t.asl)
    cp pc_look.py /tmp/t/look.py; cp pc_tables.py /tmp/t/look6.py; cp commands.py /tmp/t/look8.py; cp sound.py /tmp/t/look3.py; cp hear.py /tmp/t/

Needs: clang lld mtools dosfstools fdisk qemu-system-x86 ovmf acpica-tools. In pc_look.py the folder of golem6 is written at the top.

- `builds.py`: does Golem's own compiler take all of golem.c?     `copy.py`: copy, fill, same_bytes with every length and overlap
- `dell.py`: the battery driver, on the Dell's own tables (`dell/`, from its report of 23 Dec 21:09) with a pretend helper chip (its numbers: `ecs.py`)
- `touch.py`: the touchpad driver, on the same tables, with a pretend line and touchpad (it reads /tmp/x/dell.py)
- `CMDS="battery;disk" python3 look8.py` in /tmp/t: a pretend PC runs these commands. SELF=1: Golem builds itself first. DISK=1: with a pretend Windows disk (/tmp/t/hd.img)
- `CODEC=hda-output python3 look3.py; python3 hear.py`: plays sounds, and measures what was recorded
- `blue_mock.py`: Bluetooth, against a pretend chip that holds the maker's real files and compares every order (needs only gcc; works in /tmp/blu/mock)
