"""tests/lib/gcs_ref.py: gcs's answers, for tests to compare with.

Run with `python3 -I`. Modes (tests/lib/CONTRACT.md):
  colour               lines "<fn> <args...>" on stdin, one answer line each
  parse <file>         extract.parse_lines of the file, sorted JSON
  raw <theme>          extract(theme_override=theme)["single"], sorted JSON
  scheme <theme> <accent>
                       json.dumps({"single": build(raw, accent)}, sort_keys=True)
  cache <theme> <accent>
                       gcs's <cache>/ghostty_colour_sync/scheme.json for it:
                       json.dumps({"digest": d, "schemes": s}, indent=1), then
                       one newline the file doesn't have; <theme> may be
                       gcs's "light:A,dark:B"
  schemes <accent>     that, for every theme in $HW_THEMES, into
                       $HW_REF/scheme/<accent>/<theme>.json
  render <target> <accent> <home> <outdir> <theme>
                       gcs's <target>.render(schemes) with HOME=<home> (never
                       made here; <home> may exist), each file written to
                       <outdir>/<its path relative to home> (a file in a
                       session XDG folder: as under <home>/.config,
                       .local/share or .cache); <theme> may be
                       gcs's "light:A,dark:B"
  renders <target> <accent> <home>
                       that, for every theme in $HW_THEMES, into
                       $HW_REF/render/<target>/<accent>/<theme>/ (for nvim,
                       $HW_REF/render/nvim/tier1-{0,1}/<accent>/<theme>/); for
                       the targets that read the config (claude, hermes) in
                       $HW_REF/render/<target>/<config key>/<accent>/<theme>/,
                       the key being 16 hex of the sha256 of HW_GCS_CONFIG's
                       bytes (of no bytes when it is not set)

  spicetify-js <accent> <theme>
                       gcs's spicetify.live_js(kde.pick(schemes, cfg)) and a
                       newline: the DevTools expression; <theme> as render's
  spicetify-js-all <accent>
                       that, for every theme in $HW_THEMES (no config), into
                       $HW_REF/spicetify-js/<accent>/<theme>, each file the
                       text `spicetify-js` prints; prints that folder
  kde-wallpaper-js <accent> <theme>
                       gcs's kde.WALLPAPER_JS for the picked side's bg, as
                       kde.wallpaper fills it in, and a newline
  strip-shadow <file>  gcs's kde.strip_shadow of the file's bytes, on stdout

Environment: HW_GCS (gcs checkout, default ~/_dot/ghostty_colour_sync),
HW_REF (where `schemes` and `renders` write), HW_THEMES (default
/usr/share/ghostty/themes), HW_GCS_CONFIG (`render`, and `renders` of claude
and hermes: a file that is gcs's config.toml in the session, instead of the
accent-only one; for the targets that read the config), HW_GCS_TIER1 (nvim only: 0 or 1, default 1),
HW_GCS_HERMES_HOME (sets HERMES_HOME in the session when non-empty),
HW_GCS_KDE_ACTIVE (kde only: the active scheme gcs's render is given,
default "", so it renders GhosttyA; "GhosttyA" makes it render GhosttyB).

Only gcs's pure functions are called. Nothing is written outside the
temporary session and $HW_REF.
"""
import atexit
import hashlib
import importlib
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

# The pure targets `render` and `renders` know: gcs/targets/<name>.py, whose
# render(schemes) returns {path: text}. A new target is one more name here.
TARGETS = (
    "tmux",
    "mako",
    "fuzzel",
    "yazi",
    "claude",
    "nvim",
    "hermes",
    "spicetify",
    "kde",
)

# The targets above that read gcs's config.toml, so `renders` keys their cache
# by the config's bytes too.
CONFIG_TARGETS = (
    "claude",
    "hermes",
)


def usage():
    print(__doc__, file=sys.stderr)
    sys.exit(EXIT_USAGE)


def hw_session(accent, home=None, config=None):
    """B2: a session like tests/lib/session.sh's, made before gcs is imported.

    With `home`, HOME is that path instead (never made): gcs computes the
    paths it renders at import, from HOME. With `config`, that file's bytes
    are the session's config.toml instead of the accent-only one."""
    root = Path(tempfile.mkdtemp(prefix="hwtest.", dir=os.environ.get("TMPDIR") or "/tmp"))
    atexit.register(shutil.rmtree, root, ignore_errors=True)
    os.environ["HOME"] = home or str(root / "home")
    os.environ["XDG_CONFIG_HOME"] = str(root / "config")
    os.environ["XDG_DATA_HOME"] = str(root / "data")
    os.environ["XDG_STATE_HOME"] = str(root / "state")
    os.environ["XDG_CACHE_HOME"] = str(root / "cache")
    os.environ["XDG_RUNTIME_DIR"] = str(root / "runtime")
    os.environ["XDG_DATA_DIRS"] = "/usr/share"
    os.environ["HUEWIRE_RECORD"] = str(root / "record")
    os.environ.pop("DBUS_SESSION_BUS_ADDRESS", None)
    hermes_home = os.environ.get("HW_GCS_HERMES_HOME")
    if hermes_home:
        os.environ["HERMES_HOME"] = hermes_home
    else:
        os.environ.pop("HERMES_HOME", None)
    for name in ("XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME"):
        Path(os.environ[name]).mkdir(parents=True)
    if home is None:
        Path(os.environ["HOME"]).mkdir(parents=True)
    Path(os.environ["XDG_RUNTIME_DIR"]).mkdir(mode=0o700)
    cfg = Path(os.environ["XDG_CONFIG_HOME"]) / "ghostty_colour_sync"
    cfg.mkdir()
    if config is None:
        (cfg / "config.toml").write_text(f'accent = "{accent}"\n')
    else:
        (cfg / "config.toml").write_bytes(Path(config).read_bytes())


def import_gcs(gcs_dir):
    """Import the parts of gcs that are pure: colour, scheme, extract."""
    sys.dont_write_bytecode = True  # B5: no __pycache__ in the gcs checkout
    sys.path.insert(0, gcs_dir)
    from gcs import colour, extract, scheme
    return colour, extract, scheme


def as_json(obj):
    return json.dumps(obj, sort_keys=True)


def build_schemes(extract, scheme, theme, accent):
    """gcs's build_schemes (__main__.py) for one theme: {side: scheme}."""
    raw = extract.extract(theme)
    return {side: scheme.build(r, accent=accent) for side, r in raw.items()}


def scheme_json(extract, scheme, theme, accent):
    return as_json(build_schemes(extract, scheme, theme, accent))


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

def check_accent(scheme, accent):
    if accent not in scheme.ACCENTS:
        print(f"gcs_ref: accent '{accent}' is not one of {' '.join(scheme.ACCENTS)}", file=sys.stderr)
        sys.exit(EXIT_USAGE)


def ref_dir():
    ref = os.environ.get("HW_REF")
    if not ref:
        print("gcs_ref: HW_REF is not set", file=sys.stderr)
        sys.exit(EXIT_USAGE)
    return Path(ref)


def themes_path():
    return Path(os.environ.get("HW_THEMES") or DEFAULT_THEMES)


def schemes_mode(extract, scheme, accent):
    check_accent(scheme, accent)
    ref = ref_dir()
    themes_dir = themes_path()
    out_dir = ref / "scheme" / accent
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


# ---- render and renders modes ----

def parse_tier1():
    raw = os.environ.get("HW_GCS_TIER1", "1")
    if raw not in ("0", "1"):
        print(f"gcs_ref: HW_GCS_TIER1 '{raw}' must be 0 or 1", file=sys.stderr)
        sys.exit(EXIT_USAGE)
    return raw == "1"


def target_render(target, scheme, use_tier1):
    """The render(schemes) callable of gcs/targets/<target>.py (imported after HOME is set)."""
    fn = importlib.import_module(f"gcs.targets.{target}").render
    if target == "nvim":
        return lambda schemes: fn(schemes, scheme.digest(schemes), use_tier1)
    if target == "hermes":
        load_config = importlib.import_module("gcs.util").load_config
        return lambda schemes: fn(schemes, load_config())
    if target == "kde":
        load_config = importlib.import_module("gcs.util").load_config
        active = os.environ.get("HW_GCS_KDE_ACTIVE", "")
        return lambda schemes: fn(schemes, load_config(), active=active)
    return fn


# The session's XDG folders aren't under home; a file gcs renders in one is
# written where that folder would be under a home with the XDG defaults.
XDG_AS_HOME = (
    ("XDG_CONFIG_HOME", ".config"),
    ("XDG_DATA_HOME", ".local/share"),
    ("XDG_CACHE_HOME", ".cache"),
)


def home_relative(path, home):
    """path relative to home, or to the session XDG folder it is under, as
    that folder's default under home; None when it is under neither."""
    path = Path(path)
    for name, under_home in XDG_AS_HOME:
        try:
            return Path(under_home) / path.relative_to(os.environ[name])
        except ValueError:
            pass
    try:
        return path.relative_to(home)
    except ValueError:
        return None


def rendered_files(render, schemes, home):
    """{path relative to home: text}: what gcs would write, without writing it."""
    files = {}
    for path, text in render(schemes).items():
        rel = home_relative(path, home)
        if rel is None:
            print(f"gcs_ref: gcs renders '{path}', which is not under home '{home}'", file=sys.stderr)
            sys.exit(1)
        files[rel] = text
    return files


def write_files(files, out_dir):
    for rel, text in files.items():
        dest = out_dir / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        # exactly gcs's text (no newline translation), or its bytes (kde's svgz)
        dest.write_bytes(text if isinstance(text, bytes) else text.encode())


def render_mode(extract, scheme, target, accent, home, out_dir, theme, use_tier1):
    check_accent(scheme, accent)
    schemes = build_schemes(extract, scheme, theme, accent)
    render = target_render(target, scheme, use_tier1)
    write_files(rendered_files(render, schemes, home), Path(out_dir))


def config_key(config):
    """16 hex of the sha256 of the config's bytes (of no bytes: no config)."""
    data = Path(config).read_bytes() if config else b""
    return hashlib.sha256(data).hexdigest()[:16]


def renders_mode(extract, scheme, target, accent, home, use_tier1, config=None):
    check_accent(scheme, accent)
    render = target_render(target, scheme, use_tier1)
    themes_dir = themes_path()
    if target == "nvim":
        accent_dir = ref_dir() / "render" / target / f"tier1-{int(use_tier1)}" / accent
    elif target in CONFIG_TARGETS:
        accent_dir = ref_dir() / "render" / target / config_key(config) / accent
    else:
        accent_dir = ref_dir() / "render" / target / accent
    accent_dir.mkdir(parents=True, exist_ok=True)

    # What gcs renders can hold <home> (tmux's pair files source-file each
    # other by full path), but the folder names don't say which home. Keep it
    # beside them, and refuse another one rather than hand back stale files.
    home_file = accent_dir / ".home"
    if not home_file.exists():
        fd, tmp = tempfile.mkstemp(prefix=".", suffix=".tmp", dir=accent_dir)
        with os.fdopen(fd, "w") as fh:
            fh.write(home + "\n")
        os.chmod(tmp, 0o644)
        os.replace(tmp, home_file)
    cached_home = home_file.read_text().rstrip("\n")
    if cached_home != home:
        print(f"gcs_ref: {accent_dir} was rendered for home '{cached_home}', not '{home}'; "
              "remove it to render again", file=sys.stderr)
        sys.exit(1)

    for path in sorted(p for p in themes_dir.iterdir() if p.is_file()):
        dest = accent_dir / path.name
        if dest.is_dir():
            continue
        schemes = build_schemes(extract, scheme, path.name, accent)
        # gcs looks themes up through XDG_DATA_DIRS: it must find this very file
        if f'"source": {json.dumps(str(path))}' not in as_json(schemes):
            print(f"gcs_ref: gcs read '{path.name}' from elsewhere than {themes_dir}", file=sys.stderr)
            sys.exit(1)
        # a temporary folder, then a rename: a test running at once never sees half a render
        tmp = Path(tempfile.mkdtemp(prefix=".", suffix=".tmp", dir=accent_dir))
        try:
            write_files(rendered_files(render, schemes, home), tmp)
            os.chmod(tmp, 0o755)
            os.rename(tmp, dest)
        except OSError:
            shutil.rmtree(tmp, ignore_errors=True)
            if not dest.is_dir():  # another run made it first: its folder is as good
                raise
        except BaseException:
            shutil.rmtree(tmp, ignore_errors=True)
            raise
    print(accent_dir)


def spicetify_js_mode(extract, scheme, accent, theme):
    check_accent(scheme, accent)
    schemes = build_schemes(extract, scheme, theme, accent)
    spicetify = importlib.import_module("gcs.targets.spicetify")
    kde = importlib.import_module("gcs.targets.kde")
    load_config = importlib.import_module("gcs.util").load_config
    print(spicetify.live_js(kde.pick(schemes, load_config())))


def spicetify_js_all_mode(extract, scheme, accent):
    check_accent(scheme, accent)
    spicetify = importlib.import_module("gcs.targets.spicetify")
    kde = importlib.import_module("gcs.targets.kde")
    load_config = importlib.import_module("gcs.util").load_config
    themes_dir = themes_path()
    out_dir = ref_dir() / "spicetify-js" / accent
    out_dir.mkdir(parents=True, exist_ok=True)

    for path in sorted(p for p in themes_dir.iterdir() if p.is_file()):
        dest = out_dir / path.name
        if dest.exists():
            continue
        schemes = build_schemes(extract, scheme, path.name, accent)
        # gcs looks themes up through XDG_DATA_DIRS: it must find this very file
        if f'"source": {json.dumps(str(path))}' not in as_json(schemes):
            print(f"gcs_ref: gcs read '{path.name}' from elsewhere than {themes_dir}", file=sys.stderr)
            sys.exit(1)
        text = spicetify.live_js(kde.pick(schemes, load_config())) + "\n"
        # a temporary file, then a rename: a test running at once never sees half a file
        fd, tmp = tempfile.mkstemp(prefix=".", suffix=".tmp", dir=out_dir)
        try:
            with os.fdopen(fd, "w") as fh:
                fh.write(text)
            os.chmod(tmp, 0o644)
            os.replace(tmp, dest)
        except BaseException:
            os.unlink(tmp)
            raise
    print(out_dir)


def kde_wallpaper_js_mode(extract, scheme, accent, theme):
    check_accent(scheme, accent)
    schemes = build_schemes(extract, scheme, theme, accent)
    kde = importlib.import_module("gcs.targets.kde")
    load_config = importlib.import_module("gcs.util").load_config
    rgb = kde._rgb(kde.pick(schemes, load_config())["bg"])
    print(kde.WALLPAPER_JS % (rgb, rgb))


def strip_shadow_mode(path):
    kde = importlib.import_module("gcs.targets.kde")
    sys.stdout.buffer.write(kde.strip_shadow(Path(path).read_bytes()))


def main(argv):
    if not argv:
        usage()
    mode, args = argv[0], argv[1:]
    arity = {"colour": 0, "parse": 1, "raw": 1, "scheme": 2, "cache": 2, "schemes": 1, "render": 5, "renders": 3,
             "spicetify-js": 2, "spicetify-js-all": 1, "kde-wallpaper-js": 2, "strip-shadow": 1}
    if mode not in arity or len(args) != arity[mode]:
        usage()
    if mode in ("render", "renders") and args[0] not in TARGETS:
        print(f"gcs_ref: target '{args[0]}' is not one of {' '.join(TARGETS)}", file=sys.stderr)
        sys.exit(EXIT_USAGE)
    # `renders` of a target that ignores the config is keyed without it
    reads_config = mode in ("render", "spicetify-js", "kde-wallpaper-js") \
        or (mode == "renders" and args[0] in CONFIG_TARGETS)
    config = os.environ.get("HW_GCS_CONFIG") if reads_config else None
    if config and not os.path.isfile(config):
        print(f"gcs_ref: HW_GCS_CONFIG '{config}' is not a file", file=sys.stderr)
        sys.exit(EXIT_USAGE)
    use_tier1 = parse_tier1() if mode in ("render", "renders") and args[0] == "nvim" else True

    # B3
    gcs_dir = os.path.expanduser(os.environ.get("HW_GCS") or DEFAULT_GCS)
    if not os.path.isdir(os.path.join(gcs_dir, "gcs")):
        print(f"skipped: no gcs at '{gcs_dir}' (HW_GCS)")
        sys.exit(EXIT_SKIP)

    accent = {"scheme": 1, "cache": 1, "schemes": 0, "render": 1, "renders": 1, "spicetify-js": 0, "spicetify-js-all": 0, "kde-wallpaper-js": 0}.get(mode)
    accent = "blue" if accent is None else args[accent]
    # gcs computes the paths it renders at import, from HOME
    home = os.path.abspath(args[2]) if mode in ("render", "renders") else None
    hw_session(accent, home, config or None)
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
    elif mode == "cache":
        s = build_schemes(extract, scheme, args[0], args[1])
        print(json.dumps({"digest": scheme.digest(s), "schemes": s}, indent=1))
    elif mode == "schemes":
        schemes_mode(extract, scheme, args[0])
    elif mode == "render":
        render_mode(extract, scheme, args[0], args[1], home, args[3], args[4], use_tier1)
    elif mode == "spicetify-js":
        spicetify_js_mode(extract, scheme, args[0], args[1])
    elif mode == "spicetify-js-all":
        spicetify_js_all_mode(extract, scheme, args[0])
    elif mode == "kde-wallpaper-js":
        kde_wallpaper_js_mode(extract, scheme, args[0], args[1])
    elif mode == "strip-shadow":
        strip_shadow_mode(args[0])
    else:
        renders_mode(extract, scheme, args[0], args[1], home, use_tier1, config or None)


if __name__ == "__main__":
    main(sys.argv[1:])
