# JOURNAL.md: the team's memory (LOOP-9)

> One short entry per goal, by the manager, newest at the bottom: the plan
> it approved, the result, the checks, what slowed the team, what's next.
> Anything the next session needs goes here, so the manager can be
> restarted at any time without losing anything. The human reads it too.

<!-- an entry looks like this:

## 2026-11-05 14:10  g-07 song browser loads covers lazily
- plan: browser/ and covers/; covers/CONTRACT.md gains lazy_load (B4);
  3 cards; approved by the manager (inside LIMITS)
- result: met. make check passes; scrolling the browser stays at 220 MB
  (was 410 MB); check card qa-1: pass
- slowed: worker-3 limited for 40 min; its card went to worker-1
- next: g-08 playback panel (mission priority 2)
-->

## 2026-11-14  g-01 the top (plan)
- team: all Claude (manager opus:high; worker-1/2 sonnet:high, worker-3/4
  haiku:high routine; qa-1/2 opus:medium; fixer-1 opus:high), design
  `all-claude`, chosen with the human
- plan: folders core/{text,sha256,colour,theme,scheme}, sys/{paths,
  library}, cli/, tests/lib/; contracts, core/types.h, headers, stubs,
  CMake + Makefile written by the manager; one worker card for tests/lib
  (the gcs reference harness). Layout goes to the human (START-2).
- decided (WORK-12): parity is checked against gcs run live from
  `$HW_GCS` (skip, exit 77, when absent), its output in build/ref, never
  in git; accent is one of six names, anything else an error (gcs bug
  3); huewire's own theme folder is searched after Ghostty's user folder;
  fixed-size structs, no arena until targets need one; -ffp-contract=off
  for float parity.
