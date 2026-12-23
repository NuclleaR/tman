# Tasks: tman v1 - Titles and Remote Install

**Input**: Design documents from `specs/001-titles-remote-install/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: No automated tests (research R11). Each story ends with a manual check from quickstart.md.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependency on an unfinished task)
- **[Story]**: User story from spec.md
- "FBI: `path`" names the source file in Steveice10/FBI to migrate. "ftpd: `path`" means mtheall/ftpd. Clone both outside the project.
- Migration rule for every FBI task: research R1. Keep the system calls, their order and their checks; change only ownership, containers and callbacks.

---

## Phase 1: Setup

- [X] T001 Create `CMakeLists.txt` and `CMakePresets.json`: preset `3ds` with `$DEVKITPRO/cmake/3DS.cmake`, Ninja, output in `build/`; target `tman` in C++23, `-Wall -Wextra -Werror` for `src/` only, sources from `src/` by `GLOB_RECURSE CONFIGURE_DEPENDS`; link citro2d, citro3d, ctru, curl, mbedtls, zlib
- [X] T002 [P] Copy quirc from FBI: `source/libs/quirc/` to `third_party/quirc/` with its `LICENSE` and a static library in `third_party/quirc/CMakeLists.txt`
- [X] T003 [P] Add `LICENSE` (GPL-3.0) and `THIRD_PARTY.md` with origin, commit and licence text for FBI, buildtools and quirc
- [X] T004 [P] Create `meta/tman.rsf` from buildtools `3ds/template.rsf`, and `meta/icon.png` (48x48), `meta/banner.png` (256x128) and a short silent `meta/banner.wav`
- [X] T005 [P] Draw status icons (Wi-Fi levels, no Wi-Fi, battery levels, charging, title placeholder, folder, CIA) in `gfx/` and list them in `gfx/icons.t3s`
- [X] T006 Create `cmake/cia.cmake` with SMDH, banner and CIA steps (`bannertool`, `makerom`, IDs from research R3), and connect it, the 3DSX target and the icon atlas in `CMakeLists.txt` (depends on T001, T004, T005)

**Checkpoint**: `cmake --build --preset 3ds` creates `build/tman.cia` and `build/tman.3dsx` from a minimal `src/main.cpp`

---

## Phase 2: Foundational

**Blocks all user stories**

- [X] T007 [P] Create `src/system/handle.hpp`: RAII owners for `Handle`, `FS_Archive`, FS file and linear memory
- [X] T008 [P] Migrate result codes and the result-to-text table to `src/system/error.{hpp,cpp}` (FBI: `source/core/error.*`, `source/core/ui/error.c`)
- [X] T009 [P] Migrate string helpers to `src/system/text.{hpp,cpp}`, including size, unit and time formatting (FBI: `source/core/stringutil.*`, end of `source/core/ui/ui.c`)
- [X] T010 [P] Create the counted sleep lock in `src/system/sleep_lock.{hpp,cpp}` (research R7)
- [X] T011 Migrate start and exit of system services, the `am:net` fallback and the CPU time limit to `src/system/services.{hpp,cpp}`; add `mcu::HWC` as optional (FBI: `source/fbi/main.c`; depends on T008)
- [X] T012 Migrate the pause, suspend and quit events and add a worker thread class with `std::bad_alloc` handling in `src/system/task.{hpp,cpp}` (FBI: `source/core/task/task.*`; research R8, R10; depends on T007, T008)
- [X] T013 Migrate file helpers to `src/system/fs.{hpp,cpp}` (FBI: `source/core/fs.*`; depends on T007, T008)
- [X] T014 [P] Create theme colours and sizes from contracts/ui.md in `src/ui/theme.hpp`
- [X] T015 Create the citro2d layer in `src/ui/canvas.{hpp,cpp}`: both screens, rounded rectangles, icons, clipping, one-line, shortened and wrapped text, texture ownership with deletion between frames (research R4; depends on T014)
- [X] T016 Create `src/ui/input.{hpp,cpp}`: button repeat, tap and drag detection
- [X] T017 [P] Create the Wi-Fi and battery header in `src/ui/widgets/status_header.{hpp,cpp}` (research R9; depends on T015)
- [X] T018 [P] Create the two-tab toolbar with L/R and touch in `src/ui/widgets/toolbar.{hpp,cpp}` (depends on T015, T016)
- [X] T019 [P] Create the button in `src/ui/widgets/button.{hpp,cpp}` (depends on T015, T016)
- [X] T020 Create the dialog in `src/ui/widgets/dialog.{hpp,cpp}`: message, Yes/No and option list (depends on T019)
- [X] T021 Create `src/ui/app.{hpp,cpp}`: screen stack, tab change, dialog queue for workers with wait for the answer, busy state from contracts/ui.md "Dialogs" (depends on T012, T017, T018, T020)
- [X] T022 Connect services, app loop and START exit in `src/main.cpp` with two empty tabs (depends on T011, T021)

**Checkpoint**: In Azahar, the dark UI shows the header and two tabs that change with L, R and touch

---

## Phase 3: User Story 1 - Browse installed titles (P1) 🎯 MVP

**Goal**: All titles in an icon grid, details on the top screen

**Independent Test**: quickstart checks 1-4

- [X] T023 [P] [US1] Migrate SMDH and DS banner parsing to `src/titles/smdh.{hpp,cpp}` and `src/titles/ds_banner.{hpp,cpp}` (FBI: `source/core/data/smdh.*`, `source/core/data/bnr.*`)
- [X] T024 [P] [US1] Create the title type in `src/titles/title.hpp`: data-model.md `Title.id`, `Title.media`, `Title.name`, `Title.icon` and the title order defined under data-model.md "Title"
- [X] T025 [US1] Migrate title loading to `src/titles/title_list.{hpp,cpp}`: worker, cancel, batches through a locked queue, states and selection from data-model.md "TitleList" (FBI: `source/fbi/task/listtitles.*`, compare function in `source/fbi/titles.c`; depends on T012, T013, T023, T024)
- [X] T026 [P] [US1] Create the icon grid in `src/ui/widgets/icon_grid.{hpp,cpp}`: 5 columns, scrolling, drag, tap, placeholder icon, empty and loading states
- [X] T027 [P] [US1] Create label and value rows in `src/ui/widgets/info_rows.{hpp,cpp}`
- [X] T028 [US1] Create the Titles tab in `src/ui/screens/titles_screen.{hpp,cpp}`: grid, details as in FBI `task_draw_title_info`, X refresh, load error; connect it in `src/main.cpp` (depends on T025, T026, T027)

**Checkpoint**: The grid matches FBI on the console (SC-001)

---

## Phase 4: User Story 2 - Install over the network (P1)

**Goal**: Send links from FBI's PC tools and install after confirmation

**Independent Test**: quickstart checks 5-10 and 20

- [X] T029 [P] [US2] Migrate CIA, TMD and ticket parsing to `src/titles/cia.{hpp,cpp}` (FBI: `source/core/data/{cia,tmd,ticket}.*`)
- [X] T030 [P] [US2] Migrate downloads and the seed request to `src/system/http.{hpp,cpp}` without the JSON function (FBI: `source/core/http.*`)
- [X] T031 [P] [US2] Create `src/system/network.{hpp,cpp}`: Wi-Fi check, IP address and NDM lock for both servers (ftpd: `source/3ds/platform.cpp`; research R7)
- [X] T032 [P] [US2] Create the request type and link splitting in `src/install/install_request.{hpp,cpp}`: data-model.md `InstallRequest.source` and `InstallRequest.items`
- [X] T033 [US2] Migrate the copy and download worker to `src/install/data_operation.{hpp,cpp}` with cancel, speed, remaining time, retry question and sleep lock: data-model.md `Installation.state` (FBI: `source/core/task/dataop.*`; depends on T010, T012, T030)
- [X] T034 [US2] Migrate link installation to `src/install/install_links.{hpp,cpp}`: data-model.md `Installation.content`, New 3DS question, removal of the old version, firmware titles (FBI: `source/fbi/action/installurl.c`; depends on T029, T032, T033)
- [X] T035 [US2] Create the Remote Install server in `src/install/remote_server.{hpp,cpp}`: contracts/network.md "Remote Install", reading in steps (research R6), data-model.md `Server.port` and `Server.state` (FBI: `source/fbi/remoteinstall.c`; depends on T031, T032)
- [X] T036 [P] [US2] Create the progress view in `src/ui/widgets/progress_view.{hpp,cpp}`
- [X] T037 [US2] Create the installation screen in `src/ui/screens/install_screen.{hpp,cpp}`: current item, item count, progress, speed, time, B to cancel, result, refresh of the title list (depends on T034, T036)
- [X] T038 [US2] Create the Remote Install tab in `src/ui/screens/remote_screen.{hpp,cpp}`: state text from data-model.md "Server", IP, port 5000; start on first opening; connect requests to the confirmation and installation screens on both tabs in `src/main.cpp` (depends on T035, T037)

**Checkpoint**: `servefiles.py` and FBI Sender install a CIA through tman (SC-003)

---

## Phase 5: User Story 3 - Manage SD files over FTP (P2)

**Goal**: FTP access to the SD card on port 5021, one Stop/Start button

**Independent Test**: quickstart checks 11-16

- [X] T039 [P] [US3] Copy the Microsoft GSL 4.1.0 headers and licence to `third_party/gsl/`
- [X] T040 [US3] Copy the ftpd core listed in research R5 to `third_party/ftpd/` with a C++20 static library and `CLASSIC` in `third_party/ftpd/CMakeLists.txt`; add ftpd, its `posix` files and GSL to `THIRD_PARTY.md` (depends on T039)
- [X] T041 [US3] Make the five changes from research R5 in `third_party/ftpd/` and mark each changed file with a dated notice, as GPL-3.0 requires (depends on T040)
- [X] T042 [US3] Create the platform layer in `src/ftp/ftpd_platform.cpp`: thread, mutex, clock, and network functions that use `src/system/network.hpp` (ftpd: `source/3ds/platform.cpp`; depends on T031, T041)
- [X] T043 [US3] Create `src/ftp/ftp_server.{hpp,cpp}`: start, stop and status, data-model.md `Server.port` and `Server.state`, sleep lock while listening (depends on T010, T042)
- [X] T044 [US3] Add the FTP row, per-server errors and the Stop/Start button for both servers to `src/ui/screens/remote_screen.cpp`; stop both on exit in `src/main.cpp` (depends on T038, T043)
- [X] T045 [US3] On the console, download through Remote Install while the FTP server listens; if `http:C` fails, remove the NDM lock in `src/system/network.cpp` and record the result in research R7 (depends on T044)

**Checkpoint**: Files are identical after transfer (SC-005); the console does not sleep during a transfer

---

## Phase 6: User Story 4 - Install a CIA from the SD card (P2)

**Goal**: Browse the SD card and install a CIA

**Independent Test**: quickstart check 17

- [X] T046 [P] [US4] Migrate folder reading to `src/install/sd_browser.{hpp,cpp}`: folders and CIA files, CIA information on selection, data-model.md `SdEntry.kind` and `SdEntry.cia` (FBI: `source/fbi/task/listfiles.*`)
- [X] T047 [P] [US4] Migrate CIA file installation to `src/install/install_file.{hpp,cpp}`, with "Install and delete" (FBI: `source/fbi/action/installcias.c`)
- [X] T048 [P] [US4] Create the scrolling list in `src/ui/widgets/list.{hpp,cpp}`
- [X] T049 [US4] Create the browser in `src/ui/screens/sd_screen.{hpp,cpp}` and open it from the "SD files" button in `src/ui/screens/remote_screen.cpp` (depends on T046, T047, T048)

**Checkpoint**: A CIA in a nested folder installs and stays on the SD card

---

## Phase 7: User Story 5 - QR code or typed URL (P2)

**Goal**: Install from the camera or keyboard

**Independent Test**: quickstart checks 18 and 19

- [X] T050 [P] [US5] Migrate camera capture to `src/install/camera.{hpp,cpp}` (FBI: `source/core/task/capturecam.*`)
- [X] T051 [P] [US5] Migrate system keyboard input to `src/ui/keyboard.{hpp,cpp}` (FBI: `source/core/ui/kbd.*`)
- [X] T052 [US5] Create the scanner in `src/ui/screens/qr_screen.{hpp,cpp}`: camera picture, quirc decoding, X or button to switch camera (FBI: QR part of `source/fbi/remoteinstall.c`; depends on T002, T050)
- [X] T053 [US5] Connect the "Scan QR code" and "Enter URL" buttons in `src/ui/screens/remote_screen.cpp` to the shared confirmation and installation (depends on T051, T052)

**Checkpoint**: The same CIA installs from a QR code and from a typed link (SC-004)

---

## Phase 8: User Story 6 - Launch or delete a title (P2)

**Goal**: Actions for the selected title

**Independent Test**: quickstart check 21

- [X] T054 [P] [US6] Migrate launch, delete and delete with ticket to `src/titles/title_actions.{hpp,cpp}` (FBI: `source/fbi/action/launchtitle.c`, `source/fbi/action/deletetitle.c`)
- [X] T055 [US6] Add the action dialog, confirmation, result and refresh to `src/ui/screens/titles_screen.cpp`; only Launch for a game card or a system title (depends on T054)

**Checkpoint**: No deletion runs without confirmation (SC-006)

---

## Phase 9: Release feedback

**Goal**: Changes that the user asked for after trying the app on a console

**Independent Test**: quickstart checks 1, 2, 21 and 27

- [X] T061 [US1] Leave out system titles without a name and an icon in `src/titles/title_list.cpp` (FR-006)
- [X] T062 [US1] Show a progress bar with a counter instead of the grid while titles load, in `src/titles/title_list.{hpp,cpp}` and `src/ui/screens/titles_screen.cpp`: at the start, after X, an installation and a deletion
- [X] T063 [US6] Launch without a confirmation; ask only while an FTP transfer runs, and say that launching stops it, in `src/ui/screens/titles_screen.cpp` (FR-011)
- [X] T064 [US1] Also leave out system titles whose icon has only one colour, in `src/titles/title_list.cpp` (FR-006)
- [X] T065 Fill the battery icon by the exact percentage in `src/ui/widgets/status_header.cpp` (FR-004)
- [X] T066 Show the version and build time next to the app name, in `src/system/version.{hpp,cpp}`, `src/ui/widgets/status_header.{hpp,cpp}` and `CMakeLists.txt` (FR-004)
- [X] T067 Add Cancel to the title actions, and close every dialog by a tap outside it, in `src/ui/widgets/dialog.{hpp,cpp}` (FR-003)

**Checkpoint**: The user accepts the changes on the console

---

## Phase 10: Polish

- [X] T056 [P] Write `README.md`: purpose, build, installation, use, the open FTP access warning, credits, licence
- [X] T057 Add short transitions for tabs, selection and dialogs in `src/ui/app.cpp`, `src/ui/widgets/icon_grid.cpp` and `src/ui/widgets/dialog.cpp`
- [X] T058 Dropped on 2026-12-23, not checked: nobody has an Old 3DS for it. It was: check on an old 3DS that the UI stays responsive during an installation and during an FTP transfer; adjust priorities in `src/system/task.cpp` and `src/ftp/ftpd_platform.cpp` if needed
- [X] T059 Check that `THIRD_PARTY.md` covers every copied or linked library, including curl, mbedTLS, zlib, libctru, citro2d and citro3d
- [ ] T060 Run all checks in `specs/001-titles-remote-install/quickstart.md` except check 25 (no DS card), get the user's approval of the look (SC-008), and record deviations in `specs/001-titles-remote-install/plan.md`

---

## Dependencies & Execution Order

```text
Setup → Foundational → US1 → US2 ─┬→ US3
                        │         ├→ US4
                        │         └→ US5
                        └→ US6
All stories → Polish
```

- **US1** needs only the foundation.
- **US2** uses the title list from US1 only to refresh the grid.
- **US3, US4, US5** need the Remote Install tab from US2. US4 and US5 also need its installation worker and screen.
- **US6** needs only US1.
- T044, T049 and T053 all edit `remote_screen.cpp`: do them one after another.

## Parallel Examples

- **Setup**: T002, T003, T004, T005
- **Foundation**: T007-T010 and T014; then T017, T018, T019
- **US1**: T023, T024, T026, T027
- **US2**: T029, T030, T031, T032, T036
- **US3**: T039 with any task of US4 or US5
- **US4**: T046, T047, T048
- **US5**: T050, T051
- **US6**: T054 with any task of US2

## Implementation Strategy

1. **MVP**: Setup, Foundation and US1. Stop, check the grid and the look on the console.
2. **Main function**: US2. The app can now replace FBI for network installation.
3. **Then**: US3, US4, US5, US6, each checked on the console before the next.
4. **Finish**: Polish and the full quickstart run.

Tick each task when it is verified, not in groups. Commit only when the user asks.
