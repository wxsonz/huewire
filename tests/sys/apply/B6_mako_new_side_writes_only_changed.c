/* B6 (B3 for mako): mako renders one side of a pair (dark until g-06).
** A pair, then a new light side: nothing changed, "up to date", nothing
** run. Then a new dark side: mako/huewire written, the action runs. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_schemes	c;
	t_tlog		t;
	char		path[PATH_MAX_LEN];
	char		want[PATH_MAX_LEN * 2 + 64];
	struct stat	st;
	ino_t		ino;
	char		*rec;
	size_t		len;

	hw_session_begin();
	a = at_pair(10, 20);
	b = at_pair(30, 20);
	c = at_pair(30, 40);
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	at_mpath(path, sizeof(path));
	ino = 0;
	if (stat(path, &st) == 0)
		ino = st.st_ino;
	at_age(path);
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &b, &t.log) == ERR_OK,
		"second apply_run (new light side) is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out after a new light "
		"side"), "a new light side changed mako's file (pair_side is dark)");
	HW_CHECK(at_untouched(path, ino), "mako/huewire was rewritten for a new "
		"light side");
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &c, &t.log) == ERR_OK,
		"third apply_run (new dark side) is not ERR_OK");
	snprintf(want, sizeof(want), "wrote %s\nran " AT_MACTION "\n", path);
	HW_CHECK(at_same(t.log.out.data, want, "out after a new dark side"),
		"out is not the wrote line, then the ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_untouched(path, ino), "mako/huewire was not rewritten");
	HW_CHECK(at_is_render(mako_render, "mako_render", &c, path),
		"mako/huewire is not the new dark side's render");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, AT_MACTION "\n" AT_MACTION "\n",
		"record"), "the record does not hold the action for runs 1 and 3 only");
	free(rec);
	return (hw_done());
}
