# CONTRACT: gui/qml/
## Job
The window (g-14): scroll every theme, the desktop repaints live; Enter
keeps, Esc goes back. Layout, look, motion, input and timers (APP-5).
Owns `gui/qml/` (Qt Quick 6.5+); uses only gui/bridge's Session and
ThemeModel (their roles and calls).

## Publishes
- `Main.qml`, the root: a `Window` with `required property var session`
  and `required property var themes`; `currentIndex` (read-only);
  `entered`: true once the in is over (keys ignored until then).
- `Ripple.qml`: fills its parent, clipped; `start(cx, cy, colour, ms)`
  grows a circle of `colour` from (cx, cy) until it covers the farthest
  corner, over `ms` (OutQuad), then emits `done()`; `running` while it
  grows; `clear()` hides it. `objectName: "ripple"`.

## The window
- Every theme in `themes`' order, a section header per `group` (the
  `favourites` first); each row a rounded card: the name in the theme's
  fg on its bg, its ansi colours as round dots, a star on a favourite, a
  badge on a recent one. Opens at `session.startIndex`, centred, current.
- Up/Down, PageUp/PageDown, Home/End, the wheel move the current row;
  each move: `session.preview(i, false)`, and restarts a 400 ms timer
  that then calls `session.preview(i, true)`.
- Enter: `session.commit(i)`; Esc, close: `session.cancel()`. F/H:
  `session.mark(i, "fav"|"unfav"|"hide")`. `session.status` (non-empty)
  shows in a line at the bottom.
- The look: the panel (12 px corners, edge margin, soft shadow) wears
  the current row's bg, fg, accent; a header: the name large, the group
  small; the current card raised, moves ~120 ms. The system font.

## The motion (g-16: docs/project/g-16-immersion.md)
- In: rows slide in from the right edge, the current one first, then
  alternately above and below it, outward (rank 0, 1 above, 2 below,
  ...; the header and status line last). 240 ms OutCubic, 35 ms apart.
  The panel starts one row tall and grows to fit each row as it lands.
- Out: the same reversed (outermost first, the panel shrinks, the
  current row last), 180 ms InCubic, 25 ms apart. It starts on Enter
  (after the bloom) or Esc; the app quits once it is over and
  `session.finished` came, whichever is later.
- The flood: a move starts a Ripple of the new bg from the new current
  card (260 ms) at the moment it calls preview, in place of a fade; on
  `done` the panel takes that bg. Bloom: Enter floods accent (420 ms).

## Behaviours (tests/gui/qml/: QtTest, offscreen, HUEWIRE_RECORD, saved)
- **B1** Loads with no warning; the current row is startIndex. **B5**
  `qmllint gui/qml/*.qml` passes (make lint).
- **B2** Down: the next theme's live files (as `huewire preview <name>`),
  after 400 ms its settled ones; three fast Downs: the last one's.
- **B3** Down, Enter: the state names that theme; the app quits after
  the out. **B4** Down, Down, Esc: the start's files back, state as was.
- **B6** After a Down and the flood, `"panel"`'s colour is that row's
  bg and `"title"` names it. **B7** F: star, `huewire marks` lists it;
  F again: gone. H: the row dims, the current row is the next one.
- **B8** In: each card's `arrivalRank` follows 0, 1 above, 2 below...;
  the panel's height never shrinks during it; at the end every card at
  x 0. **B9** Out: ranks reversed, height never grows; quit after both.
- **B10** Ripple: `start` from a corner covers the far corner at `ms`,
  `done` once; the flood starts with each preview call.
- No logic the command needs (APP-4). Done: gui/qml/ tests, `make check`.
