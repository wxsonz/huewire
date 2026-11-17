/* B7: install records (dir) each missing folder above apply_paths' paths
** (single and pair), up to an XDG base or HOME (not them), once; a second
** install keeps the first record's dirs (B1). uninstall, after the generated
** files, rmdirs each deepest first; a non-empty or pre-existing folder stays
** with no error. sys/install/CONTRACT.md */
#include "install_test.h"
#include <errno.h>

static int	has_dir(const t_record *rec, const char *path)
{
	uint32_t	i;

	for (i = 0; i < rec->ndir; i++)
	{
		if (strcmp(rec->dir[i], path) == 0)
			return (1);
	}
	return (0);
}

static void	test_clean_uninstall_all_targets(void)
{
	static const t_target	targets[TARGET_COUNT] = {
		TARGET_TMUX, TARGET_GHOSTTY, TARGET_MAKO, TARGET_FUZZEL,
		TARGET_YAZI, TARGET_CLAUDE, TARGET_NVIM, TARGET_HERMES,
		TARGET_SPICETIFY, TARGET_KDE
	};
	char					cfg[PATH_MAX_LEN + 256];
	char					p[PATH_MAX_LEN];
	t_schemes				pair;
	t_schemes				single;
	t_record				rec;
	t_tlog					tl;
	size_t					i;

	hw_session_begin();
	snprintf(p, sizeof(p), "%s/sysdata", g_hw_session);
	mkdir(p, 0755);
	setenv("XDG_DATA_DIRS", p, 1);

	snprintf(cfg, sizeof(cfg),
		"targets = [\"tmux\", \"ghostty\", \"mako\", \"fuzzel\", \"yazi\", "
		"\"claude\", \"nvim\", \"hermes\", \"spicetify\", \"kde\"]\n"
		"hermes_home = \"%s/hh\"\nhermes_skin = \"mine\"\n",
		getenv("HOME"));
	at_write_config(cfg);
	at_hpath(p, sizeof(p), ".claude");
	mkdir(p, 0755);
	at_hpath(p, sizeof(p), "hh/skins/mine.yaml");
	it_write(p, "ui_accent: '#ff0000'\n", 21);

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install_run failed");

	/* verify recorded missing dirs per app */
	HW_CHECK(record_load("tmux", &rec) == ERR_OK && rec.ndir == 1,
		"tmux ndir != 1");
	it_cpath(p, sizeof(p), "tmux");
	HW_CHECK(has_dir(&rec, p), "tmux missing dir not recorded");

	HW_CHECK(record_load("nvim", &rec) == ERR_OK && rec.ndir == 4,
		"nvim ndir != 4");
	it_cpath(p, sizeof(p), "nvim/colors");
	HW_CHECK(has_dir(&rec, p), "nvim/colors not recorded");
	it_cpath(p, sizeof(p), "nvim");
	HW_CHECK(has_dir(&rec, p), "nvim not recorded");

	HW_CHECK(record_load("yazi", &rec) == ERR_OK && rec.ndir == 5,
		"yazi ndir != 5");
	HW_CHECK(record_load("claude", &rec) == ERR_OK && rec.ndir == 1,
		"claude ndir != 1");
	HW_CHECK(record_load("spicetify", &rec) == ERR_OK && rec.ndir == 3,
		"spicetify ndir != 3");
	HW_CHECK(record_load("kde", &rec) == ERR_OK && rec.ndir == 6,
		"kde ndir != 6");
	HW_CHECK(record_load("hermes", &rec) == ERR_OK && rec.ndir == 0,
		"hermes ndir != 0");

	/* set both pair and single schemes across all targets */
	pair = at_pair(1, 2);
	single = at_single(3);
	for (i = 0; i < TARGET_COUNT; i++)
	{
		at_log_init(&tl);
		HW_CHECK(apply_run(targets[i], &pair, &tl.log) == ERR_OK,
			"apply pair failed");
		at_log_init(&tl);
		HW_CHECK(apply_run(targets[i], &single, &tl.log) == ERR_OK,
			"apply single failed");
	}

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall_run failed");

	/* none of the folders created by install or set remain */
	it_cpath(p, sizeof(p), "tmux");
	HW_CHECK(!at_exists(p), "empty tmux/ stayed");
	it_cpath(p, sizeof(p), "ghostty");
	HW_CHECK(!at_exists(p), "empty ghostty/ stayed");
	it_cpath(p, sizeof(p), "mako");
	HW_CHECK(!at_exists(p), "empty mako/ stayed");
	it_cpath(p, sizeof(p), "fuzzel");
	HW_CHECK(!at_exists(p), "empty fuzzel/ stayed");
	it_cpath(p, sizeof(p), "yazi");
	HW_CHECK(!at_exists(p), "empty yazi/ stayed");
	it_cpath(p, sizeof(p), "nvim");
	HW_CHECK(!at_exists(p), "empty nvim/ stayed");
	it_cpath(p, sizeof(p), "spicetify");
	HW_CHECK(!at_exists(p), "empty spicetify/ stayed");
	at_hpath(p, sizeof(p), ".claude/themes");
	HW_CHECK(!at_exists(p), "empty .claude/themes/ stayed");
	snprintf(p, sizeof(p), "%s/color-schemes", getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(p), "empty color-schemes/ stayed");
	snprintf(p, sizeof(p), "%s/plasma", getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(p), "empty plasma/ stayed");
	it_cache_path(p, sizeof(p), "huewire");
	HW_CHECK(!at_exists(p), "empty cache/huewire/ stayed");

	/* base folders and existing user folders stay */
	HW_CHECK(at_exists(getenv("XDG_CONFIG_HOME")), "XDG_CONFIG_HOME removed");
	HW_CHECK(at_exists(getenv("XDG_DATA_HOME")), "XDG_DATA_HOME removed");
	HW_CHECK(at_exists(getenv("XDG_CACHE_HOME")), "XDG_CACHE_HOME removed");
	at_hpath(p, sizeof(p), ".claude");
	HW_CHECK(at_exists(p), ".claude removed");
	hw_session_end();
}

static void	test_nonempty_existing_and_second_install(void)
{
	char		p[PATH_MAX_LEN];
	char		mine[PATH_MAX_LEN];
	t_schemes	single;
	t_record	rec;
	t_tlog		tl;

	hw_session_begin();
	at_write_config("targets = [\"mako\", \"nvim\"]\n");
	/* mako/ already exists empty before install; nvim/ does not */
	it_cpath(p, sizeof(p), "mako");
	mkdir(p, 0755);

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "first install failed");
	HW_CHECK(record_load("mako", &rec) == ERR_OK && rec.ndir == 0,
		"pre-existing mako/ should not be recorded");
	HW_CHECK(record_load("nvim", &rec) == ERR_OK && rec.ndir == 4,
		"nvim ndir != 4");

	/* put a user file in nvim/colors, then install again (B1 keeps dirs) */
	it_cpath(mine, sizeof(mine), "nvim/colors/mine.vim");
	it_write(mine, "\" mine\n", 7);
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "second install failed");
	HW_CHECK(record_load("nvim", &rec) == ERR_OK && rec.ndir == 4,
		"second install overwrote nvim dirs");

	single = at_single(1);
	at_log_init(&tl);
	HW_CHECK(apply_run(TARGET_MAKO, &single, &tl.log) == ERR_OK, "apply mako");
	at_log_init(&tl);
	HW_CHECK(apply_run(TARGET_NVIM, &single, &tl.log) == ERR_OK, "apply nvim");

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");

	/* nvim/colors stays (non-empty) and keeps nvim/; nvim/lua is gone */
	it_cpath(p, sizeof(p), "nvim/lua");
	HW_CHECK(!at_exists(p), "empty nvim/lua/ stayed");
	it_cpath(p, sizeof(p), "nvim/colors");
	HW_CHECK(at_exists(p), "non-empty nvim/colors/ was removed");
	HW_CHECK(it_same_bytes(mine, "\" mine\n", 7), "user file in nvim/colors");
	it_cpath(p, sizeof(p), "nvim");
	HW_CHECK(at_exists(p), "non-empty nvim/ was removed");
	/* pre-existing mako/ stays even though now empty */
	it_cpath(p, sizeof(p), "mako");
	HW_CHECK(at_exists(p), "pre-existing mako/ was removed");
	hw_session_end();
}

static void	test_xdg_base_not_recorded(void)
{
	char		data_base[PATH_MAX_LEN];
	char		p[PATH_MAX_LEN];
	t_schemes	single;
	t_record	rec;
	t_tlog		tl;

	hw_session_begin();
	/* XDG_DATA_HOME unset -> $HOME/.local/share, which does not exist yet */
	unsetenv("XDG_DATA_HOME");
	at_hpath(data_base, sizeof(data_base), ".local/share");
	HW_CHECK(!at_exists(data_base), "test setup: .local/share exists");
	at_write_config("targets = [\"kde\"]\n");

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install kde failed");
	HW_CHECK(record_load("kde", &rec) == ERR_OK && rec.ndir == 6,
		"kde ndir != 6");
	HW_CHECK(!has_dir(&rec, data_base), "XDG_DATA_HOME base was recorded");
	at_hpath(p, sizeof(p), ".local");
	HW_CHECK(!has_dir(&rec, p), "parent above XDG base was recorded");

	single = at_single(2);
	at_log_init(&tl);
	HW_CHECK(apply_run(TARGET_KDE, &single, &tl.log) == ERR_OK, "apply kde");
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall kde failed");
	HW_CHECK(at_exists(data_base), "XDG_DATA_HOME base was removed");
	at_hpath(p, sizeof(p), ".local/share/color-schemes");
	HW_CHECK(!at_exists(p), "color-schemes stayed");
	at_hpath(p, sizeof(p), ".local/share/plasma");
	HW_CHECK(!at_exists(p), "plasma stayed");
	hw_session_end();
}

int	main(void)
{
	test_clean_uninstall_all_targets();
	test_nonempty_existing_and_second_install();
	test_xdg_base_not_recorded();
	return (hw_done());
}
