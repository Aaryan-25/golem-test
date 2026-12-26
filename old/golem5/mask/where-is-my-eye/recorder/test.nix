# GitHub's test of the recorder and its cleaner: a pretend laptop where a few things happen; are they in the record?
{ pkgs }:
pkgs.testers.runNixOSTest {
  name = "where-is-my-eye-recorder";
  nodes.golem = { lib, pkgs, ... }: {
    imports = [ ../../simple-trick/nixos/parts/network.nix ../../simple-trick/nixos/parts/eye.nix ];
    virtualisation = { memorySize = 3000; cores = 2; diskSize = 4000; };
    boot.kernelPackages = pkgs.linuxPackages_latest;
    golem.eye.record.limitMB = 60;
    users.users.root = { hashedPasswordFile = lib.mkForce null; initialPassword = "Zq7secretZq7"; };
    environment.systemPackages = [ pkgs.python3 pkgs.netcat ];
  };
  testScript = ''
    golem.wait_for_unit("eye-recorder"); golem.sleep(3)
    def seen(what): golem.wait_until_succeeds(f"grep -hE '{what}' /record/asks/*.tsv", timeout=30)
    with subtest("files: who, what, and the full contents"):
        golem.succeed("echo hello-golem > /tmp/note; cat /tmp/note")
        seen("cat\tstarts\tcat /tmp/note"); seen("cat\topens\t/tmp/note\tok"); seen("cat\treads\t/tmp/note\tok\tcontents")
        golem.succeed("grep -r hello-golem /record/contents")
        golem.succeed("head -c 3000000 /dev/urandom > /root/big; cp --reflink=never /root/big /root/copy; python3 -c \"open('/root/out','wb').write(open('/root/big','rb').read())\"")
        golem.wait_until_succeeds("f=$(find /record/contents -name '*-writes-out' | tail -1); cmp $f /root/big", timeout=30)
    with subtest("refused and missing"):
        golem.succeed("install -m 600 /dev/null /root/closed; su -s /bin/sh nobody -c 'cat /root/closed' || true; cat /not/here || true")
        seen("cat\topens\t/root/closed\tREFUSED"); seen("cat\topens\t/not/here\tnot there")
    with subtest("programs talking: internet, and to each other"):
        golem.succeed("(echo over-the-wire | nc -l -N 127.0.0.1 7777 >/dev/null &) ; sleep 1; nc -d 127.0.0.1 7777")
        seen("nc\tcalls\tinternet 127.0.0.1 port 7777"); golem.succeed("grep -r over-the-wire /record/contents")
        golem.succeed("echo through-a-pipe | cat"); seen("pipe:")
    with subtest("a typed password isn't taken along"):
        # (the search word is written in two halves: this test's own command goes through the record too)
        golem.wait_until_tty_matches("1", "login: "); golem.send_chars("root\n"); golem.sleep(3); golem.send_chars("Zq7secretZq7\n")
        golem.wait_until_tty_matches("1", "root@golem"); golem.sleep(2)
        seen("login\treads\t.*hidden: a password question"); golem.fail("grep -r 'Zq7sec'\"\"'retZq7' /record/contents")
    with subtest("eye record"):
        print(golem.succeed("eye record; eye record cat; eye record /root/closed")); golem.succeed("eye record cat | grep -q /tmp/note")
    with subtest("the cleaner: within the limit, the small things stay"):
        golem.succeed("for i in 1 2 3 4 5 6; do head -c 30000000 /dev/zero | tr '\\0' x > /root/much; done"); golem.sleep(10)
        golem.succeed("systemctl start eye-clean"); size = int(golem.succeed("du -sm /record | cut -f1")); print("record:", size, "MB"); assert size <= 65
        golem.succeed("grep -r hello-golem /record/contents")
        print("the recorder's own words:", golem.succeed("journalctl -u eye-recorder -o cat | sort | uniq -c | tail -15"))
    print(golem.succeed("grep -h 'events were lost' /record/asks/*.tsv || echo nothing lost; systemctl show eye-recorder -p CPUUsageNSec -p MemoryCurrent"))
  '';
}
