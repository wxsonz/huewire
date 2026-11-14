/* B6 (B5 for claude): a write that fails (the account's themes folder is
** a file): ERR_IO returned, err one line naming the target and the path,
** no "wrote" line. */
#include "apply_test.h"

int	main(void)
{
	static const char	*dir[] = {".claude"};
	static const t_accent	col[] = {ACCENT_RED};
	static const bool	mk[] = {true};
	t_config			c;
	t_schemes			s;
	t_tlog				t;
	char				path[PATH_MAX_LEN];
	FILE				*f;

	hw_session_begin();
	at_claude_config(&c, SIDE_DARK, 1, dir, col, mk);
	at_hpath(path, sizeof(path), ".claude/themes");
	f = fopen(path, "w");
	if (f == NULL)
		hw_skip("test setup: could not make the blocking file");
	fclose(f);
	s = at_single(9);
	at_log_init(&t);
	HW_CHECK(apply_run(at_claude(), &s, &t.log) == ERR_IO,
		"apply_run is not ERR_IO (files_write's error)");
	at_hpath(path, sizeof(path), ".claude/themes/huewire.json");
	HW_CHECK(at_names_besides(t.log.err.data, "claude", path),
		"err does not name the target (besides in the path)");
	HW_CHECK(strstr(t.log.err.data, path) != NULL, "err does not name the "
		"path");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says the file "
		"was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
