# CONTRACT: core/includes/

## Job
huewire's include lines in an app's own config text: added once, found,
and cut out again. Bytes in, bytes out (install, uninstall: sys/install).

## Owns
- `core/includes/`

## Publishes (`core/includes/includes.h`)
- `t_include_in`: `target` (tmux, ghostty, mako, fuzzel, sway), `text`/`len`
  (the file's bytes; `text` NULL: no file), `path` (what to include,
  absolute).
- `t_err includes_add(const t_include_in *in, t_text *out)`: the new
  bytes; already there (B2): the same bytes.
- `t_err includes_remove(const t_include_in *in, t_text *out)`: the bytes
  without huewire's lines.
- `bool includes_has(const t_include_in *in)`
- Other targets: ERR_BAD_INPUT. `out` full: ERR_NO_SPACE.

## The rules (a table in includes.c, one row per app: FLOW-4)
| app | line | where |
|---|---|---|
| tmux | `source-file -q <path>` | at the end (last wins) |
| ghostty | `config-file = ?<path>` | at the end |
| mako | `include=<path>` | at the top, then an empty line |
| fuzzel | `include=<path>` | after the `[main]` line, else at the top |
| sway | `include <path>` | at the end (after the bar it recolours) |
Before the line, always: `# colours by huewire (huewire uninstall removes
these lines)`. Lines end as the file's first line ends (`\n` or `\r\n`).

## Behaviours (QA tests each one)
- **B1** add: no file or empty: just the lines; a text without a final
  newline gets one before lines put at the end; nothing else changes.
- **B2** has: a whole line equal to the include line (spaces around it
  ignored), not in a comment; mako: before the first `[` criteria line;
  fuzzel: in `[main]` or before any header. A commented copy, or the
  line in another section, is not it. add when has: out = in.
- **B3** remove(add(x)) == x for: no file (out empty), empty, no final
  newline, CRLF, `[main]` followed by an empty line (gcs bug 1), mako
  with criteria sections; remove cuts the line, the comment line just
  before it and (mako) the empty line just after; remove(x) == x when
  huewire's line isn't there.
- **B4** add(add(x)) == add(x) for every case of B3.

## Rules here
- Pure C (14.10): no I/O, no malloc; `out` is the caller's.

## Done when
- `ctest --test-dir build -R '^core/includes/'` and `make check` pass;
  only core/includes/ and tests/core/includes/ change
