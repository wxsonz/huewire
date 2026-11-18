#!/bin/bash
# B16: `hide X`: `list` leaves X out, `list --all` has it with `"mark":"hidden"`
# in `--json`; `unhide X` brings it back. cli/marks/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b16-a"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-b16-b"
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw-b16-c"
PY=${PYTHON3:-python3}
fail=0

run() {
	"$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
}

# 1. hide hw-b16-b: marks shows hidden, list omits it, list --all keeps it
run hide hw-b16-b
[ "$rc" -eq 0 ] || { echo "B16: hide: exit $rc, stderr: $(cat "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/err" ] || { echo "B16: hide stderr: $(cat "$HW_SESSION/err")"; fail=1; }
printf 'hide: hw-b16-b\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B16: hide stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

run marks
printf 'hidden hw-b16-b\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B16: marks after hide: '$(cat "$HW_SESSION/out")'"; fail=1; }

run list
[ "$rc" -eq 0 ] || { echo "B16: list: exit $rc"; fail=1; }
! grep -qx 'hw-b16-b' "$HW_SESSION/out" || { echo "B16: hidden theme still in list"; fail=1; }
[ "$(wc -l <"$HW_SESSION/out")" -eq 2 ] || { echo "B16: list line count is not 2"; fail=1; }

run list --all
[ "$rc" -eq 0 ] || { echo "B16: list --all: exit $rc"; fail=1; }
grep -qx 'hw-b16-b' "$HW_SESSION/out" || { echo "B16: hidden theme missing from list --all"; fail=1; }
[ "$(wc -l <"$HW_SESSION/out")" -eq 3 ] || { echo "B16: list --all line count is not 3"; fail=1; }

for args in "--all --json" "--json --all"; do
	# shellcheck disable=SC2086
	run list $args
	[ "$rc" -eq 0 ] || { echo "B16: list $args: exit $rc"; fail=1; }
	"$PY" -I - "$HW_SESSION/out" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert len(d) == 3, d
keys = ['name', 'dark', 'tint', 'bg', 'fg', 'palette', 'mark']
for e in d:
    assert list(e) == keys, list(e)
by_name = {e['name']: e for e in d}
assert by_name['hw-b16-b']['mark'] == 'hidden', by_name['hw-b16-b']
assert by_name['hw-b16-a']['mark'] == '' and by_name['hw-b16-c']['mark'] == '', by_name
PYEOF
done

# 2. hide twice: already so
run hide hw-b16-b
[ "$rc" -eq 0 ] || { echo "B16: hide twice: exit $rc"; fail=1; }
printf 'hw-b16-b: already so\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B16: hide twice stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

# 3. unhide brings it back
run unhide hw-b16-b
[ "$rc" -eq 0 ] || { echo "B16: unhide: exit $rc"; fail=1; }
printf 'unhide: hw-b16-b\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B16: unhide stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

run list
grep -qx 'hw-b16-b' "$HW_SESSION/out" || { echo "B16: unhidden theme missing from list"; fail=1; }

run unhide hw-b16-b
printf 'hw-b16-b: already so\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B16: unhide twice stdout: '$(cat "$HW_SESSION/out")'"; fail=1; }

# 4. fav of hidden unhides it; hide of fav removes fav
"$HUEWIRE" hide hw-b16-a >/dev/null
"$HUEWIRE" fav hw-b16-a >/dev/null
run marks --json
"$PY" -I - "$HW_SESSION/out" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert d == {'fav': ['hw-b16-a'], 'recent': [], 'hidden': []}, d
PYEOF
"$HUEWIRE" hide hw-b16-a >/dev/null
run marks --json
"$PY" -I - "$HW_SESSION/out" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert d == {'fav': [], 'recent': [], 'hidden': ['hw-b16-a']}, d
PYEOF
exit $fail
