/* core/theme/theme.c: a Ghostty theme file's text into its raw colours,
** as gcs's extract.parse_lines. core/theme/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "theme.h"
#include "../colour/colour.h"

#define THEME_MAX_LEN (1024 * 1024)

/* a piece of the text: not NUL-terminated, never owned */
typedef struct s_span
{
	const char	*s;
	size_t		n;
}	t_span;

/* Ghostty's key for each slot, indexed by t_slot */
static const char *const	SLOT_KEYS[SLOT_COUNT] = {
	[SLOT_BG] = "background",
	[SLOT_FG] = "foreground",
	[SLOT_CURSOR] = "cursor-color",
	[SLOT_CURSOR_TEXT] = "cursor-text",
	[SLOT_SEL_BG] = "selection-background",
	[SLOT_SEL_FG] = "selection-foreground"
};

/* the bytes where Python's splitlines ends a line, for ASCII */
static bool	is_line_end(char c)
{
	if (c == '\n' || c == '\r' || c == '\v' || c == '\f')
		return (true);
	return (c >= 0x1c && c <= 0x1e);
}

/* the bytes Python's str.strip() trims, for ASCII */
static bool	is_space(char c)
{
	if (c == ' ' || (c >= '\t' && c <= '\r'))
		return (true);
	return (c >= 0x1c && c <= 0x1f);
}

static t_span	span_trim(t_span in)
{
	while (in.n > 0 && is_space(in.s[0]))
	{
		in.s++;
		in.n--;
	}
	while (in.n > 0 && is_space(in.s[in.n - 1]))
		in.n--;
	return (in);
}

/* Python's strip('"'): every '"' at either end */
static t_span	span_unquote(t_span in)
{
	while (in.n > 0 && in.s[0] == '"')
	{
		in.s++;
		in.n--;
	}
	while (in.n > 0 && in.s[in.n - 1] == '"')
		in.n--;
	return (in);
}

static bool	span_is(t_span in, const char *word)
{
	return (in.n == strlen(word) && memcmp(in.s, word, in.n) == 0);
}

/* a palette number written in decimal digits, leading zeros allowed, that
** is 0 to 15. Anything else (no digits, a sign, over 15) is refused. */
static bool	palette_index(t_span in, uint32_t *index)
{
	/* 1. refuse an empty number and any byte that is not a digit */
	size_t	i;

	if (in.n == 0)
		return (false);
	for (i = 0; i < in.n; i++)
	{
		if (in.s[i] < '0' || in.s[i] > '9')
			return (false);
	}
	/* 2. drop leading zeros: what is left has at most 2 digits */
	while (in.n > 1 && in.s[0] == '0')
	{
		in.s++;
		in.n--;
	}
	if (in.n > 2)
		return (false);
	/* 3. read it, and refuse over 15 */
	*index = (uint32_t)(in.s[0] - '0');
	if (in.n == 2)
		*index = *index * 10 + (uint32_t)(in.s[1] - '0');
	return (*index < ANSI_COUNT);
}

/* the value of "palette = N=#rrggbb": N=#rrggbb */
static void	parse_palette(t_span val, t_raw *out)
{
	const char	*eq;
	t_span		number;

	/* 1. split at the first '=' */
	eq = memchr(val.s, '=', val.n);
	if (eq == NULL)
		return ;
	number.s = val.s;
	number.n = (size_t)(eq - val.s);
	number = span_trim(number);
	/* 2. keep an entry with a good number and a colour */
	uint32_t	index;
	t_rgb		colour;
	size_t		rest;

	if (!palette_index(number, &index))
		return ;
	rest = (size_t)(val.s + val.n - (eq + 1));
	if (!colour_parse(eq + 1, rest, &colour))
		return ;
	out->ansi[index] = colour;
	out->has_ansi[index] = true;
}

/* one line, without its line end */
static void	parse_line(t_span line, t_raw *out)
{
	const char	*eq;
	t_span		key;
	t_span		val;

	/* 1. skip an empty line, a comment and a line with no '=' */
	line = span_trim(line);
	if (line.n == 0 || line.s[0] == '#')
		return ;
	eq = memchr(line.s, '=', line.n);
	if (eq == NULL)
		return ;
	/* 2. key and value are what is each side of the first '=' */
	key.s = line.s;
	key.n = (size_t)(eq - line.s);
	key = span_trim(key);
	val.s = eq + 1;
	val.n = (size_t)(line.s + line.n - val.s);
	val = span_unquote(span_trim(val));
	/* 3. a palette entry, or one of the six slots */
	t_slot	slot;
	t_rgb	colour;

	if (span_is(key, "palette"))
	{
		parse_palette(val, out);
		return ;
	}
	for (slot = 0; slot < SLOT_COUNT; slot++)
	{
		if (!span_is(key, SLOT_KEYS[slot]))
			continue ;
		if (colour_parse(val.s, val.n, &colour))
		{
			out->slot[slot] = colour;
			out->has_slot[slot] = true;
		}
		return ;
	}
}

t_err	theme_parse(const char *text, size_t len, t_raw *out)
{
	size_t	pos;

	assert(out != NULL && "theme_parse: out is NULL");
	assert((text != NULL || len == 0) && "theme_parse: text is NULL");
	/* 1. refuse what can't be a theme file, before touching out */
	if (len > THEME_MAX_LEN)
		return (ERR_BAD_INPUT);
	if (len > 0 && memchr(text, '\0', len) != NULL)
		return (ERR_BAD_INPUT);
	/* 2. parse each line; "\r\n" is a line and an empty line, and an
	** empty line is skipped, so it needs no case of its own */
	pos = 0;
	while (pos < len)
	{
		t_span	line;

		line.s = text + pos;
		line.n = 0;
		while (pos < len && !is_line_end(text[pos]))
		{
			pos++;
			line.n++;
		}
		parse_line(line, out);
		pos++;
	}
	return (ERR_OK);
}
