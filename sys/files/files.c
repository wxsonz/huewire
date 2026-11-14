/* sys/files/files.c: stub (DESK-10); the worker fills in the body.
** sys/files/CONTRACT.md */
#include "files.h"

t_err	files_write(const char *path, const char *data, size_t len,
			bool *changed)
{
	(void)path;
	(void)data;
	(void)len;
	*changed = false;
	return (ERR_NOT_BUILT);
}
