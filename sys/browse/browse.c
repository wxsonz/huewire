/* sys/browse/browse.c: every theme in browse order, and a theme's
** neighbour in it. sys/browse/CONTRACT.md */
#include "browse.h"
#include <stdlib.h>
#include <string.h>

/* not built yet: the swarm task builds it */
t_err	browse_build(t_accent accent, t_browse *out)
{
	(void)accent;
	memset(out, 0, sizeof(*out));
	return (ERR_NOT_BUILT);
}

void	browse_free(t_browse *b)
{
	free(b->names);
	free(b->entry);
	memset(b, 0, sizeof(*b));
}

uint32_t	browse_find(const t_browse *b, const char *name)
{
	(void)name;
	return (b->count);
}

uint32_t	browse_step(const t_browse *b, const char *name, int step)
{
	(void)b;
	(void)name;
	(void)step;
	return (0);
}
