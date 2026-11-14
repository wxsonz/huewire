/* B6 (B5 for ghostty): a render that fails (a count of 0 or 3, or a
** config dir holding ',', which ghostty_render refuses): ERR_BAD_INPUT
** returned, err one line naming ghostty, nothing written or run. */
#include "apply_test.h"

static void	one(t_schemes s, const char *why)
{
	t_tlog		t;
	char		dir[PATH_MAX_LEN];

	at_log_init(&t);
	if (apply_run(at_ghostty(), &s, &t.log) != ERR_BAD_INPUT)
		HW_CHECK(0, why);
	HW_CHECK(strstr(t.log.err.data, "ghostty") != NULL,
		"err does not name the target");
	HW_CHECK(t.log.err.len > 0 && t.log.err.data[t.log.err.len - 1] == '\n'
		&& strchr(t.log.err.data, '\n') == t.log.err.data + t.log.err.len - 1,
		"err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file was "
		"written");
	HW_CHECK(strstr(t.log.out.data, "ran ") == NULL, "out says an action ran");
	snprintf(dir, sizeof(dir), "%s/ghostty", getenv("XDG_CONFIG_HOME"));
	HW_CHECK(!at_exists(dir), "something was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
}

int	main(void)
{
	t_schemes	s;
	char		comma[700];

	hw_session_begin();
	s = at_pair(1, 2);
	s.count = 0;
	one(s, "count 0: apply_run is not ERR_BAD_INPUT (ghostty_render's)");
	s.count = 3;
	one(s, "count 3: apply_run is not ERR_BAD_INPUT (ghostty_render's)");
	snprintf(comma, sizeof(comma), "%s/con,fig", g_hw_session);
	mkdir(comma, 0755);
	setenv("XDG_CONFIG_HOME", comma, 1);
	one(at_pair(1, 2), "config dir with ',': apply_run is not ERR_BAD_INPUT");
	return (hw_done());
}
