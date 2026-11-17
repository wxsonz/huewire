/* core/includes/includes.c: huewire's include lines in an app's own config
** text. core/includes/CONTRACT.md */
#include "includes.h"

/* not built yet: the swarm task builds it */
t_err	includes_add(const t_include_in *in, t_text *out)
{
	(void)in;
	(void)out;
	return (ERR_NOT_BUILT);
}

t_err	includes_remove(const t_include_in *in, t_text *out)
{
	(void)in;
	(void)out;
	return (ERR_NOT_BUILT);
}

bool	includes_has(const t_include_in *in)
{
	(void)in;
	return (false);
}
