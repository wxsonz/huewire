# CONTRACT: gui/bridge/

## Job
The C++ between QML and sys/session (APP-5): converts C structs to Qt
types and forwards calls, off the GUI thread; and `huewire-window`, the
program that opens the window (a layer-shell drawer, else a window).

## Owns
- `gui/bridge/` (C++17)

## Publishes (`theme_model.h`, `session_bridge.h`)
- `ThemeModel(const t_browse *)`: one row per entry, in order. Roles
  (QML names): `name`, `background`, `foreground` (QColor), `ansi` (a
  list of ANSI_COUNT QColor), `dark` (bool), `mark` (`fav`, `recent` or
  ""), `group` (`favourites` for a favourite, else `dark`|`light`, a
  space, `catalog_tint_name(tint)`: the list's section). `markChanged(row)`
  emits dataChanged for `mark` (the group stays until the next open).
- `Session`: `open()` (session_open; the err line, else `<n> themes`,
  in `status`), `browse()`; properties `startIndex`, `count`, `status`;
  invokables `preview(index, settled)` (TIER_LIVE, or TIER_SETTLED when
  settled), `commit(index)`, `cancel()`, `mark(index, op)` (`fav`,
  `unfav`, `hide`, `unhide`: session_mark, on the worker); signals
  `statusChanged`, `finished(ok)` (after commit or cancel), `marked(index)`
  (main connects it to ThemeModel::markChanged). One worker thread runs every
  call in order; a preview not yet started is replaced by a newer one,
  and commit or cancel drop any waiting preview. `status` = the call's
  first `err` line, else empty. The destructor waits for the worker.
- `huewire-window [--window] [--check]`: Session::open (fails: its line
  on stderr, exit 4), ThemeModel, then `qrc:/huewire/Main.qml` with the
  initial properties `session` and `themes`. A layer-shell drawer when
  built with HW_LAYER_SHELL, `QGuiApplication::platformName()` is
  `wayland` and no `--window`: overlay layer, anchored top, bottom and
  right, keyboard exclusive, scope `huewire`, on the compositor's active
  screen (not Qt's primary); else a plain window. `--check`: prints
  `window: layer-shell|plain` and `themes: <n>`, exits 0 once Main.qml's
  root is made with no QML warning, else 1. Exits 0 after `finished`.

## Uses
- `sys/session/` (and the t_browse it holds), `core/catalog/`; Qt 6.5+
  Quick; LayerShellQt 6 when installed (APP-6)

## Behaviours (QA tests each one: tests/gui/bridge/, offscreen)
- **B1** ThemeModel over a session opened with `$HW_THEMES`: rowCount =
  count; row i's name, colours and group are entry i's.
- **B2** preview, commit, cancel through Session write what
  sys/session's do (the HUEWIRE_RECORD lines and files); `finished(true)`
  after commit; the state file only after commit.
- **B3** 50 previews queued fast run fewer than 50 times and the last
  one always runs; the GUI thread is never blocked over 16 ms by a call.
- **B5** `mark(i, "fav")`: `marked(i)`, row i's `mark` is `fav`, `huewire
  marks` lists it; `hide`: the row's `mark` is `hidden`.
- **B4** `huewire-window --check` (offscreen): exit 0, `window: plain`,
  `themes: <n>`; a config that is refused: exit 4, its line.

## Rules here
- Convert and forward only (APP-3); 14.10's style and 80 columns.

## Done when
- `ctest --test-dir build -R '^gui/bridge/'` and `make check` pass;
  only gui/bridge/ and tests/gui/bridge/ change
