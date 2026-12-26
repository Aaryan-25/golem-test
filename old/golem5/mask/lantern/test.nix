# GitHub's test of Lantern and Needle on Golem 5: a pretend laptop with a screen. Do they start, and what do they look like?
{ pkgs, microvm }:
pkgs.testers.runNixOSTest {
  name = "lantern-and-needle";
  node.specialArgs = { inherit microvm; };
  nodes.golem = { ... }: {
    imports = map (p: ../simple-trick/nixos/parts + "/${p}.nix") [ "network" "switches" "mantle" "eye" "desktop" ];
    virtualisation = { memorySize = 3000; cores = 4; qemu.options = [ "-vga none -device virtio-gpu-pci" ]; };
    golem.eye.record.enable = false;
    services.getty.autologinUser = "root";
  };
  testScript = ''
    golem.wait_for_unit("getty@tty1"); golem.wait_until_tty_matches("1", "root@golem")
    golem.send_chars("lantern > /tmp/lantern.log 2>&1\n")
    golem.wait_until_succeeds("pgrep -x lantern-menu || pgrep -f bin/.lantern-menu-wrapped", timeout=60); golem.sleep(15)
    golem.screenshot("1-lantern"); print(golem.succeed("tail -20 /tmp/lantern.log"))
    golem.send_key("meta_l-r"); golem.sleep(6); golem.screenshot("2-rooms")
    golem.send_key("meta_l-n"); golem.wait_until_succeeds("pgrep -f needle", timeout=30); golem.sleep(8); golem.screenshot("3-needle")
    golem.send_key("ctrl-alt-e"); golem.sleep(1); golem.send_chars("less\n"); golem.sleep(25); golem.screenshot("4-eye")
    golem.succeed("pgrep -f bin/.lantern-wrapped || pgrep -x lantern")
  '';
}
