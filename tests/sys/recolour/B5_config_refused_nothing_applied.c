/* B5: a config config_load refuses: its error and line, nothing applied. */
#include "recolour_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_config	c;
	char		ebuf[AT_ERR_CAP];
	t_text		e;
	t_err		want;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	at_write_config("accent = \"purple\"\ntargets = [\"tmux\"]\n");
	e = (t_text){ebuf, sizeof(ebuf), 0, false};
	ebuf[0] = '\0';
	want = config_load(&c, &e);
	HW_CHECK(want != ERR_OK && e.len > 0, "config_load does not refuse");
	s = at_single(12);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == want, "not its error");
	HW_CHECK(strstr(t.err, ebuf) != NULL, "err lacks config_load's line");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(t.out[0] == '\0', "out is not empty");
	rt_cpath(path, sizeof(path), "tmux");
	HW_CHECK(!at_exists(path), "tmux was applied");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
