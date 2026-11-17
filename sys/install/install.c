/* sys/install/install.c: each configured app made to read huewire's files,
** recorded; and put back. sys/install/CONTRACT.md */
#include "install.h"

/* not built yet: the swarm task builds them */
t_err	install_run(t_apply_log *log)
{
	(void)log;
	return (ERR_NOT_BUILT);
}

t_err	uninstall_run(t_apply_log *log)
{
	(void)log;
	return (ERR_NOT_BUILT);
}
