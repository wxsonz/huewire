/* B6 (B3 for claude): claude_side dark. A pair, then a new light side:
** "up to date", file kept. Then a new dark side: the file written, its
** "wrote" line only, no "ran". */
#include "apply_test.h"

int	main(void)
{
	static const char	*dir[] = {".claude"};
	static const t_accent	col[] = {ACCENT_GREEN};
	static const bool	mk[] = {true};
	t_config			c;
	t_schemes			a;
	t_schemes			b;
	t_schemes			d;
	t_tlog				t;
	t_render			r;
	char				*rbuf;
	char				want[PATH_MAX_LEN + 64];
	ino_t				ino[RENDER_FILES_MAX];

	hw_session_begin();
	at_claude_config(&c, SIDE_DARK, 1, dir, col, mk);
	a = at_pair(10, 20);
	b = at_pair(30, 20);
	d = at_pair(30, 40);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = at_crender(claude_render, "claude_render", &a, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	at_age_all(&r, ino);
	free(rbuf);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &b, &t.log) == ERR_OK,
		"second apply_run (new light side) is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out after a new light "
		"side"), "a new light side changed claude's file (claude_side dark)");
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &d, &t.log) == ERR_OK,
		"third apply_run (new dark side) is not ERR_OK");
	rbuf = at_crender(claude_render, "claude_render", &d, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out after a new dark side"),
		"out is not exactly the wrote line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_untouched(render_path(&r, 0), ino[0]),
		"huewire.json was not rewritten");
	HW_CHECK(at_on_disk(&r), "huewire.json is not the new dark side's render");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	free(rbuf);
	return (hw_done());
}
