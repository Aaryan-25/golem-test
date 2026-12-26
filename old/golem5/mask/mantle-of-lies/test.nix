# GitHub's test of Mantle of Lies: a pretend laptop ("golem") that runs rooms, and a pretend internet ("outside").
# The rooms are virtual PCs inside a virtual PC; "-cpu host" passes the processor's help on to them. (Without it a room is
# so slow that its own start-up steps time out.) GitHub's computers are virtual PCs themselves, and on its AMD ones a
# room, three deep, freezes at its very first step: the job asks for an Intel one, and ready() below notices a freeze.
{ pkgs, microvm }:
pkgs.testers.runNixOSTest {
  name = "mantle-of-lies";
  node.specialArgs = { inherit microvm; };
  globalTimeout = 6000;
  nodes.outside = { services.nginx = { enable = true; virtualHosts.default.locations."/".return = "200 'hello from outside'"; }; networking.firewall.allowedTCPPorts = [ 80 ]; };
  nodes.golem = { pkgs, ... }: {
    imports = map (p: ../simple-trick/nixos/parts + "/${p}.nix") [ "network" "switches" "mantle" ];
    virtualisation = { memorySize = 5000; cores = 4; emptyDiskImages = [ 8192 ]; qemu.options = [ "-cpu host" ]; fileSystems."/rooms" = { device = "/dev/vdb"; fsType = "btrfs"; autoFormat = true; }; };
    environment.systemPackages = [ pkgs.tcpdump ];
    golem.mantle = { enable = true; mainframeKeeps = 300; };
    golem.rooms = {
      web = { internet = true; keep = false; memory = 700; disk = 1; programs = [ "curl" ]; };
      lab = { memory = 700; disk = 1; folders = [ { path = "/shared/lab"; write = true; } { path = "/shared/look"; } ]; };
      pc = { kind = "other"; memory = 512; disk = 1; internet = true; };
      huge = { memory = 100000; disk = 1; };
    };
    # A door on the mainframe that rooms must not be able to open.
    systemd.services.secret = { wantedBy = [ "multi-user.target" ]; script = "cd /etc && ${pkgs.python3}/bin/python3 -m http.server 8000"; };
  };
  testScript = ''
    import time
    start_all()
    outside.wait_for_unit("nginx")
    golem.wait_for_unit("multi-user.target")
    def ready(room, limit):
        # Frozen = it answers nobody, and its own system never said hello on its screen.
        end = time.monotonic() + limit
        while time.monotonic() < end:
            if golem.execute(f"timeout 150 mantle enter {room} true", timeout=300)[0] == 0: return
            if golem.execute(f"journalctl -u room-{room} -o cat -I | grep -q 'Welcome to NixOS'")[0] != 0:
                print(f"ROOM {room} FROZE while starting: again"); golem.execute(f"systemctl kill -s KILL room-{room}; sleep 2; systemctl restart room-{room}", timeout=200)
        why = golem.execute(f"timeout 60 ssh -v -o ProxyCommand='$(. /etc/mantle/{room}; echo $SSH_PROXY) vsock/$(. /etc/mantle/{room}; echo $CID) 22' -o ProxyUseFdpass=yes -o StrictHostKeyChecking=no root@{room} true 2>&1 | tail -15")[1]
        raise Exception(why + golem.succeed(f"ls -l /dev/vhost-vsock /dev/kvm; journalctl -u room-{room} -o cat | grep -v BIOS-e820 | tail -60"))
    inside = lambda room, cmd: golem.succeed(f"mantle enter {room} '{cmd}'")
    def run(room, save=""):
        golem.succeed(f"mantle run {room} {save}")
        ready(room, 900)
    ip = "192.168.1.2"   # outside

    with subtest("the net room is up, with walls around it"):
        ready("net", 1200); golem.wait_until_succeeds("mantle enter net systemctl is-active record dnsmasq", timeout=600)
        print(golem.succeed("mantle"))
        try:
            golem.wait_until_succeeds("mantle enter net 'ip -br a show rooms0; ip -br a show uplink0' | tee /dev/stderr | grep -c 10. | grep 2", timeout=60)
        except Exception:
            print("NETROOM", golem.execute("mantle enter net 'ls -l /sys/class/net /sys/bus/virtio/devices/*/driver; lspci -nnk; ip a; dmesg | tail -60; journalctl -b --no-pager -o short-monotonic | grep -v dnsmasq | grep -i -e udev -e virtio -e modul -e eth -e net | tail -80' 2>&1", timeout=600)[1])
            raise
    with subtest("web: internet through the net room, nothing else"):
        run("web")
        try:
            golem.wait_until_succeeds(f"mantle enter web curl -sSm 60 http://{ip}/ | grep 'hello from outside'", timeout=300)
        except Exception:      # then say what every piece of the road looks like
            look = "ip -br a; ip r; ip -s l; "
            print("WEB", golem.execute(f"mantle enter web '{look} networkctl --no-pager; journalctl -u systemd-networkd -n 25 --no-pager -o cat; curl -vm 20 http://{ip}/' 2>&1", timeout=300)[1])
            print("NET", golem.execute(f"mantle enter net '{look} grep virtio /proc/modules; ls /sys/bus/virtio/devices/*/driver -d; journalctl -b --no-pager -o cat | grep -i -e udev -e virtio -e rooms0 -e uplink0 -e modul | tail -40; journalctl -u dnsmasq -n 20 --no-pager -o cat; curl -vm 20 http://{ip}/' 2>&1", timeout=300)[1])
            print("MAINFRAME", golem.execute(f"{look} bridge -d link; nft list ruleset; curl -m 20 http://{ip}/ 2>&1")[1])
            raise
        golem.succeed("curl -sm 5 http://10.5.0.2:8000/ >/dev/null")                       # the mainframe can
        golem.fail("mantle enter web curl -sm 30 http://10.5.0.2:8000/")                   # the room can't
        print(golem.succeed("sleep 3; ls -la /rooms/net/.record; mantle enter net 'ls -la /record; systemctl status record | tail -8'"))
        golem.succeed("grep -a 'hello from outside' /rooms/net/.record/net*")               # and it's all in the record
    with subtest("web is throwaway"):
        inside("web", "touch /root/mine; sync")
        golem.succeed("mantle stop web"); run("web")
        golem.fail("mantle enter web ls /root/mine")
    with subtest("lab: one room at a time, no internet, shared folders, its own programs only"):
        run("lab")
        golem.fail("systemctl is-active room-web"); golem.succeed("systemctl is-active room-net")
        assert inside("lab", "ls /sys/class/net").split() == ["lo"]
        golem.succeed("echo hi > /shared/lab/from-mainframe; echo hi > /shared/look/x")
        inside("lab", "cat /shared/lab/from-mainframe; echo hi > /shared/lab/from-lab"); golem.succeed("cat /shared/lab/from-lab")
        golem.fail("mantle enter lab 'echo no > /shared/look/x'")
        store = golem.succeed("basename $(readlink -f /run/current-system)").strip()
        golem.fail(f"mantle enter lab ls /nix/store/{store}")
    with subtest("saves: kept, copied, separate, deleted"):
        inside("lab", "echo one > /root/note; sync")
        golem.fail("mantle copy lab main second")                                          # not while it runs
        golem.succeed("mantle stop lab"); golem.succeed("mantle copy lab main second")
        run("lab", "second"); assert "one" in inside("lab", "cat /root/note"); inside("lab", "echo two > /root/note; sync")
        run("lab", "main"); assert "one" in inside("lab", "cat /root/note")
        golem.succeed("btrfs subvolume show /rooms/lab/second"); print(golem.succeed("mantle saves lab"))
        golem.succeed("echo yes | mantle delete lab second"); golem.fail("ls /rooms/lab/second")
    with subtest("another system's PC starts, and the mainframe's limits hold"):
        golem.succeed("mantle run pc"); golem.sleep(20)
        golem.succeed("systemctl is-active room-pc", "test -S /rooms/pc/main/screen.sock", "test -s /rooms/pc/main/uefi.fd")
        golem.succeed("mantle stop pc")
        print(golem.fail("mantle run huge 2>&1"))
    print(golem.succeed("journalctl -u room-net -o cat | tail -5; systemd-analyze security room-lab --no-pager | tail -1"))
  '';
}
