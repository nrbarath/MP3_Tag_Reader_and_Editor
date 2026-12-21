# MP3 Tag Reader and Editor (CLI)

![Language](https://img.shields.io/badge/Language-C-blue.svg)
![License](https://img.shields.io/badge/License-MIT-green.svg)
![Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20macOS%20%7C%20POSIX-lightgrey.svg)

A command-line utility written in C by **Barath NR** for inspecting and modifying ID3v2 metadata frames in `.mp3` files. It supports viewing tag headers and frames, editing individual supported frames via safe temporary-file replacement, and converting between big-endian, little-endian, and SyncSafe integer encodings.

## Features

- **Tag Inspection (`-v` / `-view`):** Parses the 10-byte ID3 header and extracts supported metadata frames (`TIT2`, `TPE1`, `TALB`, `TYER`, `TCON`, `COMM`).
- **Frame Editing (`-e` / `-edit`):** Rewrites a chosen frame into a temporary file (`temp.mp3`), updates the SyncSafe tag size in the header, copies remaining audio bytes in 1024-byte chunks, and atomically replaces the original file on success.
- **Multi-Word Arguments:** Joins trailing CLI tokens after the edit flag into a single space-delimited string.
- **Help Manual (`-h` / `-help`):** Prints usage syntax and available frame flags.
- **Binary & SyncSafe Handling:** Converts frame/header sizes between big-endian and host order and decodes/encodes ID3 SyncSafe integers.

## Implementation Details

| Area | Key Functions / Files | Behavior |
| :--- | :--- | :--- |
| CLI & argument parsing | `main`, `help` (`main.c`) | Validates argument counts, checks `.mp3` extension via `strrchr`, concatenates multi-word edit text with `malloc`/`strcat`, and dispatches `-h`, `-v`, or `-e`. |
| Supported frames | `supportedFrames` (`view.c`, `mp3.h`) | Defines `FRAME_COUNT` (`6`): `TPE1` (artist), `TIT2` (title), `TALB` (album), `TYER` (year), `TCON` (content type), and `COMM` (comment). |
| Tag reader | `view`, `display` (`view.c`) | Validates the `ID3` header, decodes SyncSafe tag size, skips padding zeros (`id[0] == 0`) and unsupported/empty frames, maps embedded NULs to `/`, and prints header + tag fields. |
| Tag editor | `edit`, `getOption` (`edit.c`) | Maps flags (`-t`/`-title`, `-A`/`-artist`, `-a`/`-album`, `-y`/`-year`, `-c`/`-contentType`, `-C`/`-comment`), streams frames to `temp.mp3`, converts `/` separators to `'\0'` in `COMM`, updates tag size if edited, and swaps files via `remove`/`rename`. |
| Endian & SyncSafe math | `convertEndian`, `convertSyncSafe`, `convertToSyncSafe` (`view.c`, `edit.c`) | Swaps 32-bit byte order and packs/unpacks 7-bit SyncSafe fields; note that `edit.c` writes frame sizes with `convertEndian` (big-endian) while decoding the header tag size as SyncSafe. |
| Memory cleanup | `freeFrames` (`view.c`) | Releases dynamically allocated frame content buffers (note: current `freeFrames` resets `metaData->title.content = NULL` after freeing each frame). |

## Project Structure

```text
.
├── .gitignore      # Ignores build artifacts, /mp3tag, and sample.mp3
├── LICENSE         # MIT License (Copyright (c) 2026 Barath NR)
├── README.md       # Project documentation
├── makefile        # Builds mp3tag from *.c objects; includes clean and objclean targets
├── mp3.h           # Structs (ID3Header, Frame, MP3TagDetails), macros, and prototypes
├── main.c          # CLI entry point, argument validation, and help manual
├── view.c          # ID3v2 parser, endian/SyncSafe helpers, display, and cleanup
└── edit.c          # Option mapping, temp-file frame rewriting, and SyncSafe encoder
```

## Getting Started

### Prerequisites

- A C compiler (`gcc`) and `make`.
- An `.mp3` file containing an ID3v2 tag (tested locally with `sample.mp3`, which is ignored by `.gitignore`).

### Clone & Build

```bash
git clone [https://github.com/](https://github.com/)<your-username>/<your-repo-name>.git
cd <your-repo-name>
make
```

To remove build artifacts:

```bash
make objclean   # removes *.o
make clean      # removes *.o and mp3tag
```

### Usage

#### View Tags

```bash
./mp3tag -v song.mp3
```

#### Edit a Frame

```bash
./mp3tag -e song.mp3 -t New Song Title
./mp3tag -e song.mp3 -A Artist Name
./mp3tag -e song.mp3 -C eng/Description/Comment text
```

#### Help Manual

```bash
./mp3tag -h
```

#### Sample Output (`-v`)

```text
---------------------------------------------------------------------
-------------------------- MP3 TAG DETAILS --------------------------
---------------------------------------------------------------------
Header ID    : ID3
Tag version  : 2.3.0
Header flag  : 0
Tag Size     : 1024 Bytes
---------------------------------------------------------------------
Title Name   : Sample Track
Artist Name  : Sample Artist
Year         : 2026
Album Name   : Sample Album
Content Type : Rock
Comment      : Recorded live
---------------------------------------------------------------------
```

## Constraints & Implementation Notes

- **ID3v2 scope:** Only files starting with the `ID3` header are accepted; ID3v1-only tags are rejected.
- **Text encoding:** `edit` writes encoding byte `0` (ISO-8859-1 / Latin-1) and assumes `content` is ASCII/Latin-1 without embedded NULs (except `/` expansion in `COMM`).
- **Frame size updates:** `edit` currently writes new frame sizes as big-endian integers via `convertEndian` rather than SyncSafe integers, and does not add padding blocks when shrinking tags.
- **Cleanup caveat:** `freeFrames` in `view.c` currently zeroes `metaData->title.content` on every branch instead of each corresponding frame pointer; review before reusing `MP3TagDetails` across multiple calls.
- **Build file naming:** The repository uses a lowercase `makefile`, so `make` picks it up automatically.

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.