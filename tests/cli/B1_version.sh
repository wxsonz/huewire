#!/bin/bash
# B1: `huewire --version` prints `huewire 0.1.0` and a newline, exits 0. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
fail=0

"$HUEWIRE" --version >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 0 ] || { echo "B1: --version exit $rc, want 0"; fail=1; }
printf 'huewire 0.1.0\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B1: stdout is '$(cat "$HW_SESSION/out")', want 'huewire 0.1.0' and a newline"; fail=1; }
[ ! -s "$HW_SESSION/err" ] || { echo "B1: stderr not empty: $(cat "$HW_SESSION/err")"; fail=1; }

# must not: the version is the only thing it does, and a second run is the same
"$HUEWIRE" --version >"$HW_SESSION/out2" 2>/dev/null
cmp -s "$HW_SESSION/out" "$HW_SESSION/out2" || { echo "B1: second run differs"; fail=1; }
exit $fail
