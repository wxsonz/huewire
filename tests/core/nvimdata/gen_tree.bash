# tests/core/nvimdata/gen_tree.bash: sourced by the gen.py tests (B2, B4).
# A copy of what gen.py reads, laid out as in the repo, in a temporary
# folder, and gen.py run there. core/nvimdata/CONTRACT.md

NT_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)

# nt_tree <dir>: core/nvimdata/'s files (but tables.c), core/nvimdata/gen/gen.py,
# core/types.h and data/nvim/*.json copied into <dir>; fails when gen.py is not there
nt_tree() {
	local d=$1 f
	if [ ! -f "$NT_ROOT/core/nvimdata/gen/gen.py" ]; then
		echo "FAIL: core/nvimdata/gen/gen.py is missing (not built)"
		exit 1
	fi
	mkdir -p "$d/core/nvimdata/gen" "$d/data/nvim"
	for f in "$NT_ROOT"/core/nvimdata/*; do
		[ -f "$f" ] && [ "${f##*/}" != tables.c ] && cp "$f" "$d/core/nvimdata/"
	done
	cp "$NT_ROOT/core/nvimdata/gen/gen.py" "$d/core/nvimdata/gen/"
	cp "$NT_ROOT/core/types.h" "$d/core/"
	cp "$NT_ROOT"/data/nvim/*.json "$d/data/nvim/"
}

# nt_gen <dir>: runs <dir>'s gen.py from <dir>, its output in <dir>.out;
# returns gen.py's status
nt_gen() {
	(cd "$1" && "${PYTHON3:-python3}" -E -s -B core/nvimdata/gen/gen.py) \
		>"$1.out" 2>&1
}

# nt_snapshot <dir>: every file under <dir> with its sha256, sorted
nt_snapshot() {
	(cd "$1" && find . -type f -print0 | sort -z | xargs -0 sha256sum)
}
