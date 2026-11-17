# P-001 The nvim tables are generated C, committed

- Date: 2026-11-14
- Status: accepted (the human chose it, 2026-11-14)

## Decision
gcs's measured nvim data (`mapping.json`, `overrides.json`, `tier1.json`,
made by the human's research in gcs) is copied into the repo as source
data. A Python script (standard library only) turns it into one C file of
`static const` tables, and that generated C file is committed. A test
runs the script again and fails if the committed file differs.

This changes how LAYOUT-6 applies here: one generated file is in git.

## Why
DESK-1 says core, sys and cli build with only a C compiler
(`-DWITH_GUI=OFF`), so the build can't run Python. LAYOUT-6 says
generated files stay out of git. Both can't hold for data that is born
as JSON. The human picked committing the generated C (over Python at build
time, or hand-kept C tables) so the research can still feed in, and the
drift test keeps the two from parting.

## Also decided with it
- zlib (distro package) becomes a dependency for the KDE target's svgz
  files (g-09), so its panel-shadow edit can be ported.
