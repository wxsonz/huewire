/* B2: a second run with the same schemes: "tmux: up to date" and "yazi: up
** to date", nothing written or recorded again. */
#include "recolour_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];
	ino_t		ino;
	struct stat	st;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"yazi\"]\n");
	s = at_single(7);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK, "first run failed");
	at_path(path, sizeof(path), "huewire.conf");
	stat(path, &st);
	ino = st.st_ino;
	at_age(path);
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK, "second failed");
	HW_CHECK(at_same(t.out, "tmux: up to date\nyazi: up to date\n",
		"second run's out"), "out is not the two up to date lines");
	HW_CHECK(at_untouched(path, ino), "tmux's file was rewritten");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	HW_CHECK(t.err[0] == '\0' && !t.log.reload_failed, "err or reload_failed");
	return (hw_done());
}
