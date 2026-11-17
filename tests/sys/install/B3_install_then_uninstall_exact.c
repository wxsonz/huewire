/* B3: install then uninstall = before, byte for byte, every app: files
** that didn't exist are gone again; no final newline, CRLF kept; works even
** when apps are later removed from config.toml (gcs bug 8) and through
** symlinks. */
#include "install_test.h"

static void	test_existing_edge_cases(void)
{
	char		tmux_home[PATH_MAX_LEN];
	char		ghostty_alt[PATH_MAX_LEN];
	char		mako_cfg[PATH_MAX_LEN];
	char		fuzzel_cfg[PATH_MAX_LEN];
	char		init_lua[PATH_MAX_LEN];
	const char	*tmux_orig;
	const char	*ghostty_orig;
	const char	*mako_orig;
	const char	*fuzzel_orig;
	const char	*init_orig;
	t_tlog		tl;
	t_record	rec;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\", \"mako\", \"fuzzel\", "
		"\"nvim\"]\n");
	tmux_orig = "set -g mouse on";
	ghostty_orig = "font-size = 12\r\n";
	mako_orig = "font=mono\n[urgency=high]\nborder-color=#ff0000\n";
	fuzzel_orig = "[main]\n\nterminal=foot\n";
	init_orig = "vim.opt.number = true\n";

	at_hpath(tmux_home, sizeof(tmux_home), ".tmux.conf");
	it_write(tmux_home, tmux_orig, strlen(tmux_orig));
	it_cpath(ghostty_alt, sizeof(ghostty_alt), "ghostty/config.ghostty");
	it_write(ghostty_alt, ghostty_orig, strlen(ghostty_orig));
	it_cpath(mako_cfg, sizeof(mako_cfg), "mako/config");
	it_write(mako_cfg, mako_orig, strlen(mako_orig));
	it_cpath(fuzzel_cfg, sizeof(fuzzel_cfg), "fuzzel/fuzzel.ini");
	it_write(fuzzel_cfg, fuzzel_orig, strlen(fuzzel_orig));
	it_cpath(init_lua, sizeof(init_lua), "nvim/init.lua");
	it_write(init_lua, init_orig, strlen(init_orig));

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");
	HW_CHECK(it_same_bytes(init_lua, init_orig, strlen(init_orig)),
		"install touched nvim/init.lua");

	/* gcs bug 8: drop all targets from config.toml before uninstall */
	at_write_config("targets = []\n");
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");

	HW_CHECK(it_same_bytes(tmux_home, tmux_orig, strlen(tmux_orig)),
		"tmux.conf (no final newline) not restored byte-for-byte");
	HW_CHECK(it_same_bytes(ghostty_alt, ghostty_orig, strlen(ghostty_orig)),
		"config.ghostty (CRLF) not restored byte-for-byte");
	HW_CHECK(it_same_bytes(mako_cfg, mako_orig, strlen(mako_orig)),
		"mako/config not restored byte-for-byte");
	HW_CHECK(it_same_bytes(fuzzel_cfg, fuzzel_orig, strlen(fuzzel_orig)),
		"fuzzel.ini (blank line after [main]) not restored");
	HW_CHECK(it_same_bytes(init_lua, init_orig, strlen(init_orig)),
		"uninstall touched nvim/init.lua");

	HW_CHECK(record_load("tmux", &rec) == ERR_OK && rec.count == 0,
		"tmux record not dropped");
	HW_CHECK(record_load("nvim", &rec) == ERR_OK && rec.count == 0,
		"nvim record not dropped");
	hw_session_end();
}

static void	test_absent_files_removed(void)
{
	char	tmux_xdg[PATH_MAX_LEN];
	char	ghostty_cfg[PATH_MAX_LEN];
	char	mako_cfg[PATH_MAX_LEN];
	char	fuzzel_cfg[PATH_MAX_LEN];
	t_tlog	tl;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\", "
		"\"mako\", \"fuzzel\"]\n");
	it_cpath(tmux_xdg, sizeof(tmux_xdg), "tmux/tmux.conf");
	it_cpath(ghostty_cfg, sizeof(ghostty_cfg), "ghostty/config");
	it_cpath(mako_cfg, sizeof(mako_cfg), "mako/config");
	it_cpath(fuzzel_cfg, sizeof(fuzzel_cfg), "fuzzel/fuzzel.ini");

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install absent failed");
	HW_CHECK(at_exists(tmux_xdg) && at_exists(ghostty_cfg)
		&& at_exists(mako_cfg) && at_exists(fuzzel_cfg),
		"install did not create missing config files");

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall absent failed");
	HW_CHECK(!at_exists(tmux_xdg), "tmux.conf still exists after uninstall");
	HW_CHECK(!at_exists(ghostty_cfg), "ghostty/config still exists");
	HW_CHECK(!at_exists(mako_cfg), "mako/config still exists");
	HW_CHECK(!at_exists(fuzzel_cfg), "fuzzel.ini still exists");
	hw_session_end();
}

static void	test_symlink_kept(void)
{
	char		real[PATH_MAX_LEN];
	char		link[PATH_MAX_LEN];
	struct stat	st;
	t_tlog		tl;

	hw_session_begin();
	at_write_config("targets = [\"tmux\"]\n");
	at_hpath(real, sizeof(real), "dotfiles/tmux.conf");
	it_write(real, "set -g mouse on\n", 16);
	at_hpath(link, sizeof(link), ".tmux.conf");
	HW_CHECK(symlink(real, link) == 0, "symlink setup failed");

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install symlink failed");
	HW_CHECK(lstat(link, &st) == 0 && S_ISLNK(st.st_mode),
		"install broke symlink");

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall symlink failed");
	HW_CHECK(lstat(link, &st) == 0 && S_ISLNK(st.st_mode),
		"uninstall broke symlink");
	HW_CHECK(it_same_bytes(real, "set -g mouse on\n", 16),
		"real file behind symlink not restored");
	hw_session_end();
}

int	main(void)
{
	test_existing_edge_cases();
	test_absent_files_removed();
	test_symlink_kept();
	return (hw_done());
}
