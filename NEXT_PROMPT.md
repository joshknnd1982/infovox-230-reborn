# NEXT_PROMPT: Infovox 230 Reborn and Keynote Gold speech engines

Written: 2026-12-14 17:25 EST. The prompt "make every release a full release and
easy to find" is finished for these two repositories.

## Where we are

Both are full releases now, not pre-releases, and each is its repository's
"Latest" release:

- Infovox 230 Reborn 1.0.0:
  https://github.com/joshknnd1982/infovox-230-reborn/releases/tag/v1.0.0
- Keynote Gold 1.1.0:
  https://github.com/joshknnd1982/keynote-gold-c89/releases/tag/v1.1.0
  (Keynote's older release 1.0.0, the NVDA add-on for NVDA 2023 and 2024, stays.)

Each release holds:

- an installer for Windows 7 to 11 (32-bit and 64-bit SAPI 5 engine, with that
  engine's own voice manager)
- the same installer for Windows XP and Vista
- an NVDA add-on (NVDA 2025.1 to 2026.3)
- an Android APK (one file for 64-bit and 32-bit ARM, Android 5.0 and later)
- the same four files under names without the version number, for example
  `keynote-gold.apk` and `infovox-230-reborn.apk`
- `SHA256SUMS.txt`, listing all eight files

The README of each repository has a Download section with a direct link to each
file of the newest release. Those links have the form
`https://github.com/joshknnd1982/<repo>/releases/latest/download/<name without
version>`, so they keep working only if every new release uploads the files under
those names too.

Working copies on this PC:

- Keynote Gold: `C:\Users\joshk\OneDrive\dev\sapivoice\keynote-gold-c89` (a full
  clone).
- Infovox: `C:\Users\joshk\OneDrive\dev\sapivoice\ref\infovox-ref` (a shallow clone
  that checks out only the top-level files and `android/`). For a build, clone the
  whole repository.

## What this prompt did

- The owner said on 2026-12-14: "I want everything to be a full release. ... I'll
  fix bugs later." So the 1.0.0 (Infovox) and 1.1.0 (Keynote) test releases became
  full releases, with titles that no longer say "test release". The files did not
  change.
- The version-free copies were added to each release and `SHA256SUMS.txt` was
  replaced by one that lists them too.
- The release notes start with "a full release" and a Download list with the
  direct link of each file. The rest of the notes is unchanged.
- Each README got a Download section (direct links, what each file is for, the
  changelog, all releases) and links to the owner's other speech engines.
- Keynote: `.github/README.md`, an old short README, was removed. GitHub showed it on
  the repository's front page instead of the full `README.md`.
- `CHANGELOG.md` of each: a new top section for the full release; the old headings
  say "release" instead of "test release".
- Each repository's website field on GitHub now points at its newest release, and
  each got topics (text-to-speech, nvda, sapi5, android, accessibility and others) so
  that people searching GitHub find it.
- The same prompt made Echo GPPC for Android 1.0.0 a full release and gave Echo GPPC
  for Windows a Download section (their own `NEXT_PROMPT.md` files say more).

## What was run, and what it showed

- The eight published files of the two releases were downloaded again before the
  change and checked against the old `SHA256SUMS.txt`: all match.
- Both APKs, with the SDK's tools: versions 1.1.0 (Keynote) and 1.0.0 (Infovox),
  Android 5.0 and later, libraries for arm64-v8a and armeabi-v7a, signed with the
  owner's key (certificate SHA-256 6d85d2cd...a36b07c). So no APK was missing or
  out of date; nothing was rebuilt.
- Every direct link in the READMEs and the release notes was fetched after
  publishing and gave the file with the right size.

## What was not run

- Nothing was built or rebuilt; no test suite was run again.
- The installers were never run (they need administrator rights), nothing ran on a
  real Windows XP, the NVDA add-ons never ran inside NVDA, and nothing ran on a
  phone. That is the same as before; the releases are full releases at the owner's
  word, not because those tests were done.

## Decisions made

- Full releases from now on for these engines (the owner's word above), with the
  version-free copies in every release.
- The test releases were turned into full releases in place, keeping their version
  numbers (1.0.0 and 1.1.0 are already release numbers) and their files, instead of
  making new versions with the same content.
- The APK signing key is `C:\Users\joshk\tools\keys\android-test.keystore`. Never
  delete it and never commit it: an update installs over an app on a phone only if
  it is signed with the same key.

## Needs the owner

1. Testers for the Windows voices, the NVDA add-ons and the Android APKs. The
   release notes and the README say what to try and where to report.
2. A license file for `infovox-230-reborn`, if you want one.
3. `C:\winlibs` is an empty folder left from earlier work. You can delete it.

## Next step

Fix what testers report, then publish the next version as a full release with the
version-free copies.
Model: the strongest available. Effort: high for a fault report from a real
device, medium for small fixes.

## Prompt for the next session

```
Work on the speech engines Infovox 230 Reborn
(https://github.com/joshknnd1982/infovox-230-reborn) and Keynote Gold
(https://github.com/joshknnd1982/keynote-gold-c89). Clone each repository whole
into C:\Users\joshk\OneDrive\dev\sapivoice if it is not there, and read its
NEXT_PROMPT.md, CHANGELOG.md, README.md, sapi/README.md, nvda/README.md and
android/README.md first.

Here is what the testers reported:
(paste the reports here: which file, which Windows or NVDA or phone and
Android version, what happened)

Find the cause of each fault and fix it. Install only the build tools the fix
needs; JDK 17, the Android SDK (platform 35, build-tools 35.0.0, NDK
27.3.13750724) and Zig are already in C:\Users\joshk\tools. Sign every APK with
C:\Users\joshk\tools\keys\android-test.keystore and never delete or commit that
file. Run the tests, add the changes to CHANGELOG.md, commit and push. Publish
the new version as a full release (not a pre-release) with SHA256SUMS.txt, and
upload every file twice: with the version in its name and without it (for
example keynote-gold-1.1.1.apk and keynote-gold.apk), because the README's
download links use the names without the version. Then check those links. I
have no Android phone: do not ask me to try an APK.
```
