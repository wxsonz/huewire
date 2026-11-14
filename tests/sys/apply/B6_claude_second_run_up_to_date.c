/* B6 (B2 for claude): a second run with the same scheme and config: out
** "up to date", both accounts' files kept (mtime, inode), nothing
** recorded. */
#include "apply_test.h"

int	main(void)
{
	static const char	*dir[] = {".claude", ".claude-b"};
	static const t_accent	col[] = {ACCENT_YELLOW, ACCENT_BLUE};
	static const bool	mk[] = {true, true};
	t_config			c;
	t_schemes			s;
	t_tlog				t;
	t_render			r;
	char				*rbuf;
	ino_t				ino[RENDER_FILES_MAX];
	uint32_t			i;

	hw_session_begin();
	at_claude_config(&c, SIDE_DARK, 2, dir, col, mk);
	s = at_single(3);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = at_crender(claude_render, "claude_render", &s, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "the test's claude_render did not give 2 files");
	at_age_all(&r, ino);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	for (i = 0; i < r.nfiles; i++)
		HW_CHECK(at_untouched(render_path(&r, i), ino[i]),
			"a claude theme was rewritten");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	free(rbuf);
	return (hw_done());
}
