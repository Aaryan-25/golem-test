# Default = deny for USB devices.
# Devices present at boot (keyboard, the pendrive itself) keep working.
# Anything plugged in later is BLOCKED until you allow it with `shilp-usb`,
# and that permission is forgotten when the device is unplugged.
{ pkgs, ... }:
let s = import ../settings.nix;
in {
  services.usbguard = {
    enable = true;
    presentDevicePolicy = "allow";
    presentControllerPolicy = "allow";
    insertedDevicePolicy = "apply-policy";
    implicitPolicyTarget = "block";
    rules = "";                     # no permanent allow-list
    IPCAllowedUsers = [ "root" s.user ];
  };

  environment.systemPackages = [
    (pkgs.writeShellApplication {
      name = "shilp-usb";
      runtimeInputs = with pkgs; [ usbguard gnugrep coreutils util-linux ];
      text = ''
        # Show blocked USB devices; allow one for this plug-in only.
        list=$(usbguard list-devices --blocked || true)
        if [ -z "$list" ]; then
          printf 'No blocked USB devices.\n' | shilp-menu -p "USB:"
          exit 0
        fi
        pick=$(printf '%s\n' "$list" | shilp-menu -i -l 10 -p "Blocked USB - pick one:") || exit 0
        id=''${pick%%:*}
        if [ "$(printf 'no\nyes\n' | shilp-menu -p "Allow this device (until unplugged)?")" = yes ]; then
          usbguard allow-device "$id"
          logger -t zone "USB ALLOWED (temporary): $pick"
        else
          logger -t zone "USB kept blocked: $pick"
        fi
      '';
    })
  ];
}
