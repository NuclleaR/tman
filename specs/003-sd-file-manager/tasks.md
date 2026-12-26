# Tasks: SD file manager

**Input**: Design documents from `specs/003-sd-file-manager/`

**Prerequisites**: [plan.md](./plan.md), [spec.md](./spec.md), [research.md](./research.md), [data-model.md](./data-model.md), [contracts/ui.md](./contracts/ui.md), [quickstart.md](./quickstart.md)

**Tests**: The specification asks for no automated tests. Each story ends with checks from quickstart.md in the emulator. The checks that need the user's console are separate tasks in the last phase, one topic each.

**Format**: `[ID] [P?] [Story] Description`. [P] means that the task can run in parallel, because it changes other files and does not wait for an open task.

---

## Phase 1: Setup

- [x] T001 [P] Draw the icons `gfx/file.png`, `gfx/menu.png` and `gfx/check.png` in the style of `gfx/folder.png`, and add them to `gfx/icons.t3s` and to `Icon` in `src/ui/canvas.{hpp,cpp}`
- [x] T002 [P] Write a check script in the scratchpad that prepares an SD folder with test files for Azahar, compares names and checksums of the whole folder before and after a case, and prints every difference

---

## Phase 2: Foundational

**Purpose**: Parts that all stories use

- [x] T003 Let `replace_sd_file` in `src/system/fs.{hpp,cpp}` use a free temporary name, so that it never deletes a file of the user (R4); check that saving settings and the 3DSX update still work
- [x] T004 [P] Make `src/ui/widgets/toolbar.{hpp,cpp}` and `src/ui/app.{hpp,cpp}` work with three tabs; L and R go to the previous and next tab and stop at the ends (R9)
- [x] T005 Move `src/install/sd_browser.{hpp,cpp}` to `src/files/file_browser.{hpp,cpp}`; list all files with data-model.md `Item.kind`, `Item.hidden` and `Item.size`; keep reading in the worker
- [x] T006 [P] Give `src/ui/widgets/list.{hpp,cpp}` an adjustable row height, a mark in place of the icon, and an event for a tap on the icon; the settings keep 34 px

**Checkpoint**: The app builds, and Titles, Remote Install and the settings work as before

---

## Phase 3: User Story 1 - Browse the SD card in its own tab (P1)

**Goal**: The Files tab in the standard layout and view replaces "SD files"

**Independent test**: Open the tab, go into nested folders and back, compare the list with the card, install a CIA

- [x] T007 [P] [US1] Create `src/ui/widgets/action_grid.{hpp,cpp}`: buttons in 3 columns at fixed places, dim when not possible, moved and pressed with buttons or touch
- [x] T008 [US1] Create `src/ui/screens/files_screen.{hpp,cpp}` with the files as a list on the top screen, the path bar, and the details and actions on the bottom screen; the actions so far are Install and Refresh (contracts/ui.md, "files at the top")
- [x] T009 [US1] Keep the folder and the selection between tabs, read the card at the first opening and on each return, and keep the position when the selected item is gone, as in data-model.md `Browser.folder`, `Browser.selected` and `Browser.state` (R13), in `src/files/file_browser.cpp` and `src/ui/screens/files_screen.cpp`
- [x] T010 [US1] Add the tab in `src/main.cpp`; remove the "SD files" button from `src/ui/screens/remote_screen.{hpp,cpp}`, and remove `src/ui/screens/sd_screen.{hpp,cpp}`
- [x] T011 [US1] Check in the emulator: quickstart checks 1, 2 and 3, and a question from the network over the Files tab

**Checkpoint**: Everything that "SD files" could do works in the new tab

---

## Phase 4: User Story 2 - Copy, move, rename, delete and create (P1)

**Goal**: The operations on one file or folder

**Independent test**: Each operation with a file and with a folder that has contents, compared on the PC

- [x] T012 [P] [US2] Add to `src/system/fs.{hpp,cpp}`: check a name (R10), check whether a path exists, create a folder, rename or move a file or folder, and read the free space and cluster size (R6)
- [x] T013 [P] [US2] Add one line with an initial text to `src/ui/keyboard.{hpp,cpp}`
- [x] T014 [P] [US2] Add options in two columns with "Cancel" below to `src/ui/widgets/dialog.{hpp,cpp}` (R7)
- [x] T015 [US2] Create `src/files/file_operation.{hpp,cpp}` with the worker, the scan and Delete: data-model.md `Operation.kind`, `Operation.totals`, `Operation.progress` and `Operation.result`; Cancel, HOME Menu and sleep lock as in `src/install/data_operation.cpp` (R5)
- [x] T016 [US2] Create `src/ui/screens/file_operation_screen.{hpp,cpp}` with the progress, Cancel and the result, and block FTP transfers during it (R14)
- [x] T017 [US2] Add Delete with its question to `src/ui/screens/files_screen.cpp` (after T015 and T016)
- [x] T018 [US2] Add New folder and Rename to `src/ui/screens/files_screen.cpp`, also a rename that changes only the case; the new item is selected (after T012 and T013)
- [x] T019 [US2] Add Copy to `src/files/file_operation.cpp`: a temporary file for each file, folders with their attributes, and the free space (R3, R6)
- [x] T020 [US2] Add Move to `src/files/file_operation.cpp` as a rename, and for a merge item by item (R2)
- [x] T021 [US2] Add the conflicts at the destination with data-model.md `Operation.answers` to `src/files/file_operation.cpp` and the dialogs of contracts/ui.md to `src/ui/screens/file_operation_screen.cpp` (after T014, T019 and T020)
- [x] T022 [US2] Add Copy, Move, Paste and "Clear waiting items" with data-model.md `WaitingItems.paths` and `WaitingItems.mode` to `src/ui/screens/files_screen.{hpp,cpp}`, and refuse what data-model.md "Operation" refuses before the start
- [x] T023 [US2] Check New folder, Rename and Delete in the emulator: quickstart checks 4 and 12
- [x] T024 [US2] Check Copy and Move in the emulator: quickstart checks 5 to 9
- [x] T025 [US2] Check Cancel, errors, too little space, and FTP in the emulator: quickstart checks 10, 11 and 18; use a temporary build for an error in the middle and for the free space

**Checkpoint**: The operations work, but must not be published before Phase 5

---

## Phase 5: User Story 3 - Protection of important folders (P1)

**Goal**: A clear warning before Delete, Move and Rename

**Independent test**: Start each action on each protected item and one file inside, read the warning, choose No

- [x] T026 [US3] Create `src/files/protection.{hpp,cpp}` with the kinds and texts of data-model.md "Protection" (R11)
- [x] T027 [US3] Show the warning before Delete, Move and Rename in `src/ui/screens/files_screen.cpp`, with the texts of contracts/ui.md
- [x] T028 [US3] Check in the emulator: quickstart check 13, with a comparison of the whole SD folder after each No

**Checkpoint**: The first version that can be published

---

## Phase 6: User Story 4 - Several files at once (P2)

**Goal**: Copy, move and delete marked items together

**Independent test**: Mark two files and a folder, move them, then mark and delete them

- [x] T029 [US4] Add the marks to `src/files/file_browser.{hpp,cpp}` as in data-model.md `Browser.marks`
- [x] T030 [US4] Add Y, "Mark all", B to clear the marks, and the number of marked items to `src/ui/screens/files_screen.cpp`; Copy, Move, Delete and the warning use all targets, and Rename needs exactly one
- [x] T031 [US4] Check in the emulator: quickstart check 14, and a protected item among the marked ones

---

## Phase 7: User Story 5 - Install several CIA files (P2)

**Goal**: A game, its update and its DLC with one confirmation

**Independent test**: Install two good CIA files and a damaged one together

- [x] T032 [US5] Let `src/install/data_operation.{hpp,cpp}` keep the result of each item and ask Continue, Retry or Cancel after a failure when items are left; nothing changes for links (R12)
- [x] T033 [US5] Allow several paths in `src/install/install_request.hpp` as in data-model.md `InstallRequest.items`; delete each installed file and show "2 of 3 installed." in `src/ui/screens/install_screen.{hpp,cpp}`
- [x] T034 [US5] Add "Install all" and the installation of marked CIA files to `src/ui/screens/files_screen.cpp` (after T030)
- [x] T035 [US5] Check in the emulator: quickstart checks 15 and 16, and that several links still install as before

---

## Phase 8: User Story 7 - Choose the layout and the view (P2)

**Goal**: Files at the top or at the bottom, as a list or as a grid

**Independent test**: Copy two marked files to another folder in each of the four combinations

- [x] T036 [P] [US7] Add data-model.md `Settings.files_layout` and `Settings.files_view` to `src/system/settings.{hpp,cpp}` and to `specs/002-settings-updates-releases/contracts/settings-file.md`
- [x] T037 [P] [US7] Give `src/ui/widgets/icon_grid.{hpp,cpp}` an adjustable cell size, names, marks and a long press; the Titles tab stays as it is
- [x] T038 [P] [US7] Create `src/ui/screens/file_actions_screen.{hpp,cpp}`: a list of the possible actions
- [x] T039 [US7] Add the layout with the files at the bottom to `src/ui/screens/files_screen.cpp`: the path bar with the menu button, the details on the top screen, and all touches of contracts/ui.md (after T036 and T038)
- [x] T040 [US7] Add the grid, and ZL and ZR that save the view, to `src/ui/screens/files_screen.cpp`; the folder, selection, marks and waiting items stay (after T036 and T037)
- [x] T041 [US7] Read the icons of the visible CIA files one after another in `src/files/file_browser.{hpp,cpp}`, and drop those of other folders (R15)
- [x] T042 [US7] Add the rows "Files layout" and "Files view" to `src/ui/screens/settings_screen.cpp`
- [x] T043 [US7] Check in the emulator: quickstart checks 21 to 24

---

## Phase 9: User Story 6 - Hidden files (P3)

**Goal**: A setting shows hidden files

**Independent test**: Compare the list with the setting off and on

- [x] T044 [US6] Add data-model.md `Settings.show_hidden_files` to `src/system/settings.{hpp,cpp}`, the settings file contract and `src/ui/screens/settings_screen.cpp`
- [x] T045 [US6] Use the setting in `src/files/file_browser.{hpp,cpp}`, and name the hidden items in the question of Delete
- [x] T046 [US6] Check with a temporary build that treats some names as hidden, because Azahar has no hidden attribute

---

## Phase 10: Polish

- [x] T047 Check a folder with 1000 files in the emulator: quickstart check 20
- [x] T048 Compare all hints and dialogs with contracts/ui.md in both layouts and views, and correct what differs in `src/ui/screens/`
- [x] T049 [P] Describe the Files tab, the protected folders and the layouts in `README.md`, and check that `THIRD_PARTY.md` covers the migrated FBI files
- [x] T050 Repeat the checks of Titles, Remote Install, QR and the update in the emulator, because the tabs, the dialog, the list and the installation changed

---

## Phase 11: Console

**Purpose**: Checks on the user's New 3DS. Only a folder `test` is changed. Each one can be confirmed separately.

- [x] T051 The user checks the tab, both layouts, both views, and ZL and ZR (quickstart checks 1, 2, 22 to 24)
- [ ] T052 The user installs a CIA, and several together, from the Files tab (checks 3 and 15)
- [x] T053 The user copies, moves, renames and deletes in the folder `test` (checks 4, 5, 6, 12 and 14)
- [ ] T054 The user cancels a long copy, and checks HOME and the lid during another one (checks 10 and 19)
- [ ] T055 The user reads the warnings for the protected folders and answers Cancel (check 13)
- [ ] T056 The user checks hidden files (check 17)
- [ ] T057 The user approves the look
- [ ] T058 Record deviations and confirmations in `specs/003-sd-file-manager/plan.md` (the deviations are recorded; the confirmations wait for T051 to T057)

---

## Phase 12: Requests after the first console version

- [x] T059 [US2] Remove the waiting items after a successful Copy, as after a Move, in `src/ui/screens/files_screen.cpp` (FR-008)
- [ ] T060 The user checks on the console that "1 item to copy" disappears after Paste, and stays after a cancelled copy (FR-008)
- [x] T061 [US1] Make Files the second tab and Remote Install the last one in `src/main.cpp` (FR-001)
- [ ] T062 The user checks on the console that the tabs are Titles, Files, Remote Install, and that L and R follow this order (FR-001)
- [x] T063 Publish version 0.2.0 as in `specs/002-settings-updates-releases/contracts/release.md`
- [x] T064 [US1] Put the labels of the tabs in `src/ui/app.hpp` in the same order as the screens, which T061 missed, and keep the last label away from R in `src/ui/widgets/toolbar.cpp` (FR-001)
- [x] T065 Check in the emulator with screenshots: all tabs with L, R and touch, the waiting items after Paste, and after a cancelled copy (FR-001, FR-008)
- [x] T067 Publish version 0.2.2 with the corrected tabs, and check the published files: the title version of the CIA, and the tabs of the 3DSX in the emulator
- [x] T068 [US2] Offer Duplicate, Override and Skip when a name exists, and Duplicate and Skip in the folder of the item, in `src/files/file_operation.{hpp,cpp}`, `src/system/fs.{hpp,cpp}`, `src/ui/screens/file_operation_screen.cpp`, `src/ui/screens/files_screen.cpp`, `src/ui/widgets/dialog.{hpp,cpp}` and `src/ui/widgets/button.{hpp,cpp}` (FR-010)
- [x] T069 Check T068 in the emulator with screenshots, and compare the files afterwards: the same folder, another folder, a move, Merge with duplicates inside, unusual names, Override of one file, and Cancel
- [ ] T070 The user checks on the console that Paste offers Duplicate, Override and Skip, also in the same folder (FR-010)
- [ ] T071 Publish version 0.2.3 with T068, and check the published files as in T067

---

## Dependencies & Execution Order

- **Setup → Foundational → User Story 1** block everything else.
- **User Story 2** needs User Story 1. **User Story 3** needs the actions of User Story 2. They are published together.
- **User Story 4** needs User Story 2; its warning needs User Story 3.
- **User Story 5** needs User Story 1; the marked CIA files need User Story 4.
- **User Story 7** needs User Story 1. It is done after 4 and 5, so that all actions exist in both layouts.
- **User Story 6** needs User Stories 1 and 2.
- **Console**: after a version with the stories exists. Each push and release needs the user's approval.

## Parallel Examples

- Setup: T001 and T002
- Foundational: T004 and T006 next to T003 and T005
- User Story 1: T007 before T008, next to Phase 2
- User Story 2: T012, T013 and T014
- User Story 7: T036, T037 and T038

## Implementation Strategy

1. **First usable version**: Phases 1 to 5. User Story 1 alone only replaces "SD files", and User Story 2 must not be published without the warnings.
2. **Several files and CIA files**: Phases 6 and 7.
3. **Layouts and grid**: Phase 8.
4. **Hidden files, polish, console**: Phases 9 to 11.

Each phase ends with a working app, so a version can be published after any phase from Phase 5 on.
