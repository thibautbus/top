# Building

The port builds with CMake from the repository's root. It needs a C11 compiler, CMake 3.19 or later, and SDL 3 for the launcher. The core does not build with MSVC: SameBoy uses GNU extensions.

## Linux

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The launcher is `build/the-oracles-project`, the differential harness `build/oracles-harness`. Run the launcher and choose your ROM on its Cartridge page, or start a game directly:

```bash
build/the-oracles-project
build/the-oracles-project --rom "/path/to/Oracle of Ages.gbc" --enhanced
```

[`PLAYING.md`](PLAYING.md) has the launcher, the keys and the saves; [`REFERENCE.md`](REFERENCE.md) the command line, the options and the settings.

**SDL 3.** The release pinned in `config/sdl3.json` is the minimum: an installed SDL 3 at least that recent is used (`find_package(SDL3 CONFIG)`); otherwise CMake downloads that release's archive, checks its SHA-256 and builds it in the build directory, as a shared library beside the executables, with its licence (`SDL3-LICENSE.txt`). On Linux that build needs the development packages SDL's `README-linux` lists (X11, Wayland, ALSA, PulseAudio or PipeWire...), those the CI installs; without one of them SDL's configuration fails and names the option that does without it, for instance `-DSDL_X11_XTEST=OFF`. Without network, `-DFETCHCONTENT_SOURCE_DIR_SDL3=/path/to/SDL3-3.x.y` gives already extracted sources.

**Options.**

| Option | Default | Effect |
| --- | --- | --- |
| `ORACLES_BUILD_LAUNCHER` | `ON` | the SDL 3 launcher; `OFF` builds the core, the host, the harness and the tests only, without SDL |
| `ORACLES_WARNINGS_AS_ERRORS` | `OFF` | warnings in the port's own code are errors (the CI sets it) |
| `ORACLES_SDL3_FROM_SOURCE` | `OFF` | build the pinned SDL 3 even when one is installed |
| `ORACLES_DEFAULT_CORE` | `sameboy`, `mgba` on Android | the core the games run on until the player chooses one in Display › Advanced › Core (`core=` in the settings): `sameboy` (Accurate) or `mgba` (Fast); `android/build_apk.sh` builds on mGBA, and on SameBoy with `ORACLES_DEFAULT_CORE=sameboy` (`the-oracles-project-release-sameboy.apk`) |
| `ORACLES_GIT_DESCRIBE` | empty | the commit description shown beside the version, for a copy of the sources without `.git` |
| `ORACLES_RETROACHIEVEMENTS` | `OFF` | RetroAchievements in casual mode, off for a development build and on in the `Release` workflow: rcheevos (`third_party/rcheevos`, its licence beside the executable as `rcheevos-LICENSE.txt`) built into the launcher, see below; `ORACLES_RETROACHIEVEMENTS=ON` for `tools/build_windows.sh` and `android/build_apk.sh` (`-PoraclesRetroachievements=ON` for Gradle), whose packages then carry the licence, as the Linux and macOS ones do |
| `BUILD_TESTING` | `ON` | the tests |

**RetroAchievements.** The home menu's **Achievements**, above Cheats, opens their page, for Ages and Seasons on an original ROM (greyed for any other game): RetroAchievements Off or On (`achievements=on` in `settings.txt`), the account (Log in…, Log out), the privacy line with the player's guide, and Unlock sound, On (the default) or Off (`achievements_sound=off`). Logged in and On, the game's list follows, unlocked and remaining, as the pause shows it: the page logs in with the token, then reads the game's achievements (`achievementsets`) and the account's unlocks (`unlocks`) on the network's thread while it is open, without `rc_client` loading the game: no `startsession`, no `ping`, no award, so that opening the page is no session of the game for the server, a session counting when the game starts. The unlocks waiting and `achievements-pending.txt` stay a game session's. The server gives no dates with these unlocks, so the page says "Unlocked" alone, where the pause gives the date. On both lists an achievement's detail shows its badge in large, its whole description, its rarity (the casual figure, left out when the answer has none) and its tag (Missable, Progression, Win): in the left column for the highlighted one in 16:9, in a panel over the list in 4:3, opened by Enter, A or a tap; nothing is asked of the server for it, the set's answer holding it all. Its client goes once the list and its badges are in, and leaving the page never waits for a request under way. No answer says so under the rows. The login, the launcher's first text fields, takes a keyboard's typing, Android's keyboard for a touch, or the launcher's own keyboard for a controller (desktops included); it sends the password once and keeps the account's own name and the token the server answers in `achievements.txt` beside the settings, never the password. An eye at the right end of the password shows it in letters until the login closes or the window goes away: a controller's X wherever the highlight is, a Tab stop after Password with a keyboard (Enter or Space), a click or a touch; on Android the window stays out of screenshots and of the recent applications' thumbnail while the login is open (`FLAG_SECURE`). Ctrl+V (Cmd+V on macOS), Shift+Insert, a Paste key or the launcher's keyboard's Paste pastes the clipboard into the field highlighted, and a system keyboard's text of more than one character (its own paste) goes the same way: the blanks around it dropped (no-break and zero-width spaces and a byte order mark included), then whole or not at all, a control character, a line separator, invalid UTF-8 or more than the field's 127 bytes refusing it, as the state line says ("Not pasted: more than one line", "Not pasted: too long"); the launcher's copy of the clipboard is wiped once pasted, and Android's Enter or Tab made up for a line break of that text is dropped. In a game, toasts at the top left of the picture say the game's progress at its start, each unlock with its badge, the unlocks kept offline and a suspension; the pause's Achievements lists the game's achievements. With Unlock sound On, an unlock's toast comes with a short sound, two notes in a soft square wave (D6 then A6, half a second, its peak at -12 dBFS) synthesized by the launcher at the output's rate (`launcher/ui/ui_achievements_sound.c`, no sound file), rendered once as the game's sound opens and mixed on top of each chunk of the game's sound once the core has made it, saturating: the core, the routes and the savestates never hear it. It plays as the toast first shows, so a toast the pause holds holds it too; the pause opened while it plays, it starts again from its beginning on the return when none of it was heard yet, and is dropped otherwise, rather than its end alone after a gap. It never plays with `--mute` or without a window. `--achievements-login NAME` does the same login from the command line, the password read on the standard input; from a Windows Command Prompt, run it as `start /wait the-oracles-project.exe --achievements-login NAME`, so that the prompt, which would not wait for the launcher, does not read the password. Their requests go through the update check's HTTPS clients (`launcher/update_fetch.c`, `launcher/macos/update_fetch.m`, `OraclesActivity.httpRequest`), POST and GET, queued and sent by a thread of their own, answered on the game's thread (`launcher/achievements_http.c`); the User-Agent names the application, its version, the system and its version ("Windows 11", "Android 14", "macOS 15.2", "Linux; Ubuntu 24.04.1 LTS", read once at run time, the name alone when the version is not found), the core and rcheevos. `--achievements-offline DIR` asks no server: each request is answered by `DIR/<r>.json`, `<r>` the request's name (`login2`, `achievementsets`, `startsession`, `awardachievement`, `ping`), and said on the standard error without its password or token; with it, a route replayed or a run without a window has them too, so that a set written by hand can be watched on a route, and none of the player's files is read or written: the account is `offline`, the unlocks waiting and the badges are kept in `DIR`, and `--achievements-login` writes nothing (the home screen's login with them keeps the account in memory alone). They run in casual mode alone, on Ages and Seasons (a fan game has none), in Faithful and Enhanced, never with a route replayed or recorded nor without a window otherwise. Each frame's evaluation reads the live core's memory once the frame has run, in rcheevos' map of the Game Boy Color. The game is identified by the MD5 of its image before a mod or a language changes it. A cheat turned on suspends them until the game starts again, and so does a mod's first change of the game (`game.give`, `give_treasure`, `lose_treasure`, `pay`, `set_flag`, `unset_flag`, or `--start-at-house`); a savestate loaded resets their progress, an achievement whose conditions hold in it waiting for them to fail once. An unlock the server has not acknowledged in its own JSON (a captive portal's page or an error 5xx acknowledges nothing) is kept in `achievements-pending.txt` and sent again at the next login with the time since it was earned; the badges' images of the game are fetched into `achievement-badges/`, both beside the settings. `oracles-test-achievements` runs sessions against canned replies; `oracles-test-achievements-http` the transport against a fetch of its own and, on Linux, the system's libcurl against a server of its own on 127.0.0.1; `oracles-test-launcher-achievements` their screens against the layout reference and their keys; `oracles-test-launcher-achievements-draw` an achievement's detail drawn offscreen, and what the pointer finds there; `oracles-launcher-achievements-offline` that the offline answers leave the player's files alone (and, with the user's Ages, that the claw game's payment suspends the achievements); `oracles-test-achievements --bench` times a frame's evaluation of a set the size of Ages'.

## macOS

On Apple Silicon, install SDL 3 with Homebrew, then build as on Linux. Homebrew has no Intel builds since September 2026: on Intel, leave out `brew install sdl3` and add `-DORACLES_SDL3_FROM_SOURCE=ON` to the first `cmake`, which builds the SDL 3 pinned in `config/sdl3.json`.

```bash
brew install sdl3
cmake -S . -B build -DORACLES_WARNINGS_AS_ERRORS=ON -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The executable embeds an `Info.plist` (`launcher/macos/`) that asks for a Retina display's pixels and gives the text of macOS' question about the microphone: the first call to CoreAudio's HAL loads Apple's audio driver, which opens its input and makes macOS ask, though the launcher only plays. The launcher makes that call on a thread of its own once the home screen shows (`launcher/audio_warmup.h`), so that the question waits there without freezing a window, and the game's audio starts at once after it; started from Terminal, the question is Terminal's and does not show. The Dock shows the application's icon for an app bundle only; `tools/make_macos_app.sh` makes one from a build:

```bash
./tools/make_macos_app.sh build      # "The Oracles Project.app" in the current directory
```

The bundle holds the executable (`Contents/MacOS/The Oracles Project`, its run path `@executable_path/../Frameworks`), the SDL 3 it loads (`Contents/Frameworks/libSDL3.0.dylib`, Homebrew's or the one built with `-DORACLES_SDL3_FROM_SOURCE=ON`), `Contents/Info.plist` completed with the executable's name, the version and the minimum macOS, the icon and the licences in `Contents/Resources/`; it runs on a Mac without SDL installed. It is signed ad hoc, as Apple Silicon requires, not by a developer: the first opening goes through a right-click, Open. A build configured with `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DORACLES_SDL3_FROM_SOURCE=ON` gives a universal application, as a release builds it.

## Windows

From an MSYS2 UCRT64 terminal:

```bash
./tools/build_windows.sh
```

The script installs the toolchain packages it misses, builds the pinned SDL 3 from source (MSYS2's own `SDL3.dll` would need `libiconv-2.dll` beside it), runs the tests, and leaves in `build-windows/` the executable with the two libraries it loads (`SDL3.dll`, `libwinpthread-1.dll`) and the licences to ship with them (`*-OFL.txt`, `SameBoy-LICENSE.txt`, `xBR-LICENSE.txt`, `mGBA-LICENSE.txt`, `mGBA-NOTICE.txt`, `mGBA-boot-rom.patch`, `inih-LICENSE.txt`, `Lua-LICENSE.txt`, `SDL3-LICENSE.txt`, `libwinpthread-COPYING.txt`). A repository opened from WSL (a `//wsl.localhost/...` path) is copied to a local temporary directory for the build; that copy has no `.git`, so pass `ORACLES_GIT_DESCRIBE=$(git describe --tags --always --long --match "v[0-9]*")` to the script to keep the commit shown beside the version. The executable carries a manifest (`launcher/windows/oracles.manifest`) that sets its code page to UTF-8, so paths outside ASCII open as they are.

## Android

```bash
./android/build_apk.sh             # android/build-apk/the-oracles-project-debug.apk
./android/build_apk.sh release     # the release APK, signed when the release key is given
```

The Gradle project in `android/` builds, through the NDK, `libmain.so` (the launcher, whose `main` SDL calls) and `libSDL3.so` from the root `CMakeLists.txt`, and SDL 3's own Java activity loads them. The activity and the engine come from the same SDL release, `config/sdl3.json`'s: the Gradle task `fetchSdl3` downloads its archive once, checks its SHA-256, and gives its Java sources to the application and its C sources to CMake. No SDL source is in the repository. Android 10 (API 29) at least, target API 36; ABIs `arm64-v8a` (phones and handhelds) and `x86_64` (a PC's emulator). The Android Gradle plugin installs the NDK and CMake the build names when the SDK lacks them.

On Linux or macOS the script runs Gradle with an Android SDK (`ANDROID_HOME`) and a JDK 17 or later. Under WSL without `ANDROID_HOME`, it builds on the Windows side with Android Studio (its JDK, its SDK, Windows' network) from a copy of the sources kept up to date under `%LOCALAPPDATA%\oracles-android`, and brings the APK back. The project also opens in Android Studio (the `android` folder).

The debug APK is signed with the repository's debug key (`android/debug.keystore`, Android's public debug credentials): debug APKs from the CI and from any machine install over one another. Install and start one with:

```bash
adb install -r android/build-apk/the-oracles-project-debug.apk
adb shell am start -n org.theoraclesproject/.OraclesActivity
```

The launcher's standard error, the session report included, goes to Android's log, `adb logcat -s the-oracles-project`, and to `the-oracles-project.log` in the application's folder on the shared storage ([PLAYING.md](PLAYING.md#android)).

## Tests

`ctest` runs the tests without a ROM: the core, the ROM loader, its zips and BPS patches, the guest bus and its transactions, the renderer, the ghost's key, the camera, the item hotkeys, the mods' sandbox, the routes' format, the launcher's layout, settings and file cache, and the fan games' tables against their manifests. Tests that need a ROM are skipped without one, never simulated; the route suite is one of them (`oracles-routes`, see [`ROUTES.md`](ROUTES.md)).

**The layout reference.** The launcher's layout tests compare what the launcher lays out with `tests/launcher_layout_reference.json`, the measures of every text and element of its screens in the scene's pixels at 1920x1080. It is a reference file: a failing probe names itself, its frame and its expected and actual values. When a change of layout is intended, update the values of the probes it moves in that file, and the review sees what moved.

## The icon

The application's icon lives in `launcher/icon/`: its sources, the SVGs of `launcher/icon/source/` (the mark at three levels of detail, in the rounded square and in macOS' shape, and the layers of Android's adaptive icon), and the files the platforms take, generated from them and committed, so that a build needs nothing more: the Windows `.ico`, the macOS `.icns`, PNGs for Linux desktops, the window's icon (`window_icon.c`) and Android's `mipmap-*` resources. After a change of the sources, `tools/make_icons.py` writes them all again (Linux, with librsvg, cairo and ImageMagick).

## The ROM data readers' oracle

The readers of `engine/game/data/` decode room layouts (modes 0, 1, 2 and the large rooms' dictionary), tileset definitions and layouts, and graphics (modes 0 to 3 of `decompressGraphics`), in the formats of [`ROM_DATA_FORMATS.md`](ROM_DATA_FORMATS.md). No table address is written in their code: `oracles_tables_ages.c` and `oracles_tables_seasons.c` are generated by `gen_tables.py` from the symbol files of the pinned disassembly.

```bash
cd engine/game/data
make tables DISASM=/path/to/oracles-disasm
make check DISASM=/path/to/oracles-disasm ROM_AGES=/path/to/ages.gbc ROM_SEASONS=/path/to/seasons.gbc
```

`make check` decodes everything from the user's ROMs and compares byte for byte with every room of the disassembly's `rooms/<game>/small` and `large`, every `tilesetMappingsXX.bin` and `tilesetCollisionsXX.bin` of `tileset_layouts/<game>`, and every entry of every graphics header against the disassembly's own Python decompressor applied to the same ROM bytes. The empty entries of the tables (Ages' groups 6 and 7, tileset layouts `$33` to `$3f` without a header) are refused by the decoder rather than read past. The ROMs and the disassembly stay outside the repository; the disassembly's commit is `config/disasm.json`'s.

## Releasing

The product's version is in `config/version.json`, the same on every platform, and changes only at a release. To release: change that file (`1.0.0` to `1.1.0`), commit, tag the commit `vX.Y.Z` and push the tag. A build of that commit shows `v1.1.0`; any other shows its commit's short hash beside it, `v1.1.0 (be8571e)`, and CMake warns when a release tag does not match the file. On Android the `versionCode` that decides updates follows it, `MAJOR x 10000 + MINOR x 100 + PATCH` plus one for the application on mGBA, Android's default (10001 for 1.0.0, 10000 for one built on SameBoy): a release installs over the one before, and builds between two releases over one another. The application's identifier is `org.theoraclesproject` since 1.2.0, a new application on Android, which installs beside 1.1.0 rather than over it ([CHANGELOG.md](../CHANGELOG.md)). The file's `repository`, `thibautbus/top`, is the public repository whose latest release the launcher's update check asks GitHub for (`launcher/update_check.h`): a rename of that repository changes that line.

Pushing the tag starts the `Release` workflow (`.github/workflows/release.yml`). It checks the tag against `config/version.json`, builds every platform in Release with warnings as errors and RetroAchievements (the tests are the CI's, run on the same commit), and publishes a GitHub Release of the tag with eight files, which players download with their own ROM:

| Asset | Content |
| --- | --- |
| `the-oracles-project-X.Y.Z-windows.zip` | a folder with `the-oracles-project.exe`, `SDL3.dll`, `libwinpthread-1.dll`, the licences and a `README.txt`, built by `tools/build_windows.sh` (MSYS2 UCRT64) |
| `the-oracles-project-X.Y.Z-macos.zip` | `The Oracles Project.app`, universal (Apple Silicon and Intel, macOS 11 or later), assembled by `tools/make_macos_app.sh`, and a `README.txt` |
| `the-oracles-project-X.Y.Z-linux-x86_64.AppImage` | one file, made executable, that runs without installation where the system has FUSE: the executable, `libSDL3.so.0`, the licences and the `README.txt` of the archive below, the licences of the AppImage runtime and of what it links statically, with a desktop entry, the icon and AppStream metadata (`launcher/linux/`) that a desktop's AppImage integration installs; made from the same build by `tools/make_linux_appimage.sh` with the appimagetool and the runtime pinned in `config/appimage.json` |
| `the-oracles-project-X.Y.Z-linux-x86_64.tar.gz` | for a system where the AppImage does not start: a folder with `the-oracles-project` and the `libSDL3.so.0` it loads beside it (run path `$ORIGIN`), the licences, a `README.txt`, the icon and a `.desktop` file to install by hand; built on Ubuntu 22.04, the oldest runner, for the widest glibc, by `tools/make_linux_tarball.sh` |
| `the-oracles-project-X.Y.Z-linux-arm64.AppImage` | the AppImage for Linux on ARM64 (Raspberry Pi 5, Asahi Linux...), experimental, not yet tried on real hardware: the same files built natively on GitHub's ARM64 runner `ubuntu-22.04-arm`, the same Ubuntu and glibc, with the aarch64 appimagetool and runtime of `config/appimage.json` |
| `the-oracles-project-X.Y.Z-linux-arm64.tar.gz` | the archive for Linux on ARM64, from the same build |
| `the-oracles-project-X.Y.Z-android.apk` | the Android application, signed with the release key |
| `SHA256SUMS.txt` | the checksums of the seven others |

The notes come from `.github/release-notes.md`, the version put in: what the port is, and how to install each file. The desktop files are not signed by a developer and the macOS application is not notarised: the notes say how Windows' SmartScreen and macOS' first opening let them through. Under them comes what changed, the version's section of `CHANGELOG.md` (from its `## X.Y.Z (date)` heading to the next one), headed "What's new in X.Y.Z": a version is released with its section dated, the tag refused at once, before any build, while it still says `(unreleased)`, and a rehearsal's artifact holds the notes as `release-notes.md` to read before tagging. Every `README.txt` comes from `.github/release-readme.txt` through `tools/release_readme.sh`, which names in it the licences its platform's download carries, read from the files themselves.

Run by hand (Actions, Release, Run workflow), the workflow is a rehearsal: it builds the same eight files from the chosen branch and keeps them seven days as an artifact, `the-oracles-project-X.Y.Z-rehearsal`, without releasing; download it to try each file before tagging. The ARM64 files are built by the `linux (arm64)` job: where no ARM64 machine is at hand, check at least that `file` calls the archive's `the-oracles-project` and `libSDL3.so.0`, and the AppImage, `ARM aarch64`, and that the job's log shows the AppStream and desktop entry checks passing. The Android key lives in the repository's secrets, never in the code: `ORACLES_KEYSTORE_BASE64`, the keystore file in base64, and `ORACLES_KEYSTORE_PASSWORD`; `ORACLES_KEY_ALIAS` and `ORACLES_KEY_PASSWORD` only when they differ from `oracles` and the keystore's password. The Linux archive and the AppImage can be made locally from a build with the pinned SDL 3 (`patchelf` installed):

```bash
cmake -S . -B build -DORACLES_SDL3_FROM_SOURCE=ON && cmake --build build --parallel --target oracles
./tools/make_linux_tarball.sh build dist      # dist/the-oracles-project-X.Y.Z-linux-x86_64.tar.gz (linux-arm64 on ARM64)
./tools/make_linux_appimage.sh build dist     # dist/the-oracles-project-X.Y.Z-linux-x86_64.AppImage (linux-arm64 on ARM64)
```

Both hold what `tools/linux_release_files.sh` puts in them: the executable, its run path `$ORIGIN`, the SDL 3 beside it, the licences and the `README.txt`. The AppImage script downloads appimagetool and the AppImage runtime once into `build/appimage-tools`, the releases `config/appimage.json` pins for the build machine's `uname -m`, `x86_64` or `aarch64` (appimagetool 1.9.1 and the type2 runtime of 20251108, both MIT, whose two runtimes are built from the same sources and link the same libraries), and refuses a file whose SHA-256 is not the pinned one; appimagetool runs extracted, so the build machine needs no FUSE. It validates the desktop entry, and the AppStream metadata when `appstreamcli` is installed (`apt install appstream`, as the release installs it); the one note it leaves, `developer-info-missing` with AppStream 1.0, is information, not a warning. The AppImage carries no update information. The runtime it starts with is static: it needs `fusermount` or `fusermount3` and `/dev/fuse`, not `libfuse2`; elsewhere `--appimage-extract-and-run` runs it, or the archive does. To update a pin, put the new release's URLs and SHA-256 in `config/appimage.json` and remove `build/appimage-tools`.

To build a signed APK locally:

```bash
ORACLES_KEYSTORE=/path/to/release.jks ORACLES_KEYSTORE_PASSWORD=... ./android/build_apk.sh release
```

writes `android/build-apk/the-oracles-project-release.apk`; without `ORACLES_KEYSTORE` the APK is built unsigned (`the-oracles-project-release-unsigned.apk`). Under WSL the variables reach Windows through `WSLENV`, the keystore's path translated; none is written to disk. Android installs an update only when it is signed by the same key: create it once and keep it with a backup, for instance with Android Studio's `keytool`:

```bash
keytool -genkeypair -keystore release.jks -alias oracles -keyalg RSA -keysize 4096 -validity 10000
```

The licences of the embedded fonts, of SameBoy, of mGBA (with the notice that says where its source is, and its one change as a patch) and inih, of Lua and of SDL 3 are in the APK under `assets/licences/`, and beside the desktop executable. The AppImage also carries the licences of the AppImage runtime at its head and of the libraries the runtime links statically, as `AppImage-runtime-LICENSE.txt`, `libfuse-LICENSE.txt` (LGPL-2.1), `squashfuse-LICENSE.txt`, `zstd-LICENSE.txt`, `zlib-LICENSE.txt`, `musl-LICENSE.txt` and `mimalloc-LICENSE.txt`: the upstream texts at the versions the pinned runtime was built with (type2-runtime 20251108, libfuse 3.15.0, squashfuse 0.5.2, zstd 1.5.6, zlib 1.3.1, musl 1.2.5, mimalloc 2.1.7), kept in `launcher/linux/licences/`, their origin and SHA-256 in `config/appimage.json`, which `tools/make_linux_appimage.sh` checks them against. To update the runtime, read in its sources which libraries its build links and at which versions, and update those texts with it.
