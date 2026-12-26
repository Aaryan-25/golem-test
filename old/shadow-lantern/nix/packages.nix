# The parts made from this repo: FATE, the Needle, the helper commands and the Golem Runes letters.
{ pkgs, version }:
rec {
  # Golem Runes: Cambria's letter shapes (through Caladea, its free twin), carved as stone. From the old Golem.
  runes = pkgs.runCommand "golem-runes" {
    nativeBuildInputs = [ (pkgs.python3.withPackages (p: [ p.fonttools p.pillow p.numpy ])) pkgs.potrace ];
  } ''
    mkdir -p $out/share/fonts/truetype
    python3 ${../fate/runes.py} ${pkgs.caladea}/share/fonts/truetype/Caladea-Bold.ttf $out/share/fonts/truetype/GolemRunes.ttf
  '';

  py = pkgs.python3.withPackages (p: [ p.moderngl p.glfw p.numpy p.pillow p.xlib ]);

  fate = pkgs.runCommand "fate-${version}" { nativeBuildInputs = [ pkgs.python3 ]; } ''
    mkdir -p $out/bin $out/share/fate/sounds
    cp ${../fate}/fate.py ${../fate}/fateconf.py ${../fate}/fate.conf $out/share/fate/
    # the menu's two soft sounds, made here (no files downloaded)
    python3 - <<'PY'
    import math, os, struct, wave
    for name, f0, f1, ms in (("move", 660, 700, 45), ("choose", 520, 880, 120)):
        n = int(44100 * ms / 1000)
        with wave.open(os.environ["out"] + f"/share/fate/sounds/{name}.wav", "w") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100)
            w.writeframes(b"".join(struct.pack("<h", int(9000 * math.sin(2 * math.pi * (f0 + (f1 - f0) * i / n) * i / 44100)
                                                          * math.exp(-5 * i / n))) for i in range(n)))
    PY
    cat > $out/bin/fate <<SH
    #!${pkgs.runtimeShell}
    export FATE_LIB=$out/share/fate GOLEM_RUNES=\''${GOLEM_RUNES:-${runes}/share/fonts/truetype/GolemRunes.ttf}
    exec ${py}/bin/python3 $out/share/fate/fate.py "\$@"
    SH
    chmod +x $out/bin/fate
  '';

  # Lite XL with the CRT screen in its core (needle/core/renwindow.c): every frame goes through the old monitor.
  lite-xl-crt = pkgs.lite-xl.overrideAttrs (o: {
    pname = "lite-xl-crt";
    buildInputs = o.buildInputs ++ [ pkgs.libGL ];
    mesonFlags = (o.mesonFlags or [ ]) ++ [ "-Drenderer=true" ];
    postPatch = (o.postPatch or "") + ''
      cp ${../needle/core/renwindow.c} src/renwindow.c
      cp ${../needle/core/renwindow.h} src/renwindow.h
      substituteInPlace src/main.c --replace-fail "SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN" \
        "SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL"
      substituteInPlace src/rencache.c --replace-fail "  if (rect_count > 0) {" \
        "  if (rect_count > 0 || renwin_crt_animating()) {"
      substituteInPlace src/api/renderer.c \
        --replace-fail '#include "../rencache.h"' '#include "../rencache.h"
      int f_set_crt(lua_State *L);' \
        --replace-fail '  { "show_debug",         f_show_debug         },' '  { "show_debug",         f_show_debug         },
        { "set_crt",            f_set_crt            },'
      substituteInPlace src/meson.build --replace-fail "lite_deps = [lua_dep, sdl_dep," "lite_deps = [lua_dep, sdl_dep, dependency('gl'),"
    '';
  });

  # The terminal mod's native part (from adamharrison/lite-xl-terminal, MIT; vendored in needle/vendor).
  libterminal = pkgs.stdenv.mkDerivation {
    pname = "needle-libterminal"; inherit version;
    src = ../needle/vendor/terminal;
    buildPhase = "$CC -O2 -fPIC -Isrc src/*.c -shared -o libterminal.so -lutil";
    installPhase = "install -Dm755 libterminal.so $out/libterminal.so";
  };

  needle = pkgs.runCommand "needle-${version}" { nativeBuildInputs = [ pkgs.makeWrapper ]; } ''
    mkdir -p $out/share/needle $out/bin
    cp -r ${../needle/default} $out/share/needle/default
    chmod -R u+w $out/share/needle/default
    cp ${../needle/vendor/terminal/init.lua} $out/share/needle/default/mods/terminal/init.lua
    cp ${libterminal}/libterminal.so $out/share/needle/default/mods/terminal/libterminal.so
    cp ${../needle/bin/needle} $out/bin/needle
    chmod +x $out/bin/needle
    wrapProgram $out/bin/needle \
      --set-default NEEDLE_DEFAULT $out/share/needle/default \
      --set-default NEEDLE_MONO ${pkgs.dejavu_fonts}/share/fonts/truetype/DejaVuSansMono.ttf \
      --set-default GOLEM_RUNES ${runes}/share/fonts/truetype/GolemRunes.ttf \
      --prefix PATH : ${pkgs.lib.makeBinPath [ lite-xl-crt pkgs.procps pkgs.i3 ]}
  '';

  # The small commands FATE's rows use (shadow-get, shadow-set, shadow-driver, ...). Each explains itself.
  helpers = pkgs.runCommand "shadow-helpers-${version}" { nativeBuildInputs = [ pkgs.makeWrapper pkgs.python3 ]; } ''
    mkdir -p $out/bin
    for f in ${../system/bin}/*; do
      n=$(basename $f); [ "$n" = fate ] && continue
      cp $f $out/bin/$n; chmod +x $out/bin/$n
    done
    patchShebangs $out/bin
    wrapProgram $out/bin/shadow-keys --set-default FATE_LIB ${fate}/share/fate
  '';
}
