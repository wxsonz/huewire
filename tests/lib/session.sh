# tests/lib/session.sh: sourced by test scripts. A temporary session
# (DESK-8), skips, and the gcs check. tests/lib/CONTRACT.md
hw_skip() {
	echo "skipped: $*"
	exit 77
}

hw_need_gcs() {
	[ -d "${HW_GCS:-}/gcs" ] || hw_skip "no gcs at '${HW_GCS:-}' (HW_GCS)"
}

# hw_session: HOME and every XDG_* in a new folder, removed on exit
hw_session() {
	HW_SESSION=$(mktemp -d "${TMPDIR:-/tmp}/hwtest.XXXXXX")
	trap 'rm -rf "$HW_SESSION"' EXIT
	export HOME=$HW_SESSION/home
	export XDG_CONFIG_HOME=$HW_SESSION/config
	export XDG_DATA_HOME=$HW_SESSION/data
	export XDG_STATE_HOME=$HW_SESSION/state
	export XDG_CACHE_HOME=$HW_SESSION/cache
	export XDG_RUNTIME_DIR=$HW_SESSION/runtime
	export XDG_DATA_DIRS=/usr/share
	export HUEWIRE_RECORD=$HW_SESSION/record
	unset DBUS_SESSION_BUS_ADDRESS
	mkdir -p "$HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_STATE_HOME" \
		"$XDG_CACHE_HOME"
	mkdir -m 0700 "$XDG_RUNTIME_DIR"
}
