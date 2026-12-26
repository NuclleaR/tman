# Contract: Network

5000 and 5021 are the standard ports. Since feature 002 the user can change them ([settings](../../002-settings-updates-releases/contracts/settings-file.md)).

## Remote Install - TCP 5000

Compatible with FBI. Taken from FBI `remoteinstall.c` and `servefiles.py`.

| Step | Direction | Data |
|------|-----------|------|
| 1 | PC → console | 4 bytes: payload length, unsigned, big-endian |
| 2 | PC → console | Payload: links separated by `\n` |
| 3 | console → PC | 1 byte `0x00` when the request is finished, declined or rejected |
| 4 | console | Closes the connection |

- The connection stays open during the installation. PC scripts use step 3 to stop their file server.
- Length 131072 or more: rejected with an error on the console.
- At most 128 links are used.
- A request without links: rejected with an error on the console.
- A request during an FTP file transfer: rejected with an error on the console.
- An incomplete request does not block the UI and does not install anything. The next client replaces it.
- The console downloads each link itself over HTTP or HTTPS, with up to 50 redirects.

## FTP - TCP 5021

- Any user name and password are accepted.
- Root is the SD card.
- Passive and active transfers work as in ftpd. Data connections use additional ports.
- Supported: list, download, upload, resume, rename, delete, create and remove folders.
- While an installation or its confirmation is open, or since feature 003 while the Files tab changes files, `RETR`, `STOR` and `APPE` get reply 450. The file is not changed.
- `SITE` is not supported.
- Uploading a CIA only stores the file.
