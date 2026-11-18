/* sys/marks/marks.c: favourites, recent and hidden themes. Stubs until
** task 041 builds them (APP-10). sys/marks/CONTRACT.md */
#include "marks.h"

#include <string.h>

t_err	marks_load(t_marks *out)
{
	memset(out, 0, sizeof(*out));
	return (ERR_NOT_BUILT);
}

t_err	marks_save(const t_marks *m)
{
	(void)m;
	return (ERR_NOT_BUILT);
}

t_err	marks_apply(t_marks *m, t_mark_op op, const char *name)
{
	(void)m;
	(void)op;
	(void)name;
	return (ERR_NOT_BUILT);
}

t_err	marks_seen(t_marks *m, const char *name)
{
	(void)m;
	(void)name;
	return (ERR_NOT_BUILT);
}

t_mark	marks_of(const t_marks *m, const char *name)
{
	(void)m;
	(void)name;
	return (MARK_NONE);
}
