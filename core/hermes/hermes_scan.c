/* core/hermes/hermes_scan.c: gcs's hermes regexes by hand, no regex
** library. core/hermes/CONTRACT.md */
#include <string.h>
#include "hermes_scan.h"

/* the bytes of one whitespace character past ASCII, as Python's \s knows
** them: U+0085, U+00A0, U+1680, U+2000-200A, U+2028, U+2029, U+202F,
** U+205F, U+3000 */
static size_t	hermes_space_wide(const unsigned char *u, size_t left)
{
	if (left >= 2 && u[0] == 0xc2 && (u[1] == 0x85 || u[1] == 0xa0))
		return (2);
	if (left < 3)
		return (0);
	if (u[0] == 0xe1 && u[1] == 0x9a && u[2] == 0x80)
		return (3);
	if (u[0] == 0xe2 && u[1] == 0x80 && ((u[2] >= 0x80 && u[2] <= 0x8a)
			|| u[2] == 0xa8 || u[2] == 0xa9 || u[2] == 0xaf))
		return (3);
	if (u[0] == 0xe2 && u[1] == 0x81 && u[2] == 0x9f)
		return (3);
	if (u[0] == 0xe3 && u[1] == 0x80 && u[2] == 0x80)
		return (3);
	return (0);
}

/* the bytes of the whitespace character at p (Python's \s on text), or 0 */
static size_t	hermes_space(const char *p, size_t left)
{
	const unsigned char	*u;

	u = (const unsigned char *)p;
	if (left == 0)
		return (0);
	if ((u[0] >= 0x09 && u[0] <= 0x0d) || (u[0] >= 0x1c && u[0] <= 0x20))
		return (1);
	return (hermes_space_wide(u, left));
}

size_t	hermes_line_end(const t_hspan *text, size_t at)
{
	const char	*nl;

	nl = memchr(text->p + at, '\n', text->n - at);
	if (nl == NULL)
		return (text->n);
	return ((size_t)(nl - text->p) + 1);
}

size_t	hermes_header_len(const t_hspan *text, size_t at, const char *name)
{
	size_t	nl;

	nl = strlen(name);
	if (text->n - at < nl + 2)
		return (0);
	if (memcmp(text->p + at, name, nl) != 0)
		return (0);
	if (text->p[at + nl] != ':' || text->p[at + nl + 1] != '\n')
		return (0);
	return (nl + 2);
}

/* (?:[ \t]+[^\n]*\n?)* : a line that starts with a blank, then the next */
size_t	hermes_body_len(const t_hspan *text, size_t at)
{
	size_t	i;

	i = at;
	while (i < text->n && (text->p[i] == ' ' || text->p[i] == '\t'))
		i = hermes_line_end(text, i);
	return (i - at);
}

bool	hermes_has_header(const t_hspan *text, const char *name)
{
	size_t	at;
	size_t	nl;

	nl = strlen(name);
	at = 0;
	while (at < text->n)
	{
		if (hermes_header_len(text, at, name) > 0)
			return (true);
		/* `name:` ending the text, no newline: the `$` of (\n|$) */
		if (text->n - at == nl + 1 && memcmp(text->p + at, name, nl) == 0
			&& text->p[at + nl] == ':')
			return (true);
		at = hermes_line_end(text, at);
	}
	return (false);
}

bool	hermes_first_block(const t_hspan *text, const char *name,
		t_hspan *body)
{
	size_t	at;
	size_t	hl;

	at = 0;
	while (at < text->n)
	{
		hl = hermes_header_len(text, at, name);
		if (hl > 0)
		{
			body->p = text->p + at + hl;
			body->n = hermes_body_len(text, at + hl);
			return (true);
		}
		at = hermes_line_end(text, at);
	}
	return (false);
}

/* (?:"([^"]*)"|([^\s#]+)) at i: a quoted value (it may span lines), else a
** bare word; *end is just past it */
static bool	hermes_value(const t_hspan *s, size_t i, size_t *end,
		t_hspan *val)
{
	const char	*q;
	size_t		at;

	if (i < s->n && s->p[i] == '"')
	{
		q = memchr(s->p + i + 1, '"', s->n - i - 1);
		if (q != NULL)
		{
			val->p = s->p + i + 1;
			val->n = (size_t)(q - (s->p + i + 1));
			*end = (size_t)(q - s->p) + 1;
			return (true);
		}
	}
	at = i;
	while (i < s->n && s->p[i] != '#' && hermes_space(s->p + i, s->n - i) == 0)
		i++;
	if (i == at)
		return (false);
	val->p = s->p + at;
	val->n = i - at;
	*end = i;
	return (true);
}

/* ^[ \t]+([a-z_]+):\s*(value) tried at the line start `at`; *end is just
** past the match */
static bool	hermes_try_pair(const t_hspan *s, size_t at, size_t *end,
		t_hpair *pair)
{
	size_t	i;
	size_t	k;
	size_t	w;

	/* 1. the indent */
	i = at;
	while (i < s->n && (s->p[i] == ' ' || s->p[i] == '\t'))
		i++;
	if (i == at)
		return (false);
	/* 2. the key and its colon */
	k = i;
	while (i < s->n && (s->p[i] == '_' || (s->p[i] >= 'a' && s->p[i] <= 'z')))
		i++;
	if (i == k || i == s->n || s->p[i] != ':')
		return (false);
	pair->key.p = s->p + k;
	pair->key.n = i - k;
	i++;
	/* 3. any whitespace, newlines too, then the value */
	w = hermes_space(s->p + i, s->n - i);
	while (w > 0)
	{
		i += w;
		w = hermes_space(s->p + i, s->n - i);
	}
	return (hermes_value(s, i, end, &pair->val));
}

bool	hermes_next_pair(const t_hspan *s, size_t *pos, t_hpair *pair)
{
	size_t	at;
	size_t	end;

	at = *pos;
	while (at < s->n)
	{
		if ((at == 0 || s->p[at - 1] == '\n')
			&& hermes_try_pair(s, at, &end, pair))
		{
			*pos = end;
			return (true);
		}
		at++;
	}
	*pos = s->n;
	return (false);
}
