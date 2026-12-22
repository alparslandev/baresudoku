# Bare Sudoku

Ad-free, tiny Sudoku for Android, iPhone, iPad, Mac, Apple TV, Apple Vision Pro, Windows and Meta Quest. Zero libraries, no permissions, no tracking, no internet.

Play in the browser at [baresudoku.com](https://baresudoku.com) (separate project: [baresudoku-web](https://github.com/alparslandev/baresudoku-web)), download the [latest Android APK](https://github.com/alparslandev/baresudoku/releases/latest/download/baresudoku.apk), or get it from [Google Play](https://play.google.com/store/apps/details?id=com.baresudoku) (Android), the [App Store](https://apps.apple.com/app/id6817510508) (iPhone, iPad, Mac, Apple TV, Vision Pro), the [Microsoft Store](https://apps.microsoft.com/detail/9N6PCVLPMQ4F) (Windows) or the [Meta Horizon Store](https://www.meta.com/experiences/1531867130013993/) (Quest).

<img src="android/screenshot.png" width="270" alt="Bare Sudoku on a phone">

## Features

- Five levels (Easy, Medium, Hard, Expert, Master). Every puzzle is solvable by pure logic, no guessing; the puzzle's difficulty rating is shown next to the level name.
- Notes, undo, erase, fill all notes (tap again to clear them); when a digit is erased or replaced, the notes it removed come back in its own cell and in the cells it sees; restart the same puzzle, and hints that explain the reasoning and name the technique, from singles, locked candidates, pairs and triples and the fish and wing patterns up to chains, almost locked sets and forcing nets at Master level.
- Digit-first entry: tap a digit key twice (or once with nothing selected) to lock it, then tap cells to place it. Cell-first entry works as usual.
- Row, column, box and same-digit highlights, mistake marking (can be turned off), automatic save, dark mode, five color themes, landscape layout.
- Corner notes (the notes button switches between center and corner notes) and six cell colors for marking patterns.
- A daily puzzle, the same one as on the web, statistics per level with a daily streak, sharing a solved puzzle, and an Explain button on hints that opens the step-by-step solver at baresudoku.com with the current board.
- A clock you can hide; it pauses after a minute without input and when the app loses focus.
- 59 languages, following the system language.

## Android (`android/`)

Plain Java, no Gradle. APK about 78 KB, Android 8 and newer. Needs Android SDK build-tools 36.0.0, platform 36 and JDK 17.

```sh
android/build.sh   # android/build/baresudoku.apk, prints the size in bytes
android/bundle.sh  # android/build/bundle/baresudoku.aab for Google Play: adds Google Play Billing for tips and the Supporter pack, needs bundletool.jar in $ANDROID_HOME/bundletool/
android/test.sh    # generator, solver and game state tests on the desktop JVM
android/quest.sh   # android/build/quest/baresudoku.apk for Meta Quest: same code and key, Android 10 and newer, opens as a window
android/huawei.sh  # android/build/huawei/baresudoku.apk for Huawei AppGallery: adds Huawei in-app purchases for tips and the Supporter pack
```

The Play and Huawei builds are the only ones with a library, used only for tips and the Supporter pack: Google Play Billing (`android/play/billing.lock`) and HMS IAP (`android/huawei/hms.lock`), both pinned with SHA-256 and downloaded at build time. Both share the support screen in `android/support/`. The Huawei build also needs the internet permission to reach its store. The GitHub and Quest packages stay library-free and need no permissions.

The signing key lives in `~/.baresudoku`; back it up, updates are only possible with the same key.

## Apple platforms (`ios/`)

The engine is C (`Sudoku.c`, `Game.c`), the interface is Objective-C drawn by hand (`BoardView.m` with one category file per topic such as `Menu.m`, `BoardDrawing.m`, `Input.m`; `main.m` only starts the app). No storyboards, no Swift, no libraries. One Xcode project, two targets: `BareSudoku` builds for iPhone, iPad, Mac (Mac Catalyst) and Apple Vision Pro; `BareSudokuTV` builds for Apple TV, where a cursor ring follows the Siri Remote (swipe or arrows to move, Select to tap, Menu to close the menu). Hardware keyboards on iPad and Mac: digits, arrows, Backspace, N notes, U undo, F fill notes, H hint, Esc unlocks a digit or opens the menu. The signed iPhone package is about 55 KB (installed about 150 KB, most of it Mach-O page alignment and the icon catalog Apple requires), the Mac package about 115 KB, the Apple TV package about 225 KB (layered icons and top shelf images). Needs Xcode 26 with the tvOS and visionOS platforms installed.

```sh
ios/test.sh        # the same engine and game state checks, compiled with clang
ios/build.sh sim   # quick simulator build: ios/build/sim/BareSudoku.app
open ios/BareSudoku.xcodeproj
bun run ipa        # archive and export a signed App Store IPA without uploading
```

The icon is generated from `ios/icon.svg` (the site favicon); `ios/store/` holds the App Store screenshots and listing text.

## Windows (`windows/`)

Win32 C++ on the same C engine as the Apple apps (`ios/*.c`), drawn with GDI+ and DirectWrite, no libraries. Texts and colors come from `ios/Language.m`, `ios/Theme.m`, `ios/Menu.m`, `ios/BoardView.h` and `ios/Texts.h` at build time. Everything in the game is open; the Microsoft Store version also offers tips and the Supporter pack as Store add-ons.

```sh
windows/build.sh    # windows/build/BareSudoku.exe, cross-compiled with mingw-w64 (Homebrew), prints the size in bytes
windows/package.sh  # windows/build/BareSudoku-<version>.msix for the Microsoft Store, unsigned (the Store signs it)
```

The package identity from Partner Center lives in `windows/identity.env`; store text and screenshots are in `windows/store/`.

## Releasing

`bun run deploy` releases everything at once: Android, iOS and web tests, one shared version number (the Android versionCode and the iOS build number are the same), APK and AAB, Apple archives and uploads, git tag and GitHub release, Google Play upload, App Store review submission, and the web game from `../baresudoku-web`. `PLATFORMS="ios mac" bun run deploy` picks the Apple platforms to archive (default: all four, `ios mac tv vision`).

The store steps need two credential files and are skipped with a notice when they are missing:

- `~/.baresudoku/asc.json`: `{"keyId": "...", "issuerId": "...", "key": "/path/AuthKey_XXXX.p8"}`, an App Store Connect API key with the App Manager role.
- `~/.baresudoku/play.json`: the Google Play service account key as downloaded from Google Cloud.

First-time store setup: `bun scripts/asc.js metadata <version> [ios|mac|tv|vision]` and `bun scripts/play.js listing` upload the texts, categories and screenshots from `ios/store/listing.json` and `android/store/listing.json`. The questionnaires (App Privacy, Data safety, content rating) have no API; the answers are in the two `metadata.md` files. Release notes for both stores come from `release-notes.json`.

Leaderboards (fastest time per level, classic games solved from scratch without hints): `bun scripts/asc.js board` shows the Game Center setup and `bun scripts/asc.js board open` creates it (capability, Game Center, five leaderboards `com.baresudoku.level1` to `level5`, names from `i18n/texts.json`, link to the editable store versions); `bun scripts/board-test.js` runs both against a local fake server. On Android only the Google Play package uses Play Games Services; its project ID and the five leaderboard IDs go in `android/play/res/values/board.xml`, and while they are empty the library does not start and the button stays hidden.

## License

GPL-3.0, see LICENSE. Releases published before 2026-12-05 were licensed under MIT.
