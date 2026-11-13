# PROJECT.md: what this project is, and how to check it

> Filled in by the architect (`rules/07_start.md`, or `rules/08_adopt.md`
> for an existing project). The manager keeps it true (WORK-4). While this
> file is still this template, the manager works as the architect. This
> is the desktop version: the lines marked (DESK-n) are the kind's, and
> stay unless a P-NNN decision changes them.

## What it is
One paragraph.

## Kind and stack
- kind: desktop
- the kind's rules: `kinds/desktop/` (`desktop.md`; cards list
  `worker.md` or `qa.md`); C style: `.sclaude/kinds/game/style.md`
- languages, frameworks, runtimes: C17 (`core/`, `sys/`, `cli/`), C++17
  (`gui/bridge/` only), QML on Qt <version, 6.x>; CMake <version>, CTest
  (DESK-1)
- optional at build and run time: LayerShellQt <version> (DESK-6)
- dependencies (distro packages, oldest working version):
- copied into `vendor/`:
- the record variable (DESK-8): `<APP>_RECORD`

## Folders (LAYOUT-2, DESK-3)

| Folder | Job (one sentence) |
|---|---|
| `core/<folder>/` | |
| `sys/<folder>/` | |
| `cli/` | the command: every user action, `--json` output (DESK-4) |
| `gui/bridge/` | QObjects that convert and forward to core and sys (DESK-5) |
| `gui/qml/` | the window: layout, look, input (DESK-5) |
| `tests/lib/` | test helpers: the temporary session, golden files (DESK-8) |

## Desktops (DESK-6)

| Desktop | Window | Layer-shell | Its own folder |
|---|---|---|---|
| KDE Plasma | yes | yes | |
| GNOME | yes | no: normal window | |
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
  `tests/lib/`, `vendor/`

## Checks (CHECK-1, DESK-9)

| Check | Command |
|---|---|
| everything | `make check` (build with -Werror, all tests, sanitizer run, qmllint) and `team/bin/sizes` |
| build | `make build` |
| build without Qt | `make build-nogui` |
| all tests | `make test` |
| one folder's tests | `ctest --test-dir build -R <folder>` |
| sanitizers | `make asan` |
| scope (CHECK-4) | `team/bin/scope <worktree> <base> <allowed paths>` |
| sizes (TEAM-12) | `team/bin/sizes` |

## Content kept out of git (LAYOUT-6)

| What | Where it comes from | Linked into worktrees (`team/shared`) |
|---|---|---|
| `build/`, `build-asan/` | `make build`, `make asan` | no |
| | | |

## Known problems
Kept by the manager, and committed with the change that found or fixed
each one (WORK-4). The board itself is printed: `team/bin/board`
(TEAM-14).
- (none yet)

## Test gaps (TEAM-22)
Behaviours a fixer found with no test. Each goes on QA's next card for
its folder, then off this list.
- (none yet)
