# The virtual-laptop test: Shadow Lantern starts, FATE opens, the Needle opens, fate.conf has no mistakes.
# Screen pictures of each step are kept (menu.png, fate.png, needle.png).
{ pkgs, version }:
pkgs.testers.runNixOSTest {
  name = "shadow-lantern";
  node.specialArgs = { inherit version; };
  nodes.machine = { ... }: {
    imports = [ ./shadow.nix ];
    virtualisation = { memorySize = 3072; cores = 2; resolution = { x = 1280; y = 800; }; };
  };
  enableOCR = false;
  testScript = ''
    machine.wait_for_x()
    machine.wait_until_succeeds("pgrep -f 'fate.py --daemon'", timeout=180)
    machine.sleep(25)
    machine.screenshot("menu")
    machine.succeed("su - shadow -c 'fate check'")
    machine.send_key("ret")
    machine.sleep(4)
    machine.send_key("e")
    machine.sleep(3)
    machine.screenshot("fate")
    machine.send_key("e")
    machine.sleep(3)
    machine.screenshot("mimic")
    machine.send_key("esc")
    machine.sleep(1)
    machine.send_key("esc")
    machine.sleep(2)
    machine.succeed("su - shadow -c 'DISPLAY=:0 XDG_RUNTIME_DIR=/run/user/$(id -u shadow) fate menu'")
    machine.sleep(3)
    machine.send_key("down")
    machine.sleep(1)
    machine.send_key("ret")
    machine.wait_until_succeeds("pgrep -x lite-xl", timeout=90)
    machine.sleep(8)
    machine.screenshot("needle")
    machine.succeed("su - shadow -c 'needle-crt preset amber'")
    machine.sleep(3)
    machine.send_chars("ls /etc\n")
    machine.sleep(3)
    machine.screenshot("needle-amber")
    machine.succeed("su - shadow -c 'needle-crt preset vintage'")
    machine.sleep(3)
    machine.screenshot("needle-vintage")
    machine.succeed("test -e /home/shadow/.config/shadow/needle/mods/terminal/libterminal.so")
    machine.succeed("test -s /home/shadow/.config/i3/keys")
  '';
}
