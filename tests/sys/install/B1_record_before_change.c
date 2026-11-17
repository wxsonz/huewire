/* B1: before an app's first change, its files are recorded (bytes, existed);
** a second install keeps that first record (never overwrites). Also checks
** file selection rules, stub rows, config refusal, and gcs bug 6. */
#include "install_test.h"

static void	test_record_and_selection(void)
{
	char		tmux_home[PATH_MAX_LEN];
	char		ghostty_alt[PATH_MAX_LEN];
	char		ghostty_main[PATH_MAX_LEN];
	char		mako_cfg[PATH_MAX_LEN];
	char		fuzzel_cfg[PATH_MAX_LEN];
	char		orig_buf[4096];
	t_tlog		tl;
	t_record	rec;
	t_text		orig;
	char		*got;
	size_t		len;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\", \"mako\", \"fuzzel\", "
		"\"nvim\", \"yazi\"]\n");
	at_hpath(tmux_home, sizeof(tmux_home), ".tmux.conf");
	it_write(tmux_home, "set -g mouse on\n", 16);
	it_cpath(ghostty_alt, sizeof(ghostty_alt), "ghostty/config.ghostty");
	it_write(ghostty_alt, "font-size = 13\n", 15);
	it_cpath(fuzzel_cfg, sizeof(fuzzel_cfg), "fuzzel/fuzzel.ini");
	it_write(fuzzel_cfg, "[main]\nterminal=foot\n", 21);
	it_cpath(mako_cfg, sizeof(mako_cfg), "mako/config");

	/* 1. first install records original bytes and existence */
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "first install failed");
	HW_CHECK(strstr(tl.out, "yazi: install not built yet\n") != NULL,
		"stub row did not print install not built yet");

	HW_CHECK(record_load("tmux", &rec) == ERR_OK && rec.count == 1,
		"tmux record missing");
	HW_CHECK(strcmp(rec.entry[0].path, tmux_home) == 0,
		"tmux did not pick ~/.tmux.conf when only it existed");
	HW_CHECK(rec.entry[0].existed && rec.entry[0].has_orig,
		"tmux record did not mark existed/has_orig");
	orig = text_init(orig_buf, sizeof(orig_buf));
	HW_CHECK(record_original("tmux", 0, &orig) == ERR_OK
		&& strcmp(orig.data, "set -g mouse on\n") == 0,
		"tmux orig.0 mismatch");

	HW_CHECK(record_load("ghostty", &rec) == ERR_OK && rec.count == 1,
		"ghostty record missing");
	HW_CHECK(strcmp(rec.entry[0].path, ghostty_alt) == 0,
		"ghostty did not pick config.ghostty when only it existed");

	HW_CHECK(record_load("mako", &rec) == ERR_OK && rec.count == 1,
		"mako record missing");
	HW_CHECK(strcmp(rec.entry[0].path, mako_cfg) == 0,
		"mako record path wrong");
	HW_CHECK(!rec.entry[0].existed && !rec.entry[0].has_orig,
		"mako record should mark existed=false for new file");

	HW_CHECK(record_load("nvim", &rec) == ERR_OK && rec.count == 1,
		"nvim record missing");

	/* 2. edit tmux.conf (keeping huewire line) & create ghostty/config, then
	** run install a second time: first records must NOT be overwritten */
	got = at_read(tmux_home, &len);
	HW_CHECK(got != NULL, "missing tmux.conf");
	if (got != NULL)
	{
		char	edited[4096];

		snprintf(edited, sizeof(edited), "# user edit\n%s", got);
		it_write(tmux_home, edited, strlen(edited));
		free(got);
	}
	it_cpath(ghostty_main, sizeof(ghostty_main), "ghostty/config");
	it_write(ghostty_main, "theme = dark\n", 13);

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "second install failed");
	orig = text_init(orig_buf, sizeof(orig_buf));
	HW_CHECK(record_original("tmux", 0, &orig) == ERR_OK
		&& strcmp(orig.data, "set -g mouse on\n") == 0,
		"second install overwrote tmux orig.0");
	HW_CHECK(it_same_bytes(ghostty_main, "theme = dark\n", 13),
		"second install touched newly created ghostty/config");
	hw_session_end();
}

static void	test_failure_does_not_stop_rest(void)
{
	char		mako_dir[PATH_MAX_LEN];
	char		fuzzel_cfg[PATH_MAX_LEN];
	t_tlog		tl;
	t_record	rec;

	if (geteuid() == 0)
		return ;
	hw_session_begin();
	at_write_config("targets = [\"mako\", \"fuzzel\", \"nvim\"]\n");
	it_cpath(mako_dir, sizeof(mako_dir), "mako");
	mkdir(mako_dir, 0755);
	chmod(mako_dir, 0555);
	it_cpath(fuzzel_cfg, sizeof(fuzzel_cfg), "fuzzel/fuzzel.ini");
	it_write(fuzzel_cfg, "[main]\n", 7);

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_IO,
		"failing mako should return ERR_IO");
	chmod(mako_dir, 0755);
	HW_CHECK(strncmp(tl.err, "huewire: mako:", 14) == 0,
		"err should name mako");
	HW_CHECK(record_load("fuzzel", &rec) == ERR_OK && rec.count == 1,
		"fuzzel did not install after mako failed");
	HW_CHECK(record_load("nvim", &rec) == ERR_OK && rec.count == 1,
		"nvim did not install after mako failed");
	hw_session_end();
}

static void	test_bad_config_touches_nothing(void)
{
	char		tmux_cfg[PATH_MAX_LEN];
	t_tlog		tl;
	t_record	rec;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"kitty\"]\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_BAD_INPUT,
		"unknown target should return ERR_BAD_INPUT");
	HW_CHECK(strstr(tl.err, "kitty") != NULL, "err should name kitty");
	it_cpath(tmux_cfg, sizeof(tmux_cfg), "tmux/tmux.conf");
	HW_CHECK(!at_exists(tmux_cfg), "unknown target created tmux.conf");
	HW_CHECK(record_load("tmux", &rec) == ERR_OK && rec.count == 0,
		"unknown target created tmux record");
	at_write_config("targets = \"not-an-array\"\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_BAD_INPUT,
		"bad config should return ERR_BAD_INPUT");
	HW_CHECK(at_one_line(&tl.log.err), "bad config err should be one line");
	hw_session_end();
}

int	main(void)
{
	test_record_and_selection();
	test_failure_does_not_stop_rest();
	test_bad_config_touches_nothing();
	return (hw_done());
}
