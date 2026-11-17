/* B4: de_kde_wallpaper records qdbus6 under HUEWIRE_RECORD, and with fake
** qdbus6/busctl scripts in PATH runs busctl for each all-digit screen on
** qdbus6 exit 0, ignores non-digit tokens, handles missing/failing qdbus6
** as *n = 0 ERR_OK, and skips failing busctl calls. Never real Plasma.
** sys/de_kde/CONTRACT.md */
#include "de_kde_test.h"

static void	make_tool(const char *dir, const char *name, const char *body)
{
	char	path[PATH_MAX_LEN];
	char	all[4096];

	snprintf(path, sizeof(path), "%s/%s", dir, name);
	snprintf(all, sizeof(all), "#!/bin/sh\n%s\n", body);
	dk_write_bytes(path, all, strlen(all), 0755);
}

static void	install_recorders(const char *bin, const char *log,
			const char *qdbus_script, const char *busctl_script)
{
	char	qbody[4096];
	char	bbody[4096];

	snprintf(qbody, sizeof(qbody),
		"printf 'qdbus6' >> '%s'\n"
		"for a in \"$@\"; do printf '|%%s' \"$a\" >> '%s'; done\n"
		"printf '\\n' >> '%s'\n%s",
		log, log, log, qdbus_script);
	snprintf(bbody, sizeof(bbody),
		"printf 'busctl' >> '%s'\n"
		"for a in \"$@\"; do printf '|%%s' \"$a\" >> '%s'; done\n"
		"printf '\\n' >> '%s'\n%s",
		log, log, log, busctl_script);
	make_tool(bin, "qdbus6", qbody);
	make_tool(bin, "busctl", bbody);
}

int	main(void)
{
	char		bin[DK_PATH_LEN];
	char		empty_bin[DK_PATH_LEN];
	char		log[DK_PATH_LEN];
	char		buf[4096];
	char		want[4096];
	t_text		want_t;
	uint32_t	n;
	t_err		err;
	const char	*js;
	const char	*p;
	char		orig_path[4096];

	hw_session_begin();
	p = getenv("PATH");
	snprintf(orig_path, sizeof(orig_path), "%s", p != NULL ? p : "");
	js = "print('0,1');";
	/* 1. HUEWIRE_RECORD: qdbus6 line recorded, *n is 0 */
	n = 99;
	err = de_kde_wallpaper(js, "#1e1e2e", &n);
	HW_CHECK(err == ERR_OK && n == 0, "record gives ERR_OK and n == 0");
	{
		const char	*argv[6] = {"qdbus6", "org.kde.plasmashell",
			"/PlasmaShell", "org.kde.PlasmaShell.evaluateScript", js, NULL};

		want_t = text_init(want, sizeof(want));
		HW_CHECK(exec_line(argv, &want_t) == ERR_OK, "exec_line");
		text_put(&want_t, "\n");
		dk_read_file(getenv("HUEWIRE_RECORD"), buf, sizeof(buf));
		HW_CHECK(strcmp(buf, want) == 0, "record file matches qdbus6 line");
	}
	/* 2. unset HUEWIRE_RECORD; use fake tools in PATH (never real Plasma) */
	unsetenv("HUEWIRE_RECORD");
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	snprintf(empty_bin, sizeof(empty_bin), "%s/empty", g_hw_session);
	snprintf(log, sizeof(log), "%s/calls.log", g_hw_session);
	dk_mkdir_p(bin);
	dk_mkdir_p(empty_bin);
	/* 2a. stdout "0,1\n" -> busctl for 0 and 1 with exact gcs arguments */
	setenv("PATH", bin, 1);
	unlink(log);
	install_recorders(bin, log, "printf '0,1\\n'\nexit 0", "exit 0");
	err = de_kde_wallpaper(js, "#1e1e2e", &n);
	HW_CHECK(err == ERR_OK && n == 2, "0,1 gives n == 2");
	dk_read_file(log, buf, sizeof(buf));
	snprintf(want, sizeof(want),
		"qdbus6|org.kde.plasmashell|/PlasmaShell|"
		"org.kde.PlasmaShell.evaluateScript|%s\n"
		"busctl|--user|call|org.kde.plasmashell|/PlasmaShell|"
		"org.kde.PlasmaShell|setWallpaper|sa{sv}u|org.kde.color|"
		"1|Color|s|#1e1e2e|0\n"
		"busctl|--user|call|org.kde.plasmashell|/PlasmaShell|"
		"org.kde.PlasmaShell|setWallpaper|sa{sv}u|org.kde.color|"
		"1|Color|s|#1e1e2e|1\n", js);
	HW_CHECK(strcmp(buf, want) == 0, "0,1 exact qdbus6 and busctl args");
	/* 2b. stdout "0,x" -> busctl only for 0 */
	unlink(log);
	install_recorders(bin, log, "printf '0,x\\n'\nexit 0", "exit 0");
	err = de_kde_wallpaper(js, "#abcdef", &n);
	HW_CHECK(err == ERR_OK && n == 1, "0,x gives n == 1");
	dk_read_file(log, buf, sizeof(buf));
	snprintf(want, sizeof(want),
		"qdbus6|org.kde.plasmashell|/PlasmaShell|"
		"org.kde.PlasmaShell.evaluateScript|%s\n"
		"busctl|--user|call|org.kde.plasmashell|/PlasmaShell|"
		"org.kde.PlasmaShell|setWallpaper|sa{sv}u|org.kde.color|"
		"1|Color|s|#abcdef|0\n", js);
	HW_CHECK(strcmp(buf, want) == 0, "0,x runs busctl only for 0");
	/* 2c. qdbus6 exit 1 -> no busctl, *n 0, ERR_OK */
	unlink(log);
	install_recorders(bin, log, "printf '0,1\\n'\nexit 1", "exit 0");
	n = 99;
	err = de_kde_wallpaper(js, "#1e1e2e", &n);
	HW_CHECK(err == ERR_OK && n == 0, "qdbus6 exit 1 gives n == 0, ERR_OK");
	dk_read_file(log, buf, sizeof(buf));
	snprintf(want, sizeof(want),
		"qdbus6|org.kde.plasmashell|/PlasmaShell|"
		"org.kde.PlasmaShell.evaluateScript|%s\n", js);
	HW_CHECK(strcmp(buf, want) == 0, "qdbus6 exit 1 runs no busctl");
	/* 2d. no qdbus6 in PATH -> *n 0, ERR_OK */
	setenv("PATH", empty_bin, 1);
	n = 99;
	err = de_kde_wallpaper(js, "#1e1e2e", &n);
	HW_CHECK(err == ERR_OK && n == 0, "missing qdbus6 gives n == 0, ERR_OK");
	/* 2e. one failing busctl is not counted */
	setenv("PATH", bin, 1);
	unlink(log);
	install_recorders(bin, log, "printf '0,1\\n'\nexit 0",
		"shift 12\nif [ \"$1\" = \"1\" ]; then exit 1; fi\nexit 0");
	err = de_kde_wallpaper(js, "#1e1e2e", &n);
	HW_CHECK(err == ERR_OK && n == 1, "one failing busctl gives n == 1");
	if (orig_path[0] != '\0')
		setenv("PATH", orig_path, 1);
	else
		unsetenv("PATH");
	return (hw_done());
}
