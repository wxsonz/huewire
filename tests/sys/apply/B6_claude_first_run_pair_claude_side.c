/* B6 (B1 for claude): a pair renders the config's claude_side. With
** claude_side light (kde_side dark), the file is claude_render's with
** that config, not the one with claude_side dark. */
#include "apply_test.h"

int	main(void)
{
	static const char	*dir[] = {".claude"};
	static const t_accent	col[] = {ACCENT_MAGENTA};
	static const bool	mk[] = {true};
	t_config			c;
	t_config			dark;
	t_schemes			s;
	t_tlog				t;
	t_render			r;
	char				*rbuf;
	char				want[PATH_MAX_LEN + 64];

	hw_session_begin();
	at_claude_config(&c, SIDE_LIGHT, 1, dir, col, mk);
	s = at_pair(1, 2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	rbuf = at_crender(claude_render, "claude_render", &s, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 1, "the test's claude_render did not give 1 file");
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not exactly one wrote line");
	HW_CHECK(at_on_disk(&r), "huewire.json is not claude_render's with "
		"claude_side light");
	free(rbuf);
	dark = c;
	dark.claude_side = SIDE_DARK;
	rbuf = at_crender(claude_render, "claude_render", &s, &dark, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 1 && !at_on_disk(&r), "huewire.json is the dark "
		"side's (claude_side ignored)");
	free(rbuf);
	return (hw_done());
}
