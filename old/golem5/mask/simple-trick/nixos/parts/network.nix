# The network: Wi-Fi, cable and phone tethering, all handled by one program, NetworkManager.
#   Wi-Fi            nmtui (a simple text menu), or: nmcli device wifi connect NAME password PASS
#   cable            plug it in: it connects by itself
#   phone tethering  plug the phone in by USB and turn on "USB tethering" on the phone. The phone shows up as one more
#                    cable connection. Android needs nothing else; iPhones also need usbmuxd (the piece that talks to them).
{ ... }:
{
  networking.networkmanager.enable = true;
  services.usbmuxd.enable = true;
}
