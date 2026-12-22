# Implementation Plan: tman v1 - Titles and Remote Install

**Branch**: `main` | **Date**: 2026-12-22 | **Spec**: [spec.md](./spec.md)

## Summary

A 3DS title manager with two tabs: an icon grid of installed titles, and a combined Remote Install and FTP screen. FBI supplies the title, installation, QR and Remote Install logic, migrated from C to C++. ftpd supplies the FTP server. The UI is new and drawn with citro2d and tman's own widgets.

## Technical Context

**Language/Version**: C++23 (devkitARM GCC 16.1); quirc in C

**Primary Dependencies**: libctru 2.7.1, citro2d 1.7.0, citro3d 1.7.1, curl 8.4.0, mbedTLS 2.28.8, zlib 1.3.1. Copied into the repository: FBI code, ftpd core, quirc, Microsoft GSL headers

**Storage**: SD card files through FTP and the CIA browser. tman saves no settings

**Testing**: Azahar for the UI, a real console for everything; no automated tests ([quickstart.md](./quickstart.md))

**Target Platform**: Nintendo 3DS family with custom firmware; `.cia` and `.3dsx`

**Project Type**: Single native console application

**Performance Goals**: The UI stays responsive during title loading, installation and FTP transfers, including on an old 3DS

**Constraints**: 64 MB application memory on an old 3DS; 400x240 and 320x240 screens; drawing and texture deletion only on the main thread; GPL-3.0

**Scale/Scope**: 2 tabs, SD browser, QR screen, installation view, dialogs

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

`.specify/memory/constitution.md` is still the empty template, so it defines no gates. **Pass**, before and after design.

## Project Structure

### Documentation (this feature)

```text
specs/001-titles-remote-install/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── network.md
│   └── ui.md
├── checklists/requirements.md
└── tasks.md             # created by /speckit-tasks
```

### Source Code (repository root)

```text
CMakeLists.txt
CMakePresets.json
LICENSE                  # GPL-3.0
THIRD_PARTY.md           # FBI, ftpd, quirc, GSL and others: origin and licence
README.md
cmake/cia.cmake          # banner, SMDH and CIA steps
meta/                    # icon, banner, tman.rsf (from FBI buildtools)
gfx/                     # status icons for the atlas
src/
├── main.cpp             # start, main loop, exit
├── system/              # from FBI: services, errors, fs, tasks, http; plus network and sleep lock
├── titles/              # from FBI: SMDH, DS banner, CIA, TMD, ticket, list, launch, delete
├── install/             # from FBI: data operation, link and CIA install, remote server, QR camera
├── ftp/                 # tman platform layer and start/stop/status for ftpd
└── ui/
    ├── widgets/         # toolbar, grid, list, button, dialog, progress, header, info rows
    └── screens/         # titles, remote install, SD files, QR, installation
third_party/
├── ftpd/                # server core with the changes from research R5
├── gsl/
└── quirc/
```

**Structure Decision**: One application target plus static libraries for ftpd and quirc, which need their own compile settings. Folders follow function. `titles/` and `install/` do not include `ui/`; they report state and request dialogs through interfaces, so the rest of FBI can be added later without changing the UI base.

## Implementation Order

Each step ends with something visible in the emulator or on the console.

1. **Base**: build, CIA and 3DSX packages, services, empty two-tab UI with the header.
2. **Titles**: loading, grid, details (User Story 1).
3. **Installation**: task, progress, dialogs, Remote Install server (User Story 2).
4. **FTP**: ftpd core, status, Stop/Start, sleep lock (User Story 3).
5. **Other sources**: SD files, QR, typed links (User Stories 4 and 5).
6. **Title actions**: launch and delete (User Story 6).
7. **Finish**: visual polish, README, licences, full quickstart check.

## Risks

| Risk | Handling |
|------|----------|
| Migration from C to C++ changes FBI's behaviour | Keep the order of system calls (R1); compare results with FBI on the console |
| `http:C` downloads fail while ftpd holds the NDM lock | Check at step 4 with a download during FTP; remove the lock if needed (R7) |
| Emulator does not support installation or sockets | Check these on the console |
| FTP, installation and UI together are slow on an old 3DS | Measure at step 4; adjust thread priorities |

## Deviations

- 2026-12-22: Remote Install receives data in steps instead of FBI's blocking read (R6).
- 2026-12-22: ftpd is used without `SITE` commands, mDNS and its configuration file (R5).
- 2026-12-22: FBI's files are migrated to C++ on the user's request instead of copied unchanged (R1).
- 2026-12-22: `Texture` and `IconImage` are in `src/system/texture.*`, not in the canvas (T015), because `titles/` must not include `ui/`.
- 2026-12-22: makerom 0.19.0 clears the minor part of the title version, so the CIA of 0.1.0 has version 0.0.0. Not solved yet.
- 2026-12-22: T010, T012, T013, T023 and T028 are written but stay open. Not checked yet: the sleep lock and part of the file helpers (first used in US2), pause by HOME and sleep, DS banners, and the title load error. HOME, sleep and DS cards need the console.
