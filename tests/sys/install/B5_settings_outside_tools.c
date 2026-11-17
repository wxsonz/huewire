/* B5 (spicetify, kde): outside tools only through sys/exec; with a fake
** spicetify on PATH (HUEWIRE_RECORD unset) the old values are read and the
** flag written; a missing tool is one `err` line and the other apps are
** still done; a tool that fails is told with its exit code. */
#include "install_test.h"

static void	test_fake_spicetify(void)
{
	char	ran[700];
	char	*log;
	size_t	len;
	t_tlog	tl;

	hw_session_begin();
	at_fake_path("spicetify", 0, ran, sizeof(ran));
	at_write_config("targets = [\"spicetify\"]\n");
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");
	log = at_read(ran, &len);
	HW_CHECK(log != NULL && at_same(log, "-q config spotify_launch_flags\n"
			"-q config current_theme\n-q config color_scheme\n"
			"-q config spotify_launch_flags --remote-debugging-port=9223\n",
			"fake spicetify args"), "spicetify was not asked as it should");
	free(log);
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "second install failed");
	log = at_read(ran, &len);
	HW_CHECK(log != NULL && strlen(log) == len && len < 200,
		"second install ran spicetify again");
	free(log);
	hw_session_end();
}

static void	test_missing_tools(void)
{
	t_record	rec;
	t_tlog		tl;
	char		yazi[PATH_MAX_LEN];

	hw_session_begin();
	at_fake_path(NULL, 0, NULL, 0);
	it_write_config5();
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_NOT_FOUND,
		"a missing spicetify should be ERR_NOT_FOUND");
	HW_CHECK(strcmp(tl.err, "huewire: spicetify: spicetify not found\n") == 0,
		"err should be the one line naming spicetify");
	it_cpath(yazi, sizeof(yazi), "yazi/theme.toml");
	HW_CHECK(at_exists(yazi), "yazi was not done after spicetify failed");
	HW_CHECK(record_load("kde", &rec) == ERR_OK && rec.count == 1,
		"kde was not done after spicetify failed");
	HW_CHECK(record_load("spicetify", &rec) == ERR_OK && rec.count == 1
		&& rec.entry[0].path[0] != '\0',
		"only the desktop copy should be recorded");
	it_cache_path(yazi, sizeof(yazi), "huewire/kde-previous-scheme");
	it_write(yazi, "Breeze\n", 7);
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_NOT_FOUND,
		"a missing plasma-apply-colorscheme should be ERR_NOT_FOUND");
	HW_CHECK(strcmp(tl.err,
			"huewire: kde: plasma-apply-colorscheme not found\n") == 0,
		"err should name plasma-apply-colorscheme");
	HW_CHECK(record_load("kde", &rec) == ERR_OK && rec.count == 1
		&& at_exists(yazi), "kde's record and saved scheme must stay");
	HW_CHECK(record_load("yazi", &rec) == ERR_OK && rec.count == 0,
		"the other apps were still put back");
	hw_session_end();
}

static void	test_failing_tool(void)
{
	char	ran[700];
	t_tlog	tl;

	hw_session_begin();
	at_fake_path("spicetify", 3, ran, sizeof(ran));
	at_write_config("targets = [\"spicetify\"]\n");
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_IO, "a failing spicetify is ERR_IO");
	HW_CHECK(strcmp(tl.err, "huewire: spicetify: spicetify failed "
			"(exit 3)\n") == 0, "err should say the exit code");
	hw_session_end();
}

int	main(void)
{
	test_fake_spicetify();
	test_missing_tools();
	test_failing_tool();
	return (hw_done());
}
