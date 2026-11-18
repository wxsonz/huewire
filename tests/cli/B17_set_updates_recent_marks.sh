#!/bin/bash
# B17: `set X` then `set Y`: `marks --json` recent starts Y, X; `list` orders
# them recent-first with `"mark":"recent"`, and `fav` takes precedence over
# `recent`. cli/marks/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES" "$XDG_CONFIG_HOME/huewire"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b17-x"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-b17-y"
printf 'background = #1c2428\nforeground = #d8e0e8\npalette = 4=#4080c0\n' >"$THEMES/hw-b17-z"
printf 'targets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
PY=${PYTHON3:-python3}
fail=0

"$HUEWIRE" set hw-b17-x >/dev/null 2>"$HW_SESSION/err" || { echo "B17: set X failed"; exit 1; }
"$HUEWIRE" set hw-b17-y >/dev/null 2>"$HW_SESSION/err" || { echo "B17: set Y failed"; exit 1; }

"$HUEWIRE" marks --json >"$HW_SESSION/out" 2>"$HW_SESSION/err"
[ $? -eq 0 ] || { echo "B17: marks --json failed"; fail=1; }
"$PY" -I - "$HW_SESSION/out" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert d['recent'][:2] == ['hw-b17-y', 'hw-b17-x'], d
assert d['fav'] == [] and d['hidden'] == [], d
PYEOF

"$HUEWIRE" marks >"$HW_SESSION/out" 2>"$HW_SESSION/err"
printf 'recent hw-b17-y\nrecent hw-b17-x\n' | cmp -s - "$HW_SESSION/out" ||
	{ echo "B17: marks plain: '$(cat "$HW_SESSION/out")'"; fail=1; }

"$HUEWIRE" list --json >"$HW_SESSION/out" 2>"$HW_SESSION/err"
"$PY" -I - "$HW_SESSION/out" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert [(e['name'], e['mark']) for e in d] == [
    ('hw-b17-y', 'recent'),
    ('hw-b17-x', 'recent'),
    ('hw-b17-z', ''),
], d
PYEOF

# fav wins over recent
"$HUEWIRE" fav hw-b17-x >/dev/null
"$HUEWIRE" list --json >"$HW_SESSION/out" 2>"$HW_SESSION/err"
"$PY" -I - "$HW_SESSION/out" <<'PYEOF' || fail=1
import json, sys
d = json.load(open(sys.argv[1], encoding='utf-8'))
assert [(e['name'], e['mark']) for e in d] == [
    ('hw-b17-x', 'fav'),
    ('hw-b17-y', 'recent'),
    ('hw-b17-z', ''),
], d
PYEOF
exit $fail
