# CONTRACT: core/theme/

## Job
Parses a Ghostty theme file's text into its raw colours.

## Owns
- `core/theme/`

## Publishes (`core/theme/theme.h`)
- `t_err theme_parse(const char *text, size_t len, t_raw *out)`: fills
  `out`'s colours and `has_` flags from Ghostty `key = value` lines, as
  gcs's `extract.parse_lines` (`$HW_GCS/gcs/extract.py`). Leaves
  `out->name` and `out->source` as they were (the caller sets them).

## Uses
- `core/types.h`: `t_raw`; `core/colour/`: `colour_parse()`

## Behaviours (QA tests each one)
- **B1** For every theme file in `$HW_THEMES`, the colours and which are
  set equal gcs's `parse_lines` of the same text (through
  `tests/lib/gcs_ref.py`).
- **B2** Keys: `background`, `foreground`, `cursor-color`, `cursor-text`,
  `selection-background`, `selection-foreground` set the six slots;
  `palette = N=#rrggbb` sets `ansi[N]` for N 0-15 (leading zeros allowed,
  `palette = 07=...`); N over 15 is ignored. A later line wins.
- **B3** Lines are trimmed; empty lines, lines starting with `#`, lines
  with no `=`, unknown keys and values `colour_parse` refuses (such as
  `cell-foreground`) are skipped, and the value's surrounding `"` are
  dropped. Lines end where Python's `splitlines` ends them for ASCII
  (`\n`, `\r\n`, `\r`, `\v`, `\f`, 0x1c-0x1e); `strip` trims what
  Python's `str.strip()` trims in ASCII: space, `\t\n\v\f\r`, 0x1c-0x1f.
- **B4** Empty text gives ERR_OK and nothing set. A NUL byte inside the
  text, or `len` over 1 MiB, gives ERR_BAD_INPUT and `out` unchanged.

## Rules here
- core: no I/O, no malloc, no globals.

## Done when
- `ctest --test-dir build -R '^core/theme/'` passes; `make check` passes
- only core/theme/ changes (in a swarm: the task's OWN line)
