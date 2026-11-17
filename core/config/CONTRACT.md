# CONTRACT: core/config/

## Job
Turns huewire's config text into a t_config (core/toml reads it).

## Owns
- `core/config/`

## Publishes (`core/config/config.h`)
- `void config_defaults(t_config *out)`: accent blue, kde_side and
  claude_side dark, nvim_tier1 true, one empty hermes skin (skin[0]:
  sys/config resolves it), one account `~/.claude` wearing the accent (gcs's
  defaults; the account's colour follows `accent` unless
  `claude_accounts` is set).
- `t_err config_parse(const char *text, size_t len, t_config *out,
  t_text *err)`: defaults, then every key the text sets.

## Uses
- `core/types.h`; `core/text/`; `core/toml/`: `toml_read()`;
  `core/scheme/`: `scheme_accent()`

## Behaviours (QA tests each one)
- **B1** The subset: `#` comments; `key = value` with bare
  (`A-Za-z0-9_-`) or `"quoted"` keys; values: basic strings (`\"` `\\`
  `\n` `\t` `\uXXXX` escapes), literal strings `'...'`, `true`/`false`,
  decimal integers, arrays (may span lines, trailing comma allowed),
  one-line inline tables; `[table]` and `[[array of tables]]` headers.
- **B2** Known keys, at the top level only: `accent` and
  `claude_accounts` values (`{ "<dir>" = "<accent>", ... }`, in order,
  `dir` kept as written; `{}` is no account; more than ACCOUNTS_MAX is
  ERR_BAD_INPUT) are the six accent names;
  `kde_side`, `claude_side` are `light` or `dark`; `nvim_tier1` is a
  boolean; `hermes_home`, `hermes_skin` (skin[0], as written),
  `hermes_light_theme`, `hermes_dark_theme` are strings, `hermes_keep` an
  array of strings (skin[0]'s keep). Every other key, and everything
  under another table header, is parsed and ignored (gcs's `targets`).
- **B6** Each `[[hermes_skins]]` element is the next skin (skin[1] on):
  its `home`, `skin` (both required) and `keep`; other keys ignored. An
  element starts at the table's first key and at a key the current one
  has (twice under one header is core/toml's "set twice"). No home or
  skin, over HERMES_SKINS_MAX skins or HERMES_KEEP_MAX keeps, or a value
  too long for its field: ERR_BAD_INPUT.
- **B3** A config written like gcs's (comments after values, quoted `~/`
  keys in `claude_accounts`, `[[hermes_skins]]` with multi-line `keep`
  arrays) parses: its accent, accounts and hermes skins in order, ERR_OK.
- **B4** Bad syntax, an unsupported form (dotted keys, floats, dates,
  multi-line strings), a known key with a wrong value or type, or a key
  set twice: ERR_BAD_INPUT, and `err` gets one line `config.toml:<line>:
  <what>` naming the key or form. `out` then holds the defaults only.
- **B5** Empty text: the defaults, ERR_OK. A NUL byte, over 1 MiB, more
  than 256 keys in one table or inline table, or nesting over 16 deep:
  ERR_BAD_INPUT. Any input under the caps parses in well under a second.

## Rules here
- core: no I/O, no malloc, no globals. All reading of TOML syntax is
  core/toml's: this folder only maps values to keys.

## Done when
- `ctest --test-dir build -R '^core/config/'` passes; `make check` passes
- `team/bin/scope <worktree> <base> core/config/`
