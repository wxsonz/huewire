/* B6 (B2 for mako): a second run with the same pair: out "up to date",
** mako/huewire kept (mtime, inode), nothing run or recorded. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];
	struct stat	st;
	ino_t		ino;
	char		*rec;
	size_t		len;

	hw_session_begin();
	s = at_pair(3, 4);
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	at_mpath(path, sizeof(path));
	ino = 0;
	if (stat(path, &st) == 0)
		ino = st.st_ino;
	at_age(path);
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(at_untouched(path, ino), "mako/huewire was rewritten");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, AT_MACTION "\n", "record"),
		"the record does not hold exactly the first run's one action");
	free(rec);
	return (hw_done());
}
