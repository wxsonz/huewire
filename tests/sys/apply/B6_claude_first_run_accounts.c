/* B6 (B1 for claude): first run (one scheme), config.toml naming three
** accounts, two of them there: one themes/huewire.json per existing
** account, in config order, with claude_render's bytes (the config as
** given); none for the missing one; "wrote" lines only, no "ran". */
#include "apply_test.h"

int	main(void)
{
	static const char	*dir[] = {".claude", ".claude-b", "missing"};
	static const t_accent	col[] = {ACCENT_RED, ACCENT_CYAN, ACCENT_GREEN};
	static const bool	mk[] = {true, true, false};
	t_config			c;
	t_schemes			s;
	t_tlog				t;
	t_render			r;
	char				*rbuf;
	char				want[2 * PATH_MAX_LEN + 64];
	char				path[PATH_MAX_LEN];

	hw_session_begin();
	at_claude_config(&c, SIDE_DARK, 3, dir, col, mk);
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_hpath(path, sizeof(path), ".claude/themes/huewire.json");
	HW_CHECK(at_exists(path), "~/.claude/themes/huewire.json not written");
	at_hpath(path, sizeof(path), ".claude-b/themes/huewire.json");
	HW_CHECK(at_exists(path), "~/.claude-b/themes/huewire.json not written");
	at_hpath(path, sizeof(path), "missing");
	HW_CHECK(!at_exists(path), "a missing account's folder was made");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	rbuf = at_crender(claude_render, "claude_render", &s, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "the test's claude_render did not give 2 files");
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not one wrote line per account, in config order, and no ran");
	HW_CHECK(at_on_disk(&r), "the files are not claude_render's bytes "
		"(with the config's accounts and colours)");
	free(rbuf);
	return (hw_done());
}
