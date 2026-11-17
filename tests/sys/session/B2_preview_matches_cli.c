/* B2: preview i at TIER_LIVE writes exactly what `huewire preview <name>`
** writes in a second, identical session folder (same files, same bytes,
** same record lines); the state file is unchanged. */
#include "session_test.h"

static void	setup_session_dir(const char *root)
{
	char	path[ST_PATH];

	st_init_root(root);
	snprintf(path, sizeof(path), "%s/config/huewire/config.toml", root);
	st_write_file(path,
		"accent = \"green\"\n"
		"targets = [\"ghostty\", \"tmux\", \"mako\", \"nvim\", \"yazi\"]\n");
	snprintf(path, sizeof(path), "%s/state/huewire/state", root);
	st_write_file(path, "theme alpha-start\n");
}

int	main(void)
{
	char		root_a[ST_ROOT];
	char		root_b[ST_ROOT];
	char		themes[ST_PATH];
	char		dirs[ST_PATH];
	char		state_path[ST_PATH];
	t_session	s;
	t_tlog		t;
	uint32_t	idx;
	char		*argv[4];
	char		*state_after;
	size_t		slen;

	hw_session_begin();
	snprintf(root_a, sizeof(root_a), "%s/a", g_hw_session);
	snprintf(root_b, sizeof(root_b), "%s/b", g_hw_session);
	setup_session_dir(root_a);
	setup_session_dir(root_b);
	snprintf(themes, sizeof(themes), "%s/shared/ghostty/themes/alpha-start",
		g_hw_session);
	st_write_file(themes,
		"background = #101418\nforeground = #d8dee9\npalette = 4=#4c78a8\n");
	snprintf(themes, sizeof(themes), "%s/shared/ghostty/themes/beta-target",
		g_hw_session);
	st_write_file(themes,
		"background = #1c1814\nforeground = #e8e0d8\npalette = 2=#59a14f\n");
	snprintf(dirs, sizeof(dirs), "%s/shared", g_hw_session);

	/* 1. session_preview in folder A */
	st_set_env(root_a, dirs);
	at_log_init(&t);
	HW_CHECK(session_open(&s, &t.log) == ERR_OK, "session_open");
	idx = browse_find(&s.browse, "beta-target");
	HW_CHECK(idx < s.browse.count, "beta-target in browse");
	at_log_init(&t);
	HW_CHECK(session_preview(&s, idx, TIER_LIVE, &t.log) == ERR_OK,
		"session_preview TIER_LIVE");
	HW_CHECK(t.err[0] == '\0' && !t.log.reload_failed, "preview no errors");
	session_close(&s);

	/* 2. `huewire preview beta-target` in identical folder B */
	argv[0] = getenv("HUEWIRE");
	argv[1] = "preview";
	argv[2] = "beta-target";
	argv[3] = NULL;
	HW_CHECK(st_run_cli(root_b, dirs, argv, NULL, 0) == 0,
		"huewire preview exit 0");

	/* 3. compare all written files, record lines, and state file */
	st_compare_trees(root_a, root_b);
	snprintf(state_path, sizeof(state_path), "%s/state/huewire/state", root_a);
	state_after = at_read(state_path, &slen);
	HW_CHECK(state_after != NULL
		&& strcmp(state_after, "theme alpha-start\n") == 0,
		"state file unchanged after preview");
	free(state_after);
	return (hw_done());
}
