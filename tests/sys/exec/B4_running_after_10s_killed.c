/* B4: a process still running after 10 s is killed: *status 128 + 9, the
** result ERR_IO; one that ends sooner is left alone.
** sys/exec/CONTRACT.md */
#include "exec_test.h"

int	main(void)
{
	char	p[ET_PATH_LEN];
	char	body[ET_PATH_LEN + 128];
	char	got[64];
	char	msg[256];
	double	t0;
	double	took;
	long	pid;

	et_begin();
	/* it ignores the polite signals: only SIGKILL ends it */
	snprintf(body, sizeof(body),
		"trap '' TERM INT HUP\necho $$ > '%s'\nexec sleep 60",
		et_path(p, "pid"));
	et_tool("hwhang", body);
	t0 = et_now();
	et_run_is("sleeps 60 s", (const char *[]){"hwhang", NULL}, ERR_IO,
		128 + 9);
	took = et_now() - t0;
	snprintf(msg, sizeof(msg), "returned after %.1f s, want about 10 s",
		took);
	HW_CHECK(took >= 9.5 && took < 20.0, msg);
	if (et_read("pid", got, sizeof(got)) > 0)
	{
		pid = strtol(got, NULL, 10);
		snprintf(msg, sizeof(msg), "process %ld still exists", pid);
		HW_CHECK(pid > 0 && kill((pid_t)pid, 0) != 0 && errno == ESRCH,
			msg);
		if (pid > 0)
			kill((pid_t)pid, SIGKILL);
	}
	et_no_child("killed after 10 s");
	/* under the limit: not killed */
	t0 = et_now();
	et_run_is("sleeps 3 s", (const char *[]){"sh", "-c", "sleep 3; exit 4",
		NULL}, ERR_OK, 4);
	took = et_now() - t0;
	snprintf(msg, sizeof(msg), "sleep 3 took %.1f s", took);
	HW_CHECK(took >= 2.5 && took < 9.0, msg);
	et_no_child("ends under the limit");
	return (hw_done());
}
