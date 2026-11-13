#!/bin/bash
# B3: a 2 MiB theme file exits 4 (and so does an unreadable one), naming the theme on
# one stderr line, nothing on stdout. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
# the test's own themes, found the way Ghostty and gcs find them: XDG_DATA_DIRS
export XDG_DATA_DIRS=$HW_SESSION/share:/usr/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
fail=0

check4() {
	name=$1
	"$HUEWIRE" dump "$name" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq 4 ] || { echo "B3: dump '$name': exit $rc, want 4; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B3: dump '$name': stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B3: dump '$name': stderr is not one line"; fail=1; }
	grep -qF -- "$name" "$HW_SESSION/err" ||
		{ echo "B3: dump '$name': error does not name the theme: $(cat "$HW_SESSION/err")"; fail=1; }
}

# 2 MiB of valid lines: refused for its size, not its content
yes 'background = #102030' | head -c $((2 * 1024 * 1024)) >"$THEMES/hw-big"
check4 hw-big

if [ "$(id -u)" -ne 0 ]; then	# root reads anything
	printf 'background = #102030\n' >"$THEMES/hw-unreadable"
	chmod 000 "$THEMES/hw-unreadable"
	check4 hw-unreadable
	chmod 600 "$THEMES/hw-unreadable"
fi
exit $fail
