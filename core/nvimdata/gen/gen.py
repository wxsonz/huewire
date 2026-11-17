"""Generate core/nvimdata/tables.c from data/nvim JSONs and huewire.lua."""

from __future__ import annotations

import hashlib
import json
import math
import re
import sys
from pathlib import Path

STYLES = (("bold", "NV_BOLD"), ("italic", "NV_ITALIC"),
          ("underline", "NV_UNDERLINE"), ("undercurl", "NV_UNDERCURL"),
          ("reverse", "NV_REVERSE"))
ATTRS = ("fg", "bg", "sp")
STYLE_KEYS = {k for k, _ in STYLES}
RGB_RE = re.compile(r"\A#[0-9a-fA-F]{6}\Z")


def parse_roles(path: Path) -> dict[str, str]:
    m = re.search(r"typedef\s+enum\s+e_role\s*\{(.*?)\}\s*t_role\s*;",
                  path.read_text(encoding="utf-8"), re.S)
    if not m:
        raise ValueError("cannot find e_role in core/types.h")
    roles = {t[5:].lower(): t[5:]
             for t in re.findall(r"\bROLE_[A-Z0-9_]+\b", m.group(1))
             if t != "ROLE_COUNT"}
    if not roles:
        raise ValueError("no roles found in core/types.h")
    return roles


def parse_float(group: str, raw: str) -> float:
    if not raw or raw != raw.strip() or "_" in raw:
        raise ValueError(f"{group}: invalid number {raw!r}")
    try:
        val = float(raw)
    except ValueError as exc:
        raise ValueError(f"{group}: invalid number {raw!r}") from exc
    if not math.isfinite(val):
        raise ValueError(f"{group}: non-finite number {raw!r}")
    return val


def parse_colour(group: str, attr: str, value: object,
                 roles: dict[str, str]) -> str:
    if not isinstance(value, str):
        raise ValueError(f"{group}: {attr} must be a string, got {value!r}")
    if value.startswith("mix:"):
        return f"{{NV_MIX, ROLE_BG, {parse_float(group, value[4:]).hex()}}}"
    if value.startswith("tint:"):
        parts = value.split(":")
        if len(parts) != 3 or parts[1] not in roles:
            raise ValueError(f"{group}: invalid tint {value!r}")
        t = parse_float(group, parts[2]).hex()
        return f"{{NV_TINT, ROLE_{roles[parts[1]]}, {t}}}"
    if value not in roles:
        raise ValueError(f"{group}: unknown role {value!r} for {attr}")
    return f"{{NV_ROLE, ROLE_{roles[value]}, 0.0}}"


def c_tokens(raw: bytes) -> list[str]:
    esc = {0x5C: r"\\", 0x22: r'\"', 0x0A: r"\n", 0x0D: r"\r", 0x09: r"\t"}
    out, prev = [], 0
    for b in raw:
        if b in esc:
            out.append(esc[b])
        elif b == 0x3F and prev == 0x3F:
            out.append(r"\?")
        elif 0x20 <= b <= 0x7E:
            out.append(chr(b))
        else:
            out.append(f"\\{b:03o}")
        prev = b
    return out


def c_str(raw: bytes) -> str:
    return '"' + "".join(c_tokens(raw)) + '"'


def c_str_lines(raw: bytes) -> list[str]:
    lines, cur, cur_len = [], [], 0
    for tok in c_tokens(raw):
        if cur and cur_len + len(tok) > 74:
            lines.append(f'\t"{"".join(cur)}"')
            cur, cur_len = [tok], len(tok)
        else:
            cur.append(tok)
            cur_len += len(tok)
    if cur or not lines:
        lines.append(f'\t"{"".join(cur)}"')
    return lines


def parse_rgb(label: str, value: object) -> str:
    if not isinstance(value, str) or not RGB_RE.match(value):
        raise ValueError(f"{label}: invalid colour {value!r}")
    h = value[1:].lower()
    return f"{{0x{h[:2]}, 0x{h[2:4]}, 0x{h[4:]}}}"


def wrap_items(items: list[str], prefix: str = "\t{",
               suffix: str = "},") -> str:
    lines, cur = [], f"{prefix}{items[0]}"
    for i, item in enumerate(items[1:], start=1):
        end = suffix if i == len(items) - 1 else ","
        cand = f"{cur}, {item}"
        if len(f"{cand}{end}".expandtabs(4)) <= 80:
            cur = cand
        else:
            lines.append(f"{cur},")
            cur = f"\t\t{item}"
    lines.append(f"{cur}{suffix}")
    return "\n".join(lines)


def load_groups(mapping_p: Path, overrides_p: Path,
                roles: dict[str, str]) -> list[str]:
    mapping = json.loads(mapping_p.read_text(encoding="utf-8"))
    overrides = json.loads(overrides_p.read_text(encoding="utf-8"))
    if not isinstance(mapping, dict):
        raise ValueError("mapping.json must be an object")
    if not isinstance(overrides, dict):
        raise ValueError("overrides.json must be an object")
    for group, spec in overrides.items():
        if group.startswith("_"):
            continue
        if not isinstance(spec, dict):
            raise ValueError(f"{group}: override must be an object")
        entry = mapping.setdefault(group, {})
        if not isinstance(entry, dict):
            raise ValueError(f"{group}: group must be an object")
        for k, v in spec.items():
            entry.pop(k, None) if v is None else entry.__setitem__(k, v)
    lines = []
    for group, spec in mapping.items():
        if not isinstance(spec, dict):
            raise ValueError(f"{group}: group must be an object")
        for k in spec:
            if not k.startswith("_") and k not in ATTRS and k not in STYLE_KEYS:
                raise ValueError(f"{group}: unknown attribute {k!r}")
        cols = [parse_colour(group, a, spec[a], roles) if a in spec
                else "{NV_NONE, ROLE_BG, 0.0}" for a in ATTRS]
        flags = []
        for key, flag in STYLES:
            if key in spec:
                if not isinstance(spec[key], bool):
                    raise ValueError(f"{group}: {key} must be bool")
                if spec[key]:
                    flags.append(flag)
        st = " | ".join(flags) if flags else "0u"
        lines.append(wrap_items([c_str(group.encode()), *cols, st]))
    return lines


def load_ports(tier1_p: Path) -> list[str]:
    table = json.loads(tier1_p.read_text(encoding="utf-8"))
    if not isinstance(table, dict):
        raise ValueError("tier1.json must be an object")
    lines = []
    for theme, s in table.items():
        if not isinstance(s, dict):
            raise ValueError(f"{theme}: port must be an object")
        for key in ("nvim", "activate"):
            if not isinstance(s.get(key), str):
                raise ValueError(
                    f"{theme}: {key} must be a string, got {s.get(key)!r}")
        term = s.get("terminal")
        if not isinstance(term, list) or len(term) != 16:
            raise ValueError(f"{theme}: terminal must have 16 colours")
        rgbs = [parse_rgb(f"{theme}.terminal[{i}]", c)
                for i, c in enumerate(term)]
        rgbs[0] = f"{{{rgbs[0]}"
        bg = parse_rgb(f"{theme}.bg", s.get("bg"))
        fg = parse_rgb(f"{theme}.fg", s.get("fg"))
        items = [c_str(theme.encode()), c_str(s["nvim"].encode()),
                 c_str(s["activate"].encode()), bg, fg, *rgbs]
        lines.append(wrap_items(items, prefix="\t{", suffix="}},"))
    return lines


def render(nvimdata_dir: Path) -> str:
    root = nvimdata_dir.parent.parent
    paths = [root / "data" / "nvim" / n for n in
             ("mapping.json", "overrides.json", "tier1.json")] + [
                 nvimdata_dir / "huewire.lua"]
    roles = parse_roles(root / "core" / "types.h")
    groups = load_groups(paths[0], paths[1], roles)
    ports = load_ports(paths[2])
    lua_bytes = paths[3].read_bytes()
    if b"\x00" in lua_bytes:
        raise ValueError("huewire.lua must not contain NUL bytes")
    h = hashlib.sha256()
    for p in paths:
        h.update(p.read_bytes())
    lua_lines = c_str_lines(lua_bytes)
    return (
        "/* core/nvimdata/tables.c: generated from data/nvim JSONs and"
        " huewire.lua\n** by core/nvimdata/gen/gen.py (P-001). "
        "core/nvimdata/CONTRACT.md */\n"
        '#include "nvimdata.h"\n\n'
        "static const t_nv_group\tGROUPS[] =\n{\n"
        + "\n".join(groups) + "\n};\n\n"
        "static const t_nv_port\tPORTS[] =\n{\n"
        + "\n".join(ports) + "\n};\n\n"
        "static const char\tLOADER[] =\n" + "\n".join(lua_lines) + ";\n\n"
        f'static const char\tDIGEST[] = "{h.hexdigest()[:16]}";\n\n'
        "const t_nv_group\t*nvimdata_groups(uint32_t *count)\n{\n"
        "\t*count = (uint32_t)(sizeof(GROUPS) / sizeof(GROUPS[0]));\n"
        "\treturn (GROUPS);\n}\n\n"
        "const t_nv_port\t*nvimdata_ports(uint32_t *count)\n{\n"
        "\t*count = (uint32_t)(sizeof(PORTS) / sizeof(PORTS[0]));\n"
        "\treturn (PORTS);\n}\n\n"
        "const char\t*nvimdata_loader(void)\n{\n\treturn (LOADER);\n}\n\n"
        "const char\t*nvimdata_digest(void)\n{\n\treturn (DIGEST);\n}\n"
    )


def main() -> int:
    nvimdata_dir = Path(__file__).resolve().parent.parent
    try:
        out = render(nvimdata_dir)
    except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError) as exc:
        print(f"gen.py: {exc}", file=sys.stderr)
        return 1
    (nvimdata_dir / "tables.c").write_text(out, encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
