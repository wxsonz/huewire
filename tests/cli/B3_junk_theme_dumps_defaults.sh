#!/bin/bash
# B3: a theme file of `cell-foreground` junk still dumps, exit 0: every colour is
# gcs's default (gcs's scheme of the same file). cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_need_gcs
hw_session
PY=${PYTHON3:-python3}
# the test's own theme, found the way Ghostty and gcs find them: XDG_DATA_DIRS
export XDG_DATA_DIRS=$HW_SESSION/share:/usr/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
fail=0

cat >"$THEMES/hw-junk" <<'THEME'
background = cell-foreground
foreground = cell-background
cursor-color = cell-foreground
cursor-text = cell-background
selection-background = cell-foreground
selection-foreground = cell-background
palette = 0=cell-foreground
palette = 4=cell-background
THEME

# gcs's answer for the file by its path; its name and source then are the path
"$PY" -I "$HW_TESTLIB/gcs_ref.py" scheme "$THEMES/hw-junk" blue >"$HW_SESSION/want" ||
	{ echo "B3: gcs_ref.py failed"; exit 1; }

for accent in "" blue magenta; do
	if [ -n "$accent" ]; then
		"$HUEWIRE" dump hw-junk --accent "$accent" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	else
		"$HUEWIRE" dump hw-junk >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	fi
	rc=$?
	what="dump hw-junk ${accent:+--accent $accent}"
	[ "$rc" -eq 0 ] || { echo "B3: $what: exit $rc, want 0; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; continue; }
	if [ "$accent" = magenta ]; then
		"$PY" -I "$HW_TESTLIB/gcs_ref.py" scheme "$THEMES/hw-junk" magenta >"$HW_SESSION/want"
	fi
	# the same JSON but for theme_name (the name) and source (the file), and a newline
	"$PY" -I - "$HW_SESSION/want" "$HW_SESSION/out" "$THEMES/hw-junk" <<'PYEOF' || fail=1
import json, sys
want_path, got_path, theme_path = sys.argv[1:]
want = json.loads(open(want_path).read())
want["single"]["theme_name"] = "hw-junk"
want["single"]["source"] = theme_path
want = json.dumps(want, sort_keys=True) + "\n"
got = open(got_path).read()
if got != want:
    print("B3: junk theme: got  " + got[:400])
    print("B3: junk theme: want " + want[:400])
    sys.exit(1)
PYEOF
done
exit $fail
