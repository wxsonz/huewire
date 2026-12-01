# CONTRACT: gui/qml/motion/
## Job
The window's motion pieces (g-16): Ripple, the flood of colour; Tumble,
the in and the out as cheap physics. Pure QML, no bridge; used only by
`gui/qml/Main.qml` (`import "motion"`).

## Publishes
- `Ripple.qml`: fills its parent, clipped; `start(cx, cy, colour, ms)`
  grows a circle of `colour` from (cx, cy) until it covers the farthest
  corner, over `ms` (OutQuad), then emits `done()`; `running` while it
  grows; `clear()` hides it. `objectName: "ripple"`.
- `Tumble.qml`, an Item: `run(mode, cards, slot, entry, width, height,
  row)`: `mode` "in" or "out"; `cards` in the order they go, each an
  item with `y` (its place, read every frame) and `simX`, `simY`,
  `simRot` that Tumble writes (x offset, y offset from its place,
  degrees); `slot`: the card whose place is the hole; `entry`: the x
  off the right edge; `width` x `height`: the box two cards collide in;
  `row`: a card's height.
- In: every card rushes the hole at once from a queue off x `entry`;
  they jam in the doorway, and each that squeezes through pushes the
  stack on its side out a row. Out: each card falls into the hole and speeds off
  to x `entry` (colliding no more), its side closing in a row behind it.
- `reachTop`, `reachBottom`: the stack's edges now (the hole's row and
  every card on screen), cards' coordinates.
- `settled()`: in: every card at rest in its place (simX, simY, simRot
  0); out: every card at x `entry`; or ~1.9 s passed: then they snap.
  `running` until then; `stop()`.

## Tumble's rules
- The doorway (in): held to the hole's row, drags, shakes; cards in it
  bump front to back and keep the queue's order; it gives to no card in
  the column. Out: the next card falls ~42 ms (random) after the last.
- The stack: a card's place moves toward the hole by the span of the
  cards on its side not in the stack (to come, or falling or gone).
- Springs (x into the column, y to the place once out of the doorway,
  rotation back to level); touching cards pushed apart along y toward
  their places' order (the wrong way round, they squeeze past each other
  a few px a step), a random bounce; a knock spins and shoves them.
  Random on purpose: no two ins alike. Constants at the top of the file.
- Turns run on sim time; the cap on the wall clock.

## Behaviours
- tests/gui/qml/B10_ripple.cpp (Ripple), B8_in.cpp and B9_out.cpp
  (Tumble, through Main.qml). Done: those, `make check`.
