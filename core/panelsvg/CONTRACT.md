# CONTRACT: core/panelsvg/

## Job
Removes the `shadow-*` elements from a Plasma panel SVG (`.svgz`), byte
for byte as gcs's `kde.strip_shadow` does.

## Owns
- `core/panelsvg/`

## Publishes (`core/panelsvg/panelsvg.h`)
- `t_err panelsvg_strip(const char *svgz, size_t len, t_text *work,
  t_text *out)`: gcs's `strip_shadow` (`$HW_GCS/gcs/targets/kde.py`):
  gunzip; parse the XML; remove every element whose `id` starts with
  `shadow-` unless its parent is a `{...}defs`; serialise it as Python's
  `ET.tostring(root, encoding="utf-8", xml_declaration=True)` does (the
  file's own namespace prefixes, the SVG namespace as the default, ET's
  escaping, `<tag />` for an empty element, attributes in file order);
  then `gzip.compress(..., mtime=0)` (zlib level 9, raw deflate, gzip
  header with mtime 0, XFL 2, OS 255) appended to `out`.
- `work`: the caller's scratch memory (its `cap` bytes; `len` reset on
  entry), used for zlib's allocations and the XML; core never mallocs.
- `PANELSVG_WORK_MIN`: a size of `work` that is always enough for an
  input of at most `PANELSVG_IN_MAX` (1 MiB) decompressing to at most
  `PANELSVG_XML_MAX` (4 MiB).

## Uses
- `core/types.h`; `core/text/`; zlib (the build's one outside library)

## Behaviours (QA tests each one)
- **B1** Each Breeze `panel-background.svgz` under
  `/usr/share/plasma/desktoptheme/default/` (`widgets`, `opaque/widgets`,
  `translucent/widgets`, `solid/widgets`) strips to exactly the bytes of
  `gcs_ref.py strip-shadow <file>`. Skipped (77) when none is installed.
- **B2** Small SVGs built in the test (namespaces with prefixes,
  `&amp;` `&lt;` `&quot;` and `\n` in attributes and text, comments,
  a processing instruction, a `shadow-` id inside `<defs>` and outside,
  nested shadows, an empty element, a tail text after a removed element)
  each equal gcs's bytes.
- **B3** Not gzip, a truncated stream, bad XML, more than
  PANELSVG_XML_MAX unpacked, a DOCTYPE or an entity declaration
  (refused, never expanded): ERR_BAD_INPUT, `out` unchanged.
- **B4** `work` or `out` too small: ERR_NO_SPACE, `out` unchanged.

## Rules here
- core: no I/O, no malloc (zlib's zalloc/zfree take from `work`), no
  globals. Nesting over 256 deep is ERR_BAD_INPUT.

## Done when
- `ctest --test-dir build -R '^core/panelsvg/'` and `make check` pass;
  only core/panelsvg/ and tests/core/panelsvg/ change
