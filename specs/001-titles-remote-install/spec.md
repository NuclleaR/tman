# Feature Specification: tman v1 - Titles and Remote Install

**Feature Branch**: `001-titles-remote-install`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description (translated from Ukrainian): "FBI for 3DS is an abandoned project; I want something more convenient and modern-looking with a great UI. For now the UI has 2 tabs. The first lists all titles on the console as an icon grid on the bottom screen, with title information on the top screen as in FBI. The second is Remote Install as in FBI plus FTP, 2 in 1; the top screen shows the console IP and 2 ports, one for Remote Install and one for FTP. Draw the toolbar at the top of the bottom screen; L and R switch tabs as usual. The UI must be restrained but modern, citro2d, with its own widget set. Take the code from https://github.com/Steveice10/FBI (MIT); it works, do not invent your own. This is all of the first version. Later we will bring over all FBI functionality."

Reference layout for the Remote Install tab, supplied by the user:

```text
Top (400x240)                     Bottom (320x240, touch)
┌──────────────────────────┐      ┌────────────────────┐
│ tman          Wi-Fi  87% │      │ [ SD files       ] │
│                          │      │ [ Scan QR code   ] │
│ Ready to receive         │      │ [ Enter URL      ] │
│ 192.168.1.50             │      │                    │
│ Remote Install      5000 │      │                    │
│ FTP                 5021 │      │                    │
└──────────────────────────┘      └────────────────────┘
```

The toolbar with the two tabs sits at the top of the bottom screen, above the content shown here. The "Last: Game.cia OK" line in the original sketch has no meaning and was removed on the user's instruction.

## Clarifications

### Session 2026-12-22

- Q: What does FTP do? → A: The console is an FTP server that gives a PC access to the SD card. It does not install titles.
- Q: FBI contains no FTP code. Where does it come from? → A: From mtheall/ftpd, which is GPL-3.0. tman is therefore distributed under GPL-3.0.
- Q: Which title actions are in v1? → A: Launch and delete.
- Q: What does "SD files" open? → A: A browser for choosing a CIA to install.
- Q: When do the servers run? → A: They start when the Remote Install tab is opened and stop when the app exits. The user left the stop/restart control to the author; decision: one Stop/Start button, because FTP has no password and the user needs a way to close access.
- Q: Does FTP need a login? → A: No password.
- Q: What does the "Last" line show? → A: Nothing; ignore it.
- Q: Can an installation and an FTP file transfer run together? → A: No; there is no use for it. The one that starts first runs, and the other is refused.
- Q: Can the user delete system titles, as in FBI? → A: No.
- Q: Which titles does the grid leave out? → A: System titles without a name and an icon, and system titles whose icon has only one colour. Titles on the SD card always stay.
- Q: What does the user see while titles load? → A: Progress instead of a growing grid, also after a refresh, an installation and a deletion.
- Q: Does launching need a confirmation? → A: Only while an FTP transfer runs, with a warning that launching stops it.
- Q: Can the user install a CIA from the SD card and delete the file, as in FBI? → A: Yes, "Install and delete" is in v1.
- Q: Which theme? → A: Dark.
- Q: Which package formats? → A: CIA and 3DSX.
- Q: How is the app checked? → A: In the installed Azahar emulator, plus a real console for what the emulator cannot do.
- Q: Keep the FBI code in C? → A: The user asked to migrate it to modern C++.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Browse installed titles (Priority: P1)

The user opens tman and sees every title on the console as a grid of icons on the bottom screen. The top screen shows the details of the selected title.

**Why this priority**: It is the opening screen and the base for every title action.

**Independent Test**: Open the app on a console with known titles, and compare the grid and details with FBI.

**Acceptance Scenarios**:

1. **Given** titles on the SD card, in system memory and on an inserted game card, **When** the app opens, **Then** the Titles tab is active and the grid contains all of them.
2. **Given** a filled grid, **When** the user selects a title with the buttons or by touch, **Then** the top screen shows its icon, name, description, publisher, title ID, media type, version, product code, region and size.
3. **Given** more titles than fit on the screen, **When** the user moves past the visible area or drags the grid, **Then** the grid scrolls.
4. **Given** titles are still loading, **When** the user looks at the Titles tab, **Then** the app shows how many titles are read out of how many, and the complete grid appears at the end. The other tab stays usable.

---

### User Story 2 - Install over the network (Priority: P1)

The user opens the Remote Install tab, reads the address on the top screen, and sends links from a PC tool that already works with FBI. The console asks for confirmation and installs.

**Why this priority**: It is the main way to put titles on the console without removing the SD card.

**Independent Test**: Send a link to a CIA with FBI's own PC scripts, confirm on the console, and find the title in the grid.

**Acceptance Scenarios**:

1. **Given** Wi-Fi is connected, **When** the user opens the tab, **Then** both servers start and the top screen shows "Ready to receive", the console IP, Remote Install 5000 and FTP 5021.
2. **Given** the servers run, **When** a PC sends one or more links, **Then** the console shows the links and asks whether to install.
3. **Given** the user confirms, **When** installation runs, **Then** the app shows the item number, progress, speed and remaining time, and lets the user cancel.
4. **Given** installation finishes, **When** the user opens the Titles tab, **Then** the new title is in the grid.
5. **Given** the user declines, **When** the prompt closes, **Then** nothing is installed and the server accepts new requests.

---

### User Story 3 - Manage SD files over FTP (Priority: P2)

The user connects an FTP client on a PC to the address on the top screen and works with files on the SD card.

**Why this priority**: It completes the two-in-one tab, but titles can be installed without it.

**Independent Test**: Connect with a common FTP client; list, upload, download, rename and delete a test file; compare checksums.

**Acceptance Scenarios**:

1. **Given** the servers run, **When** a client connects to port 5021 without credentials, **Then** it sees the SD card contents.
2. **Given** a connected client, **When** it uploads or downloads a file, **Then** both copies are identical.
3. **Given** a CIA was uploaded over FTP, **When** the upload ends, **Then** it is stored as a file and is not installed.
4. **Given** the servers run, **When** the user switches to the Titles tab, **Then** connections and transfers continue.
5. **Given** the servers run, **When** the user presses Stop, **Then** both ports close, the top screen shows that the servers are stopped, and the button offers Start.

---

### User Story 4 - Install a CIA from the SD card (Priority: P2)

The user presses "SD files", finds a CIA and installs it.

**Why this priority**: It lets the user install files uploaded over FTP or copied earlier.

**Independent Test**: Put a CIA in a nested folder, browse to it and install it.

**Acceptance Scenarios**:

1. **Given** the Remote Install tab, **When** the user presses "SD files", **Then** the app shows folders and CIA files, starting at the SD root.
2. **Given** a selected CIA, **When** the user looks at the top screen, **Then** it shows the CIA information that FBI shows.
3. **Given** a selected CIA, **When** the user chooses to install and confirms, **Then** it installs with progress and cancel, and the CIA file stays on the SD card.
4. **Given** a selected CIA, **When** the user chooses "Install and delete", **Then** the CIA file is deleted after a successful installation. It stays when the installation fails or is cancelled.

---

### User Story 5 - Install from a QR code or typed URL (Priority: P2)

The user scans a QR code or types a link instead of sending it from a PC.

**Why this priority**: These are existing FBI install methods and appear in the requested layout.

**Independent Test**: Install the same CIA once from a QR code and once from a typed URL.

**Acceptance Scenarios**:

1. **Given** the user presses "Scan QR code", **When** the camera sees a code with a link, **Then** the app asks for confirmation and installs.
2. **Given** the scanner is open, **When** the user chooses to switch camera, **Then** the other camera is used.
3. **Given** the user presses "Enter URL", **When** they submit one or more links, **Then** the app asks for confirmation and installs.

---

### User Story 6 - Launch or delete a title (Priority: P2)

The user opens the actions of a selected title and launches it, deletes it, or deletes it with its ticket.

**Why this priority**: It makes the grid useful for management, not only viewing.

**Independent Test**: Install a test title, launch it, then delete it and check that it is gone.

**Acceptance Scenarios**:

1. **Given** a selected title, **When** the user opens its actions, **Then** the app offers Launch, Delete, and Delete with ticket.
2. **Given** a game card title or a system title, **When** the user opens its actions, **Then** only Launch is offered.
3. **Given** the user chooses a deletion, **When** the confirmation appears, **Then** nothing happens until they confirm.
4. **Given** a confirmed deletion succeeds, **When** the grid is shown again, **Then** the title is not in it.
5. **Given** no FTP transfer runs, **When** the user chooses Launch, **Then** the title starts at once.
6. **Given** an FTP transfer runs, **When** the user chooses Launch, **Then** the app warns that launching stops the transfer and asks whether to continue.

### Edge Cases

- **Wi-Fi is off when the tab opens**: the top screen says that there is no connection and shows no address. "SD files" still works.
- **Wi-Fi drops**: the top screen stops showing "Ready to receive". The servers return when Wi-Fi returns, unless the user pressed Stop.
- **The lid is closed while the servers run**: the console stays awake, so transfers continue.
- **A server cannot start**: the app names the failed server and the reason; the other server still works.
- **A title has no icon or name**: the grid shows a placeholder icon, and the title ID replaces the name, as in FBI. A system title without both, or with an icon of only one colour, is left out.
- **There are no titles to show or loading fails**: the grid shows an empty state or the error.
- **An install fails or is cancelled**: the app shows the reason. As in FBI, an existing version is removed before the new one is written, so it is not restored.
- **A CIA is meant for New 3DS and the console is an old model**: the app warns and asks whether to continue, as in FBI.
- **The free space is not enough or the file is damaged**: installation stops with an error and the app stays usable.
- **A link request arrives while the Titles tab is open**: the confirmation appears over the current tab.
- **A link request arrives during an installation**: it does not interrupt or change the current installation.
- **A link request arrives during an FTP file transfer**: the app refuses it with a message, and the transfer continues.
- **The user starts an installation from the SD card during an FTP file transfer**: the app refuses it with a message.
- **An FTP client starts a file transfer while an installation or its confirmation is open**: the client gets an error. It can still list files.
- **The game card is inserted or removed**: the user can refresh the list, as in FBI.
- **The user exits during an FTP transfer**: the servers stop and the client sees a closed connection.

## Requirements *(mandatory)*

### Functional Requirements

**Navigation and appearance**

- **FR-001**: The app MUST have two tabs, Titles and Remote Install, in a toolbar at the top of the bottom screen.
- **FR-002**: L MUST select the left tab and R the right tab. Touching a tab MUST select it.
- **FR-003**: Every function MUST be usable with buttons, and every on-screen control MUST also respond to touch.
- **FR-004**: The top screen MUST show the app name, version, Wi-Fi state and battery percentage.
- **FR-005**: All screens, prompts, progress views and errors MUST use one restrained, modern visual style.

**Titles**

- **FR-006**: The app MUST show all titles from the SD card, system memory and an inserted game card, including DS titles, as an icon grid. It MUST leave out system titles that have no name and no icon, or an icon of only one colour.
- **FR-007**: The grid MUST use FBI's default order: by media type, then by name.
- **FR-008**: The top screen MUST show the selected title's details listed in User Story 1.
- **FR-009**: Users MUST be able to refresh the title list. The list MUST also update after an install or deletion made in the app.
- **FR-010**: Users MUST be able to launch a title, delete it, and delete it with its ticket. Launch is limited to applications by FR-025 of feature 002. Deletion MUST NOT be offered for game cards and system titles.
- **FR-011**: Deletion MUST require confirmation. Launch MUST require it only while an FTP file transfer runs, with a warning that launching stops the transfer.

**Servers**

- **FR-012**: Both servers MUST start when the Remote Install tab is first opened, keep running when the user changes tabs, and stop when the app exits.
- **FR-013**: The tab MUST have one button that stops both servers and then starts them again. After a manual stop, the servers MUST stay stopped until the user presses Start.
- **FR-014**: The top screen MUST show the current server state, console IP, and ports 5000 (Remote Install) and 5021 (FTP).
- **FR-015**: Remote Install MUST accept requests from existing PC tools made for FBI without changes to those tools.
- **FR-016**: FTP MUST let a client list, download, upload, rename and delete files and folders on the SD card without a password.
- **FR-017**: FTP MUST NOT install received files.
- **FR-017a**: An installation and an FTP file transfer MUST NOT run at the same time. The app MUST refuse the one that starts second.

**Installation**

- **FR-018**: Users MUST be able to install from received links, a scanned QR code, typed links, and a CIA chosen on the SD card.
- **FR-019**: Installation from links MUST support the same content types as FBI: CIA, ticket, 3DSX and SMDH.
- **FR-020**: Every installation MUST require confirmation on the console.
- **FR-021**: The app MUST show progress during installation, allow cancellation, and report success or the reason for failure.
- **FR-022**: The SD browser MUST show folders and CIA files, and MUST NOT offer copy, delete, rename or new folder in v1. Feature 003 replaces this browser with a file manager.

**Origin of code**

- **FR-023**: Title, installation, QR and Remote Install behaviour MUST come from the FBI code, and FTP from the ftpd code, instead of new implementations.
- **FR-024**: tman MUST be distributed under GPL-3.0 and MUST keep the copyright and licence notices of FBI, ftpd and their bundled libraries.

### Key Entities

- **Title**: Installed software. Has an ID, name, description, publisher, icon, media type, version, product code, region and size.
- **Install request**: One or more links or one CIA file, with its source (network, QR, typed, SD) and confirmation state.
- **Installation**: A confirmed request in progress. Has a current item, item count, progress, speed, remaining time and result.
- **Server**: Remote Install or FTP. Has a port and a state: running, stopped or failed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the same console, the grid contains 100% of the titles that FBI lists with its default options, with matching details, except the system titles that FR-006 leaves out.
- **SC-002**: A user can go from the opening screen to a console ready to receive with one action.
- **SC-003**: The PC scripts supplied with FBI complete an installation through tman without modification.
- **SC-004**: A CIA that FBI installs successfully also installs through each of the four sources.
- **SC-005**: Files sent over FTP in either direction match the originals in 100% of test transfers.
- **SC-006**: No title is deleted or installed without confirmation on the console, and no launch stops an FTP transfer without it.
- **SC-007**: Every v1 function can be completed with buttons only.
- **SC-008**: The user approves the look of both tabs on a real console before v1 is accepted.

## Assumptions

- The console runs custom firmware that permits title installation, as FBI requires.
- The user's development machine already has all software needed for 3DS homebrew.
- The user has fixed these constraints for planning: citro2d for drawing, a custom widget set, a dark theme, modern C++, and reuse of FBI and ftpd code.
- The local network is trusted. Anyone on it can read, change and delete SD card files while the servers run; the user accepted this.
- Interface text is in English, as in the user's layout.
- Behaviour that this document does not define follows FBI, including button roles (A selects, B returns).

### Out of Scope for v1

- Other FBI functions: save data, extdata, tickets, seeds, secure values, SMDH export, pending titles, NAND dump, self-update and full file management. They come in later versions.
- FBI's "Repeat last request" and "Forget last request", which are not in the requested layout.
- FBI's options for filtering and sorting titles.
- FTP login settings and changing the ports.
