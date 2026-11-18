/* B1 (yazi, claude, hermes, spicetify, kde): before an app's first change
** its files and old values are recorded; a second install keeps that first
** record (never overwrites). */
#include "install_test.h"

#define YAZI_ORIG "[flavor]\ndark = \"old-dark\"\n# note\n[mgr]\nshow = 1"
#define CLAUDE_ORIG "{\n  \"model\": \"opus\",\n  \"theme\": \"dark\"\n}"
#define YAZI_NEW "[flavor]\nlight = \"huewire\"\ndark = \"huewire\"\n# note\n" \
	"[mgr]\nshow = 1"
#define CLAUDE_NEW "{\n  \"model\": \"opus\",\n  \"theme\": " \
	"\"custom:huewire\"\n}"
#define SKIN_ORIG "name: mine\r\ncolors:\r\n  banner: '#111111'"

static void	check_records(void)
{
	t_record	rec;
	char		buf[4096];
	t_text		orig;
	char		desk[PATH_MAX_LEN];

	HW_CHECK(record_load("yazi", &rec) == ERR_OK && rec.count == 1
		&& rec.entry[0].existed && rec.entry[0].has_orig
		&& rec.entry[0].nvalue == 2, "yazi record");
	HW_CHECK(strcmp(rec.entry[0].value[0].key, "dark") == 0
		&& rec.entry[0].value[0].had
		&& strcmp(rec.entry[0].value[0].old, "old-dark") == 0
		&& strcmp(rec.entry[0].value[1].key, "light") == 0
		&& !rec.entry[0].value[1].had, "yazi old values");
	orig = text_init(buf, sizeof(buf));
	HW_CHECK(record_original("yazi", 0, &orig) == ERR_OK
		&& strcmp(orig.data, YAZI_ORIG) == 0, "yazi orig.0");
	HW_CHECK(record_load("claude", &rec) == ERR_OK && rec.count == 1
		&& rec.entry[0].nvalue == 1
		&& strcmp(rec.entry[0].value[0].old, "dark") == 0, "claude record");
	orig = text_init(buf, sizeof(buf));
	HW_CHECK(record_original("claude", 0, &orig) == ERR_OK
		&& strcmp(orig.data, CLAUDE_ORIG) == 0, "claude orig.0");
	HW_CHECK(record_load("hermes", &rec) == ERR_OK && rec.count == 1
		&& rec.entry[0].existed && rec.entry[0].has_orig, "hermes record");
	orig = text_init(buf, sizeof(buf));
	HW_CHECK(record_original("hermes", 0, &orig) == ERR_OK
		&& strcmp(orig.data, SKIN_ORIG) == 0, "hermes orig.0");
	it_desktop_path(desk, sizeof(desk));
	HW_CHECK(record_load("spicetify", &rec) == ERR_OK && rec.count == 2
		&& rec.entry[0].path[0] == '\0' && rec.entry[0].nvalue == 3
		&& strcmp(rec.entry[0].value[0].key, "spotify_launch_flags") == 0
		&& strcmp(rec.entry[0].value[1].key, "current_theme") == 0
		&& strcmp(rec.entry[0].value[2].key, "color_scheme") == 0,
		"spicetify settings entry");
	HW_CHECK(strcmp(rec.entry[1].path, desk) == 0 && !rec.entry[1].existed
		&& !rec.entry[1].has_orig && rec.entry[1].wrote[0] != '\0',
		"spicetify desktop entry (a copy: it did not exist)");
	HW_CHECK(record_load("kde", &rec) == ERR_OK && rec.count == 1,
		"kde record");
}

int	main(void)
{
	char		yazi[PATH_MAX_LEN];
	char		claude[PATH_MAX_LEN];
	char		skin[PATH_MAX_LEN];
	char		buf[4096];
	char		*rec;
	t_text		orig;
	t_tlog		tl;

	hw_session_begin();
	it_write_config5();
	it_cpath(yazi, sizeof(yazi), "yazi/theme.toml");
	it_write(yazi, YAZI_ORIG, strlen(YAZI_ORIG));
	at_hpath(claude, sizeof(claude), ".claude/settings.json");
	it_write(claude, CLAUDE_ORIG, strlen(CLAUDE_ORIG));
	at_hpath(skin, sizeof(skin), "hh/skins/mine.yaml");
	it_write(skin, SKIN_ORIG, strlen(SKIN_ORIG));
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "first install failed");
	HW_CHECK(tl.log.err.len == 0, "first install said something on err");
	HW_CHECK(it_same_bytes(yazi, YAZI_NEW, strlen(YAZI_NEW)), "yazi bytes");
	HW_CHECK(it_same_bytes(claude, CLAUDE_NEW, strlen(CLAUDE_NEW)),
		"claude bytes");
	HW_CHECK(it_same_bytes(skin, SKIN_ORIG, strlen(SKIN_ORIG)),
		"hermes install changed the skin");
	rec = it_recorded();
	HW_CHECK(it_has(rec, "spicetify -n config spotify_launch_flags\n")
		&& it_has(rec, "spicetify -n config current_theme\n")
		&& it_has(rec, "spicetify -n config color_scheme\n")
		&& it_has(rec, "spicetify -q -n config -- spotify_launch_flags "
			"--remote-debugging-port=9223\n"
			"spicetify -n config spotify_launch_flags\n"), "spicetify lines");
	free(rec);
	check_records();

	/* a second install, with the files edited, keeps the first record */
	it_write(yazi, "[flavor]\ndark = \"huewire\"\n", 26);
	it_write(skin, "name: other\n", 12);
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "second install failed");
	orig = text_init(buf, sizeof(buf));
	HW_CHECK(record_original("yazi", 0, &orig) == ERR_OK
		&& strcmp(orig.data, YAZI_ORIG) == 0, "second install: yazi orig.0");
	orig = text_init(buf, sizeof(buf));
	HW_CHECK(record_original("hermes", 0, &orig) == ERR_OK
		&& strcmp(orig.data, SKIN_ORIG) == 0, "second install: hermes orig.0");
	hw_session_end();
	return (hw_done());
}
