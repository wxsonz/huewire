# CONTRACT: core/nvimdata/gen/

## Job
Writes `core/nvimdata/tables.c` from gcs's nvim data and huewire's loader
(P-001).

## Owns
- `core/nvimdata/gen/gen.py` (Python 3.11, standard library only). The
  build never runs it; a person or a test does.

## Publishes
- `python3 -E -s -B core/nvimdata/gen/gen.py`, run from the repo root with
  no arguments: finds its inputs from its own path
  (`data/nvim/{mapping,overrides,tier1}.json`, `core/nvimdata/huewire.lua`,
  `core/types.h`) and writes `core/nvimdata/tables.c`, the tables that
  `core/nvimdata/CONTRACT.md` describes, with no macros and every line at
  most 80 columns (CODE-1, C-4).

## Uses
- nothing at run time

## Behaviours
- B2 and B4 of `core/nvimdata/CONTRACT.md` are this script's; their tests
  are in `tests/core/nvimdata/`.

## Rules here
- It writes nothing when it stops on an error.

## Done when
- `ctest --test-dir build -R '^core/nvimdata/'` passes; `make check` passes
- only core/nvimdata/ changes (in a swarm: the task's OWN line)
