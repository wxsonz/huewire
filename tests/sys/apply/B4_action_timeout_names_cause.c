/* B4 (the timeout path): an action still running after sys/exec's limit
** (10 s, its B4) is killed: exec_run gives ERR_IO with status 137. The
** contract is silent on the err text; the code says "timed out" and the exit
** code: "huewire: tmux: <args> timed out (exit 137)". apply_run is ERR_OK,
** reload_failed set, one err line, the file is written. The fake tmux is a
** script that sleeps 60 s (so this test takes about 10 s). */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		ran[700];
	char		want[PATH_MAX_LEN * 2 + 96];
	char		action[PATH_MAX_LEN * 2];
	char		script[700];
	char		path[PATH_MAX_LEN];
	FILE		*f;
	double		t0;
	double		took;
	struct timespec	ts;

	hw_session_begin();
	at_fake_path("tmux", 0, ran, sizeof(ran));
	snprintf(script, sizeof(script), "%s/bin/tmux", g_hw_session);
	f = fopen(script, "w");
	if (f == NULL)
		hw_skip("test setup: could not write the fake tmux");
	fprintf(f, "#!/bin/sh\ntrap '' TERM INT HUP\nexec /bin/sleep 60\n");
	fclose(f);
	chmod(script, 0755);
	/* PATH is only the fake folder: sleep is run by its full path */
	if (access("/bin/sleep", X_OK) != 0)
		hw_skip("test setup: no /bin/sleep");
	s = at_single(10);
	at_log_init(&t);
	clock_gettime(CLOCK_MONOTONIC, &ts);
	t0 = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
	HW_CHECK(apply_run(at_tmux(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK when an action times out");
	clock_gettime(CLOCK_MONOTONIC, &ts);
	took = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9 - t0;
	HW_CHECK(took >= 9.0 && took < 30.0, "the action was not killed at 10 s");
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	at_action(action, sizeof(action));
	snprintf(want, sizeof(want), "huewire: tmux: %s timed out (exit 137)\n",
		action);
	HW_CHECK(at_same(t.log.err.data, want, "err"),
		"err does not say the action timed out, with exit 137");
	HW_CHECK(strstr(t.log.out.data, "ran ") == NULL, "out says ran");
	at_path(path, sizeof(path), "huewire.conf");
	HW_CHECK(at_exists(path), "huewire.conf not written");
	return (hw_done());
}
