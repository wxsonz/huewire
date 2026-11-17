/* B3: commit i = `huewire set <name>` in a second, identical session
** folder (the same files and record lines); then `huewire current` prints
** the name. */
#include "session_test.h"

static void	setup_session_dir(const char *root)
{
	char	path[ST_PATH];

	st_init_root(root);
	snprintf(path, sizeof(path), "%s/config/huewire/config.toml", root);
	st_write_file(path,
		"accent = \"cyan\"\n"
		"targets = [\"ghostty\", \"tmux\", \"yazi\", \"nvim\"]\n");
}

int	main(void)
{
	char		root_a[ST_ROOT];
	char		root_b[ST_ROOT];
	char		themes[ST_PATH];
	char		dirs[ST_PATH];
	t_session	s;
	t_tlog		t;
	uint32_t	idx;
	char		*argv[4];
	char		cur_out[512];

	hw_session_begin();
	snprintf(root_a, sizeof(root_a), "%s/a", g_hw_session);
	snprintf(root_b, sizeof(root_b), "%s/b", g_hw_session);
	setup_session_dir(root_a);
	setup_session_dir(root_b);
	snprintf(themes, sizeof(themes), "%s/shared/ghostty/themes/gamma-one",
		g_hw_session);
	st_write_file(themes,
		"background = #12161c\nforeground = #e0e4e8\npalette = 6=#499894\n");
	snprintf(themes, sizeof(themes), "%s/shared/ghostty/themes/delta two",
		g_hw_session);
	st_write_file(themes,
		"background = #1e2028\nforeground = #d4d8e0\npalette = 6=#76b7b2\n");
	snprintf(dirs, sizeof(dirs), "%s/shared", g_hw_session);

	/* 1. session_commit in folder A */
	st_set_env(root_a, dirs);
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "session_open");
	idx = browse_find(&s.browse, "delta two");
	HW_CHECK(idx < s.browse.count, "delta two in browse");
	at_log_init(&t);
	HW_CHECK(session_commit(&s, idx, &t.log) == ERR_OK, "session_commit");
	HW_CHECK(t.err[0] == '\0' && !t.log.reload_failed, "commit no errors");
	session_close(&s);

	/* 2. `huewire set "delta two"` in identical folder B */
	argv[0] = getenv("HUEWIRE");
	argv[1] = "set";
	argv[2] = "delta two";
	argv[3] = NULL;
	HW_CHECK(st_run_cli(root_b, dirs, argv, NULL, 0) == 0,
		"huewire set exit 0");

	/* 3. compare all written files (including state) and record lines */
	st_compare_trees(root_a, root_b);

	/* 4. `huewire current` in folder A prints the committed theme name */
	argv[1] = "current";
	argv[2] = NULL;
	cur_out[0] = '\0';
	HW_CHECK(st_run_cli(root_a, dirs, argv, cur_out, sizeof(cur_out)) == 0,
		"huewire current exit 0");
	HW_CHECK(strcmp(cur_out, "delta two\n") == 0,
		"huewire current prints committed theme");
	return (hw_done());
}
