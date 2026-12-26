# Shadow Lantern: a tiny NixOS. FATE (the game menu and its settings), the Needle (a notepad that mods turn
# into anything, a terminal to start with), and an installer that works offline. docs/ explains everything.
{
  description = "Shadow Lantern";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs = { self, nixpkgs, ... }:
    let
      system = "x86_64-linux";
      version = self.shortRev or self.dirtyShortRev or "dev";
      pkgs = nixpkgs.legacyPackages.${system};
      common = [ ./nix/shadow.nix ];
      # Shadow Lantern on a laptop's own disk. The pendrive carries it whole, so installing needs no internet.
      disk = nixpkgs.lib.nixosSystem {
        inherit system;
        specialArgs = { inherit version; diskSystem = null; };
        modules = common ++ [ ./nix/disk.nix ];
      };
      # The pendrive: Shadow Lantern running from it, with INSTALL in the menu.
      live = nixpkgs.lib.nixosSystem {
        inherit system;
        specialArgs = { inherit version; diskSystem = disk.config.system.build.toplevel; };
        modules = common ++ [ ./nix/live.nix ];
      };
    in {
      nixosConfigurations = { shadow-lantern = disk; shadow-lantern-live = live; };
      packages.${system} = {
        iso = live.config.system.build.isoImage;
        system = disk.config.system.build.toplevel;
        default = self.packages.${system}.iso;
      };
      checks.${system} = {
        vm = import ./nix/test.nix { inherit pkgs version; };
        fate-conf = pkgs.runCommand "fate-conf-check" { } ''
          cd ${./fate} && ${pkgs.python3}/bin/python3 -c "import fateconf as f, sys; c=f.load('fate.conf'); print(f.report(c)); sys.exit(1 if c.errors else 0)" > $out
        '';
      };
    };
}
