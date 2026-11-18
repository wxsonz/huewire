#!/bin/bash
# B11: `list --json` is JSON, one entry per $HW_THEMES theme, dark ones first;
# plain `list` gives the same names in the same order. The colours are the
# scheme's (as `dump` gives); a theme that doesn't load is skipped, said on
# stderr, exit 0. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
[ -d "${HW_THEMES:-}" ] || hw_skip "no HW_THEMES"
hw_session	# XDG_DATA_DIRS=/usr/share
PY=${PYTHON3:-python3}
fail=0

"$HUEWIRE" list >"$HW_SESSION/plain" 2>"$HW_SESSION/err1"
rc1=$?
"$HUEWIRE" list --json >"$HW_SESSION/json" 2>"$HW_SESSION/err2"
rc2=$?
[ "$rc1" -eq 0 ] && [ "$rc2" -eq 0 ] || { echo "B11: list exits $rc1, list --json exits $rc2, want 0"; exit 1; }
[ ! -s "$HW_SESSION/err1" ] && [ ! -s "$HW_SESSION/err2" ] || { echo "B11: stderr is not empty"; fail=1; }
ls "$HW_THEMES" >/dev/null
want=$(find "$HW_THEMES" -mindepth 1 -maxdepth 1 -not -name '.*' | wc -l)

"$PY" -I - "$HW_SESSION/plain" "$HW_SESSION/json" "$want" "$HUEWIRE" <<'PYEOF' || fail=1
import json, re, subprocess, sys
plain, jpath, want, huewire = sys.argv[1:5]
names = open(plain, encoding='utf-8').read().split('\n')
assert names.pop() == '', 'plain list does not end in a newline'
raw = open(jpath, 'rb').read()
assert raw.endswith(b']\n'), 'JSON does not end in a newline'
data = json.loads(raw)
if len(data) != int(want) or len(names) != int(want):
    sys.exit(f'B11: {len(data)} JSON entries and {len(names)} names, want {want}')
if [e['name'] for e in data] != names:
    sys.exit('B11: the names or their order differ between list and list --json')
keys = ['name', 'dark', 'tint', 'bg', 'fg', 'palette', 'mark']
hexc = re.compile(r'^#[0-9a-f]{6}$')
for e in data:
    if list(e) != keys:
        sys.exit(f'B11: {e["name"]}: keys {list(e)}, want {keys}')
    if not isinstance(e['dark'], bool) or not hexc.match(e['bg']) or not hexc.match(e['fg']):
        sys.exit(f'B11: {e["name"]}: bad dark, bg or fg')
    if len(e['palette']) != 16 or not all(hexc.match(c) for c in e['palette']):
        sys.exit(f'B11: {e["name"]}: palette is not 16 colours')
# dark ones first, then light ones
dark = [e['dark'] for e in data]
if dark != sorted(dark, reverse=True):
    sys.exit('B11: a light theme comes before a dark one')
if not any(dark) or all(dark):
    sys.exit('B11: not both dark and light themes')
# the colours are the scheme's: a sample against dump
for e in data[::97]:
    s = json.loads(subprocess.run([huewire, 'dump', e['name']], capture_output=True,
                                  check=True).stdout)['single']
    if (s['bg'], s['fg'], s['ansi'], s['is_dark']) != (e['bg'], e['fg'], e['palette'], e['dark']):
        sys.exit(f'B11: {e["name"]}: colours differ from dump')
PYEOF

# a theme that doesn't load (over 1 MiB) is skipped: stderr says so, exit 0;
# a name needing escapes comes out as valid JSON
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
printf 'background = #101010\nforeground = #e0e0e0\n' >"$THEMES/hw-b11-ok"
printf 'background = #f4f4f0\nforeground = #202020\n' >"$THEMES/hw b11 \"é\" light"
head -c 2097152 /dev/zero | tr '\0' 'x' >"$THEMES/hw-b11-big"
"$HUEWIRE" list >"$HW_SESSION/out" 2>"$HW_SESSION/err"
[ $? -eq 0 ] || { echo "B11: list with a bad theme: exit $?, want 0"; fail=1; }
printf 'hw-b11-ok\nhw b11 "é" light\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B11: list with a bad theme: stdout is '$(cat "$HW_SESSION/out")'"; fail=1; }
[ "$(cat "$HW_SESSION/err")" = "huewire: skipped 1 themes" ] ||
	{ echo "B11: list with a bad theme: stderr is '$(cat "$HW_SESSION/err")'"; fail=1; }
"$HUEWIRE" list --json 2>/dev/null | "$PY" -I -c '
import json, sys
d = json.load(sys.stdin)
assert [e["name"] for e in d] == ["hw-b11-ok", "hw b11 \"é\" light"], d
' || { echo "B11: list --json with a bad theme and an escaped name is wrong"; fail=1; }

# usage
for args in "list --bogus" "list x"; do
	# shellcheck disable=SC2086
	"$HUEWIRE" $args >"$HW_SESSION/out" 2>/dev/null
	[ $? -eq 2 ] || { echo "B11: huewire $args: exit $?, want 2"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B11: huewire $args: stdout not empty"; fail=1; }
done
exit $fail
