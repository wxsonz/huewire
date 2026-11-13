"""tests/lib/gcs_ref.py: gcs's answers, for tests to compare with.

Run with `python3 -I`. Modes (tests/lib/CONTRACT.md):
  colour               lines "<fn> <args...>" on stdin, one answer line each
  parse <file>         extract.parse_lines of the file, sorted JSON
  raw <theme>          extract(theme_override=theme)["single"], sorted JSON
  scheme <theme> <accent>
                       json.dumps({"single": build(raw, accent)}, sort_keys=True)
  schemes <accent>     that, for every theme in $HW_THEMES, into
                       $HW_REF/scheme/<accent>/<theme>.json

Environment: HW_GCS (gcs checkout, default ~/_dot/ghostty_colour_sync),
HW_REF (where `schemes` writes), HW_THEMES (default
/usr/share/ghostty/themes).

Only gcs's pure functions are called. Nothing is written outside the
temporary session and $HW_REF.
"""
import atexit
import json
import os
import re
import shutil
import struct
import sys
import tempfile
from pathlib import Path

EXIT_SKIP = 77
EXIT_USAGE = 2
DEFAULT_GCS = "~/_dot/ghostty_colour_sync"
DEFAULT_THEMES = "/usr/share/ghostty/themes"


def usage():
    print(__doc__, file=sys.stderr)
    sys.exit(EXIT_USAGE)


def hw_session(accent):
    """B2: a session like tests/lib/session.sh's, made before gcs is imported."""
    root = Path(tempfile.mkdtemp(prefix="hwtest.", dir=os.environ.get("TMPDIR") or "/tmp"))
    atexit.register(shutil.rmtree, root, ignore_errors=True)
    os.environ["HOME"] = str(root / "home")
    os.environ["XDG_CONFIG_HOME"] = str(root / "config")
    os.environ["XDG_DATA_HOME"] = str(root / "data")
    os.environ["XDG_STATE_HOME"] = str(root / "state")
    os.environ["XDG_CACHE_HOME"] = str(root / "cache")
    os.environ["XDG_RUNTIME_DIR"] = str(root / "runtime")
    os.environ["XDG_DATA_DIRS"] = "/usr/share"
    os.environ["HUEWIRE_RECORD"] = str(root / "record")
    os.environ.pop("DBUS_SESSION_BUS_ADDRESS", None)
    for name in ("HOME", "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME"):
        Path(os.environ[name]).mkdir(parents=True)
    Path(os.environ["XDG_RUNTIME_DIR"]).mkdir(mode=0o700)
    cfg = Path(os.environ["XDG_CONFIG_HOME"]) / "ghostty_colour_sync"
    cfg.mkdir()
    (cfg / "config.toml").write_text(f'accent = "{accent}"\n')


def import_gcs(gcs_dir):
    """Import the parts of gcs that are pure: colour, scheme, extract."""
    sys.dont_write_bytecode = True  # B5: no __pycache__ in the gcs checkout
    sys.path.insert(0, gcs_dir)
    from gcs import colour, extract, scheme
    return colour, extract, scheme


def as_json(obj):
    return json.dumps(obj, sort_keys=True)


def scheme_json(extract, scheme, theme, accent):
    """gcs's build_schemes (__main__.py) for one theme, as the contract's JSON."""
    raw = extract.extract(theme)
    return as_json({side: scheme.build(r, accent=accent) for side, r in raw.items()})


# ---- colour mode ----

def float_arg(tok):
    """A float is 16 IEEE-754 hex digits, or anything float() reads."""
    if re.fullmatch(r"[0-9a-fA-F]{16}", tok):
        return struct.unpack(">d", bytes.fromhex(tok))[0]
    return float(tok)


def show(v):
    if v is None:
        return "none"
    if isinstance(v, float):
        return struct.pack(">d", v).hex()
    if isinstance(v, tuple):
        return " ".join(show(x) for x in v)
    return str(v)


def colour_mode(colour, extract):
    # fn -> (what each argument is: "c" colour string, "f" float), function
    c, f = "c", "f"
    funcs = {
        "hex_to_rgb": ([c], colour.hex_to_rgb),
        "rgb_to_hex": ([f, f, f], lambda r, g, b: colour.rgb_to_hex((r, g, b))),
        "_lin": ([f], colour._lin),
        "_gam": ([f], colour._gam),
        "to_oklab": ([c], colour.to_oklab),
        "from_oklab": ([f, f, f], colour.from_oklab),
        "to_oklch": ([c], colour.to_oklch),
        "from_oklch": ([f, f, f], colour.from_oklch),
        "mix": ([c, c, f], colour.mix),
        "distance": ([c, c], colour.distance),
        "lightness": ([c], colour.lightness),
        "luminance": ([c], colour.luminance),
        "contrast": ([c, c], colour.contrast),
        "ensure_contrast": ([c, c, f], colour.ensure_contrast),
    }
    for line in sys.stdin:
        line = line.rstrip("\n")
        fn, _, rest = line.partition(" ")
        try:
            if fn == "norm":
                # the whole rest of the line is the one argument, spaces and all
                print(show(extract._norm(rest)))
                continue
            kinds, func = funcs[fn]
            toks = rest.split()
            if len(toks) != len(kinds):
                raise TypeError(f"{fn} takes {len(kinds)} arguments")
            args = [float_arg(t) if k == f else t for k, t in zip(kinds, toks)]
            print(show(func(*args)))
        except Exception as e:
            print(f"error {type(e).__name__}")


# ---- schemes mode ----

def schemes_mode(extract, scheme, accent):
    if accent not in scheme.ACCENTS:
        print(f"gcs_ref: accent '{accent}' is not one of {' '.join(scheme.ACCENTS)}", file=sys.stderr)
        sys.exit(EXIT_USAGE)
    ref = os.environ.get("HW_REF")
    if not ref:
        print("gcs_ref: HW_REF is not set", file=sys.stderr)
        sys.exit(EXIT_USAGE)
    themes_dir = Path(os.environ.get("HW_THEMES") or DEFAULT_THEMES)
    out_dir = Path(ref) / "scheme" / accent
    out_dir.mkdir(parents=True, exist_ok=True)

    for path in sorted(p for p in themes_dir.iterdir() if p.is_file()):
        dest = out_dir / f"{path.name}.json"
        if dest.exists():
            continue
        text = scheme_json(extract, scheme, path.name, accent)
        # gcs looks themes up through XDG_DATA_DIRS: it must find this very file
        if f'"source": {json.dumps(str(path))}' not in text:
            print(f"gcs_ref: gcs read '{path.name}' from elsewhere than {themes_dir}", file=sys.stderr)
            sys.exit(1)
        # a temporary file, then a rename: a test running at once never sees half a file
        fd, tmp = tempfile.mkstemp(prefix=".", suffix=".tmp", dir=out_dir)
        try:
            with os.fdopen(fd, "w") as fh:
                fh.write(text + "\n")
            os.chmod(tmp, 0o644)
            os.replace(tmp, dest)
        except BaseException:
            os.unlink(tmp)
            raise
    print(out_dir)


def main(argv):
    if not argv:
        usage()
    mode, args = argv[0], argv[1:]
    arity = {"colour": 0, "parse": 1, "raw": 1, "scheme": 2, "schemes": 1}
    if mode not in arity or len(args) != arity[mode]:
        usage()

    # B3
    gcs_dir = os.path.expanduser(os.environ.get("HW_GCS") or DEFAULT_GCS)
    if not os.path.isdir(os.path.join(gcs_dir, "gcs")):
        print(f"skipped: no gcs at '{gcs_dir}' (HW_GCS)")
        sys.exit(EXIT_SKIP)

    accent = args[1] if mode == "scheme" else args[0] if mode == "schemes" else "blue"
    hw_session(accent)
    colour, extract, scheme = import_gcs(gcs_dir)

    if mode == "colour":
        colour_mode(colour, extract)
    elif mode == "parse":
        text = Path(args[0]).read_text(errors="replace")
        print(as_json(extract.parse_lines(text)))
    elif mode == "raw":
        print(as_json(extract.extract(theme_override=args[0])["single"]))
    elif mode == "scheme":
        print(scheme_json(extract, scheme, args[0], args[1]))
    else:
        schemes_mode(extract, scheme, args[0])


if __name__ == "__main__":
    main(sys.argv[1:])
