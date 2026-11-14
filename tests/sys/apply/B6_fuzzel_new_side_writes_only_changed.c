/* B6 (B3 for fuzzel): fuzzel renders one side of a pair (dark until
** g-06). A pair, then a new light side: "up to date", file kept. Then a
** new dark side: the file written, "wrote" only, no "ran". */
#include "apply_test.h"

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_schemes	c;
	t_tlog		t;
	char		path[PATH_MAX_LEN];
	char		want[PATH_MAX_LEN + 64];
	struct stat	st;
	ino_t		ino;

	hw_session_begin();
	a = at_pair(10, 20);
	b = at_pair(30, 20);
	c = at_pair(30, 40);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	at_fpath(path, sizeof(path));
	ino = 0;
	if (stat(path, &st) == 0)
		ino = st.st_ino;
	at_age(path);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &b, &t.log) == ERR_OK,
		"second apply_run (new light side) is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out after a new light "
		"side"), "a new light side changed fuzzel's file (pair_side is dark)");
	HW_CHECK(at_untouched(path, ino), "fuzzel/huewire.ini was rewritten for "
		"a new light side");
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &c, &t.log) == ERR_OK,
		"third apply_run (new dark side) is not ERR_OK");
	snprintf(want, sizeof(want), "wrote %s\n", path);
	HW_CHECK(at_same(t.log.out.data, want, "out after a new dark side"),
		"out is not exactly the wrote line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_untouched(path, ino), "fuzzel/huewire.ini was not rewritten");
	HW_CHECK(at_is_render(fuzzel_render, "fuzzel_render", &c, path),
		"fuzzel/huewire.ini is not the new dark side's render");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
