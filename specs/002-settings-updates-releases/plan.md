# Implementation Plan: Settings, updates and releases

**Branch**: `main` | **Date**: 2026-12-22 | **Spec**: [spec.md](./spec.md)

## Summary

tman gets a settings screen, a hint bar, its own update, and a GitHub workflow that publishes a release for each version tag. The settings are a text file on the SD card. The update finds the newest release by GitHub's redirect and uses the existing link installation for the CIA. The workflow follows the user's `3DSaveSync` and `fbi-sender`.

## Technical Context

**Language/Version**: C++23 (devkitARM GCC 16.1); YAML and shell for the workflow

**Primary Dependencies**: As in 001. No new library

**Storage**: `/3ds/tman/settings.ini` on the SD card

**Testing**: Azahar for the UI, settings and servers; a real console for the update; GitHub for the workflow ([quickstart.md](./quickstart.md))

**Target Platform**: Nintendo 3DS family with custom firmware; `.cia` and `.3dsx`; GitHub Actions for releases

**Project Type**: Single native console application

**Performance Goals**: The check at start does not delay the first frame, the title list or the servers noticeably

**Constraints**: Those of 001; 192 px of content between the toolbar and the hint bar

**Scale/Scope**: 7 settings, 2 new screens (Settings, About), 1 workflow

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

`.specify/memory/constitution.md` is still the empty template, so it defines no gates. **Pass**, before and after design.

## Project Structure

### Documentation (this feature)

```text
specs/002-settings-updates-releases/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── release.md
│   ├── settings-file.md
│   └── ui.md
├── checklists/requirements.md
└── tasks.md             # created by /speckit-tasks
```

### Source Code (repository root)

```text
.github/workflows/release.yml       # new: build and publish for a tag v*
tools/build-cia-tools.sh            # new, from 3DSaveSync: makerom and bannertool
gfx/                                # new icon: gear
src/
├── main.cpp                        # loads settings, passes argv[0]
├── system/
│   ├── settings.{hpp,cpp}          # new: read, check and save
│   ├── version.{hpp,cpp}           # parse and compare versions
│   ├── http.{hpp,cpp}              # last address of a redirect
│   └── fs.{hpp,cpp}                # rename a file, date of a file, the console's folder
├── update/                         # new
│   ├── update_check.{hpp,cpp}      # background check and its state
│   └── replace_3dsx.{hpp,cpp}      # download to a new file, then rename
├── titles/title_list.{hpp,cpp}     # hidden titles, order
├── titles/install_dates.{hpp,cpp}  # new: dates of the titles on the SD card
├── install/remote_server.{hpp,cpp} # port as a parameter
├── ftp/ftp_server.{hpp,cpp}        # port as a parameter, Disabled
└── ui/
    ├── app.{hpp,cpp}               # hint bar, SELECT, gear
    ├── widgets/                    # toolbar with the gear, hint_bar
    └── screens/                    # settings_screen, about_screen; hints for all
third_party/ftpd/                   # port as a parameter of FtpConfig
```

**Structure Decision**: As in 001: `system/`, `update/`, `titles/` and `install/` do not include `ui/`. The settings are one object in `main.cpp` that is passed to the parts that need it. The updater has its own folder, because it uses both the HTTP code and the installation.

## Implementation Order

Each step ends with something visible in the emulator, on the console or on GitHub.

1. **Fresh build**: find why configuring a fresh copy does not find Ninja, and fix it (research R10).
2. **Hint bar**: the bar and the changed layouts. First, because all later screens need the final space. Its texts (User Story 4) come after step 5, when the screens exist.
3. **Settings**: the file, the screen, the ports, FTP on or off, the start with the app, "Restart servers" (User Story 1).
4. **Release workflow** (User Story 2).
5. **Update**: the check, the mark, the CIA and the 3DSX (User Story 3).
6. **Grid settings**: hidden titles, order by size and by date (User Story 5).
7. **About** (User Story 6), after `THIRD_PARTY.md` of 001 (T059).

The first published version should already contain step 5, so that its users can update from the app.

## Risks

| Risk | Handling |
|------|----------|
| A failed CIA update can leave the console without tman | The confirmation warns; "Retry?" stays available while the app runs; the QR code of the release installs it again through FBI (R3) |
| The system refuses GitHub's TLS | The existing curl fallback; check on the console (R1) |
| GitHub changes the redirect | The check fails with a reason; the rest of the app is not affected |
| A copied SD card gives titles the date of the copy | Accepted; new installations get the right date (R9) |
| The CI container differs from the local tools | Build once in the same container before the first tag (R10) |
| The hint bar makes screens too full | Checks 10 and 11 on every screen; the user approves the look |

## Deviations

- 2026-12-22: T001 needed no change in the project. The user's `PATH` has an entry with terminal colour codes, and the `[` in it breaks the list that devkitPro's CMake file builds. A fresh copy builds without that entry (research R10).
- 2026-12-22: Until T031, only the settings screen has a text in the hint bar. The bar is empty on the other screens.
- 2026-12-22: T017 passed in the emulator. Azahar's own keyboard window replaces the number pad and does not show the current port, so the console must confirm the number pad (T045).
- 2026-12-23: The question before a CIA update no longer says that the old version is removed first. The code does not delete the title of the running app (research R3).
- 2026-12-23: T030 passed in the emulator with a temporary build that reads the server's address from the SD card. Azahar starts a 3DSX without the Homebrew Launcher's data, so the build also set the path of the 3DSX. The real path from `argv[0]` and an update of the running CIA need the console (T046).
- 2026-12-23: The hint for "Check for updates" is "A: Check" or "A: Update" instead of "A: Change", because each hint must be true (SC-007).
- 2026-12-23: Installation dates are read only for the order by date, not always (research R9). T038 passed with a temporary build that made up the dates, because Azahar has none. In Azahar the order by date is therefore the order by name.
- 2026-12-23: "About" also names the linked libraries, because FR-022 asks for all code that tman uses.
- 2026-12-23: T042 passed: GitHub refused the tag `v0.1.0` on a commit outside `main` and the tag `v9.9.9` with a wrong version, both with the reason and without a release. The test tags were deleted. T043 passed: `v0.1.0` was published in two minutes with the CIA, the 3DSX, the QR code and the notes, and the QR code leads to the CIA.
- 2026-12-23: The release notes and the README name the update from tman first, and another title manager such as FBI only for the first installation. The notes of `v0.1.0` were published with the older text.
- 2026-12-23: Feedback from the user on 0.1.0: settings with two values are switches; the build time (T066 of 001) is gone from the header and from "About", and no build number replaces it; the bar at the top of a screen shows an arrow instead of "B", because the hint bar already names the button.
- 2026-12-23: Also on the user's feedback, "A: Actions" and "A: Select" are gone from the hint bar. A stays only where it names a specific action, such as "A: Install".
- 2026-12-23: On the user's feedback, START also closes the app from the settings and "About". Each change is already saved then.
- 2026-12-23: On the console, 0.1.2 turned wireless on at start and off after START, but closing it from the HOME Menu hung at "closing". Even the power button did not work then. The cause is older than wireless and is in every version since 0.1.0: `Canvas::~Canvas()` waited with `C3D_FrameSync()` for the next frame. citro3d stops counting frames when HOME suspends the app, and a close from the HOME Menu does not start the count again, so the wait never ended. The app now waits only while it has the right to the GPU, as libctru's `gfxExit()` does (T058). Nobody had checked this exit on the console before.
- 2026-12-23: Before the cause of the hang was known, the user decided that only START turns wireless off again. With the cause fixed, the user asked to turn it off on every exit (T057). In 0.1.2 a close from the HOME Menu never reached this code, so the console had to confirm it. The user confirmed with 0.1.3 that closing from the HOME Menu works and turns wireless off (T059). After launching a title wireless stayed on, probably because the system ends the app before its cleanup, so the app now turns it off before the launch (T060). The app does not wait for `nwm::EXT` when the HOME Menu holds it; wireless then stays on.
- 2026-12-23: The user confirmed on the console that tman installs a release by its QR code (T044, quickstart check 16). This was the first update of tman, before the user updated it from the settings.
- 2026-12-23: The user does not use the 3DSX, so its update (quickstart check 20) passed only in the emulator (T030) and is not checked on the console.
- 2026-12-23: The user found that launching the title of an update crashes the whole console, in tman as in FBI. Launch is now offered only for applications (FR-025, T062). The category in the title ID decides: 0x0008 means that the title cannot be executed (updates, DLC, data), and 0x0020 marks applets and modules. The rule for applets and modules was added without a crash report, because they are not applications either. This replaces "only Launch" for system titles in feature 001.
- 2026-12-23: Added on the user's request (FR-026, T064): deleting a game can also delete its update and DLC, which FBI does not offer. They are found by the title ID. An update has the same lower half as the game. DLC has the same unique ID, but its last two digits are an index (3dbrew, "Title list/DLC"). The user saw equal lower halves for all titles on the console; no DLC with another index was available there. A demo does not count as the game. The game is deleted first, so a failure there leaves everything in place. Cleaning up orphaned tickets is an idea of the user for another feature.
- 2026-12-23: Added on the user's request (FR-023, T053 to T056): the app turns wireless on at start if it is off, and off again at exit. An Old 3DS is left alone, because its switch decides. Azahar always has Wi-Fi, so only the console can confirm the two calls (T056). It uses `NWMEXT_ControlWirelessEnabled`, the command of the HOME Menu on New 3DS models. The system refuses to turn on wireless that is on, so a success shows that it was off. After a crash, wireless stays on. The check for updates at start now waits for Wi-Fi instead of being skipped, because the connection comes later.
- 2026-12-26: On the console, the update to 0.2.0 from the app failed with 0xD8E08027, "Invalid or outdated title version". makerom 0.19.0 loses the minor part of the title version, so the CIA of 0.1.5 has version 5 and the one of 0.2.0 has version 0. The system refuses a lower version for the running app, because tman does not delete its own title first (research R3). For other titles this does not matter, because the old one is deleted. The cause is in makerom: `version.h` defines `VER_MINOR` as 19, its own version, and this replaces the index 1 in `user_settings.c`. `tools/build-cia-tools.sh` now renames these names before the build (T066). The published CIA of 0.2.0 stays wrong, so a new version is needed (T067). A local build with an unchanged makerom still writes the wrong version.
