/* B6 (B5 for claude): a render that fails (a count of 0 or 3, which
** claude_render refuses), with an account there: ERR_BAD_INPUT returned,
** err one line naming claude, nothing written. */
#include "apply_test.h"

static void	one(t_schemes s, const char *why)
{
	t_tlog		t;
	char		dir[PATH_MAX_LEN];

	at_log_init(&t);
	if (apply_run(at_claude(), &s, &t.log) != ERR_BAD_INPUT)
		HW_CHECK(0, why);
	HW_CHECK(strstr(t.log.err.data, "claude") != NULL,
		"err does not name the target");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file was "
		"written");
	at_hpath(dir, sizeof(dir), ".claude/themes");
	HW_CHECK(!at_exists(dir), "something was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
}

int	main(void)
{
	static const char	*dir[] = {".claude"};
	static const t_accent	col[] = {ACCENT_RED};
	static const bool	mk[] = {true};
	t_config			c;
	t_schemes			s;

	hw_session_begin();
	at_claude_config(&c, SIDE_DARK, 1, dir, col, mk);
	s = at_pair(1, 2);
	s.count = 0;
	one(s, "count 0: apply_run is not ERR_BAD_INPUT (claude_render's)");
	s.count = 3;
	one(s, "count 3: apply_run is not ERR_BAD_INPUT (claude_render's)");
	return (hw_done());
}
