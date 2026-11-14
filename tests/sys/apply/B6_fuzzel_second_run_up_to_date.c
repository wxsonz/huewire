/* B6 (B2 for fuzzel): a second run with the same scheme: out "up to
** date", fuzzel/huewire.ini kept (mtime, inode), nothing recorded. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];
	struct stat	st;
	ino_t		ino;

	hw_session_begin();
	s = at_single(3);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	at_fpath(path, sizeof(path));
	ino = 0;
	if (stat(path, &st) == 0)
		ino = st.st_ino;
	at_age(path);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(at_untouched(path, ino), "fuzzel/huewire.ini was rewritten");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
