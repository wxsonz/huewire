/* B3 (yazi, claude, hermes, spicetify, kde): install then uninstall =
** before, byte for byte: no final newline, CRLF kept, files that did not
** exist are gone again; kde puts Plasma's scheme and style back first;
** spicetify's old values go back. */
#include "install_test.h"

#define YAZI_ORIG "# yazi\r\n[flavor]\r\ndark = \"mine\"\r\n[mgr]\r\nx = 1"
#define CLAUDE_ORIG "{\r\n  \"a\": {\"theme\": \"no\"},\r\n  \"theme\": \"dark\"}"
#define SKIN_ORIG "name: mine\r\ncolors:\r\n  banner: '#111111'"
#define DESK_ORIG "[Desktop Entry]\r\nExec=spotify --uri=%u"

/* fake spicetify (old values for the three keys) and fake plasma-apply-*:
** each logs "<tool> <args>" to ran; PATH is only them, no record */
static void	fake_tools(char *ran, size_t cap)
{
	static const char *const	tool[2] = {"plasma-apply-colorscheme",
		"plasma-apply-desktoptheme"};
	char						script[PATH_MAX_LEN + 64];
	char						bin[PATH_MAX_LEN];
	FILE						*f;
	int							i;

	snprintf(ran, cap, "%s/tools-ran", g_hw_session);
	it_fake_spicetify("spicetify ", ran);
	it_spice_set("spotify_launch_flags", "--a|--b");
	it_spice_set("current_theme", "Sleek");
	it_spice_set("color_scheme", "Dracula");
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	for (i = 0; i < 2; i++)
	{
		snprintf(script, sizeof(script), "%s/%s", bin, tool[i]);
		f = fopen(script, "w");
		if (f == NULL)
			hw_skip("test setup: could not write the fake tool");
		fprintf(f, "#!/bin/sh\nprintf '%%s\\n' \"%s $*\" >> '%s'\n",
			tool[i], ran);
		fclose(f);
		chmod(script, 0755);
	}
}

static void	test_existing_files(void)
{
	char	yazi[PATH_MAX_LEN];
	char	claude[PATH_MAX_LEN];
	char	skin[PATH_MAX_LEN];
	char	desk[PATH_MAX_LEN];
	char	prev[PATH_MAX_LEN];
	char	ran[PATH_MAX_LEN];
	char	*log;
	size_t	len;
	t_tlog	tl;
	t_record	rec;
	int		i;
	static const char *const	app[5] = {"yazi", "claude", "hermes",
		"spicetify", "kde"};

	hw_session_begin();
	it_write_config5();
	it_cpath(yazi, sizeof(yazi), "yazi/theme.toml");
	it_write(yazi, YAZI_ORIG, strlen(YAZI_ORIG));
	at_hpath(claude, sizeof(claude), ".claude/settings.json");
	it_write(claude, CLAUDE_ORIG, strlen(CLAUDE_ORIG));
	at_hpath(skin, sizeof(skin), "hh/skins/mine.yaml");
	it_write(skin, SKIN_ORIG, strlen(SKIN_ORIG));
	it_desktop_path(desk, sizeof(desk));
	it_write(desk, DESK_ORIG, strlen(DESK_ORIG));
	it_cache_path(prev, sizeof(prev), "huewire/kde-previous-scheme");
	it_write(prev, "BreezeDark\n", 11);
	it_cache_path(prev, sizeof(prev), "huewire/kde-previous-style");
	it_write(prev, "default\n", 8);
	fake_tools(ran, sizeof(ran));

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");
	log = at_read(ran, &len);
	HW_CHECK(it_has(log, "spicetify -q -n config -- spotify_launch_flags "
			"--a|--b|--remote-debugging-port=9223\n"),
		"spicetify flags not added");
	free(log);
	HW_CHECK(it_spice_is("spotify_launch_flags",
			"--a|--b|--remote-debugging-port=9223"),
		"spicetify launch flags were not stored");
	HW_CHECK(record_load("spicetify", &rec) == ERR_OK && rec.count == 2
		&& rec.entry[0].value[0].had
		&& strcmp(rec.entry[0].value[0].old, "--a|--b") == 0
		&& rec.entry[0].value[1].had
		&& strcmp(rec.entry[0].value[1].old, "Sleek") == 0
		&& rec.entry[0].value[2].had
		&& strcmp(rec.entry[0].value[2].old, "Dracula") == 0,
		"non-empty old spicetify values not recorded");
	HW_CHECK(it_has(tl.out, "spicetify: set spotify_launch_flags"),
		"no set line");
	/* after install, a later apply could rewrite the skin: simulate it */
	it_write(skin, "name: synced\n", 13);

	at_write_config("targets = []\n");
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");
	HW_CHECK(tl.log.err.len == 0, "uninstall said something on err");
	HW_CHECK(it_same_bytes(yazi, YAZI_ORIG, strlen(YAZI_ORIG)),
		"yazi not restored byte for byte");
	HW_CHECK(it_same_bytes(claude, CLAUDE_ORIG, strlen(CLAUDE_ORIG)),
		"claude not restored byte for byte");
	HW_CHECK(it_same_bytes(skin, SKIN_ORIG, strlen(SKIN_ORIG)),
		"hermes skin not put back");
	HW_CHECK(it_same_bytes(desk, DESK_ORIG, strlen(DESK_ORIG)),
		"spotify.desktop not restored byte for byte");
	log = at_read(ran, &len);
	HW_CHECK(it_has(log, "spicetify -q -n config -- spotify_launch_flags "
			"--a|--b current_theme Sleek color_scheme Dracula\n"),
		"spicetify's old values not put back");
	HW_CHECK(it_spice_is("spotify_launch_flags", "--a|--b")
		&& it_spice_is("current_theme", "Sleek")
		&& it_spice_is("color_scheme", "Dracula"),
		"spicetify's stored config was not restored");
	HW_CHECK(it_has(log, "plasma-apply-colorscheme BreezeDark\n")
		&& it_has(log, "plasma-apply-desktoptheme default\n"),
		"kde's scheme and style not put back");
	free(log);
	for (i = 0; i < 5; i++)
		HW_CHECK(record_load(app[i], &rec) == ERR_OK && rec.count == 0,
			"a record is left after uninstall");
	hw_session_end();
}

static void	test_absent_files(void)
{
	char	yazi[PATH_MAX_LEN];
	char	desk[PATH_MAX_LEN];
	char	skin[PATH_MAX_LEN];
	char	*rec;
	t_tlog	tl;

	hw_session_begin();
	it_write_config5();
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	it_cpath(yazi, sizeof(yazi), "yazi/theme.toml");
	it_desktop_path(desk, sizeof(desk));
	at_hpath(skin, sizeof(skin), "hh/skins/mine.yaml");
	it_cache_path(skin, sizeof(skin), "huewire/kde-previous-scheme");
	it_write(skin, "Breeze\n", 7);
	it_cache_path(skin, sizeof(skin), "huewire/kde-previous-style");
	it_write(skin, "\n", 1);
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");
	HW_CHECK(at_exists(yazi), "yazi/theme.toml was not made");
	HW_CHECK(at_exists(desk), "spotify.desktop was not copied");
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");
	HW_CHECK(!at_exists(yazi), "yazi/theme.toml is still there");
	HW_CHECK(!at_exists(desk), "the spotify.desktop copy is still there");
	rec = it_recorded();
	HW_CHECK(it_has(rec, "plasma-apply-colorscheme Breeze\n")
		&& it_has(rec, "plasma-apply-desktoptheme default\n"),
		"kde: the scheme and the style were not put back");
	free(rec);
	it_cache_path(skin, sizeof(skin), "huewire");
	HW_CHECK(!at_exists(skin), "cache/huewire is still there");
	hw_session_end();
}

int	main(void)
{
	test_existing_files();
	test_absent_files();
	return (hw_done());
}
