#!/bin/bash
# B15: `fav X` then `marks` prints `fav X`; `list` starts with X; `unfav X`:
# gone; `fav X` twice: the second says `already so`. Also Ghostty seeding when
# no marks file exists. cli/marks/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES" "$XDG_CONFIG_HOME/ghostty"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b15-dark1"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-b15-dark2"
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw b15 \"é\" light"
LIGHT='hw b15 "é" light'
PY=${PYTHON3:-python3}
fail=0

run() {
	"$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
}

# 1. no marks file, Ghostty config seeds fav without writing the marks file
printf 'theme = hw-b15-dark2\n' >"$XDG_CONFIG_HOME/ghostty/config"
run marks
[ "$rc" -eq 0 ] || { echo "B15: seeded marks: exit $rc"; fail=1; }
printf 'fav hw-b15-dark2\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B15: seeded marks: got '$(cat "$HW_SESSION/out")'"; fail=1; }
[ ! -e "$XDG_STATE_HOME/huewire/marks" ] ||
	{ echo "B15: marks command created marks file on read"; fail=1; }
rm -f "$XDG_CONFIG_HOME/ghostty/config"

# 2. fav X: prints `fav: X`, marks shows it, list starts with X
run fav "$LIGHT"
[ "$rc" -eq 0 ] || { echo "B15: fav light: exit $rc, stderr: $(cat "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/err" ] || { echo "B15: fav stderr: $(cat "$HW_SESSION/err")"; fail=1; }
printf 'fav: %s\n' "$LIGHT" | cmp -s - "$HW_SESSION/out" ||
	{ echo "B15: fav stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

run marks
[ "$rc" -eq 0 ] || { echo "B15: marks: exit $rc"; fail=1; }
printf 'fav %s\n' "$LIGHT" | cmp -s - "$HW_SESSION/out" ||
	{ echo "B15: marks stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

run marks --json
[ "$rc" -eq 0 ] || { echo "B15: marks --json: exit $rc"; fail=1; }
"$PY" -I - "$HW_SESSION/out" "$LIGHT" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert list(d) == ['fav', 'recent', 'hidden'], d
assert d == {'fav': [sys.argv[2]], 'recent': [], 'hidden': []}, d
PYEOF

run list
[ "$rc" -eq 0 ] || { echo "B15: list: exit $rc"; fail=1; }
[ "$(head -n 1 "$HW_SESSION/out")" = "$LIGHT" ] ||
	{ echo "B15: list first line is '$(head -n 1 "$HW_SESSION/out")', want '$LIGHT'"; fail=1; }

run list --json
[ "$rc" -eq 0 ] || { echo "B15: list --json: exit $rc"; fail=1; }
"$PY" -I - "$HW_SESSION/out" "$LIGHT" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert d[0]['name'] == sys.argv[2] and d[0]['mark'] == 'fav', d[0]
assert [e['mark'] for e in d[1:]] == ['', ''], d
PYEOF

# 3. fav X twice: second says `<X>: already so`
run fav "$LIGHT"
[ "$rc" -eq 0 ] || { echo "B15: fav twice: exit $rc"; fail=1; }
printf '%s: already so\n' "$LIGHT" | cmp -s - "$HW_SESSION/out" ||
	{ echo "B15: fav twice stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

# 4. unfav X: gone from marks, list returns to catalog order (light last)
run unfav "$LIGHT"
[ "$rc" -eq 0 ] || { echo "B15: unfav: exit $rc"; fail=1; }
printf 'unfav: %s\n' "$LIGHT" | cmp -s - "$HW_SESSION/out" ||
	{ echo "B15: unfav stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

run marks
[ "$rc" -eq 0 ] && [ ! -s "$HW_SESSION/out" ] ||
	{ echo "B15: marks after unfav not empty: '$(cat "$HW_SESSION/out")'"; fail=1; }

run list
[ "$(tail -n 1 "$HW_SESSION/out")" = "$LIGHT" ] ||
	{ echo "B15: list after unfav last line is '$(tail -n 1 "$HW_SESSION/out")'"; fail=1; }

# 5. unfav X twice: already so
run unfav "$LIGHT"
[ "$rc" -eq 0 ] || { echo "B15: unfav twice: exit $rc"; fail=1; }
printf '%s: already so\n' "$LIGHT" | cmp -s - "$HW_SESSION/out" ||
	{ echo "B15: unfav twice stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }
exit $fail
