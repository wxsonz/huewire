# CONTRACT: sys/marks/

## Job
The user's favourites, recently set themes and hidden themes, kept
between runs (g-14, BRIEF "favourites and recent on top, a hide
action"). sys/browse orders by them; the commands and the window change
them.

## Owns
- `sys/marks/`; at run time `<XDG_STATE_HOME>/huewire/marks`

## Publishes (`sys/marks/marks.h`)
- `t_mark` (NONE, FAV, RECENT, HIDDEN), `t_mark_op` (FAV, UNFAV, HIDE,
  UNHIDE), `t_marks`: `fav` (in the order added), `recent` (newest
  first, at most MARKS_RECENT), `hidden`; MARKS_MAX each.
- `t_err marks_load(t_marks *out)`: the file. No file: seeded, not
  saved: `fav` = every theme name in Ghostty's config (`<config>/
  ghostty/config`, else `config.ghostty`), from each line `theme = X` or
  `# theme = X` (`#` and spaces before it allowed), in file order, each
  once; `light:A,dark:B` gives A then B. No Ghostty config: all empty.
- `t_err marks_save(const t_marks *m)`: `files_write` (atomic, only on
  change). The file (FLOW-7): lines `fav <name>`, `recent <name>`,
  `hidden <name>`, each group in its order; the name is the rest of
  the line.
- `t_err marks_apply(m, op, name)`: FAV adds to the end of `fav` (and
  takes it out of `hidden`); UNFAV takes it out; HIDE adds to `hidden`
  (and out of `fav` and `recent`); UNHIDE takes it out. Already so: no
  change, ERR_OK. A full list: ERR_NO_SPACE, `m` unchanged.
- `t_err marks_seen(m, name)`: name to the front of `recent` (once; the
  oldest falls off); a hidden name is unhidden.
- `t_mark marks_of(m, name)`: FAV, else HIDDEN, else RECENT, else NONE.

## Uses
- `core/types.h`, `core/text/`; `sys/paths/` (state, config), `sys/files/`

## Behaviours (QA tests each one, in a session)
- **B1** save then load gives the marks back (names with spaces, `#`,
  UTF-8; MARKS_MAX favourites; recent order kept).
- **B2** No file and a Ghostty config with `theme = Kanagawa Wave`, `#
  theme = Rose Pine`, `  #theme=Ayu` and `theme = light:A,dark:B`: fav is
  Kanagawa Wave, Rose Pine, Ayu, A, B. Nothing written by load.
- **B3** apply: each op and its undo; FAV of a hidden one unhides it;
  HIDE of a fav or recent one takes it out of those; twice = once.
- **B4** seen: 12 names give the last 10, newest first; seen of one
  already in recent moves it to the front.
- **B5** A file over 1 MiB, a line not in the format, a name of
  NAME_MAX_LEN or more, more than MARKS_MAX: ERR_BAD_INPUT, `out` empty.

## Rules here
- sys: the Code Book (14.10, 14.13).

## Done when
- `ctest --test-dir build -R '^sys/marks/'` and `make check` pass; only
  sys/marks/ and tests/sys/marks/ change
