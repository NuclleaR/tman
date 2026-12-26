# Research: Settings, updates and releases

Sources read: tman's code, FBI (`source/fbi/update.c`, `source/core/ui/ui.c`, `source/fbi/titles.c`), libctru 2.7.1 headers, the release workflows of the user's `3DSaveSync` and `fbi-sender`, and GitHub's answers for both repositories. Nothing here has been built or run yet, except where a check is named.

## R1. Finding the newest release

- **Decision**: Request `https://github.com/NuclleaR/tman/releases/latest` and read the address that the redirect ends at: `/releases/tag/v<version>`. An address that ends at `/releases` means that nothing is published.
- **Rationale**: Checked on 2026-12-22: `3DSaveSync` redirects to `/releases/tag/v0.2.1`, and `tman`, without releases, to `/releases`. It needs no JSON parser, so no new dependency, and the API's request limit does not apply. The page leaves out drafts and pre-releases.
- **Alternatives considered**: FBI asks `api.github.com` and parses JSON with jansson. That adds a library for one field.
- **Code**: `src/system/http.*` gets a function that follows redirects with `HEAD` requests and returns the last address, so no page is loaded. Checked in the emulator on 2026-12-23 with both repositories. It uses the same system service and the same curl fallback as `download()`.

## R2. Comparing versions

- **Decision**: Read three numbers from the tag `v<major>.<minor>.<patch>` and compare them with `TMAN_VERSION`. Offer only a larger version. A tag in another form is an error of the check.
- **Rationale**: FBI offers every version that is different, also an older one. The spec forbids that.
- **Note**: The app does not use the version in the CIA's title data, but the system does: it refuses a lower one for the running app. makerom 0.19.0 loses its minor part, so `tools/build-cia-tools.sh` corrects makerom.

## R3. Installing the update

- **Decision for CIA**: Give `releases/download/v<version>/tman.cia` to the existing link installation, which has progress, Cancel, "Retry?" and the exclusion of FTP transfers.
- **Rationale**: FBI updates itself in the same way with `action_install_url`, while it runs.
- **Known limit**: The installation does not delete the title of the running app first, unlike other titles (from FBI). What the system keeps of the old version after a cancelled or failed update is not known. So the confirmation says not to close tman after a failure, but to try again.
- **Alternative considered**: Download the whole CIA to the SD card first, then install that file. It removes the risk of a lost connection, but not of a full card. It needs a new two-step flow. Rejected for now, because FBI's way is known to work.
- **Decision for 3DSX**: Download to `<file>.new`, then rename the old file to `<file>.old`, the new one to `<file>`, and delete `<file>.old`. If a rename fails, the old name is restored. The size in the 3DSX header is compared with the written size, because a compressed download does not tell its full size.
- **Rationale**: FBI writes over the running 3DSX directly, so a cut download leaves a broken file. FR-018 forbids that. The file is not open while the app runs, because tman has no RomFS.
- **Which package runs**: `envIsHomebrew()`. The path is `argv[0]`. A path that is not on the SD card, for example from `3dslink`, cannot be updated, and the app says so.

## R4. Check at start

- **Decision**: One `sys::Worker` job after the first frame, only with a Wi-Fi connection and with the setting on. The result is a state that the UI reads each frame.
- **Rationale**: The title list already loads this way. Errors stay in the state and are shown only when the user opens the check in the settings.
- **To verify on the console**: the start with the check does not make the title list or the servers noticeably slower.

## R5. Saving the settings

- **Decision**: A text file `/3ds/tman/settings.ini` on the SD card with one `key=value` per line. It is written to a new file and then renamed. Unknown keys and bad values are ignored, and the standard value is used.
- **Rationale**: Homebrew apps keep their files in `/3ds/<app>/`. The file survives an update of the CIA and is the same for CIA and 3DSX. No library is needed.
- **Alternatives considered**: Save data of the title: a 3DSX has none, and deleting the title removes it.

## R6. Ports and restart

- **Decision**: `RemoteServer::start()` and `ftp::Server::start()` take the port. They keep it until they stop. `RemoteScreen` compares the values in use with the saved ones. If they differ while the servers run, its fourth button is "Restart servers".
- **ftpd**: `FtpConfig` gets the port as a parameter of `create()`. This is one more change to the third-party code.
- **Restart during a transfer**: `ftp::Server::block_transfers()` already tells whether a transfer runs.
- **Valid values**: 1 to 65535, different for both servers. A port that the console refuses is reported by the server, as now.
- **Entry**: The system's number pad (`SWKBD_TYPE_NUMPAD`), at most five digits.

## R7. Settings screen

- **Decision**: A screen on the `App` stack with the existing list widget. Each row has a name and a value, and the top screen explains the selected row.
- **Opening**: SELECT, as in FBI's title list, and a gear at the right end of the toolbar. Only from a tab without an open dialog.
- **Effect**: While it is open, requests from the network wait, as with the QR scanner and the SD browser.

## R8. Hint bar

- **Decision**: 20 px at the bottom of the bottom screen, drawn by `App`. Each `Screen` returns its text, for example `A: Actions  X: Refresh  SELECT: Settings`. An open dialog replaces it with its own. A text that is too wide gets smaller, as in FBI.
- **Rationale**: FBI has a bar of the same kind with one text per view (`ui->info`).
- **Layouts to change**: the grid gets 192 px, which is exactly three rows with its padding. The four buttons of Remote Install end at 226 px now, and the buttons of QR and installation at 224 px, so all of them move up.

## R9. Installation date

- **Finding**: `AM_TitleEntry` has no date. The SD card's file system keeps the time of the last change of each file, and `archive_getmtime()` reads it.
- **Decision**: Use the date of the title's `.tmd` file in `Nintendo 3DS/<id0>/<id1>/title/<high>/<low>/content/`. `FSUSER_GetSdmcCtrRootPath()` gives the folder of this console. Titles in system memory and game cards have no date.
- **Fallback**: When the system does not tell the folder, and `Nintendo 3DS` has only one, that one is used.
- **Cost**: In the emulator, reading the dates doubled the loading time (1.2 s of 2.6 s for 25 titles). So the dates are read only for the order by date.
- **Not checked**: Azahar has neither `GetSdmcCtrRootPath` nor the time of files, and no document with the exact form of the path was found. The console must confirm both calls (T045).
- **Checked on the console by FTP (2026-12-22)**: the files have real dates. Title `000400000007AF00` has 2026-11-09 23:43:28 for its `.tmd` and 23:43:30 for its `.app` files.
  Title `00040000001A4900` has 2026-12-21 00:32:20 for all of them. The titles have different dates, so the date does not come from one copy of the whole SD card. The date order stays in the plan.
- **Limit**: If the user copies the SD card with a tool that does not keep the dates, the titles on it get the date of the copy.

## R10. Release workflow

- **Decision**: `.github/workflows/release.yml` on tags `v*`, based on `3DSaveSync`: the container `devkitpro/devkitarm:20260610`, a cached build of makerom and bannertool with `tools/build-cia-tools.sh`, a build, and `gh release create --verify-tag --generate-notes`. From `fbi-sender` it takes the two checks: the tag is on the default branch and matches the version, here the one in `CMakeLists.txt`.
- **Files in the release**: `tman.cia`, `tman.3dsx`, `tman-qr.png` with the link to that version's CIA.
- **Permissions**: read for the build, `contents: write` only for the job that publishes.
- **Verified on 2026-12-23**: tman builds in the container without changes, and its 3DSX starts in the emulator. The container has the same GCC 16.1 and libraries as this computer, except libctru 2.7.0 instead of 2.7.1.
- **Fresh copy**: configuring failed on this computer with "unable to find a build program corresponding to Ninja". The cause is outside the project: `PATH` had an entry with terminal colour codes, and the `[` in it breaks the list in devkitPro's `dkp-toolchain-common.cmake`. Without that entry a fresh copy configures and builds both packages.

## R11. Tests

- **Decision**: As in 001: the emulator for the UI, the settings and the servers, and the console for the update. The version comparison and the settings file have no console calls in their logic, but no test framework is added without the user's decision.
- **Update test before the first release**: a temporary build that asks a local server instead of GitHub.
