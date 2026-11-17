# CONTRACT: sys/devtools/json/

## Job
Reads the two JSON texts `sys/devtools` gets from a DevTools server: the
page list and a Runtime.evaluate reply. Strings with escapes, and a skip
for every other value; no library. Bytes in, bytes out.

## Owns
- `sys/devtools/json/`

## Publishes (`sys/devtools/json/json.h`)
- `devtools_json_pages(body, len, want, list)`: `sys/devtools/CONTRACT.md`
  B2's page rule on a `/json/list` body.
- `devtools_json_reply(text, len, ours, ok)`: B3's id match and B6's
  `result.result.value` test on one reply text.
- the types and limits those two use (`t_page`, `t_want`, `t_pagelist`,
  `DEVTOOLS_*_CAP`).

## Uses
- `core/types.h`; the C library (`strtod`, `snprintf`)

## Behaviours (tested through `tests/sys/devtools/`, the fake server)
- **B1** A body that is one JSON array gives its pages (type `"page"`, url
  holding `want->match`, webSocketDebuggerUrl `ws://127.0.0.1:<port>/<path>`
  or `ws://localhost:<port>/<path>`; another host or port, or a path with a
  byte outside `!`..`~`, is skipped), at most 16, in order. Other keys and
  other kinds of value are skipped; escapes (`\n`, `\uXXXX`, pairs) are
  decoded; a duplicate key counts last. A string over its cap is no page.
- **B2** Text that isn't well-formed JSON (or nests over 32 deep, or has
  anything after the value) gives false and `count` 0, whatever was read.
- **B3** A reply is `ours` when its top-level `id` is the number 1; `ok`
  when `result.result.value` is the string `"ok"`. Anything else (another
  type, case, key, depth) is not.

## Rules here
- No allocation; no state kept between calls; every loop ends at `len`.

## Done when
- `ctest --test-dir build -R '^sys/devtools/'` passes
