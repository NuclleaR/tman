# Research: SD file manager

Sources: FBI `source/fbi/files.c`, `action/pastecontents.c`, `action/deletecontents.c`, `action/rename.c`, `action/newfolder.c`; libctru `fs.h`; the code of tman.

## R1. Which code is reused

- **Decision**: Extend `SdBrowser` and move it to `src/files/`. Migrate the rules of FBI's paste, delete, rename and new folder, but write one operation class for them.
- **Rationale**: The browser already reads folders in a worker. FBI builds a list of all contents first and has a separate file and state for each action. FBI has no Move, does not ask about existing files, and writes directly over them, which breaks FR-010 and FR-012.
- **Alternatives considered**: `DataOperation` for copies: it is made for a flat list of downloads and has no folders, conflicts or skipped items.

## R2. Move

- **Decision**: `FSUSER_RenameFile` and `FSUSER_RenameDirectory` to the new path. When a folder is merged, its contents are moved one by one, and the empty folder is deleted at the end.
- **Rationale**: Source and destination are always on the same card, so no data is copied. The size does not matter, no free space is needed, and an item is always complete in one of the two places.
- **Consequence**: Only Copy and Delete, and Move with Merge, take long enough for progress.
- **Alternatives considered**: Copy and delete: slow, needs space, and can lose data.

## R3. Copy

- **Decision**: Read and write blocks of 256 KiB to a temporary file in the destination folder, then give it the final name. Folders are created with their attributes. Between blocks the worker checks Cancel and the HOME Menu.
- **Rationale**: An incomplete file never has the final name (FR-012). The block size is the one that installations from the card use.
- **On cancel or error**: the temporary file is deleted. Items that are complete stay.

## R4. Replace

- **Decision**: The old file gets a free temporary name, the new one gets the final name, and only then the old one is deleted. If the second step fails, the old one gets its name back. Temporary names are `<name>.tman-new` and `<name>.tman-old`, with a number when they are taken.
- **Rationale**: The system does not rename over an existing file. The current `replace_sd_file` uses `<name>.old` and deletes a file that already has this name. In a file manager this could be a file of the user.
- **Consequence**: `replace_sd_file` changes for all its users: the settings and the 3DSX update.

## R5. Scan before Delete and Copy

- **Decision**: The worker first counts files, folders, hidden items and bytes. Delete shows the numbers in its question. Copy uses them for the progress and the free space.
- **Rationale**: A confirmation with "1240 files, 2.1 GiB" prevents mistakes, and the edge case about hidden items needs the count.
- **Alternatives considered**: `FSUSER_DeleteDirectoryRecursively`: one call without progress or cancel.

## R6. Free space

- **Decision**: `FSUSER_GetSdmcArchiveResource`. The need is the sum of the new files, each rounded up to a cluster. Files that already exist at the destination are not in this sum. Before each of these files is written, the space for that one file is checked again. When a folder is duplicated, the space for its contents is checked before it is created.
- **Rationale**: Whether existing files are replaced or skipped is not known at the start. A check with all of them could refuse a copy that fits.

## R7. Questions during an operation

- **Decision**: The worker asks through a function that the screen passes in, as `install::Prompts` does, on top of `App::ask`. Answers "for all" are kept in the operation, separately for files and folders.
- **Rationale**: Exists and handles Cancel and the end of the app.
- **Dialog**: "Duplicate", "Override", "Skip", the same three with "all" and "Cancel" do not fit in one column of 220 px. The dialog gets a layout with columns, one for each answer, and "Cancel" below. With three columns the buttons have smaller text.

## R8. Actions

- **Decision**: With the files at the top, the bottom screen has a button for each action, always at the same place; an action that is not possible now is dim. With the files at the bottom, the actions are a list on their own screen, with only the possible ones.
- **Rationale**: Buttons at fixed places can be found without reading. A CIA can have ten actions, and a dialog has room for four.

## R9. Input

- **Decision**: ZL and ZR choose list and grid. A opens a folder, or goes to the actions of a file. X goes to the actions for everything, also in an empty folder. Y marks. B clears the marks if there are any, else opens the parent folder. With the stylus: a tap on the icon marks, a tap on the row is A, a menu button in the path bar is X, and the path is B.
- **Rationale**: FR-006 needs every function with buttons only and with the stylus only.
- **L and R**: With three tabs they go to the previous and the next tab, and stop at the ends.

## R10. Names

- **Decision**: The system keyboard with one line and the old name. tman refuses `\ / : * ? " < > |`, control characters, a dot or space at the end, and more than 255 UTF-16 units. Whether a name exists is asked from the card itself.
- **Rationale**: These are the rules of FAT32 long names. The card compares names without case, so a comparison in tman could differ for letters outside ASCII.
- **Only the case changes** (`game` to `Game`): allowed, through a temporary name.

## R11. Protection

- **Decision**: The first part of the path is compared without case with the six names of FR-016. The answer is the kind of the warning.
- **Rationale**: All names are ASCII and are in the SD root, so this also covers everything inside them.
- **When it appears**: For Delete it replaces the normal question. For Move and Rename it appears when the action is chosen.

## R12. Several CIA files

- **Decision**: `InstallRequest` can have several paths. After a failure with items left, one dialog shows the reason and offers Continue, Retry and Cancel. With "Install and delete", the worker deletes each file after its installation. For links nothing changes.
- **Rationale**: `DataOperation` already installs a list, but it reports only the last result, and after "Retry?" with No it goes on without asking.
- **Order**: by name, as in the list. The system accepts an update or DLC before its game.

## R13. Loading the tab

- **Decision**: The card is read when the tab opens for the first time, and again on each return to the tab. The folder, the selection and the marks of items that still exist are kept.
- **Rationale**: FTP can add files while another tab is open. A read at the start of the app would slow the loading of titles.

## R14. FTP

- **Decision**: `ftp::Server::block_transfers()` for the time of an operation, also for New folder and Rename.
- **Limit**: It refuses file transfers only. An FTP client can still delete or rename during an operation; the operation then fails at that item with a reason.

## R15. Layouts and views

- **Decision**: One `FilesScreen` with the browser, the marks, the waiting items and the actions. The layout decides which screen gets the files. The view decides whether `List` or `IconGrid` draws them and moves the selection.
- **Rationale**: Both widgets already work with an area and an index, so all four combinations use the same state, and a change loses nothing (FR-026).
- **Focus with the files at the top**: X or A on a file moves the focus to the action buttons, B moves it back. A tap on a button works at any time.
- **CIA icons in the grid**: The worker reads the visible CIA files one after another, the selected one first. Icons of other folders are dropped. A placeholder is shown until then.
- **ZL and ZR**: Only New 3DS models have them. The settings offer the same choice.

## Open points for the console

- The longest path that the system accepts
- Whether read-only files can be renamed and deleted
- The speed of a copy, and the free space value
