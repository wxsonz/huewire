#!/bin/bash
# B3: a bad accent (orange, Blue), a missing theme argument and an unknown command
# exit 2, with one `huewire: ...` line on stderr and nothing on stdout. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
fail=0
THEME="Catppuccin Mocha"	# any theme: the error must come before it matters

# expect <code> <word the error must name, or ""> <args...>
expect() {
	want=$1 word=$2
	shift 2
	"$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
	what="huewire $*"
	[ "$rc" -eq "$want" ] || { echo "B3: $what: exit $rc, want $want; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B3: $what: stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B3: $what: stderr is not one line"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B3: $what: stderr does not start 'huewire: '"; fail=1; }
	[ -z "$word" ] || grep -qF -- "$word" "$HW_SESSION/err" ||
		{ echo "B3: $what: error does not name '$word': $(cat "$HW_SESSION/err")"; fail=1; }
}

expect 2 orange dump "$THEME" --accent orange
expect 2 Blue dump "$THEME" --accent Blue
expect 2 "" dump "$THEME" --accent BLUE
expect 2 "" dump "$THEME" --accent ""
expect 2 "" dump "$THEME" --accent	# the option without its value
expect 2 "" dump	# no theme argument
expect 2 frobnicate frobnicate
expect 2 "" dump "$THEME" --bogus
exit $fail
