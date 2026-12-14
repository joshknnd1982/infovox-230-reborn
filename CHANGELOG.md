# Changelog

## Unreleased

### Fixed

- Android: on 64-bit ARM the engine never came back from the first sentence. The
  engine reaches its list anchors through pointers of another type, and the compiler
  for ARM reordered those reads and writes. It is now compiled with
  `-fno-strict-aliasing`, for Android and, to be safe, on Windows too (`Makefile`).
  The released Windows programs are not affected: their tests against the original
  DLL pass with and without the option.

### Added

- `android/test/arm_check.sh`: runs the engine, compiled as for Android, on emulated
  64-bit and 32-bit ARM processors and compares its sound with the PC's.

### Tested

- Emulated ARM, 64-bit and 32-bit: 120 utterances in all 12 languages, each the same
  as on the PC to the sample.
- After the change of the compiler option: the tests against the original DLL
  (184936 checks), the library test (1071349 checks) and the driver test (1070
  checks, 32-bit and 64-bit): 0 failures.

## 1.0.0, 2026-12-14 (test release)

First release of the speech engines built on the C port.

### Added

- `driver/`: a streaming driver (`ivxdrv`) used by all three engines below. Text goes
  in piece by piece; sound and marks come back at once. Stop from any thread,
  silences, volume, a limit on pause length, the 60 stock voices, dictionaries.
- `sapi/`: a SAPI 5 engine for Windows, 32-bit and 64-bit, Windows XP to Windows 11.
  60 voices (12 languages, 5 speakers). Word, sentence and bookmark events, XML tags,
  rate and pitch.
- A voice manager program, installed with the engine: make your own voices with
  pitch, inflection, aspiration, speed and volume, test them, export and import them,
  add them to or remove them from Windows' voice list.
- Two installers made with Inno Setup: one for Windows 7 and later, one for
  Windows XP and Vista. Each holds the 32-bit and the 64-bit engine.
- `nvda/`: an add-on for the NVDA screen reader, NVDA 2025.1 to 2026.3. 12 voices,
  5 speakers as variants, rate, rate boost, pitch, inflection, volume, aspiration,
  pause limit, reading mode, rules version, dictionaries.
- `android/`: the source of an Android text-to-speech engine, with a build script
  for one APK for 64-bit and 32-bit ARM.

### Tested

- Driver: 1070 checks, 32-bit and 64-bit.
- SAPI engine through Windows' own speech interface: 60 voices register, speech and
  events are right, 32-bit and 64-bit audio is the same. First sound 0.3 to 1 ms
  after a call. Stop takes under 1 ms.
- Voice manager: 126 checks of its windows, 32-bit and 64-bit.
- NVDA driver against a model of NVDA's audio player: 263 checks with 64-bit and
  with 32-bit Python. First sound about 0.5 ms after NVDA asks.
- Android code on a desktop Java with the real engine: 351 checks.

### Not tested

- The installers were built, not run: installing needs administrator rights.
- Nothing ran on a real Windows XP. The programs are checked to use only functions
  Windows XP has.
- The NVDA add-on did not run inside NVDA.
- The Android APK is not built, and nothing ran on a phone or an ARM processor.
