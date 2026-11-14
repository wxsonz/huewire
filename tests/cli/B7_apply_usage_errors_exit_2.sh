#!/bin/bash
# B7: `apply` with an unknown target, both a theme and --light, or only one of
# --light/--dark exits 2: one `huewire: ` line on stderr, nothing on stdout,
# nothing written or recorded. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
# real themes of the test's own, so the error can only be the usage
export XDG_DATA_DIRS=$HW_SESSION/share:/usr/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b7-dark"
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw-b7-light"
D=hw-b7-dark L=hw-b7-light
fail=0

# the session's files before: a usage error must change none of them
snapshot() {
	(cd "$HW_SESSION" && find home config data state cache runtime -printf '%p %s %T@\n' | sort)
}
snapshot >"$HW_SESSION/before"

# expect <word the error must name, or ""> <args...>
expect() {
	word=$1
	shift
	"$HUEWIRE" apply "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
	what="huewire apply $*"
	[ "$rc" -eq 2 ] || { echo "B7: $what: exit $rc, want 2; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B7: $what: stdout not empty: $(head -c 200 "$HW_SESSION/out")"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B7: $what: stderr is not one line: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B7: $what: stderr does not start 'huewire: '"; fail=1; }
	[ -z "$word" ] || grep -qF -- "$word" "$HW_SESSION/err" ||
		{ echo "B7: $what: error does not name '$word': $(cat "$HW_SESSION/err")"; fail=1; }
	[ ! -e "$HUEWIRE_RECORD" ] || { echo "B7: $what: something was recorded"; fail=1; }
	snapshot | cmp -s - "$HW_SESSION/before" || { echo "B7: $what: files in the session changed"; fail=1; }
}

# an unknown target (names are lower case, one per target)
expect "" --target vim "$D"
expect "" --target TMUX "$D"
expect "" --target "" "$D"
expect "" --target vim --light "$L" --dark "$D"
# both a theme and --light (and --dark)
expect "" --target tmux "$D" --light "$L"
expect "" --target tmux "$D" --light "$L" --dark "$D"
expect "" --target tmux --light "$L" --dark "$D" "$D"
# only one of --light/--dark
expect "" --target tmux --light "$L"
expect "" --target tmux --dark "$D"
expect "" --target tmux "$D" --dark "$D"
# missing arguments: no target, an option without its value, no theme at all
expect "" "$D"
expect "" --target
expect "" --target tmux
expect "" --target tmux --light "$L" --dark
# a bad accent is a usage error here too
expect orange --target tmux "$D" --accent orange

# the control: the same command made right is not a usage error, so the exits
# above come from apply's own checks, not from `apply` being unknown
for args in "--target tmux $D" "--target tmux --light $L --dark $D"; do
	# shellcheck disable=SC2086
	"$HUEWIRE" apply $args >/dev/null 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -ne 2 ] || { echo "B7: huewire apply $args (well formed): exit 2: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
done
exit $fail
