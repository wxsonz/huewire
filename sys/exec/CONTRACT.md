# CONTRACT: sys/exec/

## Job
Runs every outside process, or records it when HUEWIRE_RECORD is set.

## Owns
- `sys/exec/`

## Publishes (`sys/exec/exec.h`)
- `t_err exec_run(const char *const *argv, int *status)`: runs `argv`
  (NULL-terminated, `argv[0]` looked up in PATH), waits for it, and sets
  `*status` to its exit code. The project's one way to start a process
  (APP-8): nobody else calls `fork`, `system` or `popen`.
- `t_err exec_read(const char *const *argv, t_text *out, int *status)`:
  `exec_run`, with the process's stdout appended to `out` (B7).
- `t_err exec_line(const char *const *argv, t_text *out)`: appends the
  line B1 records for `argv` (no newline), for anyone who prints it.

## Uses
- `core/types.h`; `core/text/`; POSIX (`posix_spawnp`, `waitpid`); `HUEWIRE_RECORD`

## Behaviours (QA tests each one)
- **B1** With HUEWIRE_RECORD set to a file, nothing runs: one line is
  appended to the file, the arguments joined by one space, each one
  quoted as POSIX sh would need (`'...'`, a `'` as `'\''`) only when it
  holds anything but `A-Za-z0-9` and `_-./=:,@%+`, or is empty (`''`);
  `*status` is 0, ERR_OK. Recording looks nothing up: B3 doesn't apply.
- **B2** Unset or empty: the process runs with stdin from /dev/null and
  its stdout and stderr to /dev/null; `*status` is its exit code (128 + N
  when killed by signal N).
- **B3** `argv[0]` not found in PATH: ERR_NOT_FOUND (the caller names the
  missing tool in one line, APP-6).
- **B4** A process still running after 10 s is killed: `*status` is 128
  + 9 and the result ERR_IO.
- **B6** `exec_line` gives exactly B1's line; ERR_NO_SPACE when `out`
  fills, ERR_BAD_INPUT for an empty `argv`.
- **B5** An empty `argv`, or a record file that can't be appended to:
  ERR_BAD_INPUT or ERR_IO, nothing run.
- **B7** `exec_read`: B1-B5 hold (recorded: nothing appended). Its stdout
  (stderr still to /dev/null) is appended to `out`; past `out`'s room the
  rest is read and dropped, `out->full` set, the result still ERR_OK.
  A process that never closes stdout is killed at 10 s, as B4.

## Rules here
- sys: the Code Book (14.10, 14.13); no zombie is left behind.

## Done when
- `ctest --test-dir build -R '^sys/exec/'` passes; `make check` passes
- only sys/exec/ changes (in a swarm: the task's OWN line)
