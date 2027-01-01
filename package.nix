# Infovox 230 for Speech Dispatcher, on NixOS and Sona Linux.
#
#   nix-build -E 'with import <nixpkgs> { config.allowUnfree = true; }; callPackage ./package.nix { }'
#
# What it installs:
#   bin/sd_infovox230               the Speech Dispatcher module (linux/)
#   bin/infovox230-say       says a text without Speech Dispatcher
#   bin/infovox230-voice-setup   adds the voice to your own Speech Dispatcher
#   bin/infovox230-settings  the engine's own settings
# nixos-module.nix adds the voice for everybody on a computer.
#
# License: this repository gives no license for the engine, which was rebuilt
# from a commercial program or carries data from one (README.md), so the
# package says "unfree". The files in linux/ are under the MIT license.
{ lib, stdenv, python3, coreutils, pipewire }:

stdenv.mkDerivation {
  pname = "infovox230-speechd";
  version = "1.1.0";
  src = lib.cleanSource ./.;

  nativeBuildInputs = [ python3 ];
  dontConfigure = true;

  buildPhase = ''
    runHook preBuild
    mkdir -p obj
    for f in src/synth src/synth_data src/mem src/contwork src/cwflow src/cwtest src/cwelem src/cwmath src/cwvars \
             src/cwmisc src/tpelem src/opsmooth src/opstart src/opbatch src/op_data src/ttsctrl src/tpchar src/tpstr \
             src/tp_data lib/infovox230 lib/ivxdict; do echo $f; done \
      | xargs -P $NIX_BUILD_CORES -I{} sh -c '$CC -std=c11 -O2 -fno-strict-aliasing -msse2 -mfpmath=sse \
          -Isrc -Itools/ghidra -Iinclude -Ilib -DIVX_STATIC -c {}.c -o obj/$(basename {}).o'
    mkdir -p rules/ivx112              # two versions of the language rules
    cp -r ivx22 rules/
    cp bin/*.ivx rules/ivx112/
    $CC -std=gnu11 -O2 -Iinclude -DIVX_STATIC tests/api_test.c obj/*.o -lm -o api_test
    $CC -std=gnu11 -O2 -Wall -Wextra -Ilinux -Iinclude -Idriver -DIVX_STATIC -DIVD_STATIC \
      -DSDM_DATADIR="\"$out/share/infovox230\"" -o sd_infovox230 \
      linux/sd_engine.c linux/adapter.c driver/ivxdrv.c obj/*.o -lpthread -lm
    runHook postBuild
  '';

  doCheck = true;
  checkPhase = ''
    runHook preCheck
    ./api_test
    export SDM_DATADIR="$PWD/rules"
    python3 linux/test_module.py ./sd_infovox230
    runHook postCheck
  '';

  installPhase = ''
    runHook preInstall
    install -Dm755 sd_infovox230 $out/bin/sd_infovox230
    mkdir -p $out/libexec/speech-dispatcher-modules $out/share/infovox230
    ln -s $out/bin/sd_infovox230 $out/libexec/speech-dispatcher-modules/sd_infovox230
    install -Dm644 linux/infovox230.conf $out/etc/speech-dispatcher/modules/infovox230.conf
    cp -r rules/. $out/share/infovox230/
    for f in say settings voice-setup; do
      substitute linux/$f.sh $out/bin/infovox230-$f \
        --subst-var-by shell ${stdenv.shell} --subst-var out \
        --subst-var-by coreutils ${coreutils} \
        --subst-var-by module infovox230 --subst-var-by command infovox230 \
        --subst-var-by title "Infovox 230"
      chmod 755 $out/bin/infovox230-$f
    done
    mkdir -p $out/share/applications
    substitute linux/voice-setup.desktop $out/share/applications/infovox230-voice-setup.desktop \
      --subst-var-by command infovox230 --subst-var-by title "Infovox 230"
    runHook postInstall
  '';

  passthru.speechdModules = [ "infovox230" ];

  meta = {
    description = "Infovox 230, twelve languages with five voices each, for Speech Dispatcher";
    homepage = "https://github.com/joshknnd1982/infovox-230-reborn";
    license = lib.licenses.unfree;
    platforms = [ "x86_64-linux" ];
    mainProgram = "infovox230-say";
  };
}
