/* core/scheme/scheme.c: stub (DESK-10); the worker fills in the bodies.
** core/scheme/CONTRACT.md */
#include "scheme.h"

bool	scheme_accent(const char *name, t_accent *out)
{
	(void)name;
	(void)out;
	return (false);
}

t_err	scheme_build(const t_raw *raw, t_accent accent, t_scheme *out)
{
	(void)raw;
	(void)accent;
	(void)out;
	return (ERR_NOT_BUILT);
}

void	scheme_json(const t_schemes *s, t_text *out)
{
	(void)s;
	out->full = true;
}
