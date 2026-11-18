#!/bin/bash
# B5: when stdout can't be written (>/dev/full, or closed), every command prints
# one `huewire: ` line on stderr and exits 5. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
[ -w /dev/full ] || hw_skip "no writable /dev/full"
hw_session
# the test's own theme, so dump has something to print without the system's
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' \
	>"$THEMES/hw-b5"
# set, preview, revert, current, list, next and prev work on tmux and yazi, with a choice saved
mkdir -p "$XDG_CONFIG_HOME/huewire"
printf 'targets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
fail=0

# check <how stdout is broken> <args...>: one `huewire: ` line, exit 5
check() {
	how=$1
	shift
	what="huewire $* ($how)"
	if [ "$how" = full ]; then
		"$HUEWIRE" "$@" >/dev/full 2>"$HW_SESSION/err"
	else
		"$HUEWIRE" "$@" >&- 2>"$HW_SESSION/err"
	fi
	rc=$?
	[ "$rc" -eq 5 ] || { echo "B5: $what: exit $rc, want 5; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B5: $what: stderr is not one line: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B5: $what: stderr does not start 'huewire: '"; fail=1; }
}

# the same commands work when stdout can be written: the failure is stdout's
"$HUEWIRE" --version >/dev/null 2>&1 || { echo "B5: --version fails with a good stdout"; fail=1; }
"$HUEWIRE" dump hw-b5 >/dev/null 2>&1 || { echo "B5: dump hw-b5 fails with a good stdout"; fail=1; }
for cmd in "apply --target tmux hw-b5" "set hw-b5" "preview hw-b5" "revert" \
	"current" "current --json" "list" "list --json" "next" "prev"; do
	# shellcheck disable=SC2086
	"$HUEWIRE" $cmd >/dev/null 2>&1 || { echo "B5: $cmd fails with a good stdout"; fail=1; }
done

for how in full closed; do
	check "$how" --version
	check "$how" dump hw-b5
	check "$how" dump hw-b5 --accent magenta
	check "$how" apply --target tmux hw-b5
	check "$how" apply --target tmux hw-b5 --accent magenta
	check "$how" set hw-b5
	check "$how" set hw-b5 --accent magenta
	check "$how" preview hw-b5
	check "$how" preview hw-b5 --tier all
	check "$how" revert
	check "$how" current
	check "$how" current --json
	check "$how" list
	check "$how" list --json
	check "$how" next
	check "$how" prev
done

# must not: a usage error writes nothing on stdout, so it stays exit 2
"$HUEWIRE" dump hw-b5 --accent orange >/dev/full 2>/dev/null
rc=$?
[ "$rc" -eq 2 ] || { echo "B5: bad accent to /dev/full: exit $rc, want 2"; fail=1; }
exit $fail
