# Tasks: Settings, updates and releases

**Input**: Design documents from `specs/002-settings-updates-releases/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: No automated tests were requested. Each story ends with a check in the emulator. Checks that need the console or GitHub are together in Phases 9 and 10, so that a story does not stay open because of them.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no unfinished dependency)
- **[Story]**: The user story from spec.md
- Tick a task when its code is written, used by the app and builds; tick a check when it passed

---

## Phase 1: Setup

- [X] T001 Find why configuring a fresh copy does not find Ninja, and fix it in `CMakePresets.json` or `justfile`, so that `just build` works in a fresh clone (research R10)
- [X] T002 [P] Draw the gear icon `gfx/gear.png` in the style of the other icons and add it to `gfx/icons.t3s`

**Checkpoint**: A fresh copy builds with `just build`.

---

## Phase 2: Foundational

**Purpose**: The space for the hint bar and the stored settings, which the stories need

- [X] T003 Add the bar's height to `src/ui/theme.hpp`, create `src/ui/widgets/hint_bar.{hpp,cpp}` (one text, smaller when it is too wide), add `hints()` to `Screen` in `src/ui/app.hpp`, and draw the bar on every screen in `src/ui/app.cpp` (research R8)
- [X] T004 Make the content end above the bar in `src/ui/screens/titles_screen.cpp`, `src/ui/screens/sd_screen.cpp`, `src/ui/screens/remote_screen.cpp`, `src/ui/screens/qr_screen.cpp` and `src/ui/screens/install_screen.cpp`, and center dialogs above it in `src/ui/widgets/dialog.cpp` (after T003)
- [X] T005 [P] Add renaming a file on the SD card to `src/system/fs.{hpp,cpp}`
- [X] T006 Create `src/system/settings.{hpp,cpp}`: read, check and save the file from `contracts/settings-file.md`, with the values, standards and rules in `data-model.md` for `Settings.remote_port`, `Settings.ftp_port`, `Settings.ftp_enabled`, `Settings.start_servers_with_app`, `Settings.check_updates_at_start`, `Settings.show_hidden_titles` and `Settings.title_order`; a failed save keeps the old values and returns the reason (after T005)
- [X] T007 Load the settings in `src/main.cpp` and pass the one object to the screens that need it (after T006)

**Checkpoint**: The app works as before, with an empty bar at the bottom and nothing hidden behind it.

---

## Phase 3: User Story 1 - Change settings (P1) 🎯 MVP

**Goal**: A settings screen with the server settings, and servers that follow them.

**Independent Test**: Change both ports, restart the servers, connect to the new ports, restart the app and connect again.

- [X] T008 [P] [US1] Add entry of a number of up to five digits with the system's number pad to `src/ui/keyboard.{hpp,cpp}` (research R6)
- [X] T009 [P] [US1] Make the port a parameter of `RemoteServer::start()` in `src/install/remote_server.{hpp,cpp}`
- [X] T010 [P] [US1] Make the port a parameter of `FtpConfig::create()` in `third_party/ftpd/include/ftpConfig.h` and `third_party/ftpd/source/ftpConfig.cpp`, and pass it through `ftpServer.h` and `ftpServer.cpp`; describe the change where the other changes to ftpd are recorded
- [X] T011 [US1] Make the port a parameter of `ftp::Server::start()` in `src/ftp/ftp_server.{hpp,cpp}`, and add the state `Disabled` to `src/system/server_state.hpp` (after T010)
- [X] T012 [US1] Add the gear to `src/ui/widgets/toolbar.{hpp,cpp}`, and open the settings with it and with SELECT in `src/ui/app.{hpp,cpp}`, only from a tab without an open dialog (after T002)
- [X] T013 [US1] Create `src/ui/screens/settings_screen.{hpp,cpp}` with the rows for the ports, FTP and the start with the app, the explanations on the top screen, the back bar, and the dialogs for a refused value and a failed save from `contracts/ui.md`; the rules for the ports are `data-model.md` `Settings.remote_port` and `Settings.ftp_port` (after T007, T008, T012)
- [X] T014 [US1] Show the restart message once when the user leaves the settings after a server setting changed while the servers run, in `src/ui/screens/settings_screen.cpp` (after T013)
- [X] T015 [US1] Keep the values in use in `src/ui/screens/remote_screen.{hpp,cpp}` (`data-model.md` `ServerConfig.remote_port`, `ServerConfig.ftp_port`, `ServerConfig.ftp_enabled`): "Restart servers", the question during an FTP transfer, the ports in use, and "Off" for FTP (after T009, T011, T013)
- [X] T016 [US1] Start the servers with the app when the setting is on, in `src/ui/screens/remote_screen.cpp` and `src/main.cpp` (after T015)
- [X] T017 [US1] Check in the emulator: quickstart checks 1 to 9, and that the servers work as before without a settings file (SC-008)

**Checkpoint**: The settings work. The app can be used without the later stories.

---

## Phase 4: User Story 2 - Publish a release (P1)

**Goal**: A pushed version tag creates a release.

**Independent Test**: Push a tag that matches the version, then install the release by its QR code.

- [X] T018 [P] [US2] Copy `tools/build-cia-tools.sh` from the user's `3DSaveSync` (makerom 0.19.0 and bannertool at the same commit)
- [X] T019 [US2] Build tman in the container `devkitpro/devkitarm:20260610` on this computer; fix differences from the local tools in `CMakeLists.txt` or `cmake/cia.cmake`, or choose another container version with the user (after T001, T018)
- [X] T020 [US2] Write `.github/workflows/release.yml`: the tag checks with the messages from `contracts/release.md` (`data-model.md` `Release.tag`), the build, a check that both packages exist, the QR code, the notes, and `gh release create --verify-tag --generate-notes`; only the last job can write (`data-model.md` `Release.files`) (after T019)
- [X] T021 [US2] Run the two tag checks locally against a right tag, a wrong version and a commit outside `main`, without pushing anything (after T020)

**Checkpoint**: The workflow is ready. Its first real run is in Phase 9.

---

## Phase 5: User Story 3 - Update the app (P1)

**Goal**: The app finds a newer release and installs it.

**Independent Test**: Install an older version, publish a newer one, update from the settings, and check the version in the header.

- [X] T022 [P] [US3] Add a function that follows redirects and returns the last address, with the same curl fallback as `download()`, to `src/system/http.{hpp,cpp}` (research R1)
- [X] T023 [P] [US3] Add reading `v<major>.<minor>.<patch>` and comparing versions to `src/system/version.{hpp,cpp}` (research R2)
- [X] T024 [US3] Create `src/update/update_check.{hpp,cpp}`: a background job with the states and transitions of `data-model.md` `UpdateState`, and one constant for the project's address (after T022, T023)
- [X] T025 [US3] Start the check after the first frame when the setting is on and Wi-Fi works, and show the mark on the gear, in `src/main.cpp`, `src/ui/app.{hpp,cpp}` and `src/ui/widgets/toolbar.{hpp,cpp}` (after T024)
- [X] T026 [US3] Add the rows "Check for updates at start" and "Check for updates" to `src/ui/screens/settings_screen.cpp` (after T024)
- [X] T027 [US3] Update a CIA through `src/ui/screens/install_screen.{hpp,cpp}` with the update's own question and success message from `contracts/ui.md`; the refusal during an FTP transfer stays (after T026)
- [X] T028 [US3] Create `src/update/replace_3dsx.{hpp,cpp}`: download to `<file>.new`, rename as in research R3, and restore the old name when a rename fails; detect the package and the path from `argv[0]` in `src/main.cpp` (after T005)
- [X] T029 [US3] Show the 3DSX update with progress and Cancel, using the existing installation screen, and refuse a copy that is not on the SD card, in `src/ui/screens/settings_screen.cpp` and `src/ui/screens/install_screen.{hpp,cpp}` (after T027, T028)
- [X] T030 [US3] Check in the emulator with a temporary build that asks a local server: quickstart checks 18, 20 and 21, a newer and an older published version, a release without the file, and an address without releases

**Checkpoint**: The app can update itself from a test server.

---

## Phase 6: User Story 4 - See which buttons work (P2)

**Goal**: The bar shows the right buttons everywhere.

**Independent Test**: Open every screen and compare the bar with what the buttons do.

- [X] T031 [US4] Return the texts from `contracts/ui.md` in all files of `src/ui/screens/`, changing with the state (loading titles, folder or CIA file)
- [X] T032 [US4] Show the dialog's own hints while a dialog is open, in `src/ui/widgets/dialog.{hpp,cpp}` and `src/ui/app.cpp`
- [X] T033 [US4] Check in the emulator: quickstart checks 10 and 11 on every screen and dialog

**Checkpoint**: Each listed button does what the bar says.

---

## Phase 7: User Story 5 - Choose what the grid shows (P3)

**Goal**: Hidden system titles and three orders.

**Independent Test**: Turn on the hidden titles and find a module; order by size and compare the first titles.

- [X] T034 [P] [US5] Add reading the date of a file and the console's folder in `Nintendo 3DS` to `src/system/fs.{hpp,cpp}` (research R9)
- [X] T035 [US5] Keep the hidden titles in the list with a mark, and read the installation date (`data-model.md` `Title.hidden`, `Title.installed_at`), in `src/titles/title.hpp` and `src/titles/title_list.{hpp,cpp}` (after T034)
- [X] T036 [US5] Order and filter the grid as in `data-model.md` "Grid order", and keep the selected title, in `src/titles/title_list.{hpp,cpp}` and `src/ui/screens/titles_screen.{hpp,cpp}` (after T035)
- [X] T037 [US5] Add the rows "Show hidden titles" and "Sort titles by" to `src/ui/screens/settings_screen.cpp` (after T036)
- [X] T038 [US5] Check in the emulator: quickstart checks 12 and 13, and that loading does not take noticeably longer because of the dates

**Checkpoint**: The grid follows the settings.

---

## Phase 8: User Story 6 - Read about the app (P3)

**Goal**: The version, the address and the credits in the app.

**Independent Test**: Compare "About" with `THIRD_PARTY.md`.

- [X] T039 [US6] Create `src/ui/screens/about_screen.{hpp,cpp}` with the content from `contracts/ui.md`, and open it from `src/ui/screens/settings_screen.cpp` (after T059 of feature 001, which checks `THIRD_PARTY.md`)
- [X] T040 [US6] Check in the emulator: quickstart check 22

**Checkpoint**: All stories work in the emulator.

---

## Phase 9: First release

**Purpose**: The checks that need GitHub. The user must approve each push of a commit or a tag.

- [X] T041 Describe the settings, the update and the way to publish a version in `README.md` (after T056 of feature 001)
- [X] T042 Push a tag on another branch and a tag with a wrong version, see that both runs fail with the reason and create no release, and delete the test tags (quickstart check 14)
- [X] T043 Publish the first version by its tag and check the release's files and notes (quickstart check 15)

---

## Phase 10: Console

**Purpose**: The checks that need the user's console

- [X] T044 The user installs the release by its QR code (quickstart check 16)
- [ ] T045 The user checks the settings, the servers, the hints and the grid (quickstart checks 1, 2, 5 to 13)
- [ ] T046 Publish a second version, and the user updates the CIA from the app (quickstart checks 17 to 19). The 3DSX is checked only in the emulator (T030), because the user does not use it
- [ ] T047 Record deviations and confirmations in `specs/002-settings-updates-releases/plan.md`

---

## Phase 11: Requests after the first release

**Purpose**: What the user asked for on 2026-12-23, after using 0.1.0 on the console

### Published in 0.1.1

- [X] T048 Draw a switch for the settings that are on or off, in `src/ui/widgets/list.{hpp,cpp}`, `src/ui/theme.hpp` and `src/ui/screens/settings_screen.{hpp,cpp}` (FR-002)
- [X] T049 Show only the version in the header and in "About", without the build time, in `src/system/version.{hpp,cpp}`, `src/ui/widgets/status_header.hpp`, `src/ui/screens/about_screen.cpp` and `CMakeLists.txt` (FR-022)
- [X] T050 Show an arrow instead of "B" next to the name of a screen, in `src/ui/widgets/back_bar.cpp`
- [X] T051 Leave A out of the hints where it only selects, in `src/ui/screens/titles_screen.cpp`, `src/ui/screens/remote_screen.cpp` and `src/ui/widgets/dialog.cpp` (FR-019)

### Published in 0.1.2

- [X] T052 Let START close the app from the settings and "About" too, in `src/ui/app.{hpp,cpp}` and both screens, and check in the emulator that a change made just before is saved and that START does nothing in a dialog (FR-024)
- [X] T053 Create `src/system/wireless.{hpp,cpp}`, which turns wireless on at start and off at exit only if it was off, and only on New 3DS models, and use it in `src/main.cpp` (FR-023)
- [X] T054 Let the update check at start wait until Wi-Fi connects, in `src/update/update_check.{hpp,cpp}` (after T053)
- [X] T055 Check in the emulator: start, update check and exit with Wi-Fi on; an update check without Wi-Fi; and an update check when Wi-Fi connects later
- [X] T056 The user checks on the console with wireless off before the start: Wi-Fi connects, Remote Install shows the address, and START turns wireless off again (FR-023)

### Published in 0.1.3

- [X] T057 Turn wireless off at exit without waiting for a service that the HOME Menu may hold, in `src/system/wireless.cpp` (FR-023)
- [X] T058 Fix the hang of the console after closing the app from the HOME Menu, in `src/ui/canvas.cpp`, and check it in the emulator in the same state with the old and the new code
- [X] T059 The user checks on the console that closing from the HOME Menu works after tman turned wireless on, and turns it off again (FR-023)

### Published in 0.1.4

- [X] T060 Turn wireless off before a title is launched, and on again if the launch fails, in `src/system/wireless.{hpp,cpp}`, `src/ui/screens/titles_screen.{hpp,cpp}` and `src/main.cpp`, because it stayed on in 0.1.3 (FR-023)
- [ ] T061 The user checks on the console: launching a title works after tman turned wireless on and turns it off again, START still does so too, and wireless that was on before the start stays on (FR-023)
- [X] T062 Offer Launch only for titles that the console can launch, in `src/titles/title.hpp` and `src/ui/screens/titles_screen.cpp`, because launching an update crashed the console, and check in the emulator the menus of an application, an update, DLC, a system application and an applet (FR-025)
- [ ] T063 The user checks on the console that an update and DLC do not offer Launch, and that a game, a system application and DSiWare still do (FR-025)

### For 0.1.5

- [X] T064 Offer to delete the update and DLC together with their game, in `src/titles/title.hpp`, `src/ui/widgets/dialog.{hpp,cpp}` and `src/ui/screens/titles_screen.cpp`, and check in the emulator all choices, with and without tickets, and that titles of other games and a demo stay (FR-026)
- [ ] T065 The user checks on the console that deleting a game offers its update and DLC, and that each choice deletes only what it says (FR-026)

### After 0.2.0

- [X] T066 Correct the lost minor part of the title version in makerom, in `tools/build-cia-tools.sh`, because the console refused the update from 0.1.5 to 0.2.0, and check the version inside a CIA made with the tools of this script
- [ ] T067 Publish a version with the right title version, and the user updates to it from the app (quickstart check 19)

---

## Dependencies & Execution Order

- **Setup → Foundational → stories.** Phase 2 blocks all stories except User Story 2, which needs only T001.
- **User Story 1**: needs Phase 2.
- **User Story 2**: independent of the other stories.
- **User Story 3**: needs the settings screen (T013). Its code does not need User Story 2, because T030 uses a local server.
- **User Story 4**: after the screens of the other P1 stories, so that their texts are written once. The screens of User Story 6 add their own text.
- **User Stories 5 and 6**: need T013.
- **Phase 9**: after User Stories 2 and 3, because the first version must be able to update itself. **Phase 10**: after T043.
- Outside this feature: T039 needs T059 of 001, and T041 needs T056 of 001.

## Parallel Examples

- Setup: T001 and T002
- Foundational: T005 with T003
- User Story 1: T008, T009 and T010
- User Story 2: T018, and the whole story next to User Story 1
- User Story 3: T022 and T023

## Implementation Strategy

1. **MVP**: Phases 1 to 3 give the settings with the ports.
2. **Release and update**: Phases 4 and 5.
3. **Hints, grid, About**: Phases 6 to 8, each one can be left for a later version.
4. **Publish**: Phase 9, then the console checks in Phase 10.
