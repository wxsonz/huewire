/* B6 (B5 for yazi): a render that fails (a count of 0 or 3, which
** yazi_render refuses): ERR_BAD_INPUT returned, err one line naming
** yazi, nothing written. */
#include "apply_test.h"

static void	one(t_schemes s, const char *why)
{
	t_tlog		t;
	char		dir[PATH_MAX_LEN];

	at_log_init(&t);
	if (apply_run(at_yazi(), &s, &t.log) != ERR_BAD_INPUT)
		HW_CHECK(0, why);
	HW_CHECK(strstr(t.log.err.data, "yazi") != NULL,
		"err does not name the target");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file was "
		"written");
	snprintf(dir, sizeof(dir), "%s/yazi", getenv("XDG_CONFIG_HOME"));
	HW_CHECK(!at_exists(dir), "something was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
}

int	main(void)
{
	t_schemes	s;

	hw_session_begin();
	s = at_pair(1, 2);
	s.count = 0;
	one(s, "count 0: apply_run is not ERR_BAD_INPUT (yazi_render's)");
	s.count = 3;
	one(s, "count 3: apply_run is not ERR_BAD_INPUT (yazi_render's)");
	return (hw_done());
}
