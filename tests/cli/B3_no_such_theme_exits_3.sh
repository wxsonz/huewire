#!/bin/bash
# B3: no theme of that name exits 3, naming it on one stderr line, nothing on stdout.
# cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
fail=0

for name in "hw no such theme" "Catppuccin Mocha.missing"; do
	"$HUEWIRE" dump "$name" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq 3 ] || { echo "B3: dump '$name': exit $rc, want 3; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B3: dump '$name': stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B3: dump '$name': stderr is not one line"; fail=1; }
	grep -qF "huewire: " "$HW_SESSION/err" && grep -qF -- "$name" "$HW_SESSION/err" ||
		{ echo "B3: dump '$name': error does not name the theme: $(cat "$HW_SESSION/err")"; fail=1; }
done
exit $fail
