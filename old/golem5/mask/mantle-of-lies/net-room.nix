# The inside of the net room: the small helper room that is the only door to the internet.
# It has two or three network cards:
#   rooms0    the cable to the other rooms and the mainframe. It gives rooms their address (DHCP) and answers names (DNS)
#   uplink0   the way out through the mainframe, used only while it has no Wi-Fi card of its own
#   the Wi-Fi card itself, when this PC can hand it over (NetworkManager runs it, as on the mainframe)
# Everything a room sends goes through here, and is recorded here: /record (on the mainframe: /rooms/net/.record).
{ lib, pkgs, ... }:
let
  # Wi-Fi cards need their maker's firmware. Only the Wi-Fi ones: all firmware would make this small room huge.
  wifiFirmware = pkgs.runCommand "wifi-firmware" { } ''
    cd ${pkgs.linux-firmware}/lib/firmware; mkdir -p $out/lib/firmware
    for f in iwlwifi-* intel/iwlwifi rtw88 rtw89 rtlwifi mediatek ath10k ath11k ath9k_htc brcm regulatory.db*; do
      [ -e "$f" ] || continue; mkdir -p "$out/lib/firmware/$(dirname "$f")"; cp -rP "$f" "$out/lib/firmware/$f"
    done
    chmod -R u+w $out
    # Links to files that weren't copied would only confuse the kernel.
    find $out -xtype l -delete
  '';
in
{
  hardware.firmware = [ wifiFirmware ];
  systemd.network.links = {
    "10-rooms" = { matchConfig.PermanentMACAddress = "02:60:1e:00:00:03"; linkConfig.Name = "rooms0"; };
    "10-uplink" = { matchConfig.PermanentMACAddress = "02:60:1e:00:01:03"; linkConfig.Name = "uplink0"; };
  };
  systemd.network.networks = {
    "10-rooms" = { matchConfig.Name = "rooms0"; address = [ "10.5.0.1/24" ]; networkConfig.ConfigureWithoutCarrier = true; };
    # A high number = a road used only when there's no better one (Wi-Fi's is 600).
    "10-uplink" = { matchConfig.Name = "uplink0"; address = [ "10.6.0.2/24" ]; routes = [{ Gateway = "10.6.0.1"; Metric = 2000; }]; };
  };
  networking.networkmanager = { enable = true; unmanaged = [ "interface-name:rooms0" "interface-name:uplink0" ]; };
  networking.useDHCP = false;

  # The mainframe's known Wi-Fi networks (room up puts them in /wifi).
  systemd.services.known-wifi = {
    wantedBy = [ "NetworkManager.service" ];
    before = [ "NetworkManager.service" ];
    serviceConfig.Type = "oneshot";
    script = ''
      mkdir -p /etc/NetworkManager/system-connections
      for f in /wifi/*; do [ ! -f "$f" ] || install -m 600 "$f" /etc/NetworkManager/system-connections/; done
    '';
  };

  # Addresses and names for the rooms. Names are asked from the network we're on, and from two public ones.
  services.dnsmasq = {
    enable = true;
    settings = {
      interface = "rooms0";
      bind-dynamic = true;
      log-queries = true;
      dhcp-range = "10.5.0.50,10.5.0.150,12h";
      dhcp-option = [ "option:router,10.5.0.1" "option:dns-server,10.5.0.1" ];
      server = [ "1.1.1.1" "9.9.9.9" ];
    };
  };

  # The door: rooms may go out, nothing may come in, and rooms can't reach each other through here.
  boot.kernel.sysctl."net.ipv4.ip_forward" = 1;
  networking.firewall.interfaces.rooms0 = { allowedUDPPorts = [ 53 67 ]; allowedTCPPorts = [ 53 ]; };
  networking.nftables.enable = true;
  networking.nftables.tables.door = {
    family = "inet";
    content = ''
      chain through { type filter hook forward priority 0; policy drop;
        ct state established,related accept
        iifname "rooms0" oifname != "rooms0" accept
      }
      chain out { type nat hook postrouting priority 100; oifname != "rooms0" masquerade; }
    '';
  };

  # The record: every packet that passes, whole, in 20 files of 50 MB; the oldest is written over (1 GB at most).
  systemd.services.record = {
    wantedBy = [ "multi-user.target" ];
    # Only once its network card is there.
    after = [ "sys-subsystem-net-devices-rooms0.device" ];
    bindsTo = [ "sys-subsystem-net-devices-rooms0.device" ];
    serviceConfig = {
      ExecStart = "${pkgs.tcpdump}/bin/tcpdump -i rooms0 -n -U -Z root -C 50 -W 20 -w /record/net";
      Restart = "always";
      RestartSec = 3;
    };
  };
}
