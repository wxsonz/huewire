/* B6 (B4 for claude): claude has no action, so nothing can fail or be
** missing: with PATH an empty folder and HUEWIRE_RECORD unset, the file
** is written, err is empty, reload_failed is false, ERR_OK. */
#include "apply_test.h"

int	main(void)
{
	static const char	*dir[] = {".claude"};
	static const t_accent	col[] = {ACCENT_BLUE};
	static const bool	mk[] = {true};
	t_config			c;
	t_schemes			s;
	t_tlog				t;
	t_render			r;
	char				*rbuf;
	char				want[PATH_MAX_LEN + 64];

	hw_session_begin();
	at_claude_config(&c, SIDE_DARK, 1, dir, col, mk);
	s = at_single(8);
	rbuf = at_crender(claude_render, "claude_render", &s, &c, &r);
	at_fake_path(NULL, 0, NULL, 0);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set with no action");
	HW_CHECK(at_same(t.log.err.data, "", "err"), "err is not empty");
	if (rbuf == NULL)
		return (hw_done());
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not exactly one wrote line");
	free(rbuf);
	return (hw_done());
}
