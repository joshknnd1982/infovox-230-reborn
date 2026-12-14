# NEXT_PROMPT: Infovox 230 Reborn and Keynote Gold speech engines

Written: 2026-12-14 13:26 EST

## Latest: the APKs are built and released, the wrap-up is not finished

The session stopped at the usage limit. State:

- The owner accepted the Android SDK license. Platform 35, build-tools
  35.0.0 and NDK 27.3.13750724 are installed in
  `C:\Users\joshk\tools\android-sdk`.
- Both APKs were built with `android/build_apk.sh` at the first try and
  added to the pre-releases with checksums: `infovox-230-reborn-1.0.0.apk`
  (Infovox v1.0.0) and `keynote-gold-1.1.0.apk` (Keynote v1.1.0).
- Signing key: `C:\Users\joshk\tools\keys\android-test.keystore`
  (standard debug alias and password). Keep that folder for ever.
- Checked: manifest, both ARM libraries (16 KB page alignment, only
  JNI_OnLoad exported), zip alignment, signature schemes 1, 2 and 3.
  The 32-bit ARM objects from the Infovox APK, linked with Android's own
  C library, ran on the emulated processor: 120 of 120 utterances the same
  as on the PC.
- Not finished: the same run for 64-bit ARM and for Keynote. Android's
  allocator uses tagged addresses, which the emulator does not ignore. The
  work-in-progress runner is `C:\Users\joshk\tools\build\armrun_bionic_wip.py`
  (not committed; the committed `armrun.py` is the tested one).
- Not done: changelog and README lines for the APKs, DECISIONS and PLAN
  entries, deleting the downloaded tools (list in `TOOLS.md`, add
  `C:\Users\joshk\tools\build`), nothing ran on a phone.

Next prompt:

```
Continue in C:\Users\joshk\OneDrive\dev\sapivoice. Read NEXT_PROMPT.md first.
Finish the wrap-up: update the changelogs, android/README.md, PLAN.md and
DECISIONS.md for the built APKs, commit and push, then delete the
downloaded tools listed in TOOLS.md except C:\Users\joshk\tools\keys.
I have no Android phone: do not ask me to try the APKs.
```

The sections below are from before the APK build.

## Where we are

Done, pushed and released as test releases (GitHub pre-releases):

- Infovox 230 Reborn 1.0.0:
  https://github.com/joshknnd1982/infovox-230-reborn/releases/tag/v1.0.0
- Keynote Gold 1.1.0:
  https://github.com/joshknnd1982/keynote-gold-c89/releases/tag/v1.1.0

Each release holds: an installer for Windows 7 to 11, an installer for
Windows XP and Vista, an NVDA add-on, and SHA-256 checksums. Each installer
holds the 32-bit and the 64-bit SAPI 5 engine and that engine's own voice
manager.

Not done: the Android APKs. The Android source is complete in both
repositories (`android/`), but the APKs are not built.

## What was run, and what it showed

- Engine drivers: Infovox 1070 checks, Keynote 221 checks, 0 failures,
  32-bit and 64-bit.
- Infovox engine against the original DLL: 184936 checks, 0 failures.
- SAPI 5 engines through Windows' own speech interface, without
  administrator rights (`sapi_probe regtest`): Infovox 60 voices, Keynote 6
  voices register and speak, events are right, 32-bit and 64-bit.
- Voice managers: 126 checks of the windows, 0 failures, for each engine,
  32-bit and 64-bit.
- NVDA drivers against stand-in NVDA modules: Infovox 263 checks, Keynote
  261 checks, 0 failures, 64-bit and 32-bit Python.
- Android code on a desktop Java with the real engine: Infovox 351 checks,
  Keynote 203 checks, 0 failures. The Java code compiles against Android 15.
- Engines compiled as for Android, on emulated 64-bit and 32-bit ARM
  processors (`android/test/arm_check.sh`): Infovox 120 utterances, Keynote
  66 utterances, each the same as on the PC to the sample.
  This check found and fixed a real fault: on 64-bit ARM the Infovox engine
  never came back from the first sentence (DECISIONS 36).

## What was not run

- The installers were built, not run. Installing needs administrator rights.
- Nothing ran on a real Windows XP.
- The NVDA add-ons were not run inside the real NVDA.
- `android/build_apk.sh` has never run. No APK exists. Nothing ran on a phone.
- The voice manager's "Add to voice list" and "Test" sound were not tried
  against the real system (administrator rights, audible speech).

## Decisions made

All in `DECISIONS.md` (41 entries). The ones that matter next:

- 35: the Android SDK license is the owner's to accept. Nothing of the SDK
  is installed.
- 34: test APKs are signed with a debug key kept in
  `C:\Users\joshk\tools\keys`. Keep that folder for ever.
- 36: the engines are compiled for Android with `-fno-strict-aliasing`.
- 41: the downloaded tools stay until the APKs are built. Then delete them
  (list in `TOOLS.md`).

## Needs the owner

1. Say whether you accept Google's Android SDK license. Without a yes, no
   APK can be built. Text of the license: https://developer.android.com/studio/terms
2. To try a Windows voice: run an installer from the release page and approve
   the administrator prompt.
3. To try an NVDA add-on: open the `.nvda-addon` file from the release page.
   The old Keynote add-on in your NVDA will be replaced by the new one.
4. Friends with Android phones, once the APKs exist. Test steps are in the
   release notes and in `android/README.md`.
5. A license file for `infovox-230-reborn` (it has none at the top level).

## Next step

Build the two APKs, once the owner has said yes to the license.
Model: the strongest available. Effort: high (the first real build of
`build_apk.sh` will show mistakes that no test could show so far).

## Prompt for the next session

This prompt says that you accept the Android SDK license. Send it only if
you do.

```
Continue the speech engine project in C:\Users\joshk\OneDrive\dev\sapivoice.
Read NEXT_PROMPT.md, PLAN.md, DECISIONS.md and TOOLS.md there first.

I accept the Android SDK license. Now:

1. Install the Android SDK packages with the sdkmanager in
   C:\Users\joshk\tools\android-sdk: platform 35, build-tools 35.0.0 and a
   current NDK 27. Use the JDK in C:\Users\joshk\tools\jdk-17.
2. Make a signing key in C:\Users\joshk\tools\keys and never delete that
   folder. Do not commit the key.
3. Run android/build_apk.sh in infovox-230-reborn and in keynote-gold-c89.
   The script has never run: fix what the first build shows. Shared files
   are edited in infovox-230-reborn and copied with sync_sapi.sh.
4. Check each APK as far as possible without a phone: it holds arm64-v8a
   and armeabi-v7a libraries, the manifest is right, the signature verifies,
   the libraries are aligned for 16 KB pages. Say plainly that it has not
   run on a phone. I have no Android phone: do not ask me to try it.
5. Run the desktop test and the ARM check again (commands in TOOLS.md).
6. Add the APKs and new checksums to the existing pre-releases (Infovox
   v1.0.0, Keynote v1.1.0) with the test steps for my friends, update the
   changelogs and READMEs, commit and push.
7. Then delete the downloaded tools listed in TOOLS.md, except the keys
   folder, and write NEXT_PROMPT.md again.
```
