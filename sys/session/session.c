/* sys/session/session.c: one browse in the window. Stubs until task 033
** builds them (APP-10). sys/session/CONTRACT.md */
#include "session.h"

#include <string.h>

t_err	session_open(t_session *out, t_apply_log *log)
{
	(void)log;
	memset(out, 0, sizeof(*out));
	return (ERR_NOT_BUILT);
}

void	session_close(t_session *s)
{
	browse_free(&s->browse);
	memset(s, 0, sizeof(*s));
}

t_err	session_preview(const t_session *s, uint32_t i, t_tier upto,
			t_apply_log *log)
{
	(void)s;
	(void)i;
	(void)upto;
	(void)log;
	return (ERR_NOT_BUILT);
}

t_err	session_commit(const t_session *s, uint32_t i, t_apply_log *log)
{
	(void)s;
	(void)i;
	(void)log;
	return (ERR_NOT_BUILT);
}

t_err	session_cancel(const t_session *s, t_apply_log *log)
{
	(void)s;
	(void)log;
	return (ERR_NOT_BUILT);
}
