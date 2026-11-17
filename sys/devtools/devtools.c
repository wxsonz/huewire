/* sys/devtools/devtools.c: one Runtime.evaluate per matching page over the
** DevTools protocol on 127.0.0.1. sys/devtools/CONTRACT.md */
#include "devtools.h"

/* not built yet: the task that builds sys/devtools replaces this */
t_err	devtools_evaluate(uint16_t port, const char *match, const char *expr,
			uint32_t *ok_pages)
{
	(void)port;
	(void)match;
	(void)expr;
	*ok_pages = 0;
	return (ERR_NOT_BUILT);
}
