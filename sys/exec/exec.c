/* sys/exec/exec.c: stub (DESK-10); the worker fills in the body.
** sys/exec/CONTRACT.md */
#include "exec.h"

t_err	exec_run(const char *const *argv, int *status)
{
	(void)argv;
	*status = 0;
	return (ERR_NOT_BUILT);
}
