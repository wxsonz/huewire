# CONTRACT: core/colour/

## Job
Colour maths exactly as gcs: hex, OKLab/OKLCH, mix, WCAG contrast.

## Owns
- `core/colour/`

## Publishes (`core/colour/colour.h`)
Each function is the gcs function named, in `gcs/colour.py`
(`$HW_GCS`), with `t_rgb` where gcs passes a `#rrggbb` string.
- `bool colour_parse(const char *s, size_t n, t_rgb *out)`: gcs
  `extract._norm`: trims spaces and `"`, one `#`, then 3 or 6 hex
  digits, any case. False (out untouched) for anything else.
- `t_lab colour_to_oklab(t_rgb c)` / `t_rgb colour_from_oklab(t_lab l)`
- `t_lch colour_to_oklch(t_rgb c)` / `t_rgb colour_from_oklch(t_lch l)`
- `t_rgb colour_mix(t_rgb a, t_rgb b, double t)`: `mix`
- `double colour_distance(t_rgb a, t_rgb b)`: `distance` (`math.dist`)
- `double colour_lightness(t_rgb c)`, `double colour_luminance(t_rgb c)`
- `double colour_contrast(t_rgb a, t_rgb b)`
- `t_rgb colour_ensure_contrast(t_rgb fg, t_rgb bg, double minimum)`

## Uses
- `core/types.h`; libm

## Behaviours (QA tests each one)
- **B1** For every colour of every theme in `$HW_THEMES` and every pair
  the scheme builder mixes, each function returns what gcs returns:
  colours byte-identical, doubles bit-identical (compare `%a`). QA's
  test asks gcs through `tests/lib/gcs_ref.py`.
- **B2** `colour_from_oklab` clamps each channel to [0, 1] before and
  after gamma, and rounds `x * 255` half to even, as Python `round()`.
- **B3** `colour_parse`: `#1E1E2E`, `1e1e2e`, `"#abc"` (= `#aabbcc`) and
  ` #1e1e2e ` parse; `#1e1e2`, `#ggg`, `cell-foreground`, `` fail.
- **B4** `colour_ensure_contrast` returns `fg` unchanged when the
  contrast already meets `minimum`, else steps OKLCH lightness by 0.01
  away from `bg` (at most 100 steps) exactly as gcs.

## Rules here
- core: no I/O, no malloc, no globals.
- Parity: each Python `**` is a `pow()` call, never a multiplication;
  `math.copysign(abs(x) ** (1/3), x)` is `copysign(pow(fabs(x), 1.0/3.0),
  x)`; `round()` is `rint()`; `math.dist` of two 3-vectors is computed as
  CPython's `vector_norm` does (read it: CPython `Modules/mathmodule.c`),
  not libm `hypot`; so is `math.hypot` (CPython >= 3.10 uses the same). `min`/`max` keep Python's order on NaN. Constants are
  copied digit for digit. Builds with `-ffp-contract=off` (PROJECT.md).

## Done when
- `ctest --test-dir build -R '^core/colour/'` passes; `make check` passes
- only core/colour/ changes (in a swarm: the task's OWN line)
