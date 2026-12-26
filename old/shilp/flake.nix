# Shilp — the whole system recipe. One file tree = one complete PC.
{
  description = "Shilp: a truthful, keyboard-driven, default-deny NixOS";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs = { self, nixpkgs, ... }:
    let
      system = "x86_64-linux";

      # Shilp on a pendrive. The laptop SSD target is added later.
      pendrive = nixpkgs.lib.nixosSystem {
        inherit system;
        modules = [
          ./hosts/pendrive/default.nix
          ./modules/base.nix
          ./modules/security.nix
          ./modules/zones.nix
          ./modules/desktop.nix
          ./modules/keys.nix
          ./modules/look.nix
          ./modules/lock.nix
          ./modules/truth.nix
          ./modules/windows.nix
          ./modules/mode.nix
          ./modules/update.nix
          ./modules/power.nix
          ./modules/alerts.nix
          ./modules/panel.nix
        ];
      };

      # The offline installer image, with the finished pendrive system inside.
      installer = nixpkgs.lib.nixosSystem {
        inherit system;
        specialArgs = {
          shilpSystem = pendrive.config.system.build.toplevel;
          recipe = self.outPath;
        };
        modules = [ ./installer/default.nix ];
      };
    in {
      nixosConfigurations = { inherit pendrive installer; };

      packages.${system} = {
        system = pendrive.config.system.build.toplevel;
        installer-iso = installer.config.system.build.isoImage;
        default = self.packages.${system}.system;
      };
    };
}
