# shilp-control: the graphical Control Panel (panel.c). Plain C + Xlib + Xft.
{ stdenv, pkg-config, libx11, libxft, fontconfig, freetype }:
stdenv.mkDerivation {
  pname = "shilp-control";
  version = "1";
  src = ./.;
  nativeBuildInputs = [ pkg-config ];
  buildInputs = [ libx11 libxft fontconfig freetype ];
  buildPhase = ''
    $CC -O2 -Wall -Wextra -Werror $(pkg-config --cflags xft) -o shilp-control panel.c \
      $(pkg-config --libs xft) -lX11 -lm
  '';
  installPhase = ''
    install -Dm755 shilp-control $out/bin/shilp-control
  '';
  meta.mainProgram = "shilp-control";
}
