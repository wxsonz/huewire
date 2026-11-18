/* core/scheme/scheme.c: a raw theme into its role table, and its JSON,
** step for step as gcs's scheme.py. core/scheme/CONTRACT.md */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "scheme.h"
#include "../colour/colour.h"
#include "../text/text.h"

/* gcs's TEXT_MIN (fg on bg) and ACCENT_MIN (accents, muted text) */
#define TEXT_MIN 4.5
#define ACCENT_MIN 3.0

/* gcs's xterm defaults for a palette slot the theme doesn't set */
static const t_rgb	XTERM[ANSI_COUNT] = {
	{0x00, 0x00, 0x00}, {0xcd, 0x00, 0x00}, {0x00, 0xcd, 0x00},
	{0xcd, 0xcd, 0x00}, {0x00, 0x00, 0xee}, {0xcd, 0x00, 0xcd},
	{0x00, 0xcd, 0xcd}, {0xe5, 0xe5, 0xe5}, {0x7f, 0x7f, 0x7f},
	{0xff, 0x00, 0x00}, {0x00, 0xff, 0x00}, {0xff, 0xff, 0x00},
	{0x5c, 0x5c, 0xff}, {0xff, 0x00, 0xff}, {0x00, 0xff, 0xff},
	{0xff, 0xff, 0xff}
};

/* what a key of a scheme's JSON object holds */
typedef enum e_kind
{
	KIND_ROLE,
	KIND_ANSI,
	KIND_IS_DARK,
	KIND_SOURCE,
	KIND_THEME_NAME,
	KIND_COUNT
}	t_kind;

typedef struct s_field
{
	const char	*key;
	t_kind		kind;
	t_role		role;
}	t_field;

/* every key of a scheme, in json.dumps(sort_keys=True) order. role is
** only read for KIND_ROLE. */
static const t_field	FIELDS[] = {
	{"accent", KIND_ROLE, ROLE_ACCENT},
	{"ansi", KIND_ANSI, ROLE_BG},
	{"bg", KIND_ROLE, ROLE_BG},
	{"blue", KIND_ROLE, ROLE_BLUE},
	{"blue_bg", KIND_ROLE, ROLE_BLUE_BG},
	{"cursor", KIND_ROLE, ROLE_CURSOR},
	{"cursor_text", KIND_ROLE, ROLE_CURSOR_TEXT},
	{"cyan", KIND_ROLE, ROLE_CYAN},
	{"cyan_bg", KIND_ROLE, ROLE_CYAN_BG},
	{"fg", KIND_ROLE, ROLE_FG},
	{"green", KIND_ROLE, ROLE_GREEN},
	{"green_bg", KIND_ROLE, ROLE_GREEN_BG},
	{"is_dark", KIND_IS_DARK, ROLE_BG},
	{"magenta", KIND_ROLE, ROLE_MAGENTA},
	{"muted", KIND_ROLE, ROLE_MUTED},
	{"on_accent", KIND_ROLE, ROLE_ON_ACCENT},
	{"orange", KIND_ROLE, ROLE_ORANGE},
	{"overlay", KIND_ROLE, ROLE_OVERLAY},
	{"red", KIND_ROLE, ROLE_RED},
	{"red_bg", KIND_ROLE, ROLE_RED_BG},
	{"sel_bg", KIND_ROLE, ROLE_SEL_BG},
	{"sel_fg", KIND_ROLE, ROLE_SEL_FG},
	{"source", KIND_SOURCE, ROLE_BG},
	{"subtle", KIND_ROLE, ROLE_SUBTLE},
	{"surface0", KIND_ROLE, ROLE_SURFACE0},
	{"surface1", KIND_ROLE, ROLE_SURFACE1},
	{"surface2", KIND_ROLE, ROLE_SURFACE2},
	{"theme_name", KIND_THEME_NAME, ROLE_BG},
	{"yellow", KIND_ROLE, ROLE_YELLOW},
	{"yellow_bg", KIND_ROLE, ROLE_YELLOW_BG}
};

#define FIELD_COUNT (sizeof(FIELDS) / sizeof(FIELDS[0]))

/* every key of a scheme, in gcs's scheme.build order */
static const t_field	CACHE_FIELDS[FIELD_COUNT] = {
	{"theme_name", KIND_THEME_NAME, ROLE_BG},
	{"source", KIND_SOURCE, ROLE_BG},
	{"is_dark", KIND_IS_DARK, ROLE_BG},
	{"bg", KIND_ROLE, ROLE_BG},
	{"fg", KIND_ROLE, ROLE_FG},
	{"cursor", KIND_ROLE, ROLE_CURSOR},
	{"cursor_text", KIND_ROLE, ROLE_CURSOR_TEXT},
	{"sel_bg", KIND_ROLE, ROLE_SEL_BG},
	{"sel_fg", KIND_ROLE, ROLE_SEL_FG},
	{"ansi", KIND_ANSI, ROLE_BG},
	{"surface0", KIND_ROLE, ROLE_SURFACE0},
	{"surface1", KIND_ROLE, ROLE_SURFACE1},
	{"surface2", KIND_ROLE, ROLE_SURFACE2},
	{"overlay", KIND_ROLE, ROLE_OVERLAY},
	{"subtle", KIND_ROLE, ROLE_SUBTLE},
	{"muted", KIND_ROLE, ROLE_MUTED},
	{"red", KIND_ROLE, ROLE_RED},
	{"green", KIND_ROLE, ROLE_GREEN},
	{"yellow", KIND_ROLE, ROLE_YELLOW},
	{"blue", KIND_ROLE, ROLE_BLUE},
	{"magenta", KIND_ROLE, ROLE_MAGENTA},
	{"cyan", KIND_ROLE, ROLE_CYAN},
	{"orange", KIND_ROLE, ROLE_ORANGE},
	{"accent", KIND_ROLE, ROLE_ACCENT},
	{"on_accent", KIND_ROLE, ROLE_ON_ACCENT},
	{"red_bg", KIND_ROLE, ROLE_RED_BG},
	{"green_bg", KIND_ROLE, ROLE_GREEN_BG},
	{"yellow_bg", KIND_ROLE, ROLE_YELLOW_BG},
	{"blue_bg", KIND_ROLE, ROLE_BLUE_BG},
	{"cyan_bg", KIND_ROLE, ROLE_CYAN_BG}
};

/* gcs's keys for each side, indexed by t_side */
static const char *const	SIDE_KEYS[SIDE_COUNT] = {
	[SIDE_SINGLE] = "single",
	[SIDE_LIGHT] = "light",
	[SIDE_DARK] = "dark"
};

/* the accent names, indexed by t_accent */
static const char *const	ACCENT_NAMES[ACCENT_COUNT] = {
	[ACCENT_RED] = "red",
	[ACCENT_GREEN] = "green",
	[ACCENT_YELLOW] = "yellow",
	[ACCENT_BLUE] = "blue",
	[ACCENT_MAGENTA] = "magenta",
	[ACCENT_CYAN] = "cyan"
};

/* the sides in the order json.dumps(sort_keys=True) writes their keys */
static const t_side	SIDE_ORDER[SIDE_COUNT] = {
	SIDE_DARK, SIDE_LIGHT, SIDE_SINGLE
};

/* gcs's _pick_accent: the normal colour if it reads on bg, else the bright
** one, else the normal one made to read */
static t_rgb	pick_accent(t_rgb normal, t_rgb bright, t_rgb bg)
{
	if (colour_contrast(normal, bg) >= ACCENT_MIN)
		return (normal);
	if (colour_contrast(bright, bg) >= ACCENT_MIN)
		return (bright);
	return (colour_ensure_contrast(normal, bg, ACCENT_MIN));
}

bool	scheme_accent(const char *name, t_accent *out)
{
	uint32_t	i;

	for (i = 0; i < ACCENT_COUNT; i++)
	{
		if (strcmp(name, ACCENT_NAMES[i]) == 0)
		{
			*out = (t_accent)i;
			return (true);
		}
	}
	return (false);
}

t_err	scheme_build(const t_raw *raw, t_accent accent, t_scheme *out)
{
	t_rgb		bg;
	t_rgb		fg;
	uint32_t	i;

	assert((int)accent >= 0 && (int)accent < ACCENT_COUNT
		&& "scheme_build: accent out of range");
	/* 1. name and source, as the raw theme has them */
	snprintf(out->theme_name, sizeof(out->theme_name), "%s", raw->name);
	snprintf(out->source, sizeof(out->source), "%s", raw->source);
	/* 2. bg and fg, black and white when unset */
	bg = (t_rgb){0x00, 0x00, 0x00};
	if (raw->has_slot[SLOT_BG])
		bg = raw->slot[SLOT_BG];
	fg = (t_rgb){0xff, 0xff, 0xff};
	if (raw->has_slot[SLOT_FG])
		fg = raw->slot[SLOT_FG];
	/* 3. the 16-colour palette, xterm's where the theme sets nothing */
	for (i = 0; i < ANSI_COUNT; i++)
	{
		out->ansi[i] = XTERM[i];
		if (raw->has_ansi[i])
			out->ansi[i] = raw->ansi[i];
	}
	/* 4. dark or light, then fg made to read on bg: this comes before
	** cursor and sel_fg default to fg */
	out->is_dark = colour_lightness(bg) < 0.5;
	fg = colour_ensure_contrast(fg, bg, TEXT_MIN);
	out->role[ROLE_BG] = bg;
	out->role[ROLE_FG] = fg;
	/* 5. the slots a theme may leave unset */
	out->role[ROLE_CURSOR] = fg;
	if (raw->has_slot[SLOT_CURSOR])
		out->role[ROLE_CURSOR] = raw->slot[SLOT_CURSOR];
	out->role[ROLE_CURSOR_TEXT] = bg;
	if (raw->has_slot[SLOT_CURSOR_TEXT])
		out->role[ROLE_CURSOR_TEXT] = raw->slot[SLOT_CURSOR_TEXT];
	out->role[ROLE_SEL_BG] = colour_mix(bg, fg, 0.25);
	if (raw->has_slot[SLOT_SEL_BG])
		out->role[ROLE_SEL_BG] = raw->slot[SLOT_SEL_BG];
	out->role[ROLE_SEL_FG] = fg;
	if (raw->has_slot[SLOT_SEL_FG])
		out->role[ROLE_SEL_FG] = raw->slot[SLOT_SEL_FG];
	/* 6. surfaces, overlay and subtle: bg and fg mixed */
	out->role[ROLE_SURFACE0] = colour_mix(bg, fg, 0.04);
	out->role[ROLE_SURFACE1] = colour_mix(bg, fg, 0.08);
	out->role[ROLE_SURFACE2] = colour_mix(bg, fg, 0.14);
	out->role[ROLE_OVERLAY] = colour_mix(bg, fg, 0.25);
	out->role[ROLE_SUBTLE] = colour_mix(fg, bg, 0.25);
	/* 7. muted text, made to read on bg */
	t_rgb	muted;

	muted = colour_mix(fg, bg, 0.45);
	out->role[ROLE_MUTED] = colour_ensure_contrast(muted, bg, ACCENT_MIN);
	/* 8. red to cyan: ansi 1 to 6 (normal) or 9 to 14 (bright) */
	for (i = 0; i < ACCENT_COUNT; i++)
		out->role[ROLE_RED + i] = pick_accent(out->ansi[i + 1],
				out->ansi[i + 9], bg);
	/* 9. orange, between red and yellow, made to read on bg */
	t_rgb	between;

	between = colour_mix(out->role[ROLE_RED], out->role[ROLE_YELLOW], 0.5);
	out->role[ROLE_ORANGE] = colour_ensure_contrast(between, bg, ACCENT_MIN);
	/* 10. the accent, and readable text on it: bg wins a tie */
	out->role[ROLE_ACCENT] = out->role[ROLE_RED + accent];
	out->role[ROLE_ON_ACCENT] = fg;
	if (colour_contrast(bg, out->role[ROLE_ACCENT])
		>= colour_contrast(fg, out->role[ROLE_ACCENT]))
		out->role[ROLE_ON_ACCENT] = bg;
	/* 11. tinted backgrounds for diffs and diagnostics */
	out->role[ROLE_RED_BG] = colour_mix(bg, out->role[ROLE_RED], 0.15);
	out->role[ROLE_GREEN_BG] = colour_mix(bg, out->role[ROLE_GREEN], 0.15);
	out->role[ROLE_YELLOW_BG] = colour_mix(bg, out->role[ROLE_YELLOW], 0.15);
	out->role[ROLE_BLUE_BG] = colour_mix(bg, out->role[ROLE_BLUE], 0.15);
	out->role[ROLE_CYAN_BG] = colour_mix(bg, out->role[ROLE_CYAN], 0.15);
	return (ERR_OK);
}

/* one colour as a JSON string: "#rrggbb" */
static void	put_colour(t_text *t, t_rgb c)
{
	text_put(t, "\"");
	text_put_hex(t, c);
	text_put(t, "\"");
}

/* the palette as a JSON list of colour strings */
static void	put_ansi(t_text *t, const t_scheme *sc)
{
	uint32_t	i;

	text_put(t, "[");
	for (i = 0; i < ANSI_COUNT; i++)
	{
		if (i > 0)
			text_put(t, ", ");
		put_colour(t, sc->ansi[i]);
	}
	text_put(t, "]");
}

/* the value of one key of a scheme */
static void	put_value(t_text *t, const t_scheme *sc, const t_field *field)
{
	switch (field->kind)
	{
		case KIND_ROLE:
			put_colour(t, sc->role[field->role]);
			return ;
		case KIND_ANSI:
			put_ansi(t, sc);
			return ;
		case KIND_IS_DARK:
			text_put(t, sc->is_dark ? "true" : "false");
			return ;
		case KIND_SOURCE:
			text_put_json(t, sc->source);
			return ;
		case KIND_THEME_NAME:
			text_put_json(t, sc->theme_name);
			return ;
		case KIND_COUNT:
			break ;
	}
	assert(0 && "put_value: bad field kind");
}

/* one scheme as a JSON object, keys sorted */
static void	put_scheme(t_text *t, const t_scheme *sc)
{
	size_t	i;

	text_put(t, "{");
	for (i = 0; i < FIELD_COUNT; i++)
	{
		if (i > 0)
			text_put(t, ", ");
		text_putf(t, "\"%s\": ", FIELDS[i].key);
		put_value(t, sc, &FIELDS[i]);
	}
	text_put(t, "}");
}

void	scheme_json(const t_schemes *s, t_text *out)
{
	bool	first;

	assert(s->count >= 1 && s->count <= 2 && "scheme_json: bad count");
	/* 1. the object opens; first says no ", " is due yet */
	text_put(out, "{");
	first = true;
	/* 2. each side in sorted key order, if the schemes have it */
	uint32_t	o;
	uint32_t	k;

	for (o = 0; o < SIDE_COUNT; o++)
	{
		for (k = 0; k < s->count; k++)
		{
			if (s->side[k] != SIDE_ORDER[o])
				continue ;
			if (!first)
				text_put(out, ", ");
			first = false;
			text_putf(out, "\"%s\": ", SIDE_KEYS[SIDE_ORDER[o]]);
			put_scheme(out, &s->scheme[k]);
		}
	}
	/* 3. the object closes */
	text_put(out, "}");
}

/* the palette as an indent=1 JSON list of colour strings at level 3 */
static void	put_cache_ansi(t_text *t, const t_scheme *sc)
{
	uint32_t	i;

	text_put(t, "[\n");
	for (i = 0; i < ANSI_COUNT; i++)
	{
		if (i > 0)
			text_put(t, ",\n");
		text_put(t, "    ");
		put_colour(t, sc->ansi[i]);
	}
	text_put(t, "\n   ]");
}

/* one scheme as an indent=1 JSON object at level 2, in gcs's build order */
static void	put_cache_scheme(t_text *t, const t_scheme *sc)
{
	size_t	i;

	text_put(t, "{\n");
	for (i = 0; i < FIELD_COUNT; i++)
	{
		if (i > 0)
			text_put(t, ",\n");
		text_putf(t, "   \"%s\": ", CACHE_FIELDS[i].key);
		if (CACHE_FIELDS[i].kind == KIND_ANSI)
			put_cache_ansi(t, sc);
		else
			put_value(t, sc, &CACHE_FIELDS[i]);
	}
	text_put(t, "\n  }");
}

void	scheme_cache_json(const t_schemes *s, const char *digest, t_text *out)
{
	assert(s->count >= 1 && s->count <= 2 && "scheme_cache_json: bad count");
	assert(digest != NULL && "scheme_cache_json: NULL digest");
	/* 1. the outer object opens with digest, then schemes opens */
	text_put(out, "{\n \"digest\": ");
	text_put_json(out, digest);
	text_put(out, ",\n \"schemes\": {\n");
	/* 2. each side in t_schemes order (single, or light then dark) */
	uint32_t	k;

	for (k = 0; k < s->count; k++)
	{
		if (k > 0)
			text_put(out, ",\n");
		text_putf(out, "  \"%s\": ", SIDE_KEYS[s->side[k]]);
		put_cache_scheme(out, &s->scheme[k]);
	}
	/* 3. schemes and the outer object close */
	text_put(out, "\n }\n}");
}
