# CONTRACT: core/scheme/

## Job
Derives the role table from a raw theme, and writes it as JSON.

## Owns
- `core/scheme/`

## Publishes (`core/scheme/scheme.h`)
- `bool scheme_accent(const char *name, t_accent *out)`: `red`, `green`,
  `yellow`, `blue`, `magenta`, `cyan` (exact, lower case) set `*out`;
  anything else is false (gcs bug 3: a misspelling became blue).
- `t_err scheme_build(const t_raw *raw, t_accent accent, t_scheme *out)`:
  gcs's `scheme.build(raw, accent)` (`$HW_GCS/gcs/scheme.py`), every
  role, with `theme_name` and `source` copied from `raw`.
- `void scheme_json(const t_schemes *s, t_text *out)`: appends
  `json.dumps(schemes, sort_keys=True)` byte for byte, where `schemes` is
  gcs's dict `{"single": ...}` or `{"light": ..., "dark": ...}`.
- `void scheme_cache_json(const t_schemes *s, const char *digest,
  t_text *out)`: appends gcs's cache file `json.dumps({"digest": digest,
  "schemes": schemes}, indent=1)`: gcs's key order (build's, light then
  dark), no trailing newline. `digest`: 16 hex digits (below).
- `SCHEME_ACCENT_MIN` (3.0): gcs's `scheme.ACCENT_MIN`, which gcs's nvim
  target imports for its contrast rule.
- The digest the nvim target needs (gcs `scheme.digest`) is the first 16
  hex digits of `sha256_hex` over exactly that JSON; this folder doesn't
  compute it.

## Uses
- `core/types.h`; `core/colour/`; `core/text/`

## Behaviours (QA tests each one)
- **B1** For every theme in `$HW_THEMES` and each of the six accents,
  `scheme_json` of the built scheme (count 1, SIDE_SINGLE) equals gcs's
  `json.dumps({"single": build(raw, accent)}, sort_keys=True)` byte for
  byte (through `tests/lib/gcs_ref.py`).
- **B2** A pair (LIGHT, DARK) is written `{"dark": ..., "light": ...}`
  (sorted keys) with `", "` and `": "` separators, like every object.
- **B3** A raw theme with nothing set builds gcs's defaults: bg
  `#000000`, fg `#ffffff`, the xterm palette, and the rest derived.
- **B4** `scheme_accent("Green")`, `("grene")`, `("")` and `("orange")`
  are false.
- **B5** When `out` of `scheme_json` is too small, `out->full` is set
  (core/text's B2).
- **B6** For every theme in `$HW_THEMES` (blue) and a pair,
  `scheme_cache_json` equals `gcs_ref.py cache` byte for byte (less
  its last newline); out too small sets `out->full`.

## Rules here
- core: no I/O, no malloc, no globals.
- Follow gcs's order of steps exactly: fg is contrast-fixed before
  `cursor` and `sel_fg` default to it; `on_accent` compares contrasts as
  gcs does (ties keep bg).

## Done when
- `ctest --test-dir build -R '^core/scheme/'` passes; `make check` passes
- only core/scheme/ changes (in a swarm: the task's OWN line)
