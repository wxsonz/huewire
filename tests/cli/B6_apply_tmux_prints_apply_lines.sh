#!/bin/bash
# B6: `apply --target tmux <theme>` (and a --light/--dark pair) in a session with
# HUEWIRE_RECORD prints sys/apply's lines on stdout and exits 0. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
# the test's own themes, so nothing depends on the system's
export XDG_DATA_DIRS=$HW_SESSION/share:/usr/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b6-dark"
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw-b6-light"
printf 'background = #fffaf0\nforeground = #303030\npalette = 1=#c03030\n' >"$THEMES/hw-b6-light2"
fail=0

# run <label> <args...>: exit 0, nothing on stderr, stdout only sys/apply's lines
run() {
	label=$1
	shift
	"$HUEWIRE" apply "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
	what="huewire apply $* ($label)"
	[ "$rc" -eq 0 ] || { echo "B6: $what: exit $rc, want 0; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ ! -s "$HW_SESSION/err" ] || { echo "B6: $what: stderr not empty: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
	[ -z "$(tail -c 1 "$HW_SESSION/out")" ] || { echo "B6: $what: stdout does not end in a newline"; fail=1; }
}

# changed <label>: stdout is `wrote <path>` lines (at least one), then `ran <args>`
# lines; each path is absolute, a file, inside the session; ran lines iff recorded
changed() {
	label=$1
	nw=0 nr=0 state=wrote
	while IFS= read -r line; do
		case $line in
		"wrote "*)
			[ "$state" = wrote ] || { echo "B6: $label: 'wrote' after 'ran': $line"; fail=1; }
			p=${line#wrote }
			case $p in
			"$HW_SESSION"/*) ;;
			*) echo "B6: $label: path not inside the session: $p"; fail=1 ;;
			esac
			[ -f "$p" ] || { echo "B6: $label: wrote '$p' but it is not a file"; fail=1; }
			nw=$((nw + 1)) ;;
		"ran "?*) state=ran nr=$((nr + 1)) ;;
		*) echo "B6: $label: not a sys/apply line: '$line'"; fail=1 ;;
		esac
	done <"$HW_SESSION/out"
	[ "$nw" -ge 1 ] || { echo "B6: $label: no 'wrote' line: $(head -c 400 "$HW_SESSION/out")"; fail=1; }
	if [ "$nr" -ge 1 ]; then
		[ -s "$HUEWIRE_RECORD" ] || { echo "B6: $label: $nr 'ran' lines but the record is empty"; fail=1; }
	fi
}

# uptodate <label>: stdout is exactly `up to date`, the record unchanged
uptodate() {
	printf 'up to date\n' | cmp -s - "$HW_SESSION/out" ||
		{ echo "B6: $1: stdout is '$(head -c 400 "$HW_SESSION/out")', want 'up to date'"; fail=1; }
	if [ -e "$HW_SESSION/record.before" ]; then
		cmp -s "$HW_SESSION/record.before" "$HUEWIRE_RECORD" ||
			{ echo "B6: $1: the record changed on an up-to-date run"; fail=1; }
	else
		[ ! -e "$HUEWIRE_RECORD" ] || { echo "B6: $1: something recorded on an up-to-date run"; fail=1; }
	fi
}

keep_record() {
	rm -f "$HW_SESSION/record.before"
	[ ! -e "$HUEWIRE_RECORD" ] || cp "$HUEWIRE_RECORD" "$HW_SESSION/record.before"
}

# one theme: first run writes, a second run changes nothing
run single --target tmux hw-b6-dark
changed "single, first run"
keep_record
run single --target tmux hw-b6-dark
uptodate "single, second run"

# --accent is passed on: a new accent changes the files
run accent --target tmux hw-b6-dark --accent magenta
changed "single, --accent magenta"

# a pair works too: first run writes, a second run changes nothing
run pair --target tmux --light hw-b6-light --dark hw-b6-dark
changed "pair, first run"
keep_record
run pair --target tmux --light hw-b6-light --dark hw-b6-dark
uptodate "pair, second run"

# the options in another order are the same command
keep_record
run "pair, other order" --dark hw-b6-dark --light hw-b6-light --target tmux
uptodate "pair, options in another order"

# a new light side writes again
run "pair, new light" --target tmux --light hw-b6-light2 --dark hw-b6-dark
changed "pair, new light side"

exit $fail
