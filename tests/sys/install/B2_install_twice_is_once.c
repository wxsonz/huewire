/* B2: install twice = once: the second prints `already installed` per app,
** every file's bytes (and mtime/inode) unchanged. Also checks XDG tmux.conf
** precedence and deduplication of repeated targets. */
#include "install_test.h"

int	main(void)
{
	char		tmux_xdg[PATH_MAX_LEN];
	char		tmux_home[PATH_MAX_LEN];
	char		ghostty_cfg[PATH_MAX_LEN];
	char		mako_cfg[PATH_MAX_LEN];
	char		fuzzel_cfg[PATH_MAX_LEN];
	char		*bytes[4];
	size_t		lens[4];
	ino_t		inos[4];
	const char	*paths[4];
	struct stat	st;
	t_tlog		tl;
	char		want[32768];
	int			i;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\", \"mako\", \"fuzzel\", "
		"\"nvim\", \"tmux\"]\n");
	it_cpath(tmux_xdg, sizeof(tmux_xdg), "tmux/tmux.conf");
	it_write(tmux_xdg, "set -g mouse on\n", 16);
	at_hpath(tmux_home, sizeof(tmux_home), ".tmux.conf");
	it_write(tmux_home, "# home copy\n", 12);
	it_cpath(ghostty_cfg, sizeof(ghostty_cfg), "ghostty/config");
	it_write(ghostty_cfg, "font-size = 12\n", 15);
	it_cpath(mako_cfg, sizeof(mako_cfg), "mako/config");
	it_write(mako_cfg, "font=mono\n", 10);
	it_cpath(fuzzel_cfg, sizeof(fuzzel_cfg), "fuzzel/fuzzel.ini");
	it_write(fuzzel_cfg, "[main]\n", 7);

	/* 1. first install */
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "first install failed");
	snprintf(want, sizeof(want),
		"tmux: added source-file -q %s/tmux/huewire.conf to %s\n"
		"ghostty: added config-file = ?%s/ghostty/huewire.conf to %s\n"
		"mako: added include=%s/mako/huewire to %s\n"
		"fuzzel: added include=%s/fuzzel/huewire.ini to %s\n"
		"nvim: add colorscheme huewire to init.lua yourself\n",
		getenv("XDG_CONFIG_HOME"), tmux_xdg,
		getenv("XDG_CONFIG_HOME"), ghostty_cfg,
		getenv("XDG_CONFIG_HOME"), mako_cfg,
		getenv("XDG_CONFIG_HOME"), fuzzel_cfg);
	HW_CHECK(at_same(tl.out, want, "first install out"),
		"first install output mismatch");
	HW_CHECK(it_same_bytes(tmux_home, "# home copy\n", 12),
		"~/.tmux.conf was touched when XDG tmux.conf existed");

	/* 2. snapshot bytes and age every file */
	paths[0] = tmux_xdg;
	paths[1] = ghostty_cfg;
	paths[2] = mako_cfg;
	paths[3] = fuzzel_cfg;
	for (i = 0; i < 4; i++)
	{
		bytes[i] = at_read(paths[i], &lens[i]);
		HW_CHECK(bytes[i] != NULL, "missing file after first install");
		HW_CHECK(stat(paths[i], &st) == 0, "stat failed");
		inos[i] = st.st_ino;
		at_age(paths[i]);
	}

	/* 3. second install: already installed, files untouched */
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "second install failed");
	HW_CHECK(at_same(tl.out,
			"tmux: already installed\n"
			"ghostty: already installed\n"
			"mako: already installed\n"
			"fuzzel: already installed\n"
			"nvim: already installed\n",
			"second install out"),
		"second install should print already installed for all 5");
	for (i = 0; i < 4; i++)
	{
		HW_CHECK(it_same_bytes(paths[i], bytes[i], lens[i]),
			"second install changed file bytes");
		HW_CHECK(at_untouched(paths[i], inos[i]),
			"second install rewrote file");
		free(bytes[i]);
	}
	return (hw_done());
}
