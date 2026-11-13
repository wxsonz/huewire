/* tests/core/text/text_test.h: shared by the core/text tests (not a test).
** Opens a text and stops with "not built" when text_init is still a stub,
** so the other checks don't touch a NULL buffer. */
#ifndef TEXT_TEST_H
# define TEXT_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/text/text.h"

static inline t_text	tt_open(char *buf, size_t cap)
{
	t_text	t;

	memset(buf, 'X', cap);
	t = text_init(buf, cap);
	if (t.data != buf || t.cap != cap || t.len != 0 || t.full
		|| buf[0] != '\0')
	{
		fprintf(stderr, "FAIL: core/text not built: text_init(buf, %zu)"
			" gave data=%p cap=%zu len=%zu full=%d buf[0]=%d\n",
			cap, (void *)t.data, t.cap, t.len, (int)t.full, buf[0]);
		exit(1);
	}
	return (t);
}

/* 1 when t holds exactly want (len, data, NUL); else prints both */
static inline int	tt_is(const t_text *t, const char *want, const char *what)
{
	size_t	n;

	n = strlen(want);
	if (t->len == n && memcmp(t->data, want, n + 1) == 0)
		return (1);
	fprintf(stderr, "%s: got len %zu [%.*s], want len %zu [%s]\n", what,
		t->len, (int)(t->len < t->cap ? t->len : t->cap), t->data, n, want);
	return (0);
}

#endif
