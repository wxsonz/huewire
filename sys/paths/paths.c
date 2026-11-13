/* sys/paths/paths.c: stub (DESK-10); the worker fills in the bodies.
** sys/paths/CONTRACT.md */
#include "paths.h"

t_err	paths_dir(t_xdg kind, t_text *out)
{
	(void)kind;
	(void)out;
	return (ERR_NOT_BUILT);
}

t_err	paths_data_dirs(t_text *out)
{
	(void)out;
	return (ERR_NOT_BUILT);
}
