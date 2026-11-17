# CONTRACT: core/settings/

## Job
One setting in an app's own config text, read, set or taken out, every
other byte kept: yazi's `[flavor]` keys, Claude Code's `"theme"`, the
debugging flag in spotify.desktop and in spicetify's launch flags.

## Owns
- `core/settings/`

## Publishes (`core/settings/settings.h`)
`t_setting_in`: `text`/`len` (NULL: no file), `section`, `key`, `value`.
`out` is the caller's; full: ERR_NO_SPACE.
- `t_err settings_toml_value(in, t_text *out)`: a `key = "value"` line's
  value in `[section]`; none: ERR_NOT_FOUND.
- `t_err settings_toml_set(in, t_text *out)`: that line set to `key =
  "value"` (replaced in place; a new key right after the header; no
  section: `[section]`, the key and an empty line at the top). `value`
  NULL: the key's line taken out, and then a section left with only
  empty lines goes too.
- `t_err settings_json_string(in, t_text *out, t_text *old)`: the
  top-level `"key": "..."` string replaced by `value` (JSON-escaped);
  `old` gets the value it had (unescaped); no such key or not a string:
  ERR_NOT_FOUND; not a JSON object: ERR_BAD_INPUT. Only those bytes
  change.
- `t_err settings_exec_flag(in, bool add, t_text *out)`: `key` is the
  program, `value` the flag: in each `Exec=` line whose command is the
  program (or a path ending `/program`), ` flag` right after the command
  (add, when it isn't there), or taken out.
- `t_err settings_flag_list(in, bool add, t_text *out)`: `text` is
  spicetify's `|`-separated flags, `value` the flag; add puts it last
  when it isn't there (empty: just the flag); remove takes it out.

## Behaviours (QA tests each one)
- **B1** toml: set then value gives the value; set on a file with other
  keys and comments in `[flavor]` keeps them (gcs bug 2); set twice ==
  once; set(set(x, v), old) == x when the key was there with `old`, and
  set(set(x, v), NULL) == x when it wasn't (with or without the section).
- **B2** json: Claude's real `settings.json` shape (nested objects,
  `"theme"` among them; a `"theme"` inside a nested object is not it):
  only the value's bytes change; set back to `old` == the original.
- **B3** exec: `Exec=spotify %U`, `Exec=/usr/bin/spotify --uri=%u`, two
  Exec lines (actions), `Exec=env X=1 spotify` (not the command: kept);
  add twice == once; remove(add(x)) == x.
- **B4** flags: ``, `a`, `a|b`, already there; add twice == once;
  remove(add(x)) == x.
- **B5** CRLF text, no final newline, no file (toml set: the section
  alone; the others: ERR_NOT_FOUND) all work as above.

## Rules here
- Pure C (14.10): no I/O, no malloc.

## Done when
- `ctest --test-dir build -R '^core/settings/'` and `make check` pass;
  only core/settings/ and tests/core/settings/ change
