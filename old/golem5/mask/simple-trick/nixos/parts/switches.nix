# The switches (set in configuration.nix) and what each one does when it's on. All are off unless you turn them on.
#
# How a switch works: "options" makes the switch exist (its name, and that it starts off); each "mkIf" block below
# only becomes part of the system when its switch is true. Off = those lines simply aren't there.
{ config, lib, pkgs, ... }:
let
  cfg = config.golem;
in
{
  options.golem = {
    nvidia.enable = lib.mkEnableOption "NVIDIA's own driver (the Asus's card), for AI training";
    vm.enable = lib.mkEnableOption "KVM/QEMU: run other systems as virtual PCs";
    vfio.enable = lib.mkEnableOption "vfio GPU passthrough: hand a whole graphics card to a virtual PC";
    vfio.ids = lib.mkOption {
      type = lib.types.listOf lib.types.str;
      default = [ ];
      example = [ "10de:1f99" "10de:10fa" ];
      description = "The card's ids (its graphics part and its sound part), from `lspci -nn`.";
    };
  };

  config = lib.mkMerge [

    # NVIDIA: NVIDIA's own driver, with no graphics on screen. "videoDrivers" only picks which driver loads;
    # the screen stays text-only because X stays off. NVIDIA's driver isn't on NixOS's pre-made shelf, so when
    # this is on, its kernel part is built on your PC (a few minutes, once per kernel).
    (lib.mkIf cfg.nvidia.enable {
      hardware.graphics.enable = true;                    # the userspace side (CUDA and friends find the card through it)
      services.xserver.videoDrivers = [ "nvidia" ];
      hardware.nvidia.open = true;                        # NVIDIA's open kernel part: fits the Asus's GTX 1650 (Turing or newer)
      hardware.nvidia.modesetting.enable = true;          # the driver sets the screen mode itself
      hardware.nvidia.package = config.boot.kernelPackages.nvidiaPackages.stable;   # matched to the kernel in kernel.nix
    })

    # KVM/QEMU: KVM is the processor's own support for virtual PCs (Intel's or AMD's part, whichever this PC has);
    # QEMU is the program that runs them. pciutils gives `lspci`, to find a card's ids for vfio.
    (lib.mkIf cfg.vm.enable {
      boot.kernelModules = [ "kvm-intel" "kvm-amd" ];
      environment.systemPackages = [ pkgs.qemu_kvm pkgs.pciutils ];
    })

    # vfio: at start-up, before any graphics driver can take it, the card with these ids is given to vfio-pci.
    # vfio holds it untouched, so QEMU can hand the whole card to a virtual PC.
    (lib.mkIf cfg.vfio.enable {
      # Checks that stop the rebuild with a plain message, instead of a system that starts but can't pass the card.
      assertions = [
        { assertion = cfg.vm.enable; message = "golem.vfio needs golem.vm (QEMU) switched on too."; }
        { assertion = cfg.vfio.ids != [ ]; message = "golem.vfio.ids is empty: put the card's ids in (lspci -nn)."; }
      ];
      # IOMMU: the walls between devices that passthrough needs. Intel's is off unless asked for; AMD's is on
      # already, and on an AMD PC the intel_ word is simply ignored. iommu=pt: devices the PC keeps run at full speed.
      boot.kernelParams = [ "intel_iommu=on" "iommu=pt" ];
      # vfio's parts load first thing (in the start-up image), so they claim the card before anything else.
      boot.initrd.kernelModules = [ "vfio_pci" "vfio" "vfio_iommu_type1" ];
      # Tell vfio-pci which card is its, and make the NVIDIA and nouveau drivers wait until vfio has claimed it.
      boot.extraModprobeConfig = ''
        options vfio-pci ids=${lib.concatStringsSep "," cfg.vfio.ids}
        softdep nvidia pre: vfio-pci
        softdep nouveau pre: vfio-pci
      '';
    })
  ];
}
