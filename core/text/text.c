/* core/text/text.c: stub (DESK-10); the worker fills in the bodies.
** core/text/CONTRACT.md */
#include "text.h"

t_text	text_init(char *buf, size_t cap)
{
	t_text	t;

	t.data = buf;
	t.cap = cap;
	t.len = 0;
	t.full = true;
	return (t);
}

void	text_put(t_text *t, const char *s)
{
	(void)t;
	(void)s;
}

void	text_putn(t_text *t, const char *s, size_t n)
{
	(void)t;
	(void)s;
	(void)n;
}

void	text_putf(t_text *t, const char *fmt, ...)
{
	(void)t;
	(void)fmt;
}

void	text_put_json(t_text *t, const char *s)
{
	(void)t;
	(void)s;
}

void	text_put_hex(t_text *t, t_rgb c)
{
	(void)t;
	(void)c;
}
