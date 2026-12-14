# Infovox 230 Reborn for Android

An Android text-to-speech engine. Android can use it as the voice of the phone
(TalkBack and every app that speaks), and it can be installed from the APK file
without a store.

- One APK for 64-bit ARM (arm64-v8a) and 32-bit ARM (armeabi-v7a), Android 5.0 and later.
- 12 languages, 5 speakers each, both versions of the language rules. All files are
  in the app; it needs no network and asks for no permission.
- Settings: speaker, rate, pitch, inflection, aspiration, volume, longest pause
  between sentences, reading mode (sentences, word by word, spelling), rules version,
  pronunciation dictionary with import and export.
- Words are reported to Android as they are spoken (Android 8 and later), so apps
  can follow the speech.

## State

The source is complete. It is tested on a desktop computer, and the engine, compiled
as for Android, is tested on emulated 64-bit and 32-bit ARM processors (see Test).
**The APK has not been built and nothing has run on a phone yet.** Building needs the
Android SDK, and its license has to be accepted by the owner first.

## Files

| File | What it is |
| --- | --- |
| `app.conf` | name, package, version, the engine's C sources |
| `build_apk.sh` | builds the APK with the SDK's own tools, no Gradle |
| `AndroidManifest.xml`, `res/` | the app's description for Android |
| `jni/tts_jni.c` | the driver (`driver/ivxdrv.h`) as Java methods |
| `java/.../NativeEngine.java` | those Java methods |
| `java/.../Engine.java` | what the app needs from an engine, and helpers |
| `java/.../EngineImpl.java` | this engine: voices, settings, speaking |
| `java/.../TtsService.java` | the Android speech service |
| `java/.../SettingsActivity.java` | the settings screen |
| `java/.../CheckVoiceData.java`, `GetSampleText.java` | answers for Android's settings |
| `test/run_desktop.sh`, `DesktopTest.java`, `fakeandroid/` | the desktop test and its stand-ins for Android |
| `test/arm_check.sh`, `arm_check.c`, `armrun.py` | the engine on emulated ARM processors |

Everything but `app.conf`, `EngineImpl.java` and this file is the same in the
Keynote Gold repository (`keynote-gold-c89`). Edit the shared files here.

## Build

Needs a JDK (17 or later) and the Android SDK with a platform, build-tools and the NDK:

```
sdkmanager "platforms;android-35" "build-tools;35.0.0" "ndk;27.2.12479018"
```

```
ANDROID_HOME=/path/to/android-sdk JAVA_HOME=/path/to/jdk sh android/build_apk.sh
```

The result is `build/android/infovox-230-reborn-<version>.apk`. The script signs it
with the key named by `KEYSTORE` (default: the Android debug key, made on first use).
Keep that key file: an update must be signed with the same key as the installed app.

The engine is compiled with `-fsigned-char` (plain `char` is unsigned on ARM),
`-ffp-contract=off` (no fused multiply-add) and `-fno-strict-aliasing`, so that it
computes as on a PC. The last one is needed: without it the engine never came back
from a sentence on 64-bit ARM (found with `test/arm_check.sh`; the cause is in the
comment in `build_apk.sh`).

## Test

```
JAVA_HOME=/path/to/jdk sh android/test/run_desktop.sh
```

This runs the app's real Java code, the real native layer and the real engine in a
desktop Java. Android's own classes are replaced by small stand-ins; the callback
that takes the audio follows the rules of Android's. It checks: all voices and how
Android's locales map to them, speech in every language, word reports and their
places in the audio, stop from another thread (the speaking call returns in under a
millisecond on a PC), every setting, the dictionary, block sizes, rate and pitch of a
request, and requests for languages the engine lacks. Last run: 351 checks, 0 failures.

With `ANDROID_JAR` set to an `android.jar`, the whole app is also compiled against
Android's real classes.

```
ZIG=/path/to/zig sh android/test/arm_check.sh
```

This shows that the engine computes the same on ARM as on a PC. It compiles the engine
and the driver with the flags of `build_apk.sh`, as Linux programs for 64-bit ARM and
for 32-bit ARM, and runs them on an emulated processor. It needs the Zig compiler
(which, like Android's, is clang) and Python with the `unicorn` package
(`pip install unicorn`); `armrun.py` plays the part of Linux for the program. 120
utterances are spoken: every language with every speaker and with several speeds,
pitches, reading modes and pause limits, with both versions of the language files.
Last run: on both kinds of ARM, all 120 have the same number of samples and the same
checksum as on the PC.

What these cannot show: that the APK installs, that Android lists the engine, how it
sounds on a phone's speaker and how fast a phone is. Those need a phone.

## How it answers fast

- Android calls the service on one thread, one request at a time. The audio goes to
  Android block by block as the engine makes it (441 samples, 20 ms), so speech starts
  when the first block is ready, not when the sentence is done.
- The language is loaded when Android names it (`onLoadLanguage`), on another thread,
  before the first request. Up to three languages stay loaded.
- Stop only raises the engine's stop flag from Android's thread. The engine halts at
  its next block.
- The engine's silence before the first sound is cut, and the silence after the last
  sound is held to 60 ms.

## Voices

Each language has six voices: `en-US` speaks with the speaker chosen in the app's
settings; `en-US-male`, `en-US-female`, `en-US-giant`, `en-US-child` and
`en-US-zombie` are fixed. Android's language choice uses the first; an app can ask
for the others by name (`TextToSpeech.setVoice`) or with the locale's variant.

## Test steps for a phone

For the person who tries the APK:

1. Copy the APK file to the phone and open it. Android asks whether to allow installing
   from this source; allow it, then install.
2. Open the app "Infovox 230 Reborn". Choose "Speak a test sentence". You should hear
   a sentence in the phone's language, or in English.
3. Choose "Android's text-to-speech settings". Set the preferred engine to
   Infovox 230 Reborn. Play the example there.
4. If you use TalkBack: it now speaks with this voice. Move around, type, and read a
   long text. Interrupt it often.
5. Back in the app, change Speaker, Rate and Pitch, and speak the test sentence again.

Please report: the phone's make and model, the Android version, whether it installed,
whether the test sentence spoke, whether TalkBack spoke with it, whether speech
starts and stops at once or lags, any crash or silence, and which languages you tried.
