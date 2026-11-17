/* sys/state/state.c: the chosen theme or pair, in a text file under
** XDG_STATE_HOME. sys/state/CONTRACT.md */
#include "state.h"
#include <string.h>

/* not built yet: the task that builds sys/state replaces these */
t_err	state_load(t_choice *out)
{
	memset(out, 0, sizeof(*out));
	return (ERR_NOT_BUILT);
}

t_err	state_save(const t_choice *c)
{
	(void)c;
	return (ERR_NOT_BUILT);
}
