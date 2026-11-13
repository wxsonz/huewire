#!/bin/bash
# B4: no command prints the usage text on stderr, nothing on stdout, exit 2. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
fail=0

"$HUEWIRE" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 2 ] || { echo "B4: no command: exit $rc, want 2; stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/out" ] || { echo "B4: stdout not empty: $(head -c 300 "$HW_SESSION/out")"; fail=1; }
[ -s "$HW_SESSION/err" ] || { echo "B4: no usage text on stderr"; fail=1; }
grep -q 'huewire' "$HW_SESSION/err" || { echo "B4: usage text does not name huewire"; fail=1; }

# must not: the usage does not depend on the session (nothing read from it)
"$HUEWIRE" >/dev/null 2>"$HW_SESSION/err2" </dev/null
cmp -s "$HW_SESSION/err" "$HW_SESSION/err2" || { echo "B4: second run differs"; fail=1; }
exit $fail
