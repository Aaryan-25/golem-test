# shilp-veil: the particle scene (see veil.c). Plain C + Xlib.
{ stdenv, libx11 }:
stdenv.mkDerivation {
  pname = "shilp-veil";
  version = "1";
  src = ./.;
  buildInputs = [ libx11 ];
  buildPhase = ''
    $CC -O2 -Wall -Wextra -Werror -o shilp-veil veil.c -lX11 -lm
  '';
  installPhase = ''
    install -Dm755 shilp-veil $out/bin/shilp-veil
  '';
  meta.mainProgram = "shilp-veil";
}
