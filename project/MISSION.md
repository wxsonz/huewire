# MISSION.md: what this project is for (rules/06_loop.md)

Status: open

> The human's file. The first time, the manager writes it with you; after
> that the team works toward whatever this file says, so change it any
> time. The goals that get it there are in `project/GOALS.md`.
> Status: `draft` → `open` (the postman hands out the goals) → `done`. Set
> `paused` yourself to stop the queue, and `open` to go on.
>
> Start from `project/BRIEF.md`: what the human decided before the team
> existed, the measurements, the milestones and the open questions.

## What it is
huewire lets you pick any of ~900 terminal colour themes, scroll through
them live across the whole desktop, and gives every app a readable
version of the theme, using the app's official port of it when one
exists. It is for the human first (one Arch + KDE machine, many apps),
and for anyone on any Linux desktop after. It replaces
`~/_dot/ghostty_colour_sync` (gcs): huewire holds the theme, Ghostty
becomes one more app it recolours.

## Done looks like
- `huewire set <theme>` recolours Ghostty, tmux, yazi, nvim, Claude Code,
  fuzzel, mako, KDE, Hermes and Spotify, with output byte-for-byte gcs's
  for all 819 themes (except where a gcs bug is fixed on purpose)
- the KDE "switch back to the previous theme" bug is gone
- gcs is switched off and huewire runs the human's desktop (the cutover)
- the window: scrolling through themes repaints the desktop live, Esc
  reverts, Enter keeps
- it builds and runs on a second desktop (GNOME or a wlroots one)

## Priorities
1. correctness: gcs parity, contrast-checked colours, never touching the
   human's live session from a test
2. speed: a preview step fast enough to follow a scroll
3. the window and browsing (M4)
4. more desktops and theme sources (M5)

## Limits
- quota: the three Claude accounts in `team/roster`; no other paid
  services
- when: any time the mission is `open`
- agents: the roster as it is; a stronger or bigger team is the human's
  call

## You decide (LOOP-7)
- product choices: what it does, how it looks and feels, its scope
  (BRIEF's open questions 1-5)
- the cutover from gcs: disabling `gcs.path`, changing the real
  Ghostty config, any write outside a test session
- changes to the rules in `rules/`
- anything hard to undo: deleting data, pushing, publishing (AUR, PyPI,
  GitHub), deploying, spending money
- spending past the limits above

Anything not listed here, the manager decides and reports.

## Not now
- templates in roles, more theme sources, GNOME/GTK/portal parts (M5)
- packaging and publishing
- a Plasma widget or GNOME extension of our own
