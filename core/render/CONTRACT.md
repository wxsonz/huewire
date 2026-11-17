# CONTRACT: core/render/

## Job
Collects a target's files and reloads into one buffer the caller owns.

## Owns
- `core/render/`

## Publishes (`core/render/render.h`)
- `t_render render_init(char *buf, size_t cap)`: empty, `must_act`
  false (a target sets it itself), err ERR_OK
  (ERR_NO_SPACE when `cap` is 0).
- `void render_file_begin(t_render *r, const char *path)`: starts a file
  at the absolute `path`; its bytes are what the target then appends to
  `r->text` (core/text) until `render_file_end(r)`.
- `void render_file_end(t_render *r)`: closes the file (always, even
  after an error), sets its `len`.
- `void render_action(t_render *r, uint32_t argc, const char *const *argv)`:
  adds a process to run, copying the `argc` arguments.
- `const char *render_path(const t_render *r, uint32_t i)`,
  `const char *render_data(const t_render *r, uint32_t i)`: file `i`.
- `const char *render_arg(const t_render *r, uint32_t a, uint32_t k)`:
  argument `k` of action `a`.

## Uses
- `core/types.h`: `t_render`, `t_rfile`, `t_action`; `core/text/`

## Behaviours (QA tests each one)
- **B1** Files and actions come back in the order added, each path, data
  and argument byte for byte; data may hold NUL bytes.
- **B2** A path or argument is stored NUL-terminated; file data is not
  (its `len` says how long).
- **B3** When the buffer fills, or a 33rd file, a 17th action or a 17th
  argument is added, `err` becomes ERR_NO_SPACE and stays; nothing is
  added after that. `render_file_begin` while a file is open, or
  `render_file_end` with none open, or `render_action` while a file is
  open, is ERR_BAD_INPUT the same way.
- **B4** `render_path`, `render_data`, `render_arg` out of range return
  NULL.

## Rules here
- core: no I/O, no malloc, no globals.

## Done when
- `ctest --test-dir build -R '^core/render/'` passes; `make check` passes
- only core/render/ changes (in a swarm: the task's OWN line)
