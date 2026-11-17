/* B2 (yazi, claude, hermes, spicetify, kde): install twice = once: the
** second prints `already installed` per app, every file's bytes stay, and
** no outside process runs again. */
#include "install_test.h"


int	main(void)
{
	char		yazi[PATH_MAX_LEN];
	char		claude[PATH_MAX_LEN];
	char		skin[PATH_MAX_LEN];
	char		desk[PATH_MAX_LEN];
	char		*b[4];
	size_t		n[4];
	char		*rec1;
	char		*rec2;
	t_tlog		tl;
	int			i;

	hw_session_begin();
	it_write_config5();
	it_cpath(yazi, sizeof(yazi), "yazi/theme.toml");
	it_write(yazi, "[mgr]\nshow = 1\n", 15);
	at_hpath(claude, sizeof(claude), ".claude/settings.json");
	it_write(claude, "{\"theme\": \"light\"}\n", 19);
	at_hpath(skin, sizeof(skin), "hh/skins/mine.yaml");
	it_write(skin, "name: mine\n", 11);
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	it_desktop_path(desk, sizeof(desk));

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "first install failed");
	HW_CHECK(!it_has(tl.out, "already installed"),
		"first install said already installed");
	b[0] = at_read(yazi, &n[0]);
	b[1] = at_read(claude, &n[1]);
	b[2] = at_read(skin, &n[2]);
	b[3] = at_read(desk, &n[3]);
	rec1 = it_recorded();
	at_age(yazi);

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "second install failed");
	HW_CHECK(it_lines(tl.out, "yazi: already installed") == 1
		&& it_lines(tl.out, "claude: already installed") == 1
		&& it_lines(tl.out, "hermes: already installed") == 1
		&& it_lines(tl.out, "spicetify: already installed") == 1
		&& it_lines(tl.out, "kde: already installed") == 1,
		"second install: one already installed per app");
	HW_CHECK(it_same_bytes(yazi, b[0], n[0]) && it_same_bytes(claude, b[1], n[1])
		&& it_same_bytes(skin, b[2], n[2]) && it_same_bytes(desk, b[3], n[3]),
		"second install changed a file");
	rec2 = it_recorded();
	HW_CHECK(rec1 != NULL && rec2 != NULL && strcmp(rec1, rec2) == 0,
		"second install ran an outside process");
	for (i = 0; i < 4; i++)
		free(b[i]);
	free(rec1);
	free(rec2);
	hw_session_end();
	return (hw_done());
}
