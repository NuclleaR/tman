# Feature Specification: SD file manager

**Feature Branch**: `003-sd-file-manager`

**Created**: 2026-12-23

**Status**: Draft

**Input**: User description (translated from Ukrainian): "A file manager for the SD card must be made." Added later: "Add layouts to the settings. The first: the list of files at the bottom, details at the top; the top screen is almost empty, but everything works with the stylus. The second: the list of files at the top, actions at the bottom; then everything is controlled with buttons. Switching between grid and list is also in the settings, and in the file manager itself with ZL and ZR."

## Clarifications

### Session 2026-12-23

- Q: Where is the file manager? → A: In a third tab, "Files". The "SD files" button disappears from Remote Install, and CIA files are installed from the new tab.
- Q: What can it do besides copy, move, rename, delete, new folder and installing a CIA? → A: Select several files and folders, install several CIA files with one confirmation, and show hidden files with a setting. A viewer for text and pictures was offered and not chosen.
- Q: What happens when a file with the same name exists at the destination? → A: The app asks each time: Replace, Skip or Cancel, with a way to use the answer for the rest.
- Q: What happens when a folder with the same name exists there? → A: The app first asks about the folder: Merge, Skip or Cancel. After Merge it asks about equal files.
- Q (2026-12-26, replaces the two answers above): What does Paste offer when the name exists? → A: For a file Duplicate, Override or Skip; for a folder Duplicate, Merge or Skip; each also for the rest, and Cancel. In the folder of the item itself: Duplicate or Skip. The duplicate of `photo.jpg` is `photo_(copy).jpg`, then `photo_(copy 2).jpg`.
- Q: How are important folders protected? → A: Delete, move and rename are allowed, with a separate warning that says what will be lost.
- Q: What gets this warning? → A: `Nintendo 3DS`, `luma`, `boot.firm`, `3ds`, `boot.3dsx` and `gm9`, with everything inside them.
- Q: Can file operations run during an FTP transfer? → A: No. Only one of them runs, and the other is refused with a reason, as for installations.
- Q: What happens when one of several CIA files fails to install? → A: The app shows the reason and asks whether to continue with the rest.
- Q: On which screen are the files? → A: The user chooses the layout in the settings: files at the bottom with details at the top, or files at the top with actions at the bottom. Files at the top is the standard.
- Q: Are the files a list or a grid? → A: The user chooses this in the settings, or with ZL (list) and ZR (grid) in the Files tab. Both ways save the choice. The list is the standard.
- Q: Can the actions at the bottom be pressed with the stylus when the files are at the top? → A: Yes, with buttons and with the stylus.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Browse the SD card in its own tab (Priority: P1)

The user opens the "Files" tab, sees all files and folders on the SD card, and installs a CIA from there.

**Why this priority**: All other stories need this list, and it replaces "SD files" without losing a function.

**Independent Test**: Open the tab, go into nested folders and back, compare the list with the card on a PC, and install a CIA.

**Acceptance Scenarios**:

1. **Given** the app is open, **When** the user changes tabs with L, R or the stylus, **Then** the tabs are Titles, Files and Remote Install, in this order.
2. **Given** the Files tab, **When** it opens for the first time after the start, **Then** it shows the folders and files of the SD root.
3. **Given** a folder inside another one, **When** the user presses B or taps the bar with the path, **Then** the parent folder is shown and the folder that the user left is selected.
4. **Given** a selected file, **When** the user looks at the screen without the files, **Then** its name and size are shown. For a CIA, the details are the same as before in "SD files".
5. **Given** a CIA, **When** the user opens its actions, **Then** Install and Install and delete are offered, and work as in feature 001.
6. **Given** the Remote Install tab, **When** the user opens it, **Then** there is no "SD files" button.

---

### User Story 2 - Copy, move, rename, delete and create (Priority: P1)

The user tidies the SD card without a PC.

**Why this priority**: This makes the tab a file manager.

**Independent Test**: On a test folder, do each operation with a file and with a folder that has files in it, then compare the card on a PC.

**Acceptance Scenarios**:

1. **Given** a file or folder, **When** the user chooses Copy or Move, opens another folder and chooses Paste, **Then** it is there with all its contents. After Move it is not in the old place.
2. **Given** a file or folder, **When** the user chooses Rename and enters a free, valid name, **Then** it has the new name and stays selected.
3. **Given** a file or folder, **When** the user chooses Delete, **Then** nothing is deleted until the user confirms. The confirmation names it.
4. **Given** any folder, also an empty one, **When** the user chooses New folder and enters a name, **Then** the folder appears and is selected.
5. **Given** a long operation, **When** it runs, **Then** the app shows its progress and the user can cancel it.
6. **Given** a file with the same name at the destination, **When** the user pastes, **Then** the app asks Duplicate, Override, Skip or Cancel, and offers to use the answer for the rest. After Duplicate, `a.txt` stays and the new file is `a_(copy).txt`.
7. **Given** a folder with the same name there, **When** the user pastes, **Then** the app asks Duplicate, Merge, Skip or Cancel before it asks about files in it.

---

### User Story 3 - Protection of important folders (Priority: P1)

The user is about to delete, move or rename something that the console, the custom firmware or the homebrew apps need, and gets a clear warning first.

**Why this priority**: One wrong deletion can remove all games and saves, so User Story 2 must not be published without it.

**Independent Test**: Start to delete each protected item and one file inside each, read the warning, and choose No.

**Acceptance Scenarios**:

1. **Given** `Nintendo 3DS` or something in it, **When** the user chooses Delete, Move or Rename, **Then** the warning says that installed games, updates, DLC and saves can be lost.
2. **Given** `luma` or `boot.firm`, **When** the user chooses one of these actions, **Then** the warning says that the custom firmware can lose its settings or stop starting.
3. **Given** `3ds` or `boot.3dsx`, **When** the user chooses one of these actions, **Then** the warning says that homebrew apps and their data, also the settings of tman, can be lost.
4. **Given** `gm9`, **When** the user chooses one of these actions, **Then** the warning says that GodMode9 scripts and backups can be lost.
5. **Given** a warning, **When** the user answers No or closes it, **Then** nothing changes.

---

### User Story 4 - Several files at once (Priority: P2)

The user marks several files and folders and copies, moves or deletes them together.

**Why this priority**: It saves much time, but each operation also works without it.

**Independent Test**: Mark two files and a folder, move them, then mark and delete them.

**Acceptance Scenarios**:

1. **Given** a folder, **When** the user marks items with a button or the stylus, **Then** the marks are visible, and the app shows how many items are marked.
2. **Given** marked items, **When** the user chooses Copy, Move or Delete, **Then** it applies to all of them. The confirmation of a deletion says how many.
3. **Given** a protected item among the marked ones, **When** the user chooses Move or Delete, **Then** the warning of User Story 3 appears.
4. **Given** marked items, **When** the user opens another folder or clears the marks, **Then** nothing is marked.

---

### User Story 5 - Install several CIA files (Priority: P2)

The user installs a game, its update and its DLC with one confirmation.

**Why this priority**: Useful with updates and DLC, but the files can be installed one by one.

**Independent Test**: Put two good CIA files and a damaged one in a folder and install all of them.

**Acceptance Scenarios**:

1. **Given** a folder with several CIA files, **When** the user opens the actions, **Then** the app offers to install all CIA files of this folder.
2. **Given** marked CIA files, **When** the user chooses to install, **Then** only the marked ones are installed.
3. **Given** several CIA files, **When** the user is asked to confirm, **Then** the question says how many there are and offers Install, Install and delete, and Cancel.
4. **Given** one of them fails, **When** others are left, **Then** the app shows the reason and asks whether to continue with the rest.
5. **Given** the end, **When** the result is shown, **Then** it says how many were installed. With "Install and delete", only the installed files are deleted.

---

### User Story 6 - Hidden files (Priority: P3)

The user turns on a setting and sees hidden files and folders.

**Why this priority**: Needed rarely.

**Independent Test**: Hide a file on a PC, then compare the list with the setting off and on.

**Acceptance Scenarios**:

1. **Given** the setting is off, which is the standard, **When** a folder is shown, **Then** hidden items are not listed.
2. **Given** the setting is on, **When** a folder is shown, **Then** hidden items are listed.

---

### User Story 7 - Choose the layout and the view (Priority: P2)

The user chooses which screen shows the files, and whether they are a list or a grid.

**Why this priority**: One layout and one view are enough to manage files, but the two layouts suit different habits.

**Independent Test**: In each of the four combinations, open a folder, mark two files, copy them and paste them in another folder.

**Acceptance Scenarios**:

1. **Given** the standard settings, **When** the Files tab opens, **Then** the top screen shows a list of the files, and the bottom screen shows the details and the actions.
2. **Given** the layout with the files at the top, **When** the user wants an action, **Then** it can be chosen with buttons or with the stylus, without opening another screen.
3. **Given** the layout with the files at the bottom, **When** the user works in the tab, **Then** the bottom screen shows the files, the top screen shows the details, and everything works with the stylus.
4. **Given** the Files tab, **When** the user presses ZL or ZR, **Then** the files are shown as a list or as a grid, the same item stays selected, and the marks stay.
5. **Given** a view chosen with ZL or ZR, **When** the user opens the settings or starts the app again, **Then** it is still chosen.
6. **Given** the grid, **When** a CIA has an icon, **Then** the grid shows this icon.

### Edge Cases

- **The console has no ZL and ZR, as an Old 3DS**: the view can be chosen in the settings.
- **The choice of the view cannot be saved**: the view changes until the app closes, and the app shows the reason.
- **A name does not fit in the grid**: it is shortened there; the full name of the selected item is on the other screen.

- **Not enough free space**: the app says so before it copies anything.
- **Cancel or failure during a copy**: no incomplete file stays. Items that were already copied stay.
- **Cancel or failure during a move**: each item is complete in the old or in the new place, never in neither.
- **Cancel or failure during Replace**: the old file stays complete until the new one is complete.
- **Cancel or failure during a deletion**: what is already deleted cannot come back. The app says that the operation did not finish.
- **A folder is pasted into itself or into a folder inside it**: refused with a reason.
- **A copied item is pasted into the folder where it already is**: the app asks Duplicate, Skip or Cancel. An item never replaces itself.
- **A moved item is pasted into the folder where it already is**: refused with a reason.
- **The name of a duplicate exists too**: it gets the next free number. A name that would be too long is shortened before `_(copy)`.
- **A file replaces a folder, or a folder a file**: refused for this item with a reason; Duplicate, Skip and Cancel are offered.
- **The copied or cut item is gone when the user pastes**: the app says so and refreshes the list.
- **A name is empty, too long, has a character that the card does not allow, or exists already**: refused with a reason, and nothing changes. Upper and lower case count as equal, as on the card.
- **A folder with hidden items is copied, moved or deleted**: the hidden items are included, whatever the setting says. The confirmation of a deletion mentions them if there are any.
- **Another program changed the card, such as FTP**: the user can refresh the list. An operation on an item that is gone shows an error.
- **The lid is closed or HOME is pressed during an operation**: the same as during an installation in feature 001.
- **START during an operation**: does nothing, as during an installation.
- **A file of tman itself is deleted, such as the running 3DSX**: allowed after the warning for `3ds`.

## Requirements *(mandatory)*

### Functional Requirements

**Tab and list**

- **FR-001**: The app MUST have the tabs Titles, Files and Remote Install, in this order. Remote Install MUST always be the last tab. The "SD files" button MUST be removed. This replaces FR-022 of feature 001.
- **FR-002**: The Files tab MUST show all folders and files of the open folder, folders first, then by name. Reading a folder MUST NOT block the app.
- **FR-003**: The tab MUST keep the open folder and the selection while the user changes tabs.
- **FR-004**: The screen without the files MUST show the full name and the size of the selected file, and for a CIA the details from feature 001.
- **FR-005**: Users MUST be able to refresh the list.
- **FR-006**: In both layouts all functions MUST be usable with buttons only. With the files at the bottom they MUST also be usable with the stylus only, except for text entry. With the files at the top the stylus MUST work for the actions, and the files are chosen with buttons. The hint bar MUST name the buttons that work.

**Operations**

- **FR-007**: Users MUST be able to copy, move, rename and delete files and folders, and create folders. Operations on a folder MUST include all its contents.
- **FR-008**: Copy and Move MUST remember the items until the user pastes them in another folder, chooses other items, or clears the choice. The app MUST show that items are waiting to be pasted. After a successful Paste, copied and moved items are no longer remembered. When the operation is cancelled or fails, the items that are still in the old place stay remembered.
- **FR-009**: Delete MUST require a confirmation that names the item or the number of items.
- **FR-010**: When a file exists at the destination, the app MUST ask Duplicate, Override, Skip or Cancel. When a folder exists there, it MUST ask Duplicate, Merge, Skip or Cancel. In the folder of the copied item itself it MUST ask Duplicate, Skip or Cancel. Duplicate MUST keep the existing item and give the new one the name with `_(copy)` before the extension, or `_(copy 2)` and so on. Users MUST be able to use an answer for the rest of the operation.
- **FR-011**: Copy, a move that has to copy, and Delete MUST show progress and MUST be cancellable.
- **FR-012**: A cancelled or failed operation MUST NOT leave an incomplete file, and MUST NOT lose an item other than by a confirmed deletion or replacement.
- **FR-013**: Before a copy, the app MUST check that the free space is enough.
- **FR-014**: A failure MUST be shown with the name of the item and the reason.
- **FR-015**: After an operation the list MUST show the new state.

**Protection**

- **FR-016**: Delete, Move and Rename MUST show a separate warning for `Nintendo 3DS`, `luma`, `boot.firm`, `3ds`, `boot.3dsx` and `gm9` in the SD root and for everything inside them. The warning MUST name the item and say what can be lost.
- **FR-017**: The warning MUST NOT depend on upper and lower case, and MUST also appear when a protected item is one of several.
- **FR-018**: File operations and FTP transfers MUST NOT run at the same time. The one that starts second MUST be refused with a reason. The same applies to installations.

**Several items**

- **FR-019**: Users MUST be able to mark several items in the open folder, see how many are marked, and clear the marks. Copy, Move and Delete MUST then apply to all of them. Rename MUST work only with one item.
- **FR-020**: Users MUST be able to install the marked CIA files, or all CIA files of the open folder, with one confirmation that says how many and offers Install, Install and delete, and Cancel.
- **FR-021**: When one of several installations fails and others are left, the app MUST show the reason and ask whether to continue. At the end it MUST say how many were installed.
- **FR-022**: "Install and delete" MUST delete only files that were installed successfully.

**Settings**

- **FR-023**: The settings MUST have a switch for hidden files, which is off by default.
- **FR-024**: The settings MUST have the layout of the Files tab: files at the top with the actions at the bottom, which is the standard, or files at the bottom with the details at the top.
- **FR-025**: The settings MUST have the view of the files: list, which is the standard, or grid. In the Files tab ZL MUST choose the list and ZR the grid, and the app MUST save this choice.
- **FR-026**: A change of the layout or the view MUST keep the open folder, the selection, the marks and the waiting items.

### Key Entities

- **Item**: a file or folder on the SD card. It has a name, a place and a kind (folder, CIA, other file); a file has a size. It can be hidden, protected or marked.
- **Waiting items**: the items chosen with Copy or Move, and which of the two it was.
- **Operation**: a copy, move, deletion or series of installations, with its progress, the answers for the rest, and its result.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The list shows 100% of the items that a PC shows for the same folder, except hidden ones while the setting is off.
- **SC-002**: A copied folder has the same files with identical contents as the original.
- **SC-003**: In every test with a cancelled or failed copy, move or replacement, no file is lost or incomplete.
- **SC-004**: No item is deleted or replaced without an answer of the user, and no protected item is deleted, moved or renamed without its warning.
- **SC-005**: The user installs a game, its update and its DLC from one folder with one confirmation.
- **SC-006**: The app answers to buttons during every operation, also in a folder with 1000 items.
- **SC-007**: Everything that "SD files" could do still works in the Files tab.
- **SC-008**: Every operation succeeds in all four combinations of layout and view.

## Assumptions

- Names are entered with the keyboard of the console, as for links.
- The order of the list and the details of a CIA stay as in "SD files".
- Installed titles are not removed through files; deleting titles stays in the Titles tab.
- The local network and FTP stay as in features 001 and 002.
- The user's console is a New 3DS. Speed on an Old 3DS is not checked.

### Out of Scope

- Viewing or editing text and pictures
- Archives such as ZIP, search, and other orders of the list
- The internal memory of the console (NAND), save data and extdata
- Installing ticket files from the SD card
- A trash folder or undo
