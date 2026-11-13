#!/bin/bash
# B2: `huewire dump <theme> --accent A` prints gcs's scheme JSON and a newline, exit 0,
# for every theme in $HW_THEMES and all six accents. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_need_gcs
hw_session	# XDG_DATA_DIRS=/usr/share, empty config and data homes
PY=${PYTHON3:-python3}
ACCENTS="red green yellow blue magenta cyan"

# gcs's answers, made at once for the six accents (tests/lib B4)
pids=""
for a in $ACCENTS; do
	"$PY" -I "$HW_TESTLIB/gcs_ref.py" schemes "$a" >"$HW_SESSION/ref.$a" &
	pids="$pids $!"
done
for p in $pids; do
	wait "$p" || { echo "B2: gcs_ref.py schemes failed"; exit 1; }
done

# one accent per process, at once; each writes its failures to a file
check_accent() {
	a=$1
	ref=$(cat "$HW_SESSION/ref.$a")
	n=0 bad=0
	for want in "$ref"/*.json; do
		theme=$(basename "$want" .json)
		n=$((n + 1))
		"$HUEWIRE" dump "$theme" --accent "$a" >"$HW_SESSION/out.$a" 2>"$HW_SESSION/err.$a"
		rc=$?
		if [ "$rc" -ne 0 ] || ! cmp -s "$want" "$HW_SESSION/out.$a"; then
			bad=$((bad + 1))
			if [ "$bad" -le 3 ]; then
				echo "B2: dump '$theme' --accent $a: exit $rc, want 0; stderr: $(head -c 200 "$HW_SESSION/err.$a")"
				[ "$rc" -ne 0 ] || diff <(tr ',' '\n' <"$want") <(tr ',' '\n' <"$HW_SESSION/out.$a") | head -6
			fi
		fi
	done
	[ "$n" -gt 0 ] || { echo "B2: no themes for $a in $ref"; bad=1; }
	echo "B2: accent $a: $bad of $n themes wrong"
	[ "$bad" -eq 0 ]
}

pids=""
for a in $ACCENTS; do
	check_accent "$a" >"$HW_SESSION/log.$a" 2>&1 &
	pids="$pids $!"
done
fail=0
for p in $pids; do
	wait "$p" || fail=1
done
for a in $ACCENTS; do
	cat "$HW_SESSION/log.$a"
done

# the default accent is blue (gcs's default)
theme=$(basename "$(ls "$(cat "$HW_SESSION/ref.blue")"/*.json | head -1)" .json)
"$HUEWIRE" dump "$theme" >"$HW_SESSION/out.default" 2>/dev/null
cmp -s "$(cat "$HW_SESSION/ref.blue")/$theme.json" "$HW_SESSION/out.default" ||
	{ echo "B2: dump '$theme' without --accent is not the blue scheme"; fail=1; }
exit $fail
