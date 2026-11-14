/* B2: a process killed by signal N gives *status 128 + N.
** sys/exec/CONTRACT.md */
#include "exec_test.h"

static void	killed(int sig, const char *name)
{
	char	sh[64];
	char	what[64];

	snprintf(sh, sizeof(sh), "kill -%s $$; sleep 5", name);
	snprintf(what, sizeof(what), "SIG%s", name);
	et_run_is(what, (const char *[]){"sh", "-c", sh, NULL}, ERR_OK,
		128 + sig);
}

int	main(void)
{
	et_begin();
	killed(SIGHUP, "HUP");
	killed(SIGKILL, "KILL");
	killed(SIGUSR1, "USR1");
	killed(SIGTERM, "TERM");
	setenv("HUEWIRE_RECORD", "", 1);
	killed(SIGTERM, "TERM");
	et_no_child("killed");
	return (hw_done());
}
