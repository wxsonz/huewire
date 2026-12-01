/* B1-B4, B6 (vesktop): install adds "huewire.theme.css" to Vencord's
** enabledThemes (recorded first); twice = once; uninstall = before, byte
** for byte; an edit after install stays and only huewire's entry goes; no
** file: "add ... yourself", nothing made; the generated theme goes. */
#include "install_test.h"

#define ORIG "{\r\n    \"useQuickCss\": true,\r\n    \"enabledThemes\": [\r\n" \
	"        \"mine.css\"\r\n    ],\r\n    \"plugins\": {}\r\n}"
#define WANT "{\r\n    \"useQuickCss\": true,\r\n    \"enabledThemes\": [\r\n" \
	"        \"mine.css\",\r\n        \"huewire.theme.css\"\r\n    ],\r\n" \
	"    \"plugins\": {}\r\n}"

static void	settings_path(char *buf, size_t cap)
{
	it_cpath(buf, cap, "vesktop/settings/settings.json");
}

static void	test_round_trip(void)
{
	char		path[PATH_MAX_LEN];
	char		theme[PATH_MAX_LEN];
	t_tlog		tl;
	t_record	rec;
	t_schemes	s;

	hw_session_begin();
	at_write_config("targets = [\"vesktop\"]\n");
	settings_path(path, sizeof(path));
	it_write(path, ORIG, strlen(ORIG));
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install: ERR_OK");
	HW_CHECK(it_same_bytes(path, WANT, strlen(WANT)),
		"install: the entry added, every other byte kept");
	HW_CHECK(it_has(tl.out, "vesktop: set enabledThemes in"), "a set line");
	HW_CHECK(record_load("vesktop", &rec) == ERR_OK && rec.count == 1
		&& rec.entry[0].existed, "B1: the file is recorded");
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK
		&& it_has(tl.out, "vesktop: already installed"),
		"B2: the second install is already installed");
	HW_CHECK(it_same_bytes(path, WANT, strlen(WANT)), "B2: bytes unchanged");
	s = at_single(5);
	at_log_init(&tl);
	HW_CHECK(apply_run(TARGET_VESKTOP, &s, &tl.log) == ERR_OK, "apply");
	it_cpath(theme, sizeof(theme), "vesktop/themes/huewire.theme.css");
	HW_CHECK(at_exists(theme), "the theme was written");
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK && tl.log.err.len == 0,
		"uninstall: ERR_OK, nothing on err");
	HW_CHECK(it_same_bytes(path, ORIG, strlen(ORIG)),
		"B3: settings.json back byte for byte");
	HW_CHECK(!at_exists(theme), "B6: the generated theme is gone");
	hw_session_end();
}

static void	test_edited_after(void)
{
	char	path[PATH_MAX_LEN];
	t_tlog	tl;
	char	*edited;

	hw_session_begin();
	at_write_config("targets = [\"vesktop\"]\n");
	settings_path(path, sizeof(path));
	it_write(path, ORIG, strlen(ORIG));
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install: ERR_OK");
	edited = "{\"enabledThemes\": [\"huewire.theme.css\", \"new.css\"], "
		"\"x\": 2}";
	it_write(path, edited, strlen(edited));
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall: ERR_OK");
	edited = "{\"enabledThemes\": [\"new.css\"], \"x\": 2}";
	HW_CHECK(it_same_bytes(path, edited, strlen(edited)),
		"B4: the edit stays, only huewire's entry goes");
	HW_CHECK(it_has(tl.out, "changed since install"), "B4: says so");
	hw_session_end();
}

static void	test_no_file(void)
{
	char	path[PATH_MAX_LEN];
	t_tlog	tl;

	hw_session_begin();
	at_write_config("targets = [\"vesktop\"]\n");
	settings_path(path, sizeof(path));
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "no file: ERR_OK");
	HW_CHECK(it_has(tl.out, "vesktop: add \"huewire.theme.css\" to "
			"enabledThemes in"), "no file: add ... yourself");
	HW_CHECK(!at_exists(path), "no file: none made");
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "no file: uninstall ERR_OK");
	HW_CHECK(!at_exists(path), "no file: still none");
	hw_session_end();
}

int	main(void)
{
	test_round_trip();
	test_edited_after();
	test_no_file();
	return (hw_done());
}
