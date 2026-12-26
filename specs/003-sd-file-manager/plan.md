# Implementation Plan: SD file manager

**Branch**: `main` | **Date**: 2026-12-23 | **Spec**: [spec.md](./spec.md)

## Summary

A third tab, "Files", replaces the "SD files" screen. It has two layouts, files at the top or at the bottom, and two views, list and grid. The existing browser is extended to all files. One background operation class copies, moves and deletes, and asks the user about conflicts through the dialogs that installations already use. A move is always a rename on the same card. A copy writes to a temporary file that gets its name only when it is complete.

## Technical Context

**Language/Version**: C++23 (devkitARM GCC 16.1)

**Primary Dependencies**: As in 001. No new library

**Storage**: The SD card; three new keys in `/3ds/tman/settings.ini`

**Testing**: Azahar, whose SD card is a folder on the PC, so results can be compared with checksums; a real console for speed, hidden files and free space ([quickstart.md](./quickstart.md))

**Target Platform**: Nintendo 3DS family with custom firmware; `.cia` and `.3dsx`

**Project Type**: Single native console application

**Performance Goals**: 60 frames per second during operations (SC-006); a move inside the card does not depend on the file size

**Constraints**: Those of 001; 188 px for the files on the top screen and 168 px on the bottom screen, below the path bar; card access only in workers, except single short calls

**Scale/Scope**: 1 tab with 2 layouts and 2 views, 2 new screens (actions, operation), 3 settings; folders with 1000 items

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

`.specify/memory/constitution.md` is still the empty template, so it defines no gates. **Pass**, before and after design.

## Project Structure

### Documentation (this feature)

```text
specs/003-sd-file-manager/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/ui.md
├── checklists/requirements.md
└── tasks.md             # created by /speckit-tasks
```

### Source Code (repository root)

```text
gfx/                                  # new icons: file, menu, check
src/
├── main.cpp                          # Files as the second tab
├── files/                            # new
│   ├── file_browser.{hpp,cpp}        # from install/sd_browser: all files, marks, hidden files
│   ├── file_operation.{hpp,cpp}      # scan, copy, move, delete in a worker
│   └── protection.{hpp,cpp}          # which paths need a warning
├── install/
│   ├── sd_browser.{hpp,cpp}          # removed, moved to files/
│   ├── install_request.hpp           # several files from the SD card
│   └── data_operation.{hpp,cpp}      # result of each item, question after a failure
├── system/
│   ├── fs.{hpp,cpp}                  # free names, rename, create, free space
│   └── settings.{hpp,cpp}            # show_hidden_files, files_layout, files_view
└── ui/
    ├── app.{hpp,cpp}                 # three tabs
    ├── keyboard.{hpp,cpp}            # one line with an initial text
    ├── widgets/toolbar.{hpp,cpp}     # any number of tabs
    ├── input.{hpp,cpp}               # long press
    ├── widgets/list.{hpp,cpp}        # row height, marks, tap on the icon
    ├── widgets/icon_grid.{hpp,cpp}   # cell size, names, marks
    ├── widgets/action_grid.{hpp,cpp} # new: buttons for the actions
    ├── widgets/dialog.{hpp,cpp}      # options in two columns
    └── screens/
        ├── sd_screen.{hpp,cpp}       # removed
        ├── files_screen.{hpp,cpp}    # new: the tab
        ├── file_actions_screen.{hpp,cpp}    # new: list of actions, for files at the bottom
        ├── file_operation_screen.{hpp,cpp}  # new: progress and Cancel
        ├── remote_screen.cpp         # without "SD files"
        ├── install_screen.{hpp,cpp}  # several files, deletes each installed one
        └── settings_screen.cpp       # new rows
```

**Structure Decision**: As in 001, `files/` does not include `ui/`; questions go through functions that the screen passes in. The browser leaves `install/`, because it is no longer only for CIA files.

## Implementation Order

Each step ends with something that works in the emulator.

1. **Tab**: three tabs, the browser with all files, the path bar, the standard layout and view (files at the top, list), installation of one CIA, "SD files" removed (User Story 1).
2. **Actions without a worker**: buttons for the actions, New folder, Rename, and the protection rules (part of User Stories 2 and 3).
3. **Delete**: scan, confirmation, warning, progress (User Stories 2 and 3).
4. **Copy and Move**: waiting items, Paste, conflicts, free space (User Story 2).
5. **Marks** (User Story 4).
6. **Several CIA files** (User Story 5).
7. **Layout and view**: files at the bottom with the actions screen, the grid, ZL and ZR, the settings (User Story 7).
8. **Hidden files** (User Story 6).

Step 3 must not be published without its warning, and steps 1 to 4 are published together, because "SD files" disappears in step 1.

## Risks

| Risk | Handling |
|------|----------|
| An error in the code deletes files of the user | Checks compare the whole SD folder of the emulator before and after each case; the first console checks use only a test folder |
| `replace_sd_file` deletes an existing `<name>.old`, which can be a file of the user | Use a free temporary name (R4); also corrects this for the update of the 3DSX |
| Power loss during Replace | The old file exists under its temporary name; nothing is deleted before the new one has its name (R4) |
| Azahar has no hidden attribute and can report made-up free space | Temporary builds for these cases; the console confirms them |
| Scanning `Nintendo 3DS` takes long | The scan shows its count and can be cancelled (R5) |
| Very long paths | The system refuses them; the operation stops at this item with the reason. The limit is measured on the console |
| Four combinations of layout and view behave differently | One screen owns the state and the actions; layout and view only draw and read input (R15) |

## Deviations

- 2026-12-23: The first design had only the files at the bottom, as a list. The user did not like it and asked for two layouts and two views (FR-024 to FR-026).
- 2026-12-24: T001 to T050 are done and passed in Azahar. The checks used a copy of the app with scripted input and screenshots, and compared the whole SD folder before and after each case. Temporary builds made up the free space, hidden names, an error in the middle of a copy and the address of the update.
- 2026-12-24: Azahar's SD card distinguishes upper and lower case, but the real one does not. A rename that changes only the case therefore needs the console (T053). Real free space, hidden files, speed, HOME and the lid need it too.
- 2026-12-24: A copy keeps only the hidden attribute. Read-only and archive are not copied.
- 2026-12-24: If the old file cannot be deleted at the end of a replacement, everything goes back: the old file gets its name again and the operation reports the error.
- 2026-12-24: The progress of an operation shows items and bytes, but no speed and no remaining time.
- 2026-12-24: The warnings say "You can lose …", with one sentence for all kinds together.
- 2026-12-24: Holding the stylus for half a second marks a cell of the grid. The specification names no time, so the user can change it (T051).
- 2026-12-24: ZL and ZR needed no change in `src/ui/input.cpp`, because libctru reads them with the other buttons.
- 2026-12-24: When the last of several CIA files fails, the old question "Retry?" appears, because there is nothing left to continue with.
- 2026-12-24: The FTP reply 450 said that an installation is open, which was wrong during a copy. It now says "The console is installing or changing files" (`third_party/ftpd/source/ftpSession.cpp`).
- 2026-12-24: `THIRD_PARTY.md` did not change. It already covers every file in `src/` that names FBI in its first line, and the new files do.
- 2026-12-26: The user reported that an item stays in the list of waiting items after Paste. A copy kept them on purpose, so that they could be pasted again in another folder. Now a successful copy removes them, as a move does. To paste a second time, the user chooses Copy again. After Cancel or an error they stay, so that the user can try again (FR-008).
- 2026-12-26: The user confirmed T051 on the console: the tab, both layouts, both views, and ZL and ZR work.
- 2026-12-26: The user confirmed a part of T053 on the console: copying, creating a folder, deleting a folder and renaming a file work. Not confirmed yet: moving, a rename that changes only the case, refused names, and several marked items.
- 2026-12-26: The user asked for Files as the second tab, with Remote Install always last. Files was the third tab before, because it was added last. A later tab goes before Remote Install (FR-001).
- 2026-12-26: The user answered the list of open checks of T053 from the console: moving a file, the rename, and copying several marked items work, `?` cannot be entered in a name, and Cancel deletes nothing. T053 is done. The user did not name moving a folder, an empty or existing name, and moving or deleting several marked items; these passed only in the emulator.
- 2026-12-26: The user asked for a release and chose the number 0.2.0, because the file manager is a large new function. They chose to publish before the console checks T052, T054 to T057, T060 and T062.
- 2026-12-26: 0.2.0 and 0.2.1 were published with a wrong toolbar. T061 changed the order of the screens but not the labels, so "Files" opened Remote Install and the reverse. T059 and T061 were only compiled before the release, not run. The user found the error on the console. T064 corrects the labels. The screenshots of T065 also showed that "Remote Install" touched R as the last tab, so the tabs now lie between L and R.
- 2026-12-26: T065 passed in Azahar with scripted input, its own profile and a virtual screen: L and R stop at the ends, a tap opens the right tab, "1 item to copy" disappears after Paste and stays after Cancel, and the cancelled copy left no file.
- 2026-12-26: The user changed their earlier choice for equal names: Paste now offers Duplicate, Override and Skip instead of Replace and Skip (FR-010, T068). They chose `photo_(copy).jpg` as the name, Duplicate, Merge and Skip for folders, a question with Duplicate and Skip in the same folder, and to keep the answers for all and Cancel. A file and a folder with the same name now also offer Duplicate, because only Override is impossible there.
- 2026-12-26: T069 passed in Azahar with six scenarios. Too little space for a duplicate was not tested, because Azahar reports made-up free space.
