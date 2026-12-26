# attrs.nix: finds each program's place in NixOS's big shelf (nixpkgs), its home page, and whether it's closed.
# collect asks (one line per folder: /nix/store/... TAB name); the answer is one line per folder:
#   folder TAB place TAB open|closed TAB home page        (place is "-" when it isn't found)
# The place is what `eye build` changes: "less" means pkgs.less.
#
# How: Nix doesn't write down where on the shelf a program stood. So the likely places for its name are tried, and one
# counts only if it gives exactly the same /nix/store folder.
{ flake, ask }:
let
  system = (builtins.getFlake flake).nixosConfigurations.golem5;
  inherit (system) pkgs;
  inherit (pkgs) lib;
  lines = lib.filter (l: l != "") (lib.splitString "\n" (builtins.readFile ask));

  # The likely places for a name, best first: as it is, with _ or nothing instead of -, with a capital per word,
  # its "Minimal" sibling, and the shelves for kernel parts, Python and Perl.
  places = n:
    let
      low = lib.toLower n;
      under = lib.replaceStrings [ "-" "." ] [ "_" "_" ] n;
      none = lib.replaceStrings [ "-" ] [ "" ] low;
      words = lib.splitString "-" n;
      big = w: lib.toUpper (lib.substring 0 1 w) + lib.substring 1 (-1) w;
      camel = lib.head words + lib.concatStrings (map big (lib.tail words));
      short = lib.removeSuffix "-minimal" n;
    in map (lib.splitString ".") (lib.unique (
      (if n == "linux" then [ "linux_latest" ] else [ ])
      ++ [ n low under none camel (short + "Minimal") (none + "3") (none + "2") (none + "_1") ("lib" + n) (lib.removePrefix "lib" n)
           (n + "Interactive") "linuxPackages_latest.${n}" "python3Packages.${lib.removePrefix "python3-" n}"
           "perlPackages.${lib.replaceStrings [ "-" ] [ "" ] n}" "stdenv.cc.cc" "stdenv.cc.libc" ]));

  # Everything a place on the shelf gives (its folders), or nothing if the place doesn't exist or doesn't work.
  safe = value: other: let r = builtins.tryEval (builtins.deepSeq value value); in if r.success then r.value else other;
  folders = p: safe (
    let x = lib.attrByPath p null pkgs;
    in if lib.isDerivation x then map (o: builtins.unsafeDiscardStringContext x.${o}.outPath) x.outputs else [ ]) [ ];

  answer = line:
    let
      w = lib.splitString "\t" line;
      folder = lib.elemAt w 0;
      name = lib.elemAt w 1;
      place = lib.findFirst (p: lib.elem folder (folders p)) null (places name);
      meta = (lib.attrByPath place { } pkgs).meta or { };
      # Closed: its licence doesn't give the code, or it's only ready-made machine code. Without a place, by its name.
      closed =
        if place == null then builtins.match ".*(firmware|microcode|nvidia-x11).*" name != null
        else safe ((meta.unfree or false) || lib.any (t: !(t.isSource or true)) (meta.sourceProvenance or [ ])) false;
      home = if place == null then "-" else safe (let h = meta.homepage or "-"; in if lib.isList h then lib.head h else h) "-";
    in "${folder}\t${if place == null then "-" else lib.concatStringsSep "." place}\t${if closed then "closed" else "open"}\t${home}\n";
in
lib.concatStrings (map answer lines)
