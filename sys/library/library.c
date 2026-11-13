/* sys/library/library.c: stub (DESK-10); the worker fills in the bodies.
** sys/library/CONTRACT.md */
#include "library.h"

t_err	library_find(const char *name, t_text *path)
{
	(void)name;
	(void)path;
	return (ERR_NOT_BUILT);
}

t_err	library_load(const char *name, t_raw *out)
{
	(void)name;
	(void)out;
	return (ERR_NOT_BUILT);
}
