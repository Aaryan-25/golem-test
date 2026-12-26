# Puts eye and collect into one Nix package, each told where its tools are.
{ lib, runCommand, makeWrapper, bash, nix, coreutils, findutils, gawk, gnugrep, gnused, gnutar, gzip, bzip2, xz, zstd, lzip
, unzip, patch, git, curl, jq, systemd }:
runCommand "where-is-my-eye" { nativeBuildInputs = [ makeWrapper ]; buildInputs = [ bash ]; } ''
  mkdir -p $out/bin $out/eye
  cp ${./eye} $out/eye/eye; cp ${./collect} $out/eye/collect; cp ${./attrs.nix} $out/eye/attrs.nix
  chmod +x $out/eye/eye $out/eye/collect; patchShebangs $out/eye
  for p in eye collect; do
    makeWrapper $out/eye/$p $out/bin/$p --prefix PATH : ${lib.makeBinPath [ nix coreutils findutils gawk gnugrep gnused
      gnutar gzip bzip2 xz zstd lzip unzip patch git curl jq systemd ]}:$out/bin
  done
''
