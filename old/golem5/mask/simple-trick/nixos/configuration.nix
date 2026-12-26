# Golem 5 - Simple Trick: YOUR CHOICES. This is the one file you change.
#
# How it works: NixOS reads this file, follows the "imports" into parts/, and puts together exactly the system they
# describe, from pre-made pieces (nothing is compiled). Change a line here, rebuild, and the system becomes what the
# file says. The old system stays in the start-up menu, so a bad change is one restart away from undone.
#   Rebuild (installed):  nixos-rebuild switch --flake /path/to/mask/simple-trick/nixos#golem5
#
# What each part does (read them in this order):
#   parts/kernel.nix    the newest kernel, all firmware, drivers for almost every PC
#   parts/disk.nix      btrfs, and the start-up menu
#   parts/network.nix   Wi-Fi, cable, phone tethering
#   parts/carapace.nix  Carapace's report (to golem-reports)
#   parts/eye.nix       Where is my eye: the code of everything, and your changes to it
#   parts/mantle.nix    Mantle of Lies: how the rooms below become virtual PCs
#   parts/desktop.nix   Lantern (the desktop) and Needle (the notepad)
#   parts/switches.nix  what the NVIDIA / KVM-QEMU / vfio switches below do when they're on
#   parts/live.nix      only for the pendrive (flake.nix adds it there, not here)
{ ... }:
{
  imports = [
    ./parts/kernel.nix
    ./parts/disk.nix
    ./parts/network.nix
    ./parts/carapace.nix
    ./parts/eye.nix
    ./parts/mantle.nix
    ./parts/desktop.nix
    ./parts/switches.nix
  ];

  # ---- The switches: all OFF. Change false to true, then rebuild. ---------------------------------------------
  golem.nvidia.enable = false;   # NVIDIA's own driver (the Asus's card), for AI training
  golem.vm.enable = false;       # KVM/QEMU: run other systems as virtual PCs
  golem.vfio.enable = false;     # vfio: hand a whole graphics card to a virtual PC (needs golem.vm too)
  golem.vfio.ids = [ ];          # that card's ids, from `lspci -nn`, e.g. [ "10de:1f99" "10de:10fa" ]

  # ---- Where is my eye: the recorder --------------------------------------------------------------------------
  # Records what every program asks for and gives, with the full contents, in /record (see it with: eye record).
  # Private things go by in there too (messages, keys, your GitHub token), so it stays on the laptop, for root only.
  golem.eye.record.enable = true;
  golem.eye.record.limitMB = 2048;   # when it's fuller, it cleans itself: useless, then big, then old things first
  golem.eye.record.days = 7;         # and nothing older than this is kept

  # ---- Mantle of Lies: the rooms ------------------------------------------------------------------------------
  # Every save is a room: a virtual PC of its own. A room may do nothing except what's written here. Everything that
  # can be written about a room is listed, with what it means, at the top of parts/mantle.nix. Then: `mantle`.
  # The net room (the only door to the internet) is always there beside these.
  golem.mantle.enable = false;   # switches on KVM/QEMU too
  golem.rooms = {
    # Internet only, and throwaway: whatever happens in it is gone when it stops.
    web = { internet = true; keep = false; programs = [ "w3m" "curl" ]; };
    # No internet at all, kept, with one folder shared with the mainframe.
    lab = { memory = 1024; folders = [{ path = "/shared/lab"; write = true; }]; programs = [ "git" "python3" ]; };

    # More kinds, ready to switch on by taking away the #:
    # Another system. Put its image at /rooms/windows/install.iso.
    #windows = { kind = "other"; memory = 4096; processors = 4; disk = 80; internet = true; };
    # Games: Windows with the whole graphics card (needs golem.vfio above). usb: your keyboard and mouse (lsusb).
    #games = { kind = "other"; memory = 8192; processors = 6; disk = 200; internet = true; gpu = true; sound = true; usb = [ ]; };
    # AI training: the whole graphics card, with NVIDIA's driver inside.
    #ai = { memory = 8192; processors = 6; disk = 100; internet = true; gpu = true; programs = [ "python3" "git" ]; };
    # Testing Wi-Fi networks: a USB Wi-Fi stick of its own (its id from lsusb), no other way to the internet.
    #wifi-test = { usb = [ "0bda:8812" ]; config = { networking.networkmanager.enable = true; hardware.enableRedistributableFirmware = true; }; };
  };

  # ---- Root only, text screen ---------------------------------------------------------------------------------
  # No other users exist. It starts as a text screen; `lantern` opens the desktop (Lantern, with Needle in it).
  golem.desktop.enable = true;
  users.users.root.initialPassword = "golem";   # used only the first time: change it with `passwd`
  services.xserver.enable = false;
  networking.hostName = "golem5";

  # ---- India time ---------------------------------------------------------------------------------------------
  time.timeZone = "Asia/Kolkata";

  # ---- Rebuilding from this folder needs these two Nix features on --------------------------------------------
  nix.settings.experimental-features = [ "nix-command" "flakes" ];

  # NixOS's note of which version first set this system up. It only decides some old defaults; leave it as it is.
  system.stateVersion = "25.11";
}
