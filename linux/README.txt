Infovox 230 on Linux
====================

Infovox 230, twelve languages with five voices each, as a voice for Speech Dispatcher: for
Linda and Orca, and every program that speaks through Speech Dispatcher.
Made for Sona Linux and NixOS, on 64-bit Intel and AMD computers.

Install it from a release: download the .nix-closure.xz file, then

    xz -dc FILE.nix-closure.xz | sudo nix-store --import
    nix profile add STORE-PATH

STORE-PATH is the line in the release's .store-path.txt file. Or build it from
this repository's folder:

    nix-build -E 'with import <nixpkgs> { config.allowUnfree = true; }; callPackage ./package.nix { }'

Then add the voice for yourself, and hear it:

    infovox230-voice-setup
    spd-say -o infovox230 "Hello"

infovox230-voice-setup --remove takes it out again. For Fenrir, the screen reader
of the text consoles, there is one more command; it asks for your password:

    infovox230-voice-setup --console

Rate, pitch, volume and voice are set in the screen reader. The engine's own
settings have a command. The first line lists them, the second changes one, and
the next words spoken have it:

    infovox230-settings
    infovox230-settings EndPause 100

Synth version: there are two versions of Infovox 230 here, 2.2 of 2002 and 1.12
of 1998. Each has its own pronunciation rules and word lists, and the same
sound engine, rebuilt from 1.12, speaks both. There are two ways to choose:

  - In a screen reader, by the voice. Every voice is there three times, for
    example "American English Male", and the same name with "+synth version
    2.2" and with "+synth version 1.12" after it. In Linda the version is a
    setting of its own in the voice settings: Synth version, or Variant in a
    Linda that does not have that name for it yet. Orca and Fenrir have all the
    names in their lists of voices.
  - For the voices with no version in their name, by a setting. It is 2.2 until
    you change it:

        infovox230-settings SynthVersion 1.12

Without Speech Dispatcher:

    infovox230-say "Hello"
    infovox230-say --voices

Files: sd_engine.c is the Speech Dispatcher module, the same in every engine's
repository; adapter.c connects this engine to it. test_module.py checks the
module the way the server talks to it, test_server.sh through a real server,
test_setup.sh the command that adds the voice,
test_latency.py how quickly it answers, test_languages.py whether a speech
recogniser understands it. ../nixos-module.nix adds the voice for everybody on
a NixOS computer.

License: the files in this folder are under the MIT license. That does not
cover the engine; see the README at the top of the repository.
