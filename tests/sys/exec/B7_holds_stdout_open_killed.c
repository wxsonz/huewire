/* B7: a process that never closes stdout is killed at 10 s, as B4:
** *status is 128 + 9 and the result ERR_IO. sys/exec/CONTRACT.md */
#include "exec_test.h"
#include "../../../core/text/text.h"

int	main(void)
{
	char	p[ET_PATH_LEN];
	char	body[ET_PATH_LEN + 128];
	char	buf[128];
	char	got[64];
	char	msg[256];
	double	t0;
	double	took;
	long	pid;
	t_text	out;

	et_begin();
	/* process ignores polite signals, holds stdout open */
	snprintf(body, sizeof(body),
		"trap '' TERM INT HUP\necho $$ > '%s'\nexec sleep 60",
		et_path(p, "pid"));
	et_tool("hwhangout", body);
	out = text_init(buf, sizeof(buf));
	t0 = et_now();
	et_read_is("sleeps 60 s holding stdout",
		(const char *[]){"hwhangout", NULL}, &out, ERR_IO, 128 + 9);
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
	return (hw_done());
}
