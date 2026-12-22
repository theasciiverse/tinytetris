# Changes from upstream

This is the Asciiverse edition of tinytetris, Conor Taylor's falling
blocks in 80x23 characters of C++ (2019, Apache-2.0), from his repository
github.com/taylorconor/tinytetris (the `upstream` remote), at `master`
`38d4cc3` (2021-10-25). The `asciiverse` branch carries the changes below.

The game is built from `tinytetris-commented.cpp`, Conor's readable
version of the same program, which carries our changes; `tinytetris.cpp`,
the minified one shaped into the 80-column logo, is left as he wrote it.

## Code

- **Runs under today's compilers.** `update_piece` was an `int` function
  that returned nothing; GCC 15 turns that into an illegal instruction, so
  the game died on its first frame. It is `void` now.
- **Line clears move every row.** The rows above a full line moved down
  one short (row 1 stayed where it was, so it showed twice), and only the
  first 10 bytes of the top row were emptied.
- **Centred.** The well sits in the middle of the terminal, with a panel
  beside it when there is room (the best score and the keys), and follows
  a resize. The original shrank curses' idea of the screen to 22x22 and
  drew in the corner.
- **Arrow keys** beside `wasd`: Left and Right move, Up turns, Down (or
  Space) drops.
- **The end of a game is shown in the well**: the lines cleared and the
  best score, with r to play again and q to quit. The original closed the
  moment the stack reached the top, without showing the score.
- **A best score**, kept in the state folder:
  `$XDG_STATE_HOME/tinytetris/best`, else
  `~/.local/state/tinytetris/best` (`~/Library/Application
  Support/tinytetris` on macOS, `%LOCALAPPDATA%\tinytetris` on Windows).
  The score and the best are printed on the way out.
- **Colours by their curses names** (`A_REVERSE | COLOR_PAIR(n)` for the
  raw ncurses bit values) and `napms` for `usleep`, so the same source
  builds against PDCurses on Windows.
- **Session log**: `TINYTETRIS_LOG=path` appends every key, each new
  piece, landing and cleared line, game over and a snapshot of the game
  once a second.
- **Makefile** builds `tinytetris` from the readable source against
  ncursesw.

## Packaging

- `asciiverse/package.sh` builds the program and packs
  `dist/tinytetris-<target>.tar.gz` (`.zip` on Windows) with LICENSE,
  README.md and this file.
- `.github/workflows/release.yml` (after TinyCols'): Linux x86-64 and
  ARM64 built in Alpine with ncurses linked statically, macOS x86-64 and
  ARM64 against the system ncurses, Windows x86-64 cross-built with MinGW
  against PDCurses; SHA256SUMS; runs on `*-av.*` tags.
- `asciiverse/record.sh` and `asciiverse/drive.py` record
  `asciiverse/tinytetris.cast`, the 100x30 catalog preview: the driver
  reads the well and its colours from the pane, finds the new piece's
  turn and column from the game's own block table, tries every placement
  and plays the best.
- Windows ARM64 (aarch64-pc-windows-gnu) since v20211025-av.2: cross-built on Linux
  with llvm-mingw 20261202 (pinned), beside the x64 MinGW-w64 build; no
  code change.
- macOS archives in v20211025-av.2 are carried over unchanged from v20211025-av.1 (Mac
  runners oversubscribed; no Mac-side change). The workflow's macos-carry
  job downloads them; the real macos job is kept, switched off.
