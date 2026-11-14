/* sys/apply/apply.c: stub (DESK-10); the worker fills in the bodies.
** sys/apply/CONTRACT.md */
#include "apply.h"

bool	apply_target_named(const char *name, t_target *out)
{
	(void)name;
	(void)out;
	return (false);
}

t_err	apply_run(t_target t, const t_schemes *s, t_apply_log *log)
{
	(void)t;
	(void)s;
	(void)log;
	return (ERR_NOT_BUILT);
}
