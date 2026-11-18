# CONTRACT: sys/browse/

## Job
Every theme the library finds, built and in browse order, and a theme's
neighbour in it: what `list`, `next`, `prev` and later the window show.

## Owns
- `sys/browse/`

## Publishes (`sys/browse/browse.h`)
- `t_entry`: `item` (core/catalog's `t_item`: name, bg, is_dark, tint,
  hue_deg), `fg`, `ansi[ANSI_COUNT]`, `mark` (sys/marks' `marks_of`).
- `t_browse`: `names` (every name, NUL after each; each entry's
  `item.name` points into it), `entry` (`count` of them, in order),
  `count`, `skipped`, `hidden` (left out). Its memory is malloc'd:
  `browse_free` it.
- `t_err browse_build(t_accent accent, t_browse *out)`; `browse_build_all`:
  the same with hidden themes kept (in their catalog place, `hidden` 0).
- `void browse_free(t_browse *b)`: frees, and zeroes `*b`; a zeroed or
  freed one is fine.
- `uint32_t browse_find(const t_browse *b, const char *name)`: its index,
  or `count` when it isn't listed (or name is NULL).
- `uint32_t browse_step(const t_browse *b, const char *name, int step)`:
  the index `step` places after name's (negative: before), wrapping
  around; name NULL or not listed: 0. `count` 0: 0 (the caller checks).

## Uses
- `core/types.h`, `core/scheme/`, `core/catalog/`, `core/text/`;
  `sys/library/` (library_list, library_load), `sys/marks/` (marks_load)

## Behaviours (QA tests each one, in a session)
- **B1** build: every name `library_list` gives, `library_load`ed and
  `scheme_build`ed with `accent`; `item.bg` = role BG, `is_dark` and
  `ansi` from the scheme, `fg` = role FG; then `catalog_sort` order
  (tint and hue_deg set). A name that doesn't load or build is skipped
  and counted in `skipped`, not an error.
- **B2** No themes: ERR_OK, `count` 0. `library_list` fails: its error;
  out of memory: ERR_NO_SPACE. On any error `*out` is zeroed, nothing to
  free.
- **B3** find: the exact name (strcmp): its index; another name, NULL,
  or a name that only differs in case: `count`.
- **B4** step: +1 from the last is the first, -1 from the first is the
  last; +1 then -1 is where it began; any step wraps (modulo count).
- **B5** With `$HW_THEMES` alone: `count + skipped` is the number of
  theme files; dark entries all come before light ones; no name twice.
- **B6** marks (marks_load; it failing: as no marks): favourites first,
  in `fav` order, then the rest in catalog order; recent ones stay in
  their place (only marked: a `set` must not move what `next` walks);
  hidden left out and counted; a marked name not in the library skipped.

## Rules here
- sys: the Code Book (14.10, 14.13). Text and sizes: the library's caps.

## Done when
- `ctest --test-dir build -R '^sys/browse/'` and `make check` pass; only
  sys/browse/ and tests/sys/browse/ change
