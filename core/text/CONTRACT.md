# CONTRACT: core/text/

## Job
Builds text into a caller's fixed buffer: plain, formatted, JSON strings.

## Owns
- `core/text/`

## Publishes (`core/text/text.h`)
- `t_text text_init(char *buf, size_t cap)`: an empty text over `buf`
  (`cap` >= 1); `buf[0]` becomes NUL.
- `void text_put(t_text *t, const char *s)`: appends `s`.
- `void text_putn(t_text *t, const char *s, size_t n)`: appends `n` bytes.
- `void text_putf(t_text *t, const char *fmt, ...)`: appends `printf`
  output (`vsnprintf` rules).
- `void text_put_json(t_text *t, const char *s)`: appends `s` as a JSON
  string, quotes included, escaped exactly as Python's
  `json.dumps(s)` (ensure_ascii on).
- `void text_put_hex(t_text *t, t_rgb c)`: appends `#rrggbb`, lower case.

## Uses
- `core/types.h`: `t_text`, `t_rgb`

## Behaviours (QA tests each one)
- **B1** After any calls that fit, `data` holds their output in order,
  NUL-terminated, `len` is its length, `full` is false.
- **B2** When an append doesn't fit, as many of its bytes as fit are kept
  (a cut may split an escape or a UTF-8 sequence),
  `data` stays NUL-terminated within `cap`, and `full` becomes true and
  stays true; later appends change nothing.
- **B3** `text_put_json` escapes `"` `\` as `\"` `\\`; `\b \f \n \r \t`
  as those two-character escapes; other bytes below 0x20 and 0x7f as
  `\u00XX` (lower-case hex, as Python); UTF-8 sequences as `\uXXXX`, and
  above U+FFFF as a surrogate pair, as Python. Invalid UTF-8 is first
  replaced as Python's `s.decode("utf-8", "replace")` does (maximal
  subparts), then each U+FFFD is written `\ufffd` (six ASCII bytes).
- **B4** `text_put_hex` of {0x1e,0x1e,0x2e} gives `#1e1e2e`.
- **B5** `text_putf(t, "%s=%d", "a", 3)` appends `a=3`.

## Rules here
- core: no I/O, no malloc, no globals (Code Book 14.10, 14.13)

## Done when
- `ctest --test-dir build -R '^core/text/'` passes; `make check` passes
- only core/text/ changes (in a swarm: the task's OWN line)
