# Research: tman v1

Sources read: Steveice10/FBI, Steveice10/buildtools, mtheall/ftpd (v3.2.2), the installed devkitPro CMake files. Nothing has been built or run yet.

## R1. Language

- **Decision**: C++23 for the whole app. FBI's C code is migrated to C++ while it is brought in. quirc stays in C as an unmodified third-party library.
- **Rationale**: The user asked for modern C++. ftpd is already C++20, so one language removes a C/C++ boundary. RAII replaces FBI's manual `calloc`/`free` and handle cleanup.
- **Rule for the migration**: Keep the sequence, arguments and result checks of every system call from FBI. Change only ownership (RAII), containers (`linked_list` → `std::vector`) and callbacks (`void*` → typed callables). This keeps the "take working code" requirement (FR-023).
- **Alternatives considered**: Leave FBI in C (less risk, but two styles and `void*` interfaces in new code); rewrite from scratch (rejected by the user in the spec).

## R2. Build system

- **Decision**: CMake with devkitPro's `3DS.cmake` toolchain and Ninja.
- **Rationale**: ftpd needs its own compile definitions, quirc is C, and the app is C++23; CMake sets these per target. The toolchain already has helpers for SMDH, 3DSX, RomFS and texture atlases. The CIA needs a custom step with `bannertool` and `makerom`, both installed.
- **Alternatives considered**: devkitPro Makefile template (per-part flags by hand); FBI's buildtools (tied to FBI's flat C layout).

## R3. Output and permissions

- **Decision**: Build `tman.cia` and `tman.3dsx`. The CIA uses the FBI buildtools `template.rsf` as its permission base, because the same system calls need the same permissions. Add any service that ftpd or the battery reading needs and the template lacks.
- **Unique ID**: `0xF8074`, product code `CTR-P-TMAN`. FBI uses `0xF8001`, so both apps can be installed together. The ID was not checked against a public list. It must not change after the first release, or an update installs a second copy.
- **3DSX**: Keep FBI's fallback for missing `am:net` access (`attempt_patch_pid`).

## R4. Drawing

- **Decision**: citro2d replaces FBI's `screen.c` completely. Shapes are drawn as primitives, status icons come from one tex3ds atlas, and text uses the system font.
- **Rationale**: citro2d is the user's constraint. The system font has the Japanese and accented characters found in title names.
- **Title icons**: 3DS icons are 48x48 tiled RGB565, DS icons are 32x32; both go in 64x64 textures, as in FBI. Each title owns its texture. This removes FBI's 1024-texture table, which stops the app when full.
- **Rule**: Textures are deleted only on the main thread and between frames.

## R5. FTP

- **Decision**: Copy the ftpd server core and build it with its existing `CLASSIC` definition, which removes ImGui, curl and jansson. Replace its `platform.cpp` with a small tman version.
- **Files**: `fs`, `ftpConfig`, `ftpServer`, `ftpSession`, `ioBuffer`, `log`, `sockAddr`, `socket`, and `posix/{collate,collcmp,glob}`.
- **Extra dependency**: ftpd includes the header-only Microsoft GSL 4.1.0. Its headers are copied to `third_party/gsl` so the build needs no download.
- **Required changes**:
  1. Port 5021, no user or password, set in code. ftpd's `/config/ftpd/ftpd.cfg` is not read, because it could set another port or a password.
  2. The `SITE` command is removed. It lets any client change the port and password and save them, which v1 excludes.
  3. mDNS is removed. It opens another port that the UI does not show and nobody asked for.
  4. `draw()` is removed and a status query (listening, address, session count, error) is added.
  5. The log is limited to a fixed number of messages. In ftpd only `drawLog()` trims it, so without drawing it would grow forever.
  6. File transfers can be blocked, because an installation and an FTP transfer must not run together (FR-017a).
- **Alternatives considered**: git submodule (the changes above need a fork).

## R6. Remote Install server

- **Decision**: Keep FBI's protocol and checks, but receive data in steps, once per frame.
- **Rationale**: FBI waits inside the UI loop until all bytes arrive or B is pressed. In FBI the user is on a waiting screen. In tman the server also runs behind the Titles tab, so a client that connects and sends nothing would freeze the app.
- **Busy state**: One client at a time. The server does not accept another while a prompt or installation is open; the system queue holds waiting clients (FBI uses a backlog of 5).
- **Not brought in**: `/fbi/lasturls`, because "Repeat last request" is out of scope.

## R7. Network, sleep and Wi-Fi loss

- **Decision**: One network module owns `soc:U`, the Wi-Fi check and the NDM lock for both servers.
- **Sleep conflict**: ftpd blocks sleep while the network is active, and FBI allows sleep again after every installation. Together, an installation would let the console sleep while the servers run. A counted sleep lock replaces the direct calls in both.
- **Effect**: The console does not sleep while the servers run. Closing the lid does not stop a transfer.
- **Wi-Fi loss**: ftpd already closes its socket and listens again when Wi-Fi returns. Remote Install does the same. A manual Stop turns this off until Start.
- **To verify on the console**: ftpd takes an exclusive NDM state and FBI downloads through `http:C`. ftpd does not use `http:C`, so the pair is untested. This matters without an FTP transfer too, because the lock is held while a server listens. If downloads fail, remove the NDM lock.

## R8. Threads

- **Decision**: Keep the placement used by the originals: title loading and installation on the system core with FBI's 30% limit; ftpd one priority level below the UI on the application core.
- **UI access**: Workers never draw. They send title batches and dialog requests through locked queues, and wait on an event for a dialog answer (New 3DS warning, retry).

## R9. Battery percentage

- **Decision**: Read the percentage from `mcu::HWC`. If the service is not available, show only the five-step battery icon from `ptm:u`.
- **Rationale**: FBI reads only five steps, and the requested layout shows "87%".

## R10. Error handling

- **Decision**: System results stay as `Result` and return through `std::expected`. FBI's result-to-text table is reused. Code in tman does not throw; each worker catches `std::bad_alloc` and reports it as out of memory.

## R11. Verification

- **Decision**: No automated tests in v1. Use the build with warnings as errors for tman code, then Azahar, then a real console.
- **Azahar** (installed as Flatpak `org.azahar_emu.Azahar`): layout, navigation, dialogs, title grid and SD browser. How well it handles installation and server sockets is unknown until tried.
- **Real console only**: camera scanning, system titles, game cards, Wi-Fi loss, sleep, speed.
- **PC clients**: FBI's `servefiles.py` and `sendurls.py`, and the user's installed "FBI Sender" app.

## R12. Inherited behaviour to keep in mind

- FBI does not verify TLS certificates for downloads. This stays, because the console's certificate store is old.
- FBI removes the installed version before writing the new one, except when an app reinstalls itself.
- After a CIA install FBI requests the title's seed from Nintendo's server when `/fbi/seed` has none. This stays, including the path.
