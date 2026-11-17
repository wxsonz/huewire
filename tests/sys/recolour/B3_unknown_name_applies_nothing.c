/* B3: targets = ["tmux", "kitty"]: ERR_BAD_INPUT, err "huewire: config:
** unknown target 'kitty'", nothing applied (tmux comes first and is not). */
#include "recolour_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"kitty\"]\n");
	s = at_single(8);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_BAD_INPUT,
		"not ERR_BAD_INPUT");
	HW_CHECK(at_same(t.err, "huewire: config: unknown target 'kitty'\n",
		"err"), "err is not the unknown-target line");
	HW_CHECK(t.out[0] == '\0', "out is not empty");
	rt_cpath(path, sizeof(path), "tmux");
	HW_CHECK(!at_exists(path), "tmux was applied");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
