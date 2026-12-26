# Data model: SD file manager

## Item

| Field | Meaning |
|-------|---------|
| name | As on the card |
| path | From the SD root; a folder ends with a slash |
| kind | Folder, Cia or File. Cia is decided by the name, as before |
| hidden | The attribute on the card |
| size | Only for files; read with the folder |

Order: folders first, then by name without case.

## Browser

| Field | Meaning |
|-------|---------|
| folder | The open folder, the SD root at first |
| state | loading, ready, failed (reason) |
| items | Without hidden ones while show_hidden_files is off |
| selected | One item, or none in an empty folder |
| marks | Paths in the open folder |
| cia | Details of the selected CIA, read separately |

- Opening another folder removes the marks.
- Reading the same folder again keeps the marks and the selection of items that still exist. If the selected one is gone, its position is kept.
- **Targets** of an action: the marked items, or the selected one when nothing is marked.

## WaitingItems

| Field | Meaning |
|-------|---------|
| paths | The targets when Copy or Move was chosen |
| mode | copy or move |

- One set at a time. A new Copy or Move replaces it. "Clear waiting items" removes it.
- After a Paste: a successful copy or move removes them. After a cancelled or failed move, those that still exist stay. A cancelled or failed copy keeps all of them.
- They are not saved when the app closes.

## Operation

| Field | Meaning |
|-------|---------|
| kind | scan, copy, move, delete |
| sources | Paths |
| destination | Folder, for copy and move |
| totals | Files, folders, hidden items, bytes; from the scan |
| progress | Current item, files done, bytes done |
| answers | For the rest: files (duplicate, override, skip), folders (duplicate, merge, skip) |
| result | done, cancelled, or the item and the reason |

States: `scanning` → `waiting for the confirmation` (delete only) → `running` → `done`, `cancelled` or `failed`.

Refused before it starts:
- Moving into the folder where the item already is
- Pasting a folder into itself or into a folder inside it
- Not enough free space (copy)
- An FTP transfer is running

Conflicts at the destination:

| Source | Existing | Question |
|--------|----------|----------|
| File | File | Duplicate, Override, Skip, Cancel |
| Folder | Folder | Duplicate, Merge, Skip, Cancel |
| File | Folder, or the reverse | Reason; Duplicate, Skip, Cancel |
| Copied item | Itself, in the same folder | Duplicate, Skip, Cancel |

A duplicate is `<name>_(copy)<extension>`, then `_(copy 2)`. A folder and a name such as `.conf` have no extension. A duplicated folder gets all its contents without more questions.

A skipped item stays in its old place. After a move with skipped items, their folder stays too.

An error stops the operation at that item. Completed items stay completed.

## Protection

| First part of the path | What can be lost |
|------------------------|------------------|
| `Nintendo 3DS` | Installed games, updates, DLC and saves |
| `luma`, `boot.firm` | Settings of the custom firmware, or its start |
| `3ds`, `boot.3dsx` | Homebrew apps and their data, also the settings of tman |
| `gm9` | GodMode9 scripts and backups |

Compared without case. With several targets, the warning names each kind once.

## Settings (change to 002)

| Field | Values | Standard | Takes effect |
|-------|--------|----------|--------------|
| show_hidden_files | yes, no | no | On return to the Files tab |
| files_layout | top, bottom (the screen with the files) | top | On return to the Files tab |
| files_view | list, grid | list | On return to the Files tab; at once with ZL and ZR |

## InstallRequest (change to 001)

- `items` can have several paths for `SdFile`.
- Each item has a result: installed, failed, not started. "Install and delete" deletes only installed ones.
