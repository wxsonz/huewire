/* core/text/text.c: text built into a caller's fixed buffer.
** core/text/CONTRACT.md */
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "text.h"

/* how many bytes a UTF-8 sequence with this lead byte has; 0 when the
** byte can never start one (80..C1 and F5..FF) */
static size_t	utf8_len(unsigned char lead)
{
	size_t	len;

	len = 0;
	if (lead >= 0xc2 && lead <= 0xdf)
		len = 2;
	else if (lead >= 0xe0 && lead <= 0xef)
		len = 3;
	else if (lead >= 0xf0 && lead <= 0xf4)
		len = 4;
	return (len);
}

/* 1 when c may be byte k of a sequence that starts with lead. Only the
** second byte has a narrower range: the well-formed ranges of Unicode's
** table 3-7, so an invalid sequence is cut where Python cuts it */
static bool	utf8_byte_ok(unsigned char lead, size_t k, unsigned char c)
{
	unsigned char	lo;
	unsigned char	hi;

	lo = 0x80;
	hi = 0xbf;
	if (k == 1 && lead == 0xe0)
		lo = 0xa0;
	else if (k == 1 && lead == 0xed)
		hi = 0x9f;
	else if (k == 1 && lead == 0xf0)
		lo = 0x90;
	else if (k == 1 && lead == 0xf4)
		hi = 0x8f;
	return (c >= lo && c <= hi);
}

/* 1. decode the unit at s (never empty) into *cp; return how many bytes
**    it took: one ASCII byte, a whole valid sequence, or the maximal
**    subpart of an invalid one, which becomes one U+FFFD */
static size_t	utf8_next(const unsigned char *s, uint32_t *cp)
{
	size_t	n;
	size_t	k;
	uint32_t	value;

	if (s[0] < 0x80)
	{
		*cp = s[0];
		return (1);
	}
	n = utf8_len(s[0]);
	if (n == 0)
	{
		*cp = 0xfffd;
		return (1);
	}
	k = 1;
	while (k < n && utf8_byte_ok(s[0], k, s[k]))
		k++;
	if (k != n)
	{
		*cp = 0xfffd;
		return (k);
	}
	/* the lead byte keeps the bits below its length marker */
	value = s[0] & (0xff >> (n + 1));
	for (k = 1; k < n; k++)
		value = (value << 6) | (s[k] & 0x3f);
	*cp = value;
	return (n);
}

/* one ASCII byte, escaped as Python's json.dumps does */
static void	json_put_ascii(t_text *t, char c)
{
	if (c == '"')
		text_put(t, "\\\"");
	else if (c == '\\')
		text_put(t, "\\\\");
	else if (c == '\b')
		text_put(t, "\\b");
	else if (c == '\f')
		text_put(t, "\\f");
	else if (c == '\n')
		text_put(t, "\\n");
	else if (c == '\r')
		text_put(t, "\\r");
	else if (c == '\t')
		text_put(t, "\\t");
	else if (c < 0x20 || c == 0x7f)
		text_putf(t, "\\u%04x", (unsigned int)c);
	else
		text_putn(t, &c, 1);
}

/* one code point as \uXXXX, or as a surrogate pair above U+FFFF */
static void	json_put_cp(t_text *t, uint32_t cp)
{
	uint32_t	rest;

	if (cp < 0x10000)
	{
		text_putf(t, "\\u%04x", (unsigned int)cp);
		return ;
	}
	rest = cp - 0x10000;
	text_putf(t, "\\u%04x\\u%04x",
		(unsigned int)(0xd800 + (rest >> 10)),
		(unsigned int)(0xdc00 + (rest & 0x3ff)));
}

/* an empty text over buf; cap counts the NUL, so buf needs cap bytes */
t_text	text_init(char *buf, size_t cap)
{
	t_text	t;

	assert(cap >= 1 && "text_init: cap must be at least 1");
	t.data = buf;
	t.cap = cap;
	t.len = 0;
	t.full = false;
	buf[0] = '\0';
	return (t);
}

/* appends the first n bytes of s; keeps what fits, then sets full */
void	text_putn(t_text *t, const char *s, size_t n)
{
	size_t	room;
	size_t	take;

	if (t->full)
		return ;
	room = t->cap - 1 - t->len;
	take = n;
	if (n > room)
	{
		take = room;
		t->full = true;
	}
	memcpy(t->data + t->len, s, take);
	t->len += take;
	t->data[t->len] = '\0';
}

void	text_put(t_text *t, const char *s)
{
	text_putn(t, s, strlen(s));
}

/* appends printf output; a result that doesn't fit is cut by vsnprintf */
void	text_putf(t_text *t, const char *fmt, ...)
{
	va_list	ap;
	size_t	room;
	int		n;

	if (t->full)
		return ;
	/* 1. print straight into the space left, NUL included */
	room = t->cap - t->len;
	va_start(ap, fmt);
	n = vsnprintf(t->data + t->len, room, fmt, ap);
	va_end(ap);
	/* 2. a failed print leaves the text incomplete */
	if (n < 0)
	{
		t->data[t->len] = '\0';
		t->full = true;
		return ;
	}
	/* 3. fits when n bytes plus the NUL fit in room */
	if ((size_t)n < room)
		t->len += (size_t)n;
	else
	{
		t->len = t->cap - 1;
		t->full = true;
	}
}

/* appends s as a JSON string, quotes included, as Python's json.dumps */
void	text_put_json(t_text *t, const char *s)
{
	const char	*p;
	uint32_t	cp;

	/* 1. opening quote */
	text_put(t, "\"");
	/* 2. each unit: an ASCII byte, or one code point of UTF-8 */
	p = s;
	while (*p != '\0')
	{
		p += utf8_next((const unsigned char *)p, &cp);
		if (cp < 0x80)
			json_put_ascii(t, (char)cp);
		else
			json_put_cp(t, cp);
	}
	/* 3. closing quote */
	text_put(t, "\"");
}

/* appends #rrggbb in lower case */
void	text_put_hex(t_text *t, t_rgb c)
{
	text_putf(t, "#%02x%02x%02x",
		(unsigned int)c.r, (unsigned int)c.g, (unsigned int)c.b);
}
