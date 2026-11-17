# P-002 A faster pipeline: goals overlap, mechanical style checks

- Date: 2026-11-17
- Status: accepted (the human asked for it: "do anything to make it speed
  up the whole process, because we are fast moving project", 2026-11-17)

## Decision
How LOOP-3 ("one goal at a time") and the card flow apply here:
1. **Goals overlap.** The manager may run up to three goals at once when
   their folders don't overlap. Each goal's top (contracts, types, CMake,
   enums) is still written by the manager before its cards (TEAM-4), on
   main or on the goal's apply branch. Shared files (core/types.h,
   sys/apply, tests/lib/gcs_ref.py, CMake) change only at the top, one
   goal at a time, in order.
2. **A goal's check card (LOOP-14) runs while the next goals go on.**
   A goal is `done` only when its check passes, as before.
3. **Research cards.** Before writing a goal's top, the manager may send a
   card that reads the reference (gcs) and reports what it does (files,
   processes, config keys, bugs), so the manager plans from the report.
4. **Mechanical style is checked by commands, not QA rounds.** `make
   columns` (STYLE-8) and `make style` (STYLE-6) are in `make check`; every
   worker card asks for `make check`, so these never cost a QA round.
5. **Dependent branches stack.** A task that needs an unmerged task
   starts on that task's branch; the manager moves it onto main with
   `rebase --onto` when the first merges.

## Why
In g-07 and g-08 most waiting was serial: idle agents while one goal's
last QA round and check ran, and full QA rounds for column and parameter
counts a script can see.
