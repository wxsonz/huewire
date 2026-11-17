# CONTRACT: core/toml/

## Job
Reads TOML-subset text and calls back once for every value in it.

## Owns
- `core/toml/`

## Publishes (`core/toml/toml.h`)
- `t_err toml_read(const char *text, size_t len, const t_toml_cb *cb,
  t_text *err)`: walks the text once, in order, calling `cb->fn(cb->ctx,
  &item)` for each value; stops at the first error, or when `fn` returns
  anything but ERR_OK (that value is returned; `fn` writes its own err).
- `t_toml_item` (in toml.h): `table` (the `[table]`/`[[table]]` header
  name, "" at the top level), `key` (the key; for an element of an
  array, the array's key), `parent` (for an entry of an inline table,
  or an element of an array inside one, that table's key, else NULL), `kind` (TOML_STRING, TOML_BOOL, TOML_INT,
  TOML_ARRAY, TOML_TABLE: the opening of an array or inline table), the
  decoded `str`, `num`, `boolean`, its `line` (1-based), and `header`:
  the line of the `[table]`/`[[table]]` header it is under, 0 at the top
  level (so each `[[table]]` element is told apart). Pointers are valid
  during the call only.

## Uses
- `core/types.h`; `core/text/`

## Behaviours (QA tests each one)
- **B1** The subset of core/config's B1 (comments, bare and quoted keys,
  the string escapes, literal strings, booleans, decimal integers,
  multi-line arrays with a trailing comma, one-line inline tables,
  `[table]`, `[[table]]`): each value is called back once, in text
  order, with the fields above.
- **B2** Bad syntax, an unsupported form (dotted keys, floats, dates,
  multi-line strings), a key set twice in one table or inline table,
  more than 256 keys in one, or nesting over 16 deep: ERR_BAD_INPUT and
  one `err` line `config.toml:<line>: <what>`.
  So is a string or key over 4095 bytes. Accepted although plain TOML
  refuses them (huewire ignores every table): a repeated `[table]` header,
  a header named like a top-level key, integers with leading zeros.
- **B3** Any input up to 1 MiB that is under the caps reads in under 0.2
  s (a test: 256 inline tables of 256 keys; a 1 MiB array then 255 keys;
  a NUL byte or over 1 MiB is ERR_BAD_INPUT).
- **B4** A callback's error stops the walk and is returned as is.

## Rules here
- core: no I/O, no malloc, no globals. Read each byte a bounded number of
  times: no re-parsing to look back (keep seen keys' offsets instead).

## Done when
- `ctest --test-dir build -R '^core/toml/'` passes; `make check` passes
- only core/toml/ changes (in a swarm: the task's OWN line)
