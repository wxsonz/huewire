/* B5 (spicetify, kde): outside tools only through sys/exec; with a fake
** spicetify on PATH (HUEWIRE_RECORD unset) the old values are read and the
** flag written; a missing tool is one `err` line and the other apps are
** still done; a tool that fails is told with its exit code. */
#include "install_test.h"

static void	test_fake_spicetify(void)
{
	char		ran[PATH_MAX_LEN];
	char		*log;
	char		*log2;
	size_t		len;
	t_record	rec;
	t_tlog		tl;

	hw_session_begin();
	snprintf(ran, sizeof(ran), "%s/spicetify-ran", g_hw_session);
	it_fake_spicetify("", ran);
	it_spice_set("spotify_launch_flags", "--old");
	it_spice_set("current_theme", "Nord");
	it_spice_set("color_scheme", "Dark");
	at_write_config("targets = [\"spicetify\"]\n");
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");
	HW_CHECK(tl.log.err.len == 0, "install said something on err");
	log = at_read(ran, &len);
	HW_CHECK(log != NULL && at_same(log, "-n config spotify_launch_flags\n"
			"-n config current_theme\n-n config color_scheme\n"
			"-q -n config -- spotify_launch_flags "
			"--old|--remote-debugging-port=9223\n"
			"-n config spotify_launch_flags\n",
			"fake spicetify args"), "spicetify was not asked as it should");
	HW_CHECK(it_spice_is("spotify_launch_flags",
			"--old|--remote-debugging-port=9223"),
		"spicetify launch flags were not stored");
	HW_CHECK(record_load("spicetify", &rec) == ERR_OK && rec.count == 2
		&& rec.entry[0].value[0].had
		&& strcmp(rec.entry[0].value[0].old, "--old") == 0
		&& strcmp(rec.entry[0].value[1].old, "Nord") == 0
		&& strcmp(rec.entry[0].value[2].old, "Dark") == 0,
		"old values not recorded");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "second install failed");
	log2 = at_read(ran, &len);
	HW_CHECK(log2 != NULL && strcmp(log, log2) == 0,
		"second install ran spicetify again");
	free(log);
	free(log2);
	hw_session_end();
}

static void	test_spicetify_didnt_take_and_first_run(void)
{
	char		ran[PATH_MAX_LEN];
	char		first[PATH_MAX_LEN];
	t_record	rec;
	t_tlog		tl;

	/* 1. a stub that exits 0 without storing (e.g. drops --value): fails */
	hw_session_begin();
	at_fake_path("spicetify", 0, ran, sizeof(ran));
	at_write_config("targets = [\"spicetify\"]\n");
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_IO,
		"unverified spicetify write must fail with ERR_IO");
	HW_CHECK(strcmp(tl.err,
			"huewire: spicetify: spotify_launch_flags didn't take\n") == 0,
		"err should say spotify_launch_flags didn't take");
	HW_CHECK(record_load("spicetify", &rec) == ERR_OK && rec.count == 1
		&& rec.entry[0].path[0] != '\0',
		"failed flags write should not stay in record");
	hw_session_end();

	/* 2. first-run config-xpui.ini generation message on read: retried */
	hw_session_begin();
	snprintf(ran, sizeof(ran), "%s/spicetify-ran", g_hw_session);
	it_fake_spicetify("", ran);
	it_spice_set("spotify_launch_flags", "--kept");
	snprintf(first, sizeof(first), "%s/spice/.first_run", g_hw_session);
	it_write(first, "1\n", 2);
	at_write_config("targets = [\"spicetify\"]\n");
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed after first run");
	HW_CHECK(record_load("spicetify", &rec) == ERR_OK && rec.count == 2
		&& strcmp(rec.entry[0].value[0].old, "--kept") == 0,
		"first-run message polluted recorded old value");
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
	test_spicetify_didnt_take_and_first_run();
	test_missing_tools();
	test_failing_tool();
	return (hw_done());
}
