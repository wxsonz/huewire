# CONTRACT: core/vesktop/

## Job
Renders Discord's colours as a Vencord theme for Vesktop, and puts that
theme in or out of Vencord's list of enabled themes.

## Owns
- `core/vesktop/`

## Publishes (`core/vesktop/vesktop.h`)
- `t_err vesktop_render(const t_target_in *in, t_render *out)`: adds one
  file, `<dir[BASE_CONFIG]>/vesktop/themes/huewire.theme.css`
  (`VESKTOP_THEME`), then returns `out->err`. No action: Vencord watches
  its themes folder and reloads the theme itself.
- The file: Vencord's meta comment (`@name huewire`, `@author`,
  `@version`, `@description` saying it is generated), then a rule per
  side. Each sets Discord's colour variables (`--background-*`,
  `--text-*`, `--icon-*`, `--control-*`, `--brand-*`, `--ansi-*`...) from
  the scheme's roles, `!important`, as `#rrggbb` or `#rrggbbaa`.
- One scheme: one rule for `.theme-light`, `.theme-dark`,
  `.theme-darker`, `.theme-midnight`. A pair: the light side for
  `.theme-light`, the dark side for the other three (Discord's own
  appearance setting picks, and can follow the desktop).
- `t_err vesktop_enable(text, len, bool add, t_text *out)`: `text` is
  Vencord's `settings.json` (NULL: no file); in its top-level
  `"enabledThemes"` array, `"huewire.theme.css"` added last (after a
  comma and the whitespace before the first entry) when it isn't there,
  or taken out with the comma that joined it. Every other byte kept.
  No file, no such key or not an array: ERR_NOT_FOUND; not a JSON
  object: ERR_BAD_INPUT; `out` full: ERR_NO_SPACE.

## Uses
- `core/types.h`; `core/render/`; `core/text/`; `core/colour/`

## Behaviours (QA tests each one)
- **B1** For every theme in `$HW_THEMES`: one file at that path, the meta
  comment first, one rule with all four selectors; every variable line
  is `  --<name>: #<6 or 8 hex> !important;`; `--text-default` is the
  fg, `--background-base-lowest` the bg, `--brand-500` the accent,
  `--ansi-red` palette 1. No action.
- **B2** A pair: two rules, `.theme-light` from the light scheme, then
  the dark selectors from the dark one; `pair_side` changes nothing.
- **B3** `out` too small: ERR_NO_SPACE, no file left open.
- **B4** NULL `schemes` or `dir[BASE_CONFIG]`, a count other than 1 or
  2, a path too long: ERR_BAD_INPUT, `out` unchanged.
- **B5** enable: `[]`, `["a.css"]`, Vencord's pretty-printed list, the
  key last or first, a nested `"enabledThemes"` (not it); add twice ==
  once; remove(add(x)) == x; remove when absent == x; no key, not an
  array, NULL: ERR_NOT_FOUND; `[1]` or text not an object: as above.

## Rules here
- core: no I/O, no malloc, no globals.

## Done when
- `ctest --test-dir build -R '^core/vesktop/'` passes; `make check` passes
