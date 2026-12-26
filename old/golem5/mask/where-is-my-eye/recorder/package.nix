# Builds the recorder: the watcher (for the kernel's little machine, by clang) inside one ordinary program (by gcc).
{ lib, stdenv, libbpf, elfutils, zlib, bpftools, llvmPackages, linuxHeaders, makeWrapper, coreutils, findutils, gawk, util-linux }:
stdenv.mkDerivation {
  name = "eye-recorder";
  src = lib.cleanSource ./.;
  nativeBuildInputs = [ bpftools makeWrapper ];
  buildInputs = [ libbpf elfutils zlib ];
  # The bare clang: NixOS's usual one adds safety flags the kernel's machine doesn't know.
  env = { BPF_CLANG = "${llvmPackages.clang-unwrapped}/bin/clang"; BPF_CFLAGS = "-I${linuxHeaders}/include -I${lib.getDev libbpf}/include"; };
  installPhase = ''
    install -Dm755 recorder $out/bin/recorder
    install -Dm755 clean $out/bin/record-clean; patchShebangs $out/bin
    wrapProgram $out/bin/record-clean --prefix PATH : ${lib.makeBinPath [ coreutils findutils gawk util-linux ]}
  '';
}
