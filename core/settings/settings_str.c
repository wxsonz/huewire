/* core/settings/settings_str.c: a string's quotes put on and taken off.
** core/settings/CONTRACT.md */
#include <stdlib.h>
#include "../text/text.h"
#include "settings_str.h"

/* the character after a backslash that stands for one byte; 0 for none */
static char	simple_escape(char c)
{
	if (c == 'n')
		return ('\n');
	if (c == 't')
		return ('\t');
	if (c == 'r')
		return ('\r');
	if (c == 'b')
		return ('\b');
	if (c == 'f')
		return ('\f');
	if (c == '"' || c == '\\' || c == '/')
		return (c);
	return (0);
}

/* the escape letter for a byte, or 0 when it needs none (or only \u) */
static char	escape_letter(char c)
{
	if (c == '"' || c == '\\')
		return (c);
	if (c == '\n')
		return ('n');
	if (c == '\t')
		return ('t');
	if (c == '\r')
		return ('r');
	if (c == '\b')
		return ('b');
	if (c == '\f')
		return ('f');
	return (0);
}

void	settings_put_quoted(t_text *t, const char *s, size_t n)
{
	size_t	i;
	char	letter;
	char	pair[2];

	text_put(t, "\"");
	for (i = 0; i < n; i++)
	{
		letter = escape_letter(s[i]);
		if (letter != 0)
		{
			pair[0] = '\\';
			pair[1] = letter;
			text_putn(t, pair, 2);
		}
		else if ((unsigned char)s[i] < 0x20 || s[i] == 0x7f)
			text_putf(t, "\\u%04x", (unsigned int)(unsigned char)s[i]);
		else
			text_putn(t, s + i, 1);
	}
	text_put(t, "\"");
}

/* the value of 4 hex digits at s, or -1 when s has fewer or other bytes */
static long	hex4(const char *s, size_t avail)
{
	long	v;
	size_t	i;
	char	d[2];

	if (avail < 4)
		return (-1);
	v = 0;
	for (i = 0; i < 4; i++)
	{
		d[0] = s[i];
		d[1] = '\0';
		if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f')
				|| (s[i] >= 'A' && s[i] <= 'F')))
			return (-1);
		v = v * 16 + (long)strtol(d, NULL, 16);
	}
	return (v);
}

/* one code point as UTF-8 */
static void	put_utf8(t_text *t, long cp)
{
	char	b[4];
	size_t	n;

	if (cp < 0x80)
	{
		b[0] = (char)cp;
		n = 1;
	}
	else if (cp < 0x800)
	{
		b[0] = (char)(0xc0 | (cp >> 6));
		b[1] = (char)(0x80 | (cp & 0x3f));
		n = 2;
	}
	else if (cp < 0x10000)
	{
		b[0] = (char)(0xe0 | (cp >> 12));
		b[1] = (char)(0x80 | ((cp >> 6) & 0x3f));
		b[2] = (char)(0x80 | (cp & 0x3f));
		n = 3;
	}
	else
	{
		b[0] = (char)(0xf0 | (cp >> 18));
		b[1] = (char)(0x80 | ((cp >> 12) & 0x3f));
		b[2] = (char)(0x80 | ((cp >> 6) & 0x3f));
		b[3] = (char)(0x80 | (cp & 0x3f));
		n = 4;
	}
	text_putn(t, b, n);
}

/* the \uXXXX at s[0..n) (s points at the backslash); puts its character
** and returns how many bytes it took, or 0 when it is not a good one */
static size_t	put_u_escape(t_text *t, const char *s, size_t n)
{
	long	hi;
	long	lo;

	hi = hex4(s + 2, n - 2);
	if (hi < 0)
		return (0);
	if (hi >= 0xd800 && hi <= 0xdbff && n >= 12 && s[6] == '\\'
		&& s[7] == 'u')
	{
		lo = hex4(s + 8, n - 8);
		if (lo >= 0xdc00 && lo <= 0xdfff)
		{
			put_utf8(t, 0x10000 + ((hi - 0xd800) << 10) + (lo - 0xdc00));
			return (12);
		}
	}
	if (hi >= 0xd800 && hi <= 0xdfff)
		hi = 0xfffd;
	put_utf8(t, hi);
	return (6);
}

void	settings_put_unquoted(t_text *t, const char *s, size_t n)
{
	size_t	i;
	size_t	took;
	char	c;

	i = 0;
	while (i < n)
	{
		took = 0;
		c = 0;
		if (s[i] == '\\' && i + 1 < n)
		{
			c = simple_escape(s[i + 1]);
			if (c != 0)
				took = 2;
			else if (s[i + 1] == 'u')
				took = put_u_escape(t, s + i, n - i);
			if (c != 0)
				text_putn(t, &c, 1);
		}
		if (took == 0)
		{
			text_putn(t, s + i, 1);
			took = 1;
		}
		i += took;
	}
}
