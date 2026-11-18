# CONTRACT: sys/devtools/

## Job
Runs one JavaScript expression in a running app's pages over the Chrome
DevTools protocol on 127.0.0.1, or records it when HUEWIRE_RECORD is set.

## Owns
- `sys/devtools/`

## Publishes (`sys/devtools/devtools.h`)
- `t_err devtools_evaluate(uint16_t port, const char *match,
  const char *expr, uint32_t *ok_pages)`: gcs's `spicetify.live` and
  `_ws_call` (`$HW_GCS/gcs/targets/spicetify.py`) with `match` for its
  `"xpui"`: lists the pages at `http://127.0.0.1:<port>/json/list`, sends
  `{"id":1,"method":"Runtime.evaluate","params":{"expression":<expr>}}`
  (expr as a JSON string) to each matching page, and sets `*ok_pages` to
  how many replied with `result.result.value` equal to `"ok"`.

## Uses
- `core/types.h`; `core/text/` (`text_put_json`); POSIX sockets, `poll`,
  `getrandom`; `HUEWIRE_RECORD`

## Behaviours (QA tests each one, against a fake DevTools server the test
starts on 127.0.0.1, port 0 then `getsockname`, never Spotify)
- **B1** With HUEWIRE_RECORD set to a file, nothing connects: one line
  `devtools 127.0.0.1:<port> <match> <expr>` is appended to it; `*ok_pages`
  is 0, ERR_OK. An `expr` or `match` holding a newline: ERR_BAD_INPUT,
  nothing recorded. A record file that can't be appended to: ERR_IO.
- **B2** Unset or empty: `GET /json/list HTTP/1.1` with `Host:
  127.0.0.1:<port>` and `Connection: close`; read until the peer closes
  or the body has `Content-Length` bytes (Spotify keeps it open). The
  body is a JSON array of objects. A page is an element whose `type` is `"page"`, whose
  `url` holds `match`, and whose `webSocketDebuggerUrl` is
  `ws://127.0.0.1:<port>/<path>` or `ws://localhost:<port>/<path>` (any
  other host is skipped, never connected to). Other keys and non-string
  values are skipped. At most 16 pages, in the array's order.
- **B3** Each page: a WebSocket upgrade (RFC 6455: `Sec-WebSocket-Key` of
  16 random bytes, version 13; a reply without ` 101 ` skips the page),
  then one masked text frame (random mask; 7-bit, 16-bit or 64-bit
  length) holding the request; then frames are read until a text frame
  whose JSON has `"id": 1`. Frames of other opcodes, and text frames with
  another id (events), are skipped; a close frame, a frame over 1 MiB, or
  a fragmented message ends that page with no count.
- **B4** Nothing listening, a refused or reset connection, a reply that
  isn't HTTP 200, a body over 256 KiB or not JSON: `*ok_pages` 0, ERR_OK
  (Spotify isn't running with the port: not an error). A page that fails
  in any way is skipped; the next one is still tried.
- **B5** Time limits: 1 s for the list (connect to last byte), 3 s per
  page; a server that never answers costs at most that, and `*ok_pages`
  counts only pages that answered.
- **B6** A reply whose value is anything but `"ok"` (a string `"no"`, an
  `exceptionDetails`, no `result`) is not counted.

## Rules here
- sys: the Code Book (14.10, 14.13). No allocation over the caps above;
  every socket closed on every path. Only 127.0.0.1 is ever connected to.

## Done when
- `ctest --test-dir build -R '^sys/devtools/'` passes; `make check` passes
- only sys/devtools/ and tests/sys/devtools/ change (the task's OWN line)
