# Contract: releases

Between the release workflow and the app. An installed app depends on it, so later versions must keep it.

## Publishing

1. Change `VERSION` in `CMakeLists.txt` on `main` and push it.
2. Push the tag `v<version>` on a commit of `main`.

The workflow stops before it publishes when:

| Check | Message |
|-------|---------|
| The tag is not on `main` | `Tag <tag> is not on main` |
| The tag is not the version | `Tag <tag> does not match version <version> in CMakeLists.txt` |
| The build fails or a file is missing | The failed step |

An existing release is never overwritten.

## Addresses that the app uses

| Purpose | Address |
|---------|---------|
| Newest version | `https://github.com/NuclleaR/tman/releases/latest`, which redirects to `/releases/tag/v<version>` |
| CIA | `https://github.com/NuclleaR/tman/releases/download/v<version>/tman.cia` |
| 3DSX | `https://github.com/NuclleaR/tman/releases/download/v<version>/tman.3dsx` |

The app sends no data about the user or the console. The request has only the user agent with the version of tman.

## Release notes

How to install the CIA and the 3DSX, the QR code, the direct link to the CIA, and GitHub's generated list of changes.
