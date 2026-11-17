/* core/settings/settings_str.c: a string's quotes put on and taken off.
** core/settings/CONTRACT.md */
#include <string.h>
#include "../text/text.h"
#include "settings_str.h"

/* the start of the line after the one at `at`; *end is where its text
** stops (before its \r\n or \n) */
size_t	settings_line_next(const t_setting_in *in, size_t at, size_t *end)
{
	size_t	i;

	i = at;
	while (i < in->len && in->text[i] != '\n')
		i++;
	*end = i;
	if (i < in->len)
	{
		i++;
		if (*end > at && in->text[*end - 1] == '\r')
			(*end)--;
	}
	return (i);
}

/* the bytes with a short escape, and their letters (aligned); / only
** unescapes */
static const char	g_bytes[] = "\n\t\r\b\f\"\\/";
static const char	g_letters[] = "ntrbf\"\\/";
static const char	g_hex[] = "0123456789abcdef0123456789ABCDEF";

void	settings_put_quoted(t_text *t, const char *s, size_t n)
{
	size_t		i;
	const char	*at;
	char		pair[2];

	text_put(t, "\"");
	for (i = 0; i < n; i++)
	{
		at = NULL;
		if (s[i] != '\0' && s[i] != '/')
			at = strchr(g_bytes, s[i]);
		pair[0] = '\\';
		if (at != NULL)
		{
			pair[1] = g_letters[at - g_bytes];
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
	long		v;
	size_t		i;
	const char	*d;

	if (avail < 4)
		return (-1);
	v = 0;
	for (i = 0; i < 4; i++)
	{
		d = strchr(g_hex, s[i]);
		if (s[i] == '\0' || d == NULL)
			return (-1);
		v = v * 16 + (d - g_hex) % 16;
	}
	return (v);
}

/* one code point as UTF-8 */
static void	put_utf8(t_text *t, long cp)
{
	char	b[4];
	size_t	n;
	size_t	i;

	n = 1 + (cp >= 0x80) + (cp >= 0x800) + (cp >= 0x10000);
	b[0] = (char)cp;
	for (i = n - 1; n > 1 && i > 0; i--)
	{
		b[i] = (char)(0x80 | (cp & 0x3f));
		cp >>= 6;
	}
	if (n > 1)
		b[0] = (char)((0xff00 >> n) | cp);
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
	size_t		i;
	size_t		took;
	const char	*at;

	for (i = 0; i < n; i += took)
	{
		took = 0;
		at = NULL;
		if (s[i] == '\\' && i + 1 < n && s[i + 1] != '\0')
			at = strchr(g_letters, s[i + 1]);
		if (at != NULL)
		{
			text_putn(t, g_bytes + (at - g_letters), 1);
			took = 2;
		}
		else if (s[i] == '\\' && i + 1 < n && s[i + 1] == 'u')
			took = put_u_escape(t, s + i, n - i);
		if (took == 0)
		{
			text_putn(t, s + i, 1);
			took = 1;
		}
	}
}
