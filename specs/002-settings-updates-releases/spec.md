# Feature Specification: Settings, updates and releases

**Feature Branch**: `002-settings-updates-releases`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description (translated from Ukrainian): "Now make a settings page. The ports can be set there. The update check and the app update are also in the settings, and this must be done. Set up GitHub Actions that publish a new version when a new tag appears in main, the way I usually do it in my repositories. Suggest what else can go in the settings." Added later: "There must also be a bar with hints at the bottom, as in FBI."

## Clarifications

### Session 2026-12-22

- Q: Where are the settings? → A: SELECT opens them. For the stylus there is a gear icon in the toolbar.
- Q: When does tman check for a new version? → A: At every start, which can be turned off, and with a button. An installation starts only after the user agrees.
- Q: Which server settings are there besides the ports? → A: FTP on or off, and starting the servers with the app. No FTP login.
- Q: Which app settings are there? → A: Showing the hidden titles, the grid order, and "About".
- Q: Which grid orders are there besides the name? → A: Size, and the installation date if it is possible.
- Q: When does a changed port or FTP switch take effect? → A: After the user restarts the servers with the button in the Remote Install tab. A message says so. A restart during a transfer asks first.
- Q: How is a tman that runs as a 3DSX file updated? → A: The 3DSX file is replaced.
- Q: How do the user's repositories publish? → A: A pushed tag `v*` builds the app and creates a release with the tag's name. The tag must be on the default branch and match the app version (`fbi-sender`). The release has the CIA, a QR code to install it, and generated notes (`3DSaveSync`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Change settings (Priority: P1)

The user opens the settings with SELECT or the gear icon, changes a value, and finds it unchanged after the next start.

**Why this priority**: Every other setting and the update need this page.

**Independent Test**: Change both ports, restart the servers, connect from a PC to the new ports, then restart the app and connect again.

**Acceptance Scenarios**:

1. **Given** either tab is open, **When** the user presses SELECT or taps the gear icon, **Then** the settings open. B or an on-screen control closes them, and the same tab is shown again.
2. **Given** the settings are open, **When** the user enters a valid port for Remote Install or FTP, **Then** it is saved.
3. **Given** the servers run, **When** the user changes a port or the FTP switch, **Then** a message says that the servers must be restarted with the button in the Remote Install tab, and the servers keep their old values until then.
4. **Given** such a change is waiting, **When** the user opens the Remote Install tab, **Then** the button offers to restart the servers.
5. **Given** an FTP transfer runs, **When** the user presses the restart button, **Then** the app warns that the restart stops the transfer and asks whether to continue.
6. **Given** FTP is turned off, **When** the servers start, **Then** only Remote Install runs, and the top screen shows that FTP is off.
7. **Given** starting the servers with the app is turned on, **When** the app starts, **Then** both enabled servers start without opening the Remote Install tab.
8. **Given** saved settings, **When** the app is closed and opened, **Then** all values are the same.

---

### User Story 2 - Publish a release (Priority: P1)

The author pushes a version tag that is on the main branch. A release with files that a console can install appears without other manual steps.

**Why this priority**: The update needs published releases, and users need a place to get the app.

**Independent Test**: Push a tag that matches the app version, then install the release on the console by its QR code.

**Acceptance Scenarios**:

1. **Given** a tag `v` plus the app version on the main branch, **When** it is pushed, **Then** a release with the tag's name appears with the CIA, the 3DSX, a QR code for the CIA, and generated notes.
2. **Given** a tag that is not on the main branch, **When** it is pushed, **Then** no release is created, and the failure names the reason.
3. **Given** a tag that does not match the app version, **When** it is pushed, **Then** no release is created, and the failure names both versions.
4. **Given** the build fails, **When** the run ends, **Then** no release is created.
5. **Given** a published release, **When** the user scans its QR code in tman or FBI, **Then** that version installs.

---

### User Story 3 - Update the app (Priority: P1)

The user learns that a newer version exists and installs it from the settings.

**Why this priority**: The user named it as required.

**Independent Test**: Install an older version, publish a newer one, update from the settings, and check the version in the header.

**Acceptance Scenarios**:

1. **Given** the check at start is on and Wi-Fi works, **When** the app starts and a newer version exists, **Then** the gear icon gets a mark, and the settings show the new version. No dialog appears, and the app stays usable during the check.
2. **Given** the settings are open, **When** the user presses the check button, **Then** the app shows the newer version, or says that the installed one is the latest, or shows why the check failed.
3. **Given** a newer version was found, **When** the user chooses to update, **Then** the app shows both versions and asks for confirmation before it downloads anything.
4. **Given** tman is installed as a CIA, **When** the user confirms, **Then** the new version installs with progress and Cancel.
5. **Given** tman runs as a 3DSX, **When** the user confirms, **Then** the file it was started from is replaced after the new one is completely downloaded.
6. **Given** the update succeeded, **When** the app reports it, **Then** it says that the new version runs after tman is opened again.
7. **Given** the check at start is off, **When** the app starts, **Then** it does not contact the release page.

---

### User Story 4 - See which buttons work (Priority: P2)

A bar at the bottom of the bottom screen shows the buttons that work now and what they do, as in FBI.

**Why this priority**: SELECT and X have no visible sign without it.

**Independent Test**: Open every screen and compare the bar with what the buttons do.

**Acceptance Scenarios**:

1. **Given** any screen, **When** it is shown, **Then** the bar lists its buttons and their actions.
2. **Given** the available actions change, **When** the screen updates, **Then** the bar changes with them.
3. **Given** a list or grid with more content than fits, **When** the user scrolls to the end, **Then** the bar does not cover the last item.

---

### User Story 5 - Choose what the grid shows (Priority: P3)

The user shows the hidden system titles or changes the order of the grid.

**Why this priority**: It is useful, but the grid already works without it.

**Independent Test**: Turn on the hidden titles and find a system module in the grid; order by size and compare the first titles.

**Acceptance Scenarios**:

1. **Given** showing hidden titles is on, **When** the grid is shown, **Then** it also contains the system titles that tman otherwise leaves out. They offer Launch only if they are applications (FR-025), and never Delete.
2. **Given** the order by size, **When** the grid is shown, **Then** the largest titles come first.
3. **Given** the order by installation date, **When** the grid is shown, **Then** the newest titles come first, and titles without a known date come after them.
4. **Given** either setting changes, **When** the user returns to the Titles tab, **Then** the grid follows it, and the selected title stays selected if it is still shown.

---

### User Story 6 - Read about the app (Priority: P3)

The user opens "About" in the settings and sees the version, the project address, and the projects whose code tman uses.

**Why this priority**: The licences ask for credit, and users need to know where the project is.

**Independent Test**: Open "About" and compare it with the licence files in the repository.

**Acceptance Scenarios**:

1. **Given** the settings are open, **When** the user opens "About", **Then** it shows the version, the project address, the licence of tman, and the authors and licences of FBI, ftpd and quirc.

### Edge Cases

- **The settings are missing or damaged**: the app starts and uses the standard value for each setting that it cannot read.
- **The settings cannot be saved**: the app shows the reason, and the old values stay.
- **Both servers get the same port, or the value is not a port**: the app refuses the value and says why.
- **The new port cannot be opened**: the app names the failed server and the reason, as it does now.
- **There is no Wi-Fi at start**: the check at start waits for it without a message.
- **Wireless communication is off at start**: the app turns it on, and off again when it closes. If the console refuses, the app works without Wi-Fi as before.
- **The check at start fails**: there is no message. Only the check button shows the reason.
- **The installed version is newer than the published one**: the app does not offer an update.
- **The newest release has no file for this package format**: the app shows an error and changes nothing.
- **The update fails or is cancelled during a 3DSX download**: the old file stays usable.
- **An FTP transfer or an installation runs**: the update is refused, as other installations are now.
- **A release for the tag already exists**: it is not overwritten.

## Requirements *(mandatory)*

### Functional Requirements

**Settings**

- **FR-001**: SELECT and a gear icon in the toolbar MUST open the settings from both tabs.
- **FR-002**: Every setting MUST be usable with buttons and by touch. A setting that is on or off MUST be shown as a switch.
- **FR-003**: The settings MUST contain: the Remote Install port, the FTP port, FTP on or off, starting the servers with the app, the update check at start, showing hidden titles, the grid order, the update, and "About".
- **FR-004**: Until the user changes them, the values MUST match the present behaviour: ports 5000 and 5021, FTP on, servers start with the Remote Install tab, hidden titles not shown, order by name. The update check at start MUST be on.
- **FR-005**: The app MUST keep the settings between starts and after an update.
- **FR-006**: The app MUST refuse a value that is not a port, and the same port for both servers.
- **FR-007**: A changed port or FTP switch MUST take effect at the next start of the servers. If they run, the app MUST say that they need a restart with the button in the Remote Install tab, and that button MUST offer the restart.
- **FR-008**: A restart of the servers during an FTP file transfer MUST require confirmation, with a warning that it stops the transfer.
- **FR-009**: The Remote Install tab MUST show the ports in use, and MUST show when FTP is turned off.

**Releases**

- **FR-010**: A pushed tag `v` plus a version MUST build the app and publish a release with the tag's name.
- **FR-011**: Publishing MUST stop with a clear reason when the tag is not on the main branch or does not match the app version.
- **FR-012**: Each release MUST contain the CIA, the 3DSX, a QR code with the link to the CIA, and notes about the changes.

**Updates**

- **FR-013**: The app MUST compare its version with the newest published release and offer only a newer one.
- **FR-014**: The app MUST check at start, unless the user turned it off, and when the user asks for it. The check MUST NOT block the app.
- **FR-015**: A newer version found at start MUST be shown by a mark on the gear icon and in the settings, without a dialog.
- **FR-016**: The app MUST NOT download or install an update without confirmation.
- **FR-017**: The update MUST match the running package: it installs the CIA, or replaces the 3DSX file that the app was started from.
- **FR-018**: The app MUST replace a 3DSX only after a complete download, so that a failure leaves the old file usable.

**Hints**

- **FR-019**: Every screen MUST show a bar at the bottom of the bottom screen with the buttons that work there and their actions. A MUST be left out where it only selects.
- **FR-024**: START MUST close the app from both tabs, the settings and "About", but not while a dialog is open.

**Grid**

- **FR-020**: Users MUST be able to show the system titles that the grid leaves out. The rule against deleting system titles MUST stay.
- **FR-021**: Users MUST be able to order the grid by name, by size, and by installation date if the console provides it. If it does not, the date order MUST NOT be offered.

**About**

- **FR-022**: "About" MUST show the version, project address, licence, and the authors and licences of the code that tman uses.

**Wireless**

- **FR-023**: If wireless communication is off when the app starts, the app MUST turn it on, and MUST turn it off when it closes, with START as well as from the HOME Menu or by launching a title. The app MUST close even when the console refuses this. If it was on, the app MUST leave it on. On an Old 3DS, which has a switch for wireless, the app MUST NOT change it.

**Title actions**

- **FR-025**: The app MUST offer Launch only for applications: games, demos, system applications, DSiWare and game cards. Updates, DLC, system data, applets and modules MUST NOT offer it. For a title without any action, the app MUST say so.
- **FR-026**: When the user deletes a game that has an update or DLC installed, the app MUST show their sizes and the total, and offer to delete all, only the game, or nothing. It MUST NOT delete the update or DLC without this choice. If the game cannot be deleted, its update and DLC MUST stay. Deleting an update or DLC alone MUST NOT change the game.

### Key Entities

- **Settings**: The user's saved choices, listed in FR-003. Each one has a standard value.
- **Release**: A published version. Has a tag, a version, notes, a CIA, a 3DSX and a QR code.
- **Update state**: Not checked, checking, latest installed, newer version found, or failed with a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A user can open the settings from either tab with one action.
- **SC-002**: 100% of the settings keep their values after the app is closed, opened and updated.
- **SC-003**: The author publishes a version with one action after the version change: pushing the tag.
- **SC-004**: No release appears for a tag outside the main branch or with a wrong version.
- **SC-005**: A user goes from "newer version found" to an installed update without a PC.
- **SC-006**: An interrupted 3DSX update leaves a working app in 100% of tests.
- **SC-007**: On every screen, each listed button does what the bar says.
- **SC-008**: Without changed settings, the servers and the grid work as before this feature.

## Assumptions

- The project's GitHub repository stays public, so a console can read its releases without an account.
- The SD card keeps a date for each installed title. Two titles on the user's console had different, real dates (research R9). Titles in system memory and on game cards have none.
- Test versions are not published as releases, so there is no choice between stable and test updates.
- The interface stays in English, and the FTP server stays without a password.
