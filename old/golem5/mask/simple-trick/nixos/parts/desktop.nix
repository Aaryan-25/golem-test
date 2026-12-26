# Lantern (the desktop and its sand menu) and Needle (the notepad) on Golem 5. The start stays a text screen; type
#   lantern    the desktop: ROOMS shows Mantle of Lies, NEEDLE opens Needle. Super+Return: a terminal. LOG OUT leaves it.
# Their code is ../../../lantern and ../../../needle (copied from Golem4), with the code by others they share (Lua, stb)
# in ../../../outside. Change something there, rebuild, and it's in.
{ config, lib, pkgs, ... }:
let
  # Both build from the same three folders beside each other, because each looks for ../outside/code.
  code = lib.fileset.toSource {
    root = ../../..;
    fileset = lib.fileset.unions [ ../../../lantern ../../../needle ../../../outside ];
  };
  needle = pkgs.stdenv.mkDerivation {
    name = "needle";
    src = code;
    # Needle looks for its letters in fonts/needle.ttf first (NixOS has no usual place for fonts).
    preBuild = "cd needle; mkdir -p fonts; cp ${pkgs.dejavu_fonts}/share/fonts/truetype/DejaVuSansMono.ttf fonts/needle.ttf";
    nativeBuildInputs = [ pkgs.pkg-config pkgs.makeWrapper ];
    buildInputs = [ pkgs.sdl3 pkgs.libGL pkgs.harfbuzz ];
    makeFlags = [ "PREFIX=$(out)" ];
    # The eye extension stands in for map (that one asks the older Mask, on Guix); both use the same keys.
    postInstall = ''
      rm -r $out/share/needle/extensions/map
      # bubblewrap: the wall Needle puts around extensions that are programs. python3: runs the ones written in Python.
      wrapProgram $out/bin/needle --prefix LD_LIBRARY_PATH : ${lib.makeLibraryPath [ pkgs.libGL ]} \
        --prefix PATH : ${lib.makeBinPath [ pkgs.bubblewrap pkgs.python3 ]}
    '';
    # Needle's own test of the eye extension (no window needed).
    doCheck = true;
    checkPhase = "NEEDLE_CONFIG=$(mktemp -d) ./needle --test tests/eye.lua";
  };
  lantern = pkgs.stdenv.mkDerivation {
    name = "lantern";
    src = code;
    preBuild = "cd lantern";
    nativeBuildInputs = [ pkgs.pkg-config pkgs.wayland-scanner pkgs.makeWrapper ];
    buildInputs = with pkgs; [ sdl3 libGL wlroots_0_19 wayland wayland-protocols libxkbcommon libinput pixman libdrm udev ];
    makeFlags = [ "PREFIX=$(out)" ];
    postInstall = ''
      for p in lantern lantern-menu; do
        # NixOS has no usual place for fonts, so Lantern is told: Caladea (its carved look comes from it), DejaVu for the rest.
        wrapProgram $out/bin/$p --set-default LANTERN_FONT ${pkgs.caladea}/share/fonts/truetype/Caladea-Bold.ttf \
          --set-default LANTERN_FALLBACK_FONT ${pkgs.dejavu_fonts}/share/fonts/truetype/DejaVuSans.ttf \
          --set-default LANTERN_INFO $out/share/lantern-menu/info --prefix LD_LIBRARY_PATH : ${lib.makeLibraryPath [ pkgs.libGL ]} --prefix PATH : $out/bin:${lib.makeBinPath [ pkgs.foot pkgs.brightnessctl ]}
      done
    '';
  };
in
{
  options.golem.desktop.enable = lib.mkOption { type = lib.types.bool; default = true; description = "Lantern and Needle (type: lantern)."; };

  config = lib.mkIf config.golem.desktop.enable {
    environment.systemPackages = [ lantern needle pkgs.foot ];
    hardware.graphics.enable = true;              # Mesa: the graphics chip's drivers
    fonts.fontconfig.enable = true;               # foot (the terminal) finds its letters through this
    fonts.packages = [ pkgs.dejavu_fonts ];
    # Lantern's settings, put there once; from then on the file is yours (Lantern changes it too).
    systemd.tmpfiles.rules = [
      "d /root/.config 0755 root root -" "d /root/.config/shadow 0755 root root -"
      # Needle's two browsers build themselves or need a program that isn't here: off until you want them (Ctrl+Shift+X).
      "d /root/.config/needle 0755 root root -"
      "C /root/.config/needle/extensions-off.txt 0644 root root - ${pkgs.writeText "extensions-off" "litehtml\nnetsurf\n"}"
      "C /root/.config/shadow/lantern.conf 0644 root root - ${lantern}/share/lantern-menu/configs/golem5.conf"
    ];
  };
}
