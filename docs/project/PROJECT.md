# PROJECT.md: what this project is, and how to check it

> Filled in by the architect (`rules/07_start.md`). The manager keeps it
> true (WORK-4). This is the desktop version: the lines marked (DESK-n)
> are the kind's, and stay unless a P-NNN decision changes them.

## What it is
huewire holds one terminal colour theme (or a light/dark pair) and
recolours every app on the desktop from it: Ghostty, tmux, yazi, nvim,
Claude Code, fuzzel, mako, KDE, Hermes and Spotify. From a theme's 22
colours it derives contrast-checked roles (`surface1`, `muted`, `accent`...)
and renders each app's own file from them, or uses the app's official
port of the theme when one exists. A window lets you scroll through ~900
themes with the whole desktop as the live preview. It replaces
`~/_dot/ghostty_colour_sync` (gcs), which is its reference: a ported
target matches gcs byte for byte. Design and measurements:
`project/BRIEF.md`.

## Kind and stack
- kind: desktop
- the kind's rules: `kinds/desktop/` (`desktop.md`; cards list
  `worker.md` or `qa.md`); C style: `.sclaude/kinds/game/style.md`
- languages, frameworks, runtimes: C17 (`core/`, `sys/`, `cli/`), C++17
  (`gui/bridge/` only), QML on Qt 6.5 or later; CMake 3.25 or later,
  CTest (DESK-1). Python 3.11+ only in `tests/lib/` (the gcs reference)
- optional at build and run time: LayerShellQt 6.0 or later (DESK-6)
- dependencies (distro packages, oldest working version): a C17 compiler
  (gcc 12, clang 15), libm; zlib 1.2 (the KDE target, g-09); Qt 6.5 for
  the window. Python 3.11 only to regenerate the nvim tables (P-001)
- copied into `vendor/`: none yet
- the record variable (DESK-8): `HUEWIRE_RECORD`
- floats: every C file builds with `-ffp-contract=off`, never
  `-ffast-math` (STYLE-10). Parity with gcs depends on it: Python's `**`,
  `round()` and `math.*` call glibc's `pow`, `rint`, `hypot`, `atan2`,
  `sin`, `cos`, and our C calls the same ones.

## Folders (LAYOUT-2, DESK-3)

| Folder | Job (one sentence) |
|---|---|
| `core/colour/` | colour maths exactly as gcs: hex, OKLab/OKLCH, mix, WCAG contrast |
| `core/theme/` | parses a Ghostty theme file's text into its raw colours |
| `core/scheme/` | derives the role table from a raw theme, and its JSON and digest |
| `core/text/` | builds text into a caller's fixed buffer: plain, formatted, JSON strings |
| `core/sha256/` | SHA-256 of bytes (FIPS 180-4) |
| `sys/paths/` | the XDG base directories, with the spec's defaults |
| `sys/library/` | finds a theme by name in the theme folders and loads it |
| `core/render/` | collects a target's files and reloads into one caller buffer |
| `core/tmux/` | renders tmux's colour files and its reload |
| `core/ghostty/` | renders Ghostty's colour include file and its reload |
| `core/mako/` | renders mako's colour include and its reload |
| `core/fuzzel/` | renders fuzzel's colour include |
| `core/yazi/` | renders yazi's flavors (UI colours, code-preview theme) |
| `core/claude/` | renders one Claude Code theme per account |
| `core/nvimdata/` | holds gcs's nvim mapping, its official ports and our loader as C (P-001) |
| `core/nvimdata/gen/` | writes core/nvimdata's tables.c from the data and the loader (P-001) |
| `core/nvim/` | renders nvim's palette, its colorscheme loader and the reload stamp |
| `core/hermes/` | renders the colour blocks of each Hermes skin, keeping the rest of it |
| `core/toml/` | reads TOML-subset text, one callback per value |
| `core/config/` | turns the config text into a t_config (known keys) |
| `sys/config/` | loads the config file and resolves its folders |
| `sys/files/` | writes a generated file atomically, only when its bytes change |
| `sys/exec/` | runs every outside process, or records it (`HUEWIRE_RECORD`) |
| `sys/apply/` | applies schemes to one target: render, write, reload |
| `cli/` | the command: every user action, `--json` output (DESK-4) |
| `tests/lib/` | test helpers: the temporary session, the gcs reference (DESK-8) |

Planned, each with its goal (contracts come with the goal): one
`core/<app>/` per target (g-09, g-10), each rendering into `t_render`
(`core/types.h`) and named in sys/apply; `sys/state/`,
`sys/de_kde/`; `gui/bridge/`, `gui/qml/` (g-14).

## Desktops (DESK-6)

| Desktop | Window | Layer-shell | Its own folder |
|---|---|---|---|
| KDE Plasma | yes | yes | `sys/de_kde/` (g-09) |
| GNOME | yes | no: normal window | `sys/de_gnome/` (g-15) |
| wlroots, Hyprland, niri | yes | yes | |
| COSMIC | yes | yes | |
| X11 | yes | no: normal window | |

## The top (LAYOUT-4, DESK-3)
Every file more than one folder depends on:
- every `CONTRACT.md`
- the published headers: `core/<folder>/<folder>.h`,
  `sys/<folder>/<folder>.h`
- shared types: `core/types.h`
- the command's JSON shapes and exit codes: `cli/CONTRACT.md`
- what QML sees: `gui/bridge/*.h`
- build and check files: every `CMakeLists.txt`, `Makefile`,
  `tests/CMakeLists.txt`, `tests/lib/`, `vendor/`

## Tests
- `tests/<folder path>/`: QA's. A `.c` file is one test program linked
  with its folder's library and `tests/lib/hwtest.h`; a `.sh` or `.py`
  file is one test script. CMake finds them; nobody edits a CMakeLists to
  add a test. Each test is named `<folder path>/<file>`.
- A test exits 0 (pass), 77 (skipped: e.g. gcs is not on this machine),
  anything else (fail).
- Test scripts get: `HUEWIRE` (the built command), `HW_TESTLIB`
  (`tests/lib/`), `HW_GCS` (the gcs checkout, default
  `~/_dot/ghostty_colour_sync`), `HW_REF` (`build/ref/`, where the gcs
  reference writes), `HW_THEMES` (`/usr/share/ghostty/themes`).

## Checks (CHECK-1, DESK-9)

| Check | Command |
|---|---|
| everything | `make check` (build with -Werror, all tests, sanitizer run, qmllint, columns) and `team/bin/sizes` |
| build | `make build` |
| build without Qt | `make build-nogui` |
| all tests | `make test` |
| one folder's tests | `ctest --test-dir build -R '^core/colour/'` |
| sanitizers | `make asan` |
| scope (CHECK-4) | `team/bin/scope <worktree> <base> <allowed paths>` |
| columns (STYLE-8) | `make columns` |
| style (STYLE-6) | `make style` |
| sizes (TEAM-12) | `team/bin/sizes` |

## Content kept out of git (LAYOUT-6)

| What | Where it comes from | Linked into worktrees (`team/shared`) |
|---|---|---|
| `build/`, `build-asan/` | `make build`, `make asan` | no |
| `build/ref/` | `tests/lib/gcs_ref.py`, from gcs on this machine | no |
| the themes | Ghostty's `/usr/share/ghostty/themes/`, read in place | no |
| gcs | `~/_dot/ghostty_colour_sync`, read in place (`HW_GCS`) | no |

## Known problems
Kept by the manager, and committed with the change that found or fixed
each one (WORK-4). The board itself is printed: `team/bin/board`
(TEAM-14).
- apply: a reload whose app isn't running (tmux with no server) counts
  as a failed reload, exit 6. To settle with `set` (g-11).
- apply: the scheme's accent comes from `--accent`, not config.toml's
  `accent` (only claude's default account reads it). `set` (g-11) uses it.

## Test gaps (TEAM-22)
Behaviours a fixer found with no test. Each goes on QA's next card for
its folder, then off this list. (Also QA's own "missing test" notes.)
- sys/paths: HOME with a trailing `/`, and HOME=`/`, for the defaults
- core/theme: `palette = 1 = #ffffff` (spaces round the inner `=`); a
  0x1f trimmed at either end
- sys/library: a file of exactly 1 MiB loads; a name of NAME_MAX_LEN
  bytes or more is ERR_BAD_INPUT (B3)
- sys/files: B4 a link whose target holds the data (B1 holds); B3 modes under umask 077; *changed false after an error
- core/render: B3 render_action while a file is open is ERR_BAD_INPUT
- sys/files: a path that is (or links to) a FIFO would block the compare (open without O_NONBLOCK); too-long path is ERR_BAD_INPUT (contract silent)
- core/render: B3 render_file_end closes after a full buffer; render_init cap 0 is ERR_NO_SPACE
- cli: B5 for apply (stdout to /dev/full)
- core/tmux: B4 a dir[BASE_CONFIG] too long for PATH_MAX_LEN is ERR_BAD_INPUT, out unchanged (contract silent)
- sys/apply: err for a record that can't be appended says 'failed (exit 0)'; several failing actions give several err lines (B4 says one); timeout path (ERR_IO, 137) untested
- cli: exit 6 (reload failed) and exit 5 (apply_run error) untested
- sys/config: no err line when the config folder can't be found or its path overflows; a relative HOME is used as is (sys/paths treats it as unset)
- core/toml: a string or key over 4095 bytes is ERR_BAD_INPUT (untested); repeated [table] headers and leading-zero integers are accepted (untested)
- core/toml: B1 the parent of an array element inside an inline table
- sys/apply: kde_side light from config.toml picks a pair's light side for mako/fuzzel (untested); a non-default accent in config.toml for a non-claude target (untested)
- core/nvimdata/gen: a non-object override or group entry stops gen.py
  with a message (checked by hand by QA, untested; B4's bad() sets only strings)
- core/nvimdata: nothing checks that tables.c's header names the real
  generator path (B2 compares gen output with the committed file only)
- core/config: a single-bracket [hermes_skins] table is read as a skin
  element (B2 says other table headers are ignored; gcs would fail)
