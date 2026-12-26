# Contract: UI

Changes to the UI contracts of [001](../../001-titles-remote-install/contracts/ui.md) and [002](../../002-settings-updates-releases/contracts/ui.md). The style stays.

## Toolbar

Three tabs of 84 px between L and R: Titles, Files, Remote Install; then the gear. A tap on L or R chooses the tab next to it. Remote Install is always the last tab. The Remote Install tab has three buttons: "Scan QR code", "Enter URL", and the server button.

## Files tab, files at the top (standard)

| Screen | Part | Position |
|--------|------|----------|
| Top | Header | As before |
| Top | Path bar | 24 px: the path, and at the right "3 marked" |
| Top | Files | 188 px |
| Bottom | Details | Name, size; for a CIA the title name and version. Below it the waiting items: "2 items to copy" |
| Bottom | Actions | Buttons in 3 columns, at fixed places; dim when not possible |

## Files tab, files at the bottom

| Screen | Part | Position |
|--------|------|----------|
| Bottom | Path bar | 24 px below the toolbar: an arrow and the path, and a menu button of 32 px at the right end. In the SD root there is no arrow |
| Bottom | Files | 168 px |
| Top | Details | A CIA as in "SD files"; another file or a folder with icon, name and size. Below it "3 marked" and the waiting items |

## Views

- **List**: rows of 28 px with icon, name, and the size of a file. A marked row has a check mark instead of its icon.
- **Grid**: 5 columns and 3 rows, with the icon and a shortened name. A CIA has its own icon. A marked item has a check mark on the icon.

## Buttons in the Files tab

| Button | Action |
|--------|--------|
| D-Pad, Circle Pad | Move |
| A | Open the folder, or go to the actions of the file |
| X | Go to the actions |
| Y | Mark or unmark, and go to the next item |
| B | Clear the marks; without marks, the parent folder. From the actions, back to the files |
| ZL / ZR | List / grid |
| L / R | Previous / next tab; nothing at the ends |
| SELECT, START | As in the other tabs |

Touch with the files at the top: a tap on an action. Touch with the files at the bottom: a tap on a row or cell is A, on the icon of a row Y, on the path B, on the menu button X. In the grid, holding the stylus on a cell is Y.

## Hints

| Screen | Text |
|--------|------|
| Files | X: Actions, Y: Mark, B: Back. In the root without B. While the actions have the focus only "B: Files". With marks "B: Clear marks" |
| Actions | B: Back |
| Operation | B: Cancel; nothing after it is pressed |

## Actions

Buttons with the files at the top; a list on its own screen with the files at the bottom, with only the possible actions. The order is the same.

| Action | Possible when |
|--------|------------|
| Install | A target is a CIA. Several marked CIA files are installed together |
| Install all | The folder has more than one CIA and nothing is marked |
| Paste | Items are waiting |
| Copy, Move, Delete | There is a target |
| Rename | There is exactly one target |
| New folder | Always |
| Mark all | The folder is not empty and not everything is marked |
| Clear waiting items | Items are waiting |
| Refresh | Always |

## Settings

After "Sort titles by":

| Row | Value |
|-----|-------|
| Show hidden files | Switch |
| Files layout | Files at the top, Files at the bottom |
| Files view | List, Grid |

## Dialogs

| Event | Text | Options |
|-------|------|---------|
| Delete | The name or "3 items", then the number of files, folders and hidden items, and the size | Delete, Cancel |
| Delete something protected | Title "Warning"; the name, what can be lost, and the same numbers | Delete, Cancel |
| Move or Rename something protected | Title "Warning"; the name and what can be lost, then "Continue?" | Yes, No |
| A file exists | "<name> already exists." and both sizes | Duplicate, Override, Skip, the same three with "all", Cancel |
| A folder exists | "The folder <name> already exists." | Duplicate, Merge, Skip, the same three with "all", Cancel |
| File and folder with the same name | "<name> cannot replace a folder." or "… a file." | Duplicate, Skip, Cancel |
| A copy is pasted into its own folder | "<name> is already in this folder." | Duplicate, Skip, both with "all", Cancel |
| Not enough space | The need and the free space | OK |
| Refused name | The reason | OK |
| Moving into the same folder, or pasting a folder into itself | The reason | OK |
| FTP transfer runs | "An FTP transfer is running. Try again when it ends." | OK |
| Cancelled | How many items were finished | OK |
| Failed | The name and the reason, and how many items were finished | OK |
| Install several CIA files | "Install 3 CIA files?" and the names | Install, Install and delete, Cancel |
| One of them failed | The name and the reason | Continue, Retry, Cancel |
| End of several installations | "2 of 3 installed." | OK |

These questions have the title "Same name". The options are in one row, those with "all" in the row below, and Cancel is at the bottom. Duplicate is selected first. The options with "all" are left out when only one file is pasted, or one folder into its own folder. A successful Copy, Move, Delete, Rename or New folder shows no message; the list shows the result.

A question from the network can now appear over the Files tab. It waits while the actions, an operation or a dialog is open.
