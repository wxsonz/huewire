#!/bin/bash
# B18: usage errors exit 2; missing theme exits 3 (`huewire: no theme '<name>'`);
# full list exits 5 (`huewire: marks: full`); bad marks file exits 4; unwritable
# stdout exits 5. cli/marks/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b18-a"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-b18-b"
fail=0

expect() {
	want=$1
	shift
	"$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq "$want" ] || { echo "B18: huewire $*: exit $rc, want $want; stderr: $(cat "$HW_SESSION/err")"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B18: huewire $*: stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B18: huewire $*: stderr not 1 line: $(cat "$HW_SESSION/err")"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B18: huewire $*: no 'huewire: ' line"; fail=1; }
}

# 1. usage errors: exit 2
for cmd in fav unfav hide unhide; do
	expect 2 "$cmd"
	expect 2 "$cmd" hw-b18-a hw-b18-b
	expect 2 "$cmd" --x
	expect 2 "$cmd" hw-b18-a --x
	expect 2 "$cmd" --x hw-b18-a
done
expect 2 marks --bogus
expect 2 marks extra
expect 2 list --all --bogus
expect 2 list --all extra

# 2. missing theme: exit 3, `huewire: no theme '<name>'`
for cmd in fav unfav hide unhide; do
	expect 3 "$cmd" NoSuch
	[ "$(cat "$HW_SESSION/err")" = "huewire: no theme 'NoSuch'" ] ||
		{ echo "B18: $cmd NoSuch stderr: '$(cat "$HW_SESSION/err")'"; fail=1; }
done

# 3. full list (256 favourites): exit 5, `huewire: marks: full`
mkdir -p "$XDG_STATE_HOME/huewire"
: >"$XDG_STATE_HOME/huewire/marks"
i=0
while [ "$i" -lt 256 ]; do
	printf 'fav fake-%d\n' "$i" >>"$XDG_STATE_HOME/huewire/marks"
	i=$((i + 1))
done
expect 5 fav hw-b18-a
[ "$(cat "$HW_SESSION/err")" = "huewire: marks: full" ] ||
	{ echo "B18: full stderr: '$(cat "$HW_SESSION/err")'"; fail=1; }

# 4. bad marks file: exit 4
printf 'bogus line\n' >"$XDG_STATE_HOME/huewire/marks"
expect 4 marks
expect 4 fav hw-b18-a
rm -f "$XDG_STATE_HOME/huewire/marks"

# 5. stdout unwritable: exit 5
if [ -w /dev/full ]; then
	for how in full closed; do
		run_bad_out() {
			if [ "$how" = full ]; then
				"$HUEWIRE" "$@" >/dev/full 2>"$HW_SESSION/err"
			else
				"$HUEWIRE" "$@" >&- 2>"$HW_SESSION/err"
			fi
			rc=$?
			[ "$rc" -eq 5 ] || { echo "B18: $* ($how): exit $rc, want 5"; fail=1; }
			[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B18: $* ($how): stderr not 1 line"; fail=1; }
			grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B18: $* ($how): no 'huewire: '"; fail=1; }
		}
		run_bad_out fav hw-b18-a
		run_bad_out unfav hw-b18-a
		run_bad_out hide hw-b18-a
		run_bad_out unhide hw-b18-a
		"$HUEWIRE" fav hw-b18-a >/dev/null
		run_bad_out marks
		run_bad_out marks --json
		run_bad_out list --all
		run_bad_out list --all --json
		"$HUEWIRE" unfav hw-b18-a >/dev/null
	done
fi
exit $fail
