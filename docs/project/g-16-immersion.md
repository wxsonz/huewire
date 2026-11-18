# g-16 immersion: design (2026-11-18)

The human: "QoL on having an immersion when changing things": a transition in and
out, colour applied seamlessly with a transition, everything in sync, and KDE and
Spotify faster. "On the applying part, surprise me."

## In and out (the human's design)
Rows arrive from off-screen (the right edge, where the drawer lives), the centre
first, then alternately the one above and the one below, outward:

    6  4  2  1  3  5  7      (top to bottom: arrival rank)

The panel (the deck) starts as tall as the centre row and grows to fit each row as
it arrives. Out is the same in reverse: the outermost rows leave first, the deck
shrinks, the centre row leaves last. The header is the outermost row above the
list, the status line the one below. Timing (planner's choice): a row slides in
over 240 ms (OutCubic), each 35 ms after the last; out 180 ms (InCubic), 25 ms apart.

## Applying (planner's choice: "surprise me")
- **The flood.** A move no longer cross-fades the panel: the new theme's background
  spreads out from the new current card as a circle until it covers the panel
  (260 ms, OutQuad). It starts the instant `preview` is called, so the panel's
  flood and the apps' repaint happen together.
- **The bloom on Enter.** The flood runs in the theme's accent from the card
  (420 ms), then settles to its background, and the window goes out row by row.
  The out begins at once; the process quits once the out is over and the commit
  has finished, so a slow Spotify refresh never holds the window on screen.
- **All at once.** Today `recolour_run` applies targets one after another, so KDE's
  two plasma tools and Spotify wait behind everything else. Each target now runs in
  its own process at the same moment (not when recording, so tests keep their
  order); the slowest target sets the time, not the sum.
- **Spotify on every move.** Spotify recoloured only on `set` (TIER_ALL: `spicetify
  refresh`, seconds). Its DevTools recolour (no file, no refresh, a few ms) now runs
  at every tier; files and refresh stay at `set`. Needs Spotify started with
  `--remote-debugging-port=9223` (the launch flag still to set: g-13).
- KDE stays on the 400 ms settle (plasma-apply-colorscheme repaints every Qt app);
  whether it should follow each move is a question for the human once it is parallel.
