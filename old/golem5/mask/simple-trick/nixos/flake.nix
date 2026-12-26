# Golem 5's Simple Trick, as a custom NixOS.
#
# The system itself is configuration.nix (your choices) and parts/ (how each part works). This file only says
#   - WHERE the pre-made pieces come from: nixpkgs, NixOS's big shelf of ready-built programs (nothing is compiled)
#   - and the ways to use that one system:
#       golem5            installed on a laptop's disk (Dell or Asus)
#       golem5-live       the same system as a live pendrive (runs in memory, touches nothing on the PC),
#                         carrying golem-install to put golem5 on a disk
#       golem5-switches   a test only: the same system with every switch on, so a mistake in parts/switches.nix
#                         shows up on GitHub instead of on the day you switch one on
#
# Build the pendrive:  nix build ./mask/simple-trick/nixos#live   (the GitHub job does this when you press Run)
{
  description = "Golem 5 - Simple Trick (custom NixOS)";

  # nixos-unstable: the newest NixOS. flake.lock pins the exact version, so the same lock = the same system every
  # time. "nix flake update" moves it forward, only when you choose to.
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  # microvm.nix: makes small virtual PCs out of NixOS configs, for Mantle of Lies (parts/mantle.nix). It uses the same
  # nixpkgs. (Its own second input, spectrum, is only for a kind of virtual PC we don't use, so it's pointed at nixpkgs.)
  inputs.microvm = { url = "github:microvm-nix/microvm.nix"; inputs.nixpkgs.follows = "nixpkgs"; inputs.spectrum.follows = "nixpkgs"; };

  outputs = { self, nixpkgs, microvm }:
    let
      system = "x86_64-linux";
      # One function makes every version: the same configuration.nix, plus any extra parts.
      golem = extra: nixpkgs.lib.nixosSystem { inherit system; specialArgs = { inherit microvm; }; modules = [ ./configuration.nix ] ++ extra; };
      pkgs = nixpkgs.legacyPackages.${system};
      # The installer, holding the finished installed system and Simple Trick's code (parts/installer.nix).
      installer = import ./parts/installer.nix {
        inherit pkgs;
        inherit (nixpkgs) lib;
        system = self.nixosConfigurations.golem5.config.system.build.toplevel;
        source = ../..;                                 # the whole mask/ folder
        rev = self.rev or self.dirtyRev or "unknown";   # which GitHub version this is (update starts from it)
      };
    in {
      nixosConfigurations.golem5 = golem [ ];
      # The pendrive also carries the finished installed system (storeContents) and golem-install, so installing
      # is only copying: offline, nothing compiled.
      # GOLEM_SRC: the folder with the packed code (Where is my eye), made by the GitHub job after the system is built.
      # Only the job sets it (with --impure); without it the pendrive simply carries no code.
      nixosConfigurations.golem5-live = golem [ ./parts/live.nix {
        isoImage.contents = nixpkgs.lib.optional (builtins.getEnv "GOLEM_SRC" != "")
          { source = builtins.path { path = builtins.getEnv "GOLEM_SRC"; name = "golem-src"; }; target = "/golem-src"; };
        isoImage.storeContents = [ self.nixosConfigurations.golem5.config.system.build.toplevel ];
        environment.systemPackages = [ installer ];
      }];
      # mkForce: "this wins over the false in configuration.nix" (two plain different values would be an error).
      nixosConfigurations.golem5-switches = golem [{
        golem.nvidia.enable = nixpkgs.lib.mkForce true;
        golem.vm.enable = nixpkgs.lib.mkForce true;
        golem.vfio.enable = nixpkgs.lib.mkForce true;
        golem.vfio.ids = [ "10de:1f99" ];   # a made-up card id, only so the vfio lines get built
      }];

      # Mantle of Lies switched on, with the rooms of configuration.nix: its code is collected too, and mistakes show up.
      nixosConfigurations.golem5-mantle = golem [{ golem.mantle.enable = nixpkgs.lib.mkForce true; }];

      packages.${system} = {
        # The pendrive image itself (a .iso file that also works on a USB stick).
        live = self.nixosConfigurations.golem5-live.config.system.build.isoImage;
        # The switches test: the whole system with every switch on, built but never used.
        switches = self.nixosConfigurations.golem5-switches.config.system.build.toplevel;
        # Everything Golem 5 can be made of, as one folder of links: the installed system, the pendrive's, and the
        # one with Mantle of Lies on (rooms included). The GitHub job collects the code of all of it. (Not NVIDIA: its code is closed.)
        everything = pkgs.linkFarm "golem5-everything" {
          installed = self.nixosConfigurations.golem5.config.system.build.toplevel;
          pendrive = self.nixosConfigurations.golem5-live.config.system.build.toplevel;
          mantle = self.nixosConfigurations.golem5-mantle.config.system.build.toplevel;
        };
        # GitHub's test of Mantle of Lies: a pretend laptop that runs rooms.
        mantle-test = import ../../mantle-of-lies/test.nix { inherit pkgs microvm; };
        # GitHub's test of Lantern and Needle: a pretend laptop with a screen (its pictures are kept).
        lantern-test = import ../../lantern/test.nix { inherit pkgs microvm; };
        # GitHub's test of the recorder: a pretend laptop where things happen.
        record-test = import ../../where-is-my-eye/recorder/test.nix { inherit pkgs; };
        # Where is my eye's commands on their own (the GitHub job collects all code with them).
        eye = pkgs.callPackage ../../where-is-my-eye/package.nix { };
        # golem-install on its own (the GitHub test runs it onto a pretend disk).
        installer = installer;
      };
    };
}
