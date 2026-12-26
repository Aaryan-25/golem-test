# shilp-alert (the red alert, alert.c) and shilp-caps (reads Caps Lock, caps.c).
{ stdenv, pkg-config, libx11, libxft, fontconfig, freetype }:
stdenv.mkDerivation {
  pname = "shilp-alert";
  version = "1";
  src = ./.;
  nativeBuildInputs = [ pkg-config ];
  buildInputs = [ libx11 libxft fontconfig freetype ];
  buildPhase = ''
    $CC -O2 -Wall -Wextra -Werror $(pkg-config --cflags xft) -o shilp-alert-bin alert.c \
      $(pkg-config --libs xft) -lX11 -lm
    $CC -O2 -Wall -Wextra -Werror -o shilp-caps caps.c -lX11
  '';
  installPhase = ''
    install -Dm755 shilp-alert-bin $out/bin/shilp-alert-bin
    install -Dm755 shilp-caps $out/bin/shilp-caps
  '';
}
