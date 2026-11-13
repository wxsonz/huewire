# tests/smoke/version.sh: the smoke test (START-3): it builds, starts, and
# answers. Manager's file.
set -eu
out=$("$HUEWIRE" --version)
[ "$out" = "huewire 0.1.0" ] || { echo "got: $out"; exit 1; }
