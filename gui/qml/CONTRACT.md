# CONTRACT: gui/qml/

## Job
The window (g-14): scroll every theme, the desktop repaints live; Enter
keeps, Esc goes back. Layout, look, input and timers only (APP-5).

## Owns
- `gui/qml/` (Qt Quick, Qt 6.5+); `Main.qml` is the root. Uses only
  gui/bridge's Session and ThemeModel (their roles and calls).

## Publishes
- `Main.qml`: a `Window` with `required property var session` (the
  bridge's Session) and `required property var themes` (ThemeModel);
  `currentIndex` (read-only), the current row.

## The window
- A list of every theme in `themes`' order, with a section header per
  `group`; each row: the name in the theme's foreground on its
  background, and its ansi colours as swatches. It opens at
  `session.startIndex`, that row centred and current.
- Up/Down, PageUp/PageDown, Home/End and the wheel move the current
  row; each move calls `session.preview(i, false)` and restarts a 400 ms
  timer that then calls `session.preview(i, true)`.
- Enter: `session.commit(currentIndex)`; Esc (or the window closed):
  `session.cancel()`; on `session.finished`: `Qt.quit()`. A non-empty
  `session.status` shows in a line at the bottom.
- F: `session.mark(i, "fav")`, or `"unfav"` on a favourite; a star on
  favourite rows. H: `session.mark(i, "hide")`; the row dims and the
  current row moves on (it is gone at the next open). The `favourites`
  section comes first (the model's order); a recent row: a small badge.

## The look (the human, 2026-11-18: the size is right; make it modern)
- The window wears the current row's theme: its background, foreground
  and accent, cross-faded (~150 ms) as you scroll. Rounded panel (12 px),
  a margin from the screen edge, a soft shadow; no hard borders.
- A header: the current theme's name, large, and its group, small.
- Rows as rounded cards with the ansi swatches as round dots; the
  current card raised (scale or a ring in its accent); the move animated
  (~120 ms). Section headers small and muted. The system font.

## Behaviours (QA tests each one: tests/gui/qml/, C++ QtTest, offscreen,
## a session with HUEWIRE_RECORD and a saved theme)
- **B1** It loads with no warning; the current row is startIndex.
- **B2** Down: the next theme's live files (as `huewire preview <name>`),
  after 400 ms its settled ones; three fast Downs: the last one's.
- **B3** Down then Enter: the state names that theme; the app quits.
- **B4** Down, Down, Esc: the start theme's files back; state unchanged.
- **B5** `qmllint gui/qml/*.qml` passes (make lint).
- **B6** The panel wears the current row: after a Down, once the fade is
  over, the panel's colour (`objectName: "panel"`) is that row's
  background; the header (`"title"`) names the theme.
- **B7** F: the row's star shows, `huewire marks` lists it; F again:
  gone. H: the row dims, the current row is the next one.

## Rules here
- No logic the command needs (APP-4); qmllint clean.

## Done when
- `ctest --test-dir build -R '^gui/qml/'` and `make check` pass; only
  gui/qml/ and tests/gui/qml/ change
