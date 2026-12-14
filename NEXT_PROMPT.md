# NEXT_PROMPT: Infovox 230 Reborn and Keynote Gold speech engines

Written: 2026-12-14 14:35 EST

## Where we are

The work that was asked for is done, pushed and released. What is left is
trying it on real devices, which only people can do.

Test releases (GitHub pre-releases):

- Infovox 230 Reborn 1.0.0:
  https://github.com/joshknnd1982/infovox-230-reborn/releases/tag/v1.0.0
- Keynote Gold 1.1.0:
  https://github.com/joshknnd1982/keynote-gold-c89/releases/tag/v1.1.0

Each release holds five files:

- an installer for Windows 7 to 11 (32-bit and 64-bit SAPI 5 engine, with
  that engine's own voice manager)
- the same installer for Windows XP and Vista
- an NVDA add-on (NVDA 2025.1 to 2026.3)
- an Android APK (one file for 64-bit and 32-bit ARM, Android 5.0 and later)
- `SHA256SUMS.txt`

The downloaded build tools are deleted, as the owner asked. Kept on
purpose: `C:\Users\joshk\tools\keys\android-test.keystore`, the key that
signs the APKs. Never delete it and never commit it: an update installs
over an app on a phone only if it is signed with the same key.

## What was done in the last session

- The owner accepted the Android SDK license. The SDK was installed and
  `android/build_apk.sh` built both APKs at the first try.
- The APKs were added to the two pre-releases with checksums. The release
  notes, changelogs and READMEs now describe them.
- `android/test/arm_check.sh` now also tests the very code that is inside
  the APK: it links the APK's object files with Android's own C library and
  runs them on emulated ARM processors.
- The downloaded tools were deleted.

## What was run, and what it showed

- Engine drivers: Infovox 1070 checks, Keynote 221 checks, 0 failures,
  32-bit and 64-bit.
- Infovox engine against the original DLL: 184936 checks, 0 failures.
- SAPI 5 engines through Windows' own speech interface, without
  administrator rights: Infovox 60 voices, Keynote 6 voices register and
  speak, events are right, 32-bit and 64-bit.
- Voice managers: 126 checks of the windows, 0 failures, for each engine,
  32-bit and 64-bit.
- NVDA drivers against stand-in NVDA modules: Infovox 263 checks, Keynote
  261 checks, 0 failures, 64-bit and 32-bit Python.
- Android code on a desktop Java with the real engine: Infovox 351 checks,
  Keynote 203 checks, 0 failures. The Java code compiles against Android 15.
- Engines on emulated 64-bit and 32-bit ARM processors, built from the
  sources and from the APK's own object files (four programs for each
  engine): Infovox 120 utterances, Keynote 66 utterances, every one the same
  as on the PC to the sample.
  This check found and fixed a real fault before the APK was built: on
  64-bit ARM the Infovox engine never came back from the first sentence
  (DECISIONS 36).
- Both APKs with the SDK's tools: manifest (speech service, the two helper
  screens, settings screen), package ids, Android 5.0 as the lowest version,
  both ARM libraries, 16 KB page alignment, zip alignment, signature schemes
  1, 2 and 3.
- Both APKs downloaded again from the release pages: checksums match.
- The final build script ran once more from nothing for Infovox and made an
  APK of the same size.

## What was not run

- The installers were built, not run. Installing needs administrator rights.
- Nothing ran on a real Windows XP.
- The NVDA add-ons were not run inside the real NVDA.
- Nothing ran on a phone. Not shown: that an APK installs, that Android
  lists the engine, how it sounds and how fast it is there. The small
  native layer between Java and the engine (`android/jni/tts_jni.c`) has
  run on the PC only.
- The voice manager's "Add to voice list" and "Test" sound were not tried
  against the real system (administrator rights, audible speech).

## Decisions made

All in `DECISIONS.md` (48 entries). The ones that matter next:

- 43: the APK signing key and why it must be kept.
- 44: the APKs carry the release versions, though built from later commits.
- 45: how the APK's own code is tested without a phone.
- 46: the apps have no icon of their own.
- 47: the tools are deleted; `TOOLS.md` says what to install for a new build.
- 40: `infovox-230-reborn` has no license file at the top level.

## Needs the owner

1. To try a Windows voice: run an installer from the release page and
   approve the administrator prompt.
2. To try an NVDA add-on: open the `.nvda-addon` file from the release page.
   The old Keynote add-on in your NVDA will be replaced by the new one.
3. Friends with Android phones: send them the release page. The test steps
   are in the release notes under "Try the Android APK".
4. A license file for `infovox-230-reborn`, if you want one.
5. `C:\winlibs` is an empty folder now. You can delete it.
6. `C:\Users\joshk\OneDrive\dev\sapivoice\work` holds small test programs
   from the start of the work. You can delete it.

## Next step

Collect what the testers report (Windows voices, NVDA add-ons, phones), fix
what they find, and then make the releases full releases.
Model: the strongest available. Effort: high for a fault report from a real
device, medium for small fixes.

## Prompt for the next session

```
Continue the speech engine project in C:\Users\joshk\OneDrive\dev\sapivoice.
Read NEXT_PROMPT.md, PLAN.md, DECISIONS.md and TOOLS.md there first.

Here is what the testers reported:
(paste the reports here: which file, which Windows or NVDA or phone and
Android version, what happened)

Find the cause of each fault and fix it. Shared files are edited in
infovox-230-reborn and copied with sync_sapi.sh. The build tools were
deleted: install again only what the fix needs (TOOLS.md lists them; I
accepted the Android SDK license on 2026-12-14). Sign every APK with
C:\Users\joshk\tools\keys\android-test.keystore and never delete or commit
that file. Run the tests, update the changelogs, commit, push, and put new
test builds on GitHub as pre-releases with checksums. Delete the tools again
at the end, except the keys folder. I have no Android phone: do not ask me
to try an APK.
```
