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
| `http:C` downloads fail while ftpd holds the NDM lock | Check at step 4 with a download while the FTP server listens; remove the lock if needed (R7) |
| Emulator does not support installation or sockets | Check these on the console |
| Installation or FTP makes the UI slow on an old 3DS | Measure at step 4; adjust thread priorities |

## Deviations

- 2026-12-22: Remote Install receives data in steps instead of FBI's blocking read (R6).
- 2026-12-22: ftpd is used without `SITE` commands, mDNS and its configuration file (R5).
- 2026-12-22: FBI's files are migrated to C++ on the user's request instead of copied unchanged (R1).
- 2026-12-22: `Texture` and `IconImage` are in `src/system/texture.*`, not in the canvas (T015), because `titles/` must not include `ui/`.
- 2026-12-22: makerom 0.19.0 clears the minor part of the title version, so the CIA of 0.1.0 has version 0.0.0. Not solved yet.
- 2026-12-22: The Remote Install server drops a client with an incomplete request when the next one connects, rejects a request without links, and sets `SO_REUSEADDR`. FBI does none of these.
- 2026-12-22: A download that ends before its announced size is an error. Up to 50 redirects are followed; FBI stops at 32.
- 2026-12-22: T010, T012 and T031 are closed, because their code is written and used by the app. The user confirmed on the console that an installation continues with the lid closed. Not yet confirmed there: the system's HOME events (quickstart check 24), and the system's report of lost Wi-Fi (check 16). In Azahar, simulated events paused and continued a download, and a simulated loss of Wi-Fi closed and reopened port 5000. The FTP port stayed open during it.
- 2026-12-22: T023, T028, T030, T033, T035 and T055 were closed after checks in Azahar. The unchanged app passed "Retry?" with Yes after a cut download, a seed from the SD card, and the menu and launch of a 3DS game card. A temporary build passed the title load error, DS banners from generated files, a seed from a local server, and a ticket that could not be deleted. The console still has to confirm a real DS card and Nintendo's seed server (quickstart checks 25 and 26).
- 2026-12-22: Azahar gives no data for responses with `Content-Encoding: gzip`, so decompression was tested with a temporary build that ignored the header. The curl fallback was also tested with a temporary build, because Azahar does not return the system's TLS error. Both need a check on the console.
- 2026-12-22: More changes to ftpd than R5 lists: the free space query is removed, because only drawing used it; code for other consoles is removed from the rewritten files (`ftpServer`, `ftpConfig`, `log`, `platform.h`); a failure to open the port or a lack of memory stops the server with an error, while ftpd tries again without end.
- 2026-12-22: When both servers fail, the top screen shows "Servers failed". data-model.md had no text for this.
- 2026-12-22: T045 is closed: on the console, the user installed a CIA sent by FBI Sender with the servers on, so the NDM lock stays (R7). ftpd's own detection of lost Wi-Fi still needs the console.
- 2026-12-22: On the user's decision, an installation and an FTP file transfer cannot run together (FR-017a). At first both were allowed.
- 2026-12-22: SD browser: hidden files and folders are not listed, which is FBI's default; v1 has no option to show them. A file that the system cannot read as a CIA is listed, but cannot be installed. FBI's limit of 1024 entries per folder is gone. The bar with the path also works as B by touch (FR-003).
- 2026-12-22: T050-T053 passed in Azahar with still pictures as the cameras and its own keyboard window, which accepts one line. Not yet confirmed on the console: real cameras, the speed of decoding, and several typed links (quickstart checks 18 and 19).
- 2026-12-22: QR scanner: the mirroring of the inner camera is turned off, because quirc cannot read a mirrored code; FBI leaves it on. Only new pictures are decoded; FBI decodes in every frame. As in FBI, scanning continues after an answer or an installation, so a code that stays in view is asked about again. FBI's "last URLs" file is not migrated, because v1 has no "Repeat last request".
- 2026-12-22: "Install and delete" for CIA files was added on the user's request. It was not in the first plan. FBI ignores a failed deletion; tman shows an error.
- 2026-12-22: Installation from the SD card shares its code with installation from links (T047), so it installs firmware only for the two NATIVE_FIRM titles, as FBI does for links.
- 2026-12-22: Title actions: when the title is deleted but its ticket is not, tman says so and refreshes the grid. FBI shows "Failed to delete title." and keeps the title in its list. The confirmation also shows the title's name.
- 2026-12-22: Release feedback from the user (T061-T063): system titles without a name and an icon are left out, progress replaces the growing grid, and launching asks only during an FTP transfer. FBI shows all titles, fills its list while loading and always asks. All titles are now counted before the first one is read. X does nothing while titles load. Checked in Azahar. The user confirmed on the console the progress, the refresh, the hidden modules and launching without a question. The user also confirmed the warning during an FTP transfer there.
- 2026-12-22: More release feedback (T064-T066), checked in Azahar and confirmed by the user on the console. On the console two system applets had a black icon: `0004003000009902` and `0004003000009B02` (the manual viewer). The system reports the battery in five rough steps, so 37% looked almost full. The build time is in the header, because the version alone does not tell two test builds apart.
- 2026-12-22: T067: on the console the user found that the title actions could not be closed by touch, which FR-003 requires. They now have Cancel, and a tap outside any dialog is the same as B. A touch that began before a dialog appeared is ignored, so that a request from the network is not answered by accident. Cancel and the outside tap were checked in Azahar; the ignored touch was not tested.
- 2026-12-22: The user confirmed on the console deletion, deletion with the ticket, and that a system title offers only Launch (quickstart check 21). Also confirmed there: installation with `servefiles.py` and with FBI Sender (checks 6 and 7), the prompt over the Titles tab, an FTP transfer that continues after a tab change, "Install" and "Install and delete" from the SD card, No and Cancel, Stop and Start servers, the refusal of an installation during an FTP transfer, and the use of all functions with buttons only (SC-007). The user accepts the look for now (SC-008).
- 2026-12-22: Real game cards stay unchecked, because the user has none: a DS card (quickstart check 25) and a 3DS card. A 3DS card image passed in Azahar.
- 2026-12-22: On the user's decision, system titles cannot be deleted. FBI allows it. A system title has the category bit 0x0010, or 0x8000 with 0x0001 for DS titles (3dbrew, "Title list"). DSiWare stays deletable.
- 2026-12-22: Installation of firmware titles (T034) is migrated but not tested, because a test would change the console's firmware.
- 2026-12-23: T058 is dropped without a check, because the user has a New 3DS and no Old 3DS. How fast tman is on an Old 3DS is not known. Check 25 is dropped too, because the user has no DS card.
- 2026-12-23: The user scanned the QR code of a release with tman on the console, and it installed (quickstart check 18). Not confirmed: the other camera, and whether the buttons respond while scanning.
- 2026-12-23: T057: the line under the tabs and the frame in the grid slide to the new place, and a dialog rises while the screen gets darker, in about 0.15 s. The contract gives no time, so the user must approve it on the console. The code is in `src/ui/transition.hpp`, the toolbar, the grid and the dialog, not in `src/ui/app.cpp` alone.
