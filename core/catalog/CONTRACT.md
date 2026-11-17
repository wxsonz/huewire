# CONTRACT: core/catalog/

## Job
Places themes in browse order: dark ones then light ones, each side by
background tint, hue order inside a tint (the human's choice, BRIEF.md).

## Owns
- `core/catalog/`

## Publishes (`core/catalog/catalog.h`)
- `t_tint`, `t_item` (in catalog.h: only cli, and later gui, use them).
- `const char *catalog_tint_name(t_tint t)`: `warm`, `cool`, `red`,
  `orange`, `yellow`, `green`, `cyan`, `blue`, `purple`, `pink`; NULL
  past TINT_COUNT. (Done.)
- `t_tint catalog_tint(t_rgb bg, double *hue_deg)`: bg's OKLCH
  (`colour_to_oklch`), hue in degrees in [0, 360) into `*hue_deg`;
  the tint from the table below.
- `void catalog_sort(t_item *items, uint32_t n)`: sets each item's tint
  and hue, then sorts in place: dark before light; then by tint, in
  t_tint's order; then by hue from the tint's start (the table, going up
  and round past 360); then by name (`strcmp`). A stable, total order.

## The table (FLOW-4: one row per tint; measured 2026-11-17 on Ghostty's
819 themes to give BRIEF's counts: 375 dark and 141 light neutrals)
- Neutral when chroma < 0.02: warm when the hue is < 140 or >= 330,
  else cool; the neutrals' start is 330 (warm) and 140 (cool).
- Otherwise the hue's bucket, by where it starts: red 20, orange 44,
  yellow 80, green 120, cyan 175, blue 230, purple 281, pink 332 (pink
  runs round past 360 to 20).

## Uses
- `core/types.h`; `core/colour/` (`colour_to_oklch`); libc `qsort`,
  `strcmp`

## Behaviours (QA tests each one)
- **B1** `catalog_tint`: a grey (#808080) is warm; #1e1e2e (Catppuccin
  Mocha's bg) is the tint its OKLCH puts it in by the table; one colour
  just each side of every boundary (built with `colour_from_oklch`, a
  chroma of 0.05) lands in the right bucket; chroma 0.0199 and 0.0201.
- **B2** Over every theme in `$HW_THEMES` (bg from the scheme, as `huewire
  dump` gives), the counts per side and tint equal the ones in
  `tests/core/catalog/counts.txt` (written by the test's first author
  from gcs's colour maths, `gcs_ref.py colour to_oklch`): 375 dark and
  141 light neutrals.
- **B3** `catalog_sort`: dark first; tints in order; hue inside; names
  break ties; pink's 350 comes before its 10; sorting twice, or a
  shuffled copy, gives the same order.
- **B4** n = 0 and n = 1 do nothing wrong; 4096 items sort in under
  10 ms.

## Rules here
- core: no I/O, no malloc, no globals.

## Done when
- `ctest --test-dir build -R '^core/catalog/'` and `make check` pass;
  only core/catalog/ and tests/core/catalog/ change
