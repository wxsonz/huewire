/* B6 (B3 for claude): only some files changed: two accounts, then the
** same scheme with the second account's colour changed in config.toml:
** the "wrote" line for its file only; the first account's file kept. */
#include "apply_test.h"

int	main(void)
{
	static const char	*dir[] = {".claude", ".claude-b"};
	static const t_accent	col1[] = {ACCENT_RED, ACCENT_CYAN};
	static const t_accent	col2[] = {ACCENT_RED, ACCENT_MAGENTA};
	static const bool	mk[] = {true, true};
	t_config			c;
	t_schemes			s;
	t_tlog				t;
	t_render			r;
	char				*rbuf;
	char				want[PATH_MAX_LEN + 64];
	ino_t				ino[RENDER_FILES_MAX];

	hw_session_begin();
	at_claude_config(&c, SIDE_DARK, 2, dir, col1, mk);
	s = at_single(6);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = at_crender(claude_render, "claude_render", &s, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "the test's claude_render did not give 2 files");
	at_age_all(&r, ino);
	free(rbuf);
	at_claude_config(&c, SIDE_DARK, 2, dir, col2, mk);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_OK,
		"second apply_run (new account colour) is not ERR_OK");
	rbuf = at_crender(claude_render, "claude_render", &s, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	at_wrote_lines(&r, 0x2u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not the second account's wrote line only");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(at_untouched(render_path(&r, 0), ino[0]),
		"the first account's file was rewritten");
	HW_CHECK(!at_untouched(render_path(&r, 1), ino[1]),
		"the second account's file was not rewritten");
	HW_CHECK(at_on_disk(&r), "the files are not the new config's render");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	free(rbuf);
	return (hw_done());
}
