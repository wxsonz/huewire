/* B6 (yazi, claude, hermes, spicetify, kde): uninstall deletes what
** sys/apply writes for the app (single and pair names; kde both slots) and
** then-empty folders named huewire*; a user's file beside them stays, and
** so does hermes's skin (it is put back, not deleted). */
#include "install_test.h"

static const char *const	GEN[] = {
	"yazi/flavors/huewire.yazi/flavor.toml",
	"yazi/flavors/huewire-light.yazi/flavor.toml",
	"yazi/flavors/huewire-dark.yazi/tmtheme.xml",
	"spicetify/Themes/huewire/color.ini",
	"spicetify/Themes/huewire/user.css",
};

int	main(void)
{
	static const t_target	target[4] = {TARGET_YAZI, TARGET_CLAUDE,
		TARGET_SPICETIFY, TARGET_KDE};
	t_schemes				pair;
	t_schemes				single;
	t_tlog					tl;
	char					p[PATH_MAX_LEN];
	char					keep[PATH_MAX_LEN];
	size_t					i;
	int						k;

	hw_session_begin();
	it_write_config5();
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	at_hpath(p, sizeof(p), ".claude");
	mkdir(p, 0755);
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");
	pair = at_pair(1, 2);
	single = at_single(3);
	for (k = 0; k < 4; k++)
	{
		at_log_init(&tl);
		HW_CHECK(apply_run(target[k], &pair, &tl.log) == ERR_OK, "apply pair");
		at_log_init(&tl);
		HW_CHECK(apply_run(target[k], &single, &tl.log) == ERR_OK,
			"apply single");
	}
	it_cpath(keep, sizeof(keep), "yazi/flavors/mine.yazi/flavor.toml");
	it_write(keep, "# mine\n", 7);
	it_cpath(p, sizeof(p), GEN[0]);
	HW_CHECK(at_exists(p), "no yazi flavor before uninstall");
	at_hpath(p, sizeof(p), ".claude/themes/huewire.json");
	HW_CHECK(at_exists(p), "no claude theme before uninstall");

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");
	for (i = 0; i < sizeof(GEN) / sizeof(GEN[0]); i++)
	{
		it_cpath(p, sizeof(p), GEN[i]);
		HW_CHECK(!at_exists(p), "a generated file is still there");
	}
	it_cpath(p, sizeof(p), "yazi/flavors/huewire.yazi");
	HW_CHECK(!at_exists(p), "an empty huewire.yazi folder is still there");
	it_cpath(p, sizeof(p), "spicetify/Themes/huewire");
	HW_CHECK(!at_exists(p), "an empty Themes/huewire folder is still there");
	HW_CHECK(it_same_bytes(keep, "# mine\n", 7), "a user's flavor was touched");
	at_hpath(p, sizeof(p), ".claude/themes/huewire.json");
	HW_CHECK(!at_exists(p), "claude's theme file is still there");
	snprintf(p, sizeof(p), "%s/color-schemes/HuewireA.colors",
		getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(p), "kde's HuewireA.colors is still there");
	snprintf(p, sizeof(p), "%s/color-schemes/HuewireB.colors",
		getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(p), "kde's HuewireB.colors is still there");
	snprintf(p, sizeof(p), "%s/plasma/desktoptheme/HuewireA",
		getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(p), "kde's HuewireA folder is still there");
	hw_session_end();
	return (hw_done());
}
